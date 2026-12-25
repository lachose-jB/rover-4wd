// =============================================================================
//  rover-4wd — firmware principal (ESP32-S3 + caméra OV2640)
// -----------------------------------------------------------------------------
//  Vue d'ensemble :
//   - Caméra : flux MJPEG sur http://<ip>:81/stream (serveur esp_http_server).
//   - UI web + commandes : http://<ip>/ (LittleFS) + WebSocket /ws (port 80).
//   - Pilotage : L298N (classe Motors), capteurs US-016 + batterie, IMU option.
//   - Sécurité : anti-collision (mode manuel), failsafe perte de liaison,
//                arrêt d'urgence, alerte inclinaison (IMU) et batterie faible.
//   - Modes : MANUEL (commandes directes) / AUTO (évitement autonome).
//
//  Protocole WebSocket (JSON) — navigateur -> rover :
//     {"cmd":"drive","dir":"F|B|L|R|S","speed":0..255}
//     {"cmd":"mode","auto":true|false}
//     {"cmd":"estop"}            arrêt d'urgence (verrouille les moteurs)
//     {"cmd":"clear"}            lève l'arrêt d'urgence
//     {"cmd":"reg","on":bool}    active/coupe la régulation de vitesse (PID)
//  rover -> navigateur (télémétrie périodique) :
//     {"dist":cm,"bat":%,"vbat":V,"mode":"M|A","estop":bool,
//      "pitch":deg,"roll":deg,"tilt":bool,"speed":0..255,"dir":"F..",
//      "rpmL":tr/min,"rpmR":tr/min,"reg":bool,"head":deg,"blk":bool}
// =============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include "esp_camera.h"
#include "esp_http_server.h"

#include "config.h"
#include "camera_pins.h"
#include "motors.h"
#include "sensors.h"
#include "imu.h"
#include "encoders.h"
#include "speed_control.h"

// ----------------------------------------------------------------------------
// État global
// ----------------------------------------------------------------------------
Motors          motors;
Imu             imu;
Encoders        encoders;
SpeedControl    pid;
AsyncWebServer  server(80);
AsyncWebSocket  ws("/ws");
httpd_handle_t  streamHttpd = nullptr;

struct State {
  bool    autoMode   = false;
  bool    estop      = false;
  char    dir        = 'S';
  uint8_t speed      = 160;
  float   distCm     = -1;
  int     batPct     = 0;
  float   vbat       = 0;
  ImuData imuData;
  float    heading   = 0;   // cap relatif (°) intégré depuis le gyro
  bool     blocked   = false;
  uint32_t stallSince = 0;  // depuis quand les roues sont immobiles (commandé)
  uint32_t blockHoldMs = 0; // arrêt forcé après blocage (manuel)
  uint32_t lastCmdMs = 0;   // dernière commande de pilotage reçue (failsafe)
} st;

// ----------------------------------------------------------------------------
// Caméra
// ----------------------------------------------------------------------------
static bool initCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_6;   // canal LEDC dédié à l'horloge caméra
  c.ledc_timer   = LEDC_TIMER_2;
  c.pin_d0=CAM_PIN_D0; c.pin_d1=CAM_PIN_D1; c.pin_d2=CAM_PIN_D2; c.pin_d3=CAM_PIN_D3;
  c.pin_d4=CAM_PIN_D4; c.pin_d5=CAM_PIN_D5; c.pin_d6=CAM_PIN_D6; c.pin_d7=CAM_PIN_D7;
  c.pin_xclk=CAM_PIN_XCLK; c.pin_pclk=CAM_PIN_PCLK;
  c.pin_vsync=CAM_PIN_VSYNC; c.pin_href=CAM_PIN_HREF;
  c.pin_sccb_sda=CAM_PIN_SIOD; c.pin_sccb_scl=CAM_PIN_SIOC;
  c.pin_pwdn=CAM_PIN_PWDN; c.pin_reset=CAM_PIN_RESET;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size   = FRAMESIZE_VGA;    // 640x480 ; baisser si WiFi faible
  c.jpeg_quality = 12;               // 10..20 (plus bas = meilleure qualité)
  c.fb_count     = 2;                // 2 avec PSRAM
  c.fb_location  = CAMERA_FB_IN_PSRAM;
  c.grab_mode    = CAMERA_GRAB_LATEST;
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) { Serial.printf("[cam] init KO 0x%x\n", err); return false; }
  return true;
}

// Handler MJPEG (schéma classique de l'exemple CameraWebServer).
static esp_err_t streamHandler(httpd_req_t* req) {
  static const char* BOUNDARY = "\r\n--frame\r\n";
  static const char* CTYPE =
      "multipart/x-mixed-replace;boundary=frame";
  httpd_resp_set_type(req, CTYPE);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  char part[64];
  while (true) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) { break; }
    int hl = snprintf(part, sizeof(part),
        "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
    if (httpd_resp_send_chunk(req, BOUNDARY, strlen(BOUNDARY)) != ESP_OK ||
        httpd_resp_send_chunk(req, part, hl) != ESP_OK ||
        httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len) != ESP_OK) {
      esp_camera_fb_return(fb); break;
    }
    esp_camera_fb_return(fb);
  }
  return ESP_OK;
}

static void startCameraServer() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.server_port = CAM_STREAM_PORT;
  cfg.ctrl_port   = CAM_STREAM_PORT;
  httpd_uri_t uri = { .uri="/stream", .method=HTTP_GET,
                      .handler=streamHandler, .user_ctx=nullptr };
  if (httpd_start(&streamHttpd, &cfg) == ESP_OK)
    httpd_register_uri_handler(streamHttpd, &uri);
}

// ----------------------------------------------------------------------------
// WiFi : STA, repli en point d'accès si échec
// ----------------------------------------------------------------------------
static void initWifi() {
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[wifi] connexion");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(400); Serial.print('.');
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[wifi] STA %s\n", WiFi.localIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_FALLBACK_SSID, AP_FALLBACK_PASS);
    Serial.printf("\n[wifi] AP %s -> %s\n", AP_FALLBACK_SSID,
                  WiFi.softAPIP().toString().c_str());
  }
}

// ----------------------------------------------------------------------------
// WebSocket : réception des commandes
// ----------------------------------------------------------------------------
static void onWsMessage(void* arg, uint8_t* data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len)) return;        // JSON invalide -> ignore
  const char* cmd = doc["cmd"] | "";

  if (!strcmp(cmd, "drive")) {
    if (st.estop) return;                             // verrouillé
    st.dir   = (doc["dir"] | "S")[0];
    st.speed = doc["speed"] | st.speed;
    st.lastCmdMs = millis();
  } else if (!strcmp(cmd, "mode")) {
    st.autoMode = doc["auto"] | false;
    motors.stop(); st.dir = 'S';
  } else if (!strcmp(cmd, "estop")) {
    st.estop = true; motors.stop(); st.dir = 'S';
  } else if (!strcmp(cmd, "clear")) {
    st.estop = false; st.lastCmdMs = millis();
  } else if (!strcmp(cmd, "reg")) {
    pid.setEnabled(doc["on"] | false);                // active/coupe le PID
  }
}

static void onWsEvent(AsyncWebSocket* s, AsyncWebSocketClient* c,
                      AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_DATA) {
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len &&
        info->opcode == WS_TEXT) onWsMessage(arg, data, len);
  }
}

// ----------------------------------------------------------------------------
// Logique de pilotage
// ----------------------------------------------------------------------------
static void applyManual(float dt) {
  // Anti-collision : interdit d'avancer si obstacle trop proche.
  if (st.dir == 'F' && st.distCm > 0 && st.distCm < OBSTACLE_STOP_CM) {
    motors.stop(); pid.reset(); return;
  }
  if (st.dir == 'S') { motors.stop(); pid.reset(); return; }

  uint8_t sp = st.speed;
  if (st.dir == 'F' && st.distCm > 0 && st.distCm < OBSTACLE_SLOW_CM)
    sp = min<uint8_t>(sp, MOTOR_SPEED_MIN + 30);      // ralentit à l'approche

  uint8_t pl, pr;
  if (pid.enabled())                                  // boucle fermée (encodeurs)
    pid.compute(sp, encoders.ppsLeft(), encoders.ppsRight(), dt, pl, pr);
  else                                                // boucle ouverte (PWM direct)
    { pl = sp; pr = sp; }

  // Aide au contrôle de direction (IMU) : en ligne droite, le lacet (gyroZ)
  // biaise le PWM entre les deux côtés pour contrer la dérive.
#if USE_IMU && HEADING_ASSIST
  if ((st.dir == 'F' || st.dir == 'B') && st.imuData.present) {
    int corr = (int)constrain(HEADING_KP * st.imuData.gyroZ,
                              -(float)HEADING_MAX_CORR, (float)HEADING_MAX_CORR);
    pl = (uint8_t)constrain((int)pl - corr, MOTOR_SPEED_MIN, 255);
    pr = (uint8_t)constrain((int)pr + corr, MOTOR_SPEED_MIN, 255);
  }
#endif
  motors.driveSides(st.dir, pl, pr);
}

// Évitement autonome : avance, et devant un obstacle -> stop, recule, tourne.
static void applyAuto() {
  static uint32_t phaseUntil = 0;
  static char     phase = 'F';
  uint32_t now = millis();

  bool obstacle = (st.distCm > 0 && st.distCm < OBSTACLE_STOP_CM) || st.blocked;
  if (obstacle && phase == 'F') {
    phase = 'B'; phaseUntil = now + 400;              // recule 0,4 s
  }
  if (now > phaseUntil) {
    if (phase == 'B') { phase = 'R'; phaseUntil = now + 500; } // tourne 0,5 s
    else              { phase = 'F'; }                          // repart
  }
  motors.drive(phase, (phase=='F') ? st.speed : MOTOR_SPEED_MIN + 40);
}

// ----------------------------------------------------------------------------
// Télémétrie
// ----------------------------------------------------------------------------
static void broadcastTelemetry() {
  JsonDocument doc;
  doc["dist"]  = (int)st.distCm;
  doc["bat"]   = st.batPct;
  doc["vbat"]  = round(st.vbat * 10) / 10.0;
  doc["mode"]  = st.autoMode ? "A" : "M";
  doc["estop"] = st.estop;
  doc["pitch"] = (int)st.imuData.pitch;
  doc["roll"]  = (int)st.imuData.roll;
  doc["tilt"]  = st.imuData.tiltWarn;
  doc["speed"] = motors.lastSpeed();
  doc["dir"]   = String(motors.lastDir());
  doc["rpmL"]  = encoders.rpmLeft();
  doc["rpmR"]  = encoders.rpmRight();
  doc["reg"]   = pid.enabled();
  doc["head"]  = (int)st.heading;     // orientation (cap relatif, °)
  doc["blk"]   = st.blocked;          // rover bloqué
  char buf[320]; size_t n = serializeJson(doc, buf);
  ws.textAll(buf, n);
}

// ----------------------------------------------------------------------------
// setup / loop
// ----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n== rover-4wd : démarrage ==");

  pinMode(PIN_LED_MODE, OUTPUT);     digitalWrite(PIN_LED_MODE, LOW);
  pinMode(PIN_LED_OBSTACLE, OUTPUT); digitalWrite(PIN_LED_OBSTACLE, LOW);
#if PIN_BUZZER
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
#endif

  motors.begin();
  Sensors::begin();
  encoders.begin();
  pid.begin();
  st.imuData.present = imu.begin();
  Serial.printf("[imu] %s\n", st.imuData.present ? "présent" : "absent/désactivé");

  if (!LittleFS.begin(true)) Serial.println("[fs] LittleFS KO (uploadfs ?)");
  if (!initCamera())         Serial.println("[cam] caméra indisponible");
  else                       startCameraServer();

  initWifi();

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
  server.on("/info", HTTP_GET, [](AsyncWebServerRequest* r){
    JsonDocument d;
    d["ip"]     = WiFi.localIP().toString();
    d["stream"] = String("http://") + WiFi.localIP().toString() + ":" + CAM_STREAM_PORT + "/stream";
    String out; serializeJson(d, out);
    r->send(200, "application/json", out);
  });
  server.begin();
  st.lastCmdMs = millis();
  Serial.println("[web] serveur prêt");
}

void loop() {
  static uint32_t tSense = 0, tTelem = 0, tCtrl = 0;
  uint32_t now = millis();

  // 1) Capteurs lents (~100 ms) : distance, batterie, inclinaison
  if (now - tSense > 100) {
    tSense = now;
    st.distCm  = Sensors::distanceFiltered();
    st.vbat    = Sensors::batteryVolts();
    st.batPct  = Sensors::batteryPercent();
    st.imuData = imu.read();
  }

  // 2) Boucle de contrôle (REG_PERIOD_MS) : encodeurs + PID + décision moteurs
  if (now - tCtrl >= REG_PERIOD_MS) {
    float dt = (now - tCtrl) / 1000.0f;
    tCtrl = now;
    encoders.update();
    bool liaisonPerdue = (now - st.lastCmdMs > FAILSAFE_MS);

    // Orientation : cap relatif intégré depuis le gyro (lacet)
    if (st.imuData.present) {
      st.heading += st.imuData.gyroZ * dt;
      if (st.heading < 0) st.heading += 360.0f;
      else if (st.heading >= 360) st.heading -= 360.0f;
    }

    // Détection de blocage : commandé à rouler mais roues immobiles.
    float vit = max(encoders.ppsLeft(), encoders.ppsRight());
    bool commandeBouger = !st.estop && st.dir != 'S' && st.speed > 0;
    if (commandeBouger && vit < BLOCKED_PPS) {
      if (st.stallSince == 0) st.stallSince = now;
    } else {
      st.stallSince = 0;
    }
    if (st.stallSince && now - st.stallSince > BLOCKED_MS) {
      if (!st.blocked) st.blockHoldMs = now + BLOCKED_HOLD_MS;  // arrêt forcé
      st.blocked = true;
    } else if (now > st.blockHoldMs) {
      st.blocked = false;
    }

    if (st.estop) {
      motors.stop(); pid.reset();
    } else if (st.imuData.present && st.imuData.tiltWarn) {
      motors.stop(); pid.reset();                    // sécurité retournement
    } else if (st.autoMode) {
      applyAuto();                                   // bloqué -> évitement
    } else if (st.blocked) {
      motors.stop(); pid.reset();                    // bloqué en manuel : arrêt
    } else if (liaisonPerdue) {
      motors.stop(); st.dir = 'S'; pid.reset();
    } else {
      applyManual(dt);                               // manuel (PID si activé)
    }
  }

  // 3) Signalisation
  digitalWrite(PIN_LED_MODE, st.autoMode ? HIGH : LOW);
  bool obstacle = (st.distCm > 0 && st.distCm < OBSTACLE_STOP_CM);
  digitalWrite(PIN_LED_OBSTACLE, (obstacle || st.blocked) ? HIGH : LOW);
#if PIN_BUZZER
  digitalWrite(PIN_BUZZER, (obstacle || st.blocked || st.batPct < 10) ? HIGH : LOW);
#endif

  // 4) Télémétrie + ménage WebSocket
  if (now - tTelem > TELEMETRY_MS) { tTelem = now; broadcastTelemetry(); }
  ws.cleanupClients();
}

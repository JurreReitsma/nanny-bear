// ege_cloud.cpp - Ege
// my part: wifi + azure iot hub (mqtt over tls) + active buzzer + rgb eyes
// it gets the co2 value from my teammate's get_CO2_level() (via main.cpp),
// I dont change their files.
//
// mqtt = esp-mqtt from esp-idf (comes with the arduino-esp32 core), same as my
// C/wokwi version (bear_net.c). wifi = arduino WiFi.h
// sources: espressif example protocols/mqtt/ssl, microsoft learn
// "communicate with an iot hub using the mqtt protocol"
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "esp_idf_version.h"
#include "mqtt_client.h"
#include "ege_cloud.h"
#include "ege_secrets.h"

// ---------- settings ----------
// pins = table 3.2 / chapter 4 (11 dec: buzzer 19 -> 33, eye 2 32/33 -> 16/17
// so gpio 32 stays free for the mode jumper and 21/22 stay for i2c)
#define PIN_BUZZER     33        // active buzzer, HIGH = beep
#define EYE_L_R 25
#define EYE_L_G 26
#define EYE_L_B 27
#define EYE_R_R 16
#define EYE_R_G 17
#define EYE_R_B 23
#define CO2_ALERT      1500      // ppm, team choice: room air ~1000, breath ~8000
#define SEND_EVERY_MS  15000     // 15s = 5760 msg/day (free hub = 8000)

#define HUB     "guardian-bear-hub.azure-devices.net"
#define DEVICE  "guardian-bear-01"
#define MQTT_URI  "mqtts://" HUB ":8883"
#define MQTT_USER HUB "/" DEVICE "/?api-version=2021-04-12"
#define TOPIC_SEND "devices/" DEVICE "/messages/events/"

// azure root certificate (DigiCert Global Root G2 + Microsoft RSA Root 2017)
// so we check the server is really azure (no setInsecure!)
static const char AZURE_CA[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh\n"
    "MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
    "d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n"
    "MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT\n"
    "MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n"
    "b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG\n"
    "9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI\n"
    "2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx\n"
    "1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ\n"
    "q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz\n"
    "tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ\n"
    "vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP\n"
    "BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV\n"
    "5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY\n"
    "1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4\n"
    "NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG\n"
    "Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91\n"
    "8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe\n"
    "pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl\n"
    "MrY=\n"
    "-----END CERTIFICATE-----\n"
    "-----BEGIN CERTIFICATE-----\n"
    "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\n"
    "RA+GsCyRxj3qrg+E\n"
    "-----END CERTIFICATE-----\n";

// ---------- state ----------
esp_mqtt_client_handle_t mqtt;
volatile bool mqttOk = false;
volatile bool playMode = false;     // false = babysitter
volatile bool sendMode = false;     // tell the twin our mode
volatile bool identify = false;
volatile unsigned long buzzUntil = 0;  // dashboard beep until this millis()
int lastCo2 = -1;
bool alarmOn = false;
unsigned long seq = 0;

// ---------- eyes ----------
// each colour just on/off, both eyes the same
void eyes(bool r, bool g, bool b) {
  digitalWrite(EYE_L_R, r); digitalWrite(EYE_L_G, g); digitalWrite(EYE_L_B, b);
  digitalWrite(EYE_R_R, r); digitalWrite(EYE_R_G, g); digitalWrite(EYE_R_B, b);
}
const char *eyeName = "blue";

// ---------- messages from the cloud ----------
// small helper: number after "key": in a json text
int jsonInt(const char *json, const char *key, int def) {
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char *p = strstr(json, pat);
  return p ? atoi(p + strlen(pat)) : def;
}

void setMode(const char *json) {
  String s = json;
  int r = s.indexOf("\"reported\"");     // whole twin also has old mode in "reported"
  if (r >= 0) s = s.substring(0, r);
  if (s.indexOf("\"mode\":\"play\"") >= 0)       playMode = true;
  if (s.indexOf("\"mode\":\"babysitter\"") >= 0) playMode = false;
  sendMode = true;
  Serial.printf("[mode] %s\n", playMode ? "play" : "babysitter");
}

// direct method = button on the dashboard
void doMethod(const char *name, const char *rid, const char *payload) {
  char resp[120] = "{}";
  int status = 200;
  if (strcmp(name, "buzz") == 0) {
    int sec = jsonInt(payload, "seconds", 3);
    if (sec > 30) sec = 30;
    buzzUntil = millis() + sec * 1000UL;
    snprintf(resp, sizeof(resp), "{\"result\":\"buzzing\",\"seconds\":%d}", sec);
  } else if (strcmp(name, "stopBuzz") == 0) {
    buzzUntil = 0;
    strcpy(resp, "{\"result\":\"stopped\"}");
  } else if (strcmp(name, "identify") == 0) {
    identify = true;
    strcpy(resp, "{\"result\":\"blinking\"}");
  } else if (strcmp(name, "getStatus") == 0) {
    snprintf(resp, sizeof(resp), "{\"mode\":\"%s\",\"co2_ppm\":%d,\"uptime_s\":%lu}",
             playMode ? "play" : "babysitter", lastCo2, millis() / 1000);
  } else if (strcmp(name, "setMode") == 0) {
    setMode(payload);
    snprintf(resp, sizeof(resp), "{\"mode\":\"%s\"}", playMode ? "play" : "babysitter");
  } else {
    status = 404;
    strcpy(resp, "{\"error\":\"unknown method\"}");
  }
  char topic[80];
  snprintf(topic, sizeof(topic), "$iothub/methods/res/%d/?$rid=%s", status, rid);
  esp_mqtt_client_publish(mqtt, topic, resp, 0, 0, 0);
  Serial.printf("[cloud] method %s -> %d %s\n", name, status, resp);
}

void onMessage(const char *topic, const char *payload) {
  Serial.printf("[cloud] got %s %s\n", topic, payload);
  if (strncmp(topic, "$iothub/twin/res/200", 20) == 0) setMode(payload);            // whole twin
  else if (strncmp(topic, "$iothub/twin/PATCH/properties/desired/", 38) == 0) setMode(payload);
  else if (strncmp(topic, "$iothub/methods/POST/", 21) == 0) {
    // topic = $iothub/methods/POST/{name}/?$rid={rid}
    char name[32] = "";
    const char *start = topic + 21;
    const char *slash = strchr(start, '/');
    const char *rid = strstr(topic, "$rid=");
    if (!slash || !rid) return;
    int n = slash - start;
    if (n > 31) n = 31;
    strncpy(name, start, n);
    name[n] = 0;
    doMethod(name, rid + 5, payload);
  }
}

// esp-mqtt calls this for every event
void mqttEvent(void *arg, esp_event_base_t base, int32_t id, void *data) {
  esp_mqtt_event_handle_t ev = (esp_mqtt_event_handle_t)data;
  if (id == MQTT_EVENT_CONNECTED) {
    mqttOk = true;
    Serial.println("[cloud] MQTT connected to Azure IoT Hub (TLS, cert checked)");
    esp_mqtt_client_subscribe(mqtt, "$iothub/methods/POST/#", 0);
    esp_mqtt_client_subscribe(mqtt, "$iothub/twin/res/#", 0);
    esp_mqtt_client_subscribe(mqtt, "$iothub/twin/PATCH/properties/desired/#", 0);
    esp_mqtt_client_publish(mqtt, "$iothub/twin/GET/?$rid=1", "", 0, 0, 0);   // ask current mode
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    mqttOk = false;
    Serial.println("[cloud] MQTT disconnected, retrying by itself");
  } else if (id == MQTT_EVENT_DATA) {
    if (ev->current_data_offset != 0 || ev->data_len != ev->total_data_len) return;  // skip big split msgs
    static char topic[160], payload[1500];
    int tl = ev->topic_len < 159 ? ev->topic_len : 159;
    int pl = ev->data_len < 1499 ? ev->data_len : 1499;
    memcpy(topic, ev->topic, tl);   topic[tl] = 0;
    memcpy(payload, ev->data, pl);  payload[pl] = 0;
    onMessage(topic, payload);
  } else if (id == MQTT_EVENT_ERROR) {
    // connect refused 4/5 = token wrong or EXPIRED
    Serial.printf("[cloud] mqtt error type=%d\n", ev->error_handle->error_type);
  }
}

// ---------- telemetry ----------
void sendTelemetry() {
  char co2Txt[10];
  if (lastCo2 >= 0) snprintf(co2Txt, sizeof(co2Txt), "%d", lastCo2); else strcpy(co2Txt, "null");
  const char *alert = alarmOn ? "co2_high" : "";
  char json[300];
  snprintf(json, sizeof(json),
    "{\"device\":\"bear01\",\"fw\":\"arduino-1.0\",\"seq\":%lu,\"mode\":\"%s\",\"alert\":\"%s\","
    "\"co2_ppm\":%s,\"eyes\":\"%s\",\"buzzer\":%d,\"rssi\":%d,\"uptime_s\":%lu}",
    seq, playMode ? "play" : "babysitter", alert, co2Txt, eyeName,
    (alarmOn && !playMode) || millis() < buzzUntil ? 1 : 0, WiFi.RSSI(), millis() / 1000);
  char topic[90];
  snprintf(topic, sizeof(topic), TOPIC_SEND "%s%s", alarmOn ? "alert=" : "", alert);  // alert as msg property
  esp_mqtt_client_publish(mqtt, topic, json, 0, 1, 0);
  Serial.printf("[cloud] sent %s\n", json);
  seq++;
}

// ---------- setup ----------
void ege_setup() {
  pinMode(PIN_BUZZER, OUTPUT);
  int eyePins[6] = { EYE_L_R, EYE_L_G, EYE_L_B, EYE_R_R, EYE_R_G, EYE_R_B };
  for (int i = 0; i < 6; i++) pinMode(eyePins[i], OUTPUT);
  eyes(0, 0, 1);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[wifi] connecting to %s ...\n", WIFI_SSID);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("[wifi] connected, IP %s\n", WiFi.localIP().toString().c_str());
  else {
    // status 1 = network not found (5 GHz? name wrong?), 4 = wrong password, 6 = disconnected
    Serial.printf("[wifi] no wifi yet (status %d), bear works offline and keeps trying\n", WiFi.status());
    int n = WiFi.scanNetworks();            // show what the esp32 can see (only 2.4 GHz)
    Serial.printf("[wifi] %d networks found:\n", n);
    for (int i = 0; i < n; i++)
      Serial.printf("   \"%s\"  ch %d  %d dBm\n", WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
    WiFi.begin(WIFI_SSID, WIFI_PASS);       // try again after the scan
  }

  configTime(0, 0, "pool.ntp.org");   // real time for the cert check (ok if it fails)

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
  esp_mqtt_client_config_t cfg = {};
  cfg.broker.address.uri = MQTT_URI;
  cfg.broker.verification.certificate = AZURE_CA;
  cfg.credentials.client_id = DEVICE;
  cfg.credentials.username = MQTT_USER;
  cfg.credentials.authentication.password = MQTT_PASSWORD;
  cfg.session.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
  cfg.session.keepalive = 60;
  cfg.network.timeout_ms = 30000;
  cfg.buffer.size = 2048;
#else
  esp_mqtt_client_config_t cfg = {};
  cfg.uri = MQTT_URI;
  cfg.cert_pem = AZURE_CA;
  cfg.client_id = DEVICE;
  cfg.username = MQTT_USER;
  cfg.password = MQTT_PASSWORD;
  cfg.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
  cfg.keepalive = 60;
  cfg.network_timeout_ms = 30000;
  cfg.buffer_size = 2048;
#endif
  mqtt = esp_mqtt_client_init(&cfg);
  esp_mqtt_client_register_event(mqtt, MQTT_EVENT_ANY, mqttEvent, NULL);
  esp_mqtt_client_start(mqtt);   // connects + reconnects by itself
}

// ---------- loop ----------
void ege_loop(int co2) {
  static unsigned long lastSend = 0, lastTick = 0;
  static bool blink = false, first = true;
  static int playColor = 0;

  if (co2 != -1) lastCo2 = co2;          // -1 = teammate's function has no new value
  bool newAlarm = !alarmOn && lastCo2 >= CO2_ALERT;
  alarmOn = lastCo2 >= CO2_ALERT;

  if (identify) {                        // blink white ~3s
    identify = false;
    for (int i = 0; i < 5; i++) { eyes(1, 1, 1); delay(300); eyes(0, 0, 0); delay(300); }
  }

  // buzzer: 0.5s on / 0.5s off when alarm (babysitter) or dashboard button
  bool buzz = (alarmOn && !playMode) || millis() < buzzUntil;
  digitalWrite(PIN_BUZZER, buzz && (millis() / 500) % 2 == 0 ? HIGH : LOW);

  if (millis() - lastTick >= 1000) {     // eyes every 1s
    lastTick = millis();
    blink = !blink;
    if (!playMode) {
      if (alarmOn) { eyes(blink, 0, 0); eyeName = "red"; }   // red blinking
      else         { eyes(0, 0, 1);     eyeName = "blue"; }  // night light
    } else {
      if (lastTick % 4000 < 1000) playColor = (playColor + 1) % 3;   // new colour every ~4s
      if (playColor == 0) { eyes(0, 1, 0); eyeName = "green"; }
      if (playColor == 1) { eyes(0, 1, 1); eyeName = "cyan"; }
      if (playColor == 2) { eyes(1, 1, 0); eyeName = "yellow"; }
    }
  }

  if (!mqttOk) return;
  if (sendMode) {
    esp_mqtt_client_publish(mqtt, "$iothub/twin/PATCH/properties/reported/?$rid=2",
                            playMode ? "{\"mode\":\"play\"}" : "{\"mode\":\"babysitter\"}", 0, 0, 0);
    sendMode = false;
  }
  if (first || millis() - lastSend >= SEND_EVERY_MS || newAlarm) {
    sendTelemetry();
    lastSend = millis();
    first = false;
  }
}

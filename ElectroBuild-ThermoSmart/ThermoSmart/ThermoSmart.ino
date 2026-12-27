// ElectroBuild ThermoSmart - ESP8266 NodeMCU + DHT11 (D2) + 5V relay (D1)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <ESP8266mDNS.h>
#include <EEPROM.h>
#include <DHT.h>
#include "page.h"
#include "logo.h"

const char* AP_SSID = "ElectroBuild ThermoSmart";
const char* AP_PASS = "Electrobuild2027";   // min 8 characters
#define RELAY_PIN D1
#define DHT_PIN   D2

DHT dht(DHT_PIN, DHT11);
ESP8266WebServer server(80);
DNSServer dns;

struct Config { uint32_t magic; int16_t onT, offT; uint8_t enabled; char ssid[33]; char pass[65]; };
const uint32_t MAGIC = 0xEB010002;
Config cfg;

float tempC = 0, hum = 0;
bool sensorOk = false, heating = false;
uint8_t fails = 0;
unsigned long lastRead = 0, wifiTimer = 0;
bool joining = false;

void joinHome() {
  if (!cfg.ssid[0]) return;
  WiFi.begin(cfg.ssid, cfg.pass);
  joining = true; wifiTimer = millis();
}

bool apOn = false;
unsigned long upSince = 0, downSince = 0;

void startAP() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns.start(53, "*", WiFi.softAPIP());
  apOn = true;
}

void stopAP() {
  dns.stop();
  WiFi.softAPdisconnect(true);   // station only from now on
  apOn = false;
}

// Home Wi-Fi connected: hotspot off (after 60 s, so the IP can be read).
// Home Wi-Fi lost: hotspot on again.
void wifiTask() {
  if (!cfg.ssid[0]) return;
  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    joining = false; wifiTimer = now; downSince = 0;
    if (!upSince) upSince = now;
    if (apOn && now - upSince > 60000) stopAP();
    return;
  }
  upSince = 0;
  if (!apOn) {
    if (!downSince) downSince = now;
    if (now - downSince > 15000) {
      WiFi.disconnect(); startAP(); joining = false; wifiTimer = now;
    }
    return;
  }
  // stop searching after 30 s so the hotspot stays stable, retry every 3 min
  if (joining && now - wifiTimer > 30000) { WiFi.disconnect(); joining = false; wifiTimer = now; }
  else if (!joining && now - wifiTimer > 180000) joinHome();
}

bool fromAP() { return server.client().localIP() == WiFi.softAPIP(); }

String esc(const char* s) {
  String o;
  for (; *s; s++) { if (*s == '"' || *s == '\\') o += '\\'; if ((uint8_t)*s >= 32) o += *s; }
  return o;
}

void handleScan() {
  if (!fromAP()) { server.send(403, "text/plain", "Scan from the device's own hotspot."); return; }
  int n = WiFi.scanComplete();
  if (server.hasArg("start") && n != WIFI_SCAN_RUNNING) {
    // a pending connection attempt blocks scanning, so stop it first
    if (WiFi.status() != WL_CONNECTED) { WiFi.disconnect(); joining = false; wifiTimer = millis(); }
    WiFi.scanDelete();
    WiFi.scanNetworks(true);                // runs in the background
    n = WIFI_SCAN_RUNNING;
  }
  if (n < 0) { server.send(200, "application/json", "{\"done\":false}"); return; }
  String j = "{\"done\":true,\"list\":[";
  for (int i = 0; i < n && i < 25; i++) {
    if (i) j += ",";
    j += "{\"s\":\"" + esc(WiFi.SSID(i).c_str()) + "\",\"r\":" + String(WiFi.RSSI(i));
    j += ",\"l\":"; j += WiFi.encryptionType(i) == ENC_TYPE_NONE ? "false}" : "true}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleWifi() {
  if (!fromAP()) { server.send(403, "text/plain", "Change Wi-Fi from the device's own hotspot."); return; }
  String s = server.arg("ssid"), p = server.arg("pass");
  if (s.length() < 1 || s.length() > 32 || p.length() > 63) {
    server.send(400, "text/plain", "Enter a valid Wi-Fi name and password."); return;
  }
  strlcpy(cfg.ssid, s.c_str(), sizeof(cfg.ssid));
  strlcpy(cfg.pass, p.c_str(), sizeof(cfg.pass));
  saveConfig();
  server.send(200, "text/plain", "OK");
  delay(300);
  WiFi.disconnect();
  joinHome();
}

// Active LOW relay: ON = pull the pin LOW, OFF = release the pin (INPUT)
void setRelay(bool on) {
  if (on) {
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, LOW);
  } else {
    pinMode(RELAY_PIN, INPUT);
  }
}

void saveConfig() { EEPROM.put(0, cfg); EEPROM.commit(); }

void control() {
  if (!cfg.enabled || !sensorOk) heating = false;
  else if (tempC <= cfg.onT)  heating = true;
  else if (tempC >= cfg.offT) heating = false;
  // between the two limits: keep the last state
  setRelay(heating);
}

void readSensor() {
  float h = dht.readHumidity(), t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    if (fails < 3) fails++;
    if (fails >= 3) sensorOk = false;       // fail safe: heater off
  } else {
    fails = 0; sensorOk = true; tempC = t; hum = h;
  }
  control();
}

void sendStatus() {
  char v[140];
  snprintf(v, sizeof(v), "{\"ok\":%s,\"t\":%.1f,\"h\":%.0f,\"heat\":%s,\"en\":%s,\"on\":%d,\"off\":%d",
           sensorOk ? "true" : "false", tempC, hum, heating ? "true" : "false",
           cfg.enabled ? "true" : "false", cfg.onT, cfg.offT);
  String j = v;
  j += ",\"ap\":"; j += fromAP() ? "true" : "false";
  j += ",\"ssid\":\"" + esc(cfg.ssid) + "\"";
  j += ",\"ip\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("")) + "\"}";
  server.send(200, "application/json", j);
}

void handleSet() {
  Config n = cfg;
  if (server.hasArg("en")) n.enabled = server.arg("en") == "1";
  if (server.hasArg("on"))  n.onT  = server.arg("on").toInt();
  if (server.hasArg("off")) n.offT = server.arg("off").toInt();
  if (n.onT < 0 || n.offT > 50 || n.onT >= n.offT) {
    server.send(400, "text/plain", "Use 0 to 50. The on value must be lower than the off value.");
    return;
  }
  cfg = n;
  saveConfig();
  control();
  server.send(200, "text/plain", "OK");
}

void setup() {
  setRelay(false);   // relay stays off at power-up
  Serial.begin(115200);
  EEPROM.begin(sizeof(Config));
  EEPROM.get(0, cfg);
  if (cfg.magic != MAGIC) {
    memset(&cfg, 0, sizeof(cfg));   // enabled = 0, empty Wi-Fi
    cfg.magic = MAGIC; cfg.onT = 20; cfg.offT = 25;
    saveConfig(); }
  dht.begin();

  WiFi.persistent(false);
  startAP();
  joinHome();

  server.on("/", [] { server.send_P(200, "text/html", PAGE); });
  server.on("/emblem.jpg", [] { server.send_P(200, "image/jpeg", (PGM_P)EMBLEM_JPG, sizeof(EMBLEM_JPG)); });
  server.on("/word.png", [] { server.send_P(200, "image/png", (PGM_P)WORD_PNG, sizeof(WORD_PNG)); });
  server.on("/api/status", sendStatus);
  server.on("/api/set", HTTP_POST, handleSet);
  server.on("/api/scan", handleScan);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.onNotFound([] {
    if (!fromAP()) { server.send(404, "text/plain", "Not found"); return; }
    server.sendHeader("Location", "http://192.168.4.1/");
    server.send(302, "text/plain", "");
  });
  server.begin();
  MDNS.begin("thermosmart");
  MDNS.addService("http", "tcp", 80);
  Serial.println(WiFi.softAPIP());
}

void loop() {
  dns.processNextRequest();
  server.handleClient();
  MDNS.update();
  wifiTask();
  if (millis() - lastRead >= 2500) { lastRead = millis(); readSensor(); }
}

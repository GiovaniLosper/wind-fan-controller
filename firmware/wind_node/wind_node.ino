// Wind fan controller for ESP32 DevKit (Arduino core 3.x). No extra libraries.
// Controls a variable speed drive (VFD). It never switches motor power itself.
#include <WiFi.h>
#include <WebServer.h>
#include "wind.h"
#include "link.h"
#include "page.h"
#include "secrets.h"

static_assert(sizeof(AP_PASSWORD) > 8, "Wi-Fi password needs at least 8 characters");
static_assert(__builtin_strcmp(AP_PASSWORD, "change-me") != 0, "Change the example password in secrets.h");

constexpr int SPEED_PIN = 25;   // PWM to an isolated PWM-to-0-10 V module
constexpr int RUN_PIN = 26;     // isolated relay across the drive's run input; high = run
constexpr int ARM_PIN = 27;     // switch to GND: closed = armed, broken wire = safe
constexpr int PWM_HZ = 1000, PWM_BITS = 10;

WebServer server(80);
Link control;
Wind wind;

bool switchOn() { return digitalRead(ARM_PIN) == LOW; }

void drive() {
  const bool run = control.armed && wind.running();
  ledcWrite(SPEED_PIN, run ? wind.output * ((1 << PWM_BITS) - 1) / 10000 : 0);
  digitalWrite(RUN_PIN, run ? HIGH : LOW);
}

void update() {
  const uint32_t now = millis();
  control.tick(switchOn(), now);
  if (!control.armed) wind.stop();
  wind.tick(now);
  drive();
}

void reply(int code = 200, uint32_t token = 0) {
  char json[260];
  snprintf(json, sizeof(json),
           "{\"switch\":%s,\"armed\":%s,\"mode\":%u,\"level\":%u,\"cap\":%u,\"ramp\":%u,"
           "\"output\":%ld,\"recording\":%s,\"recorded\":%d,\"token\":%lu}",
           switchOn() ? "true" : "false", control.armed ? "true" : "false",
           wind.mode, wind.level, wind.cap, wind.rampS, (long)(wind.output / 100),
           wind.recording ? "true" : "false", wind.length, (unsigned long)token);
  server.send(code, "application/json", json);
}

// A custom header cannot be sent by another website without permission.
bool fromPage() {
  if (server.header("X-FX") == "1") return true;
  server.send(403, "text/plain", "Forbidden");
  return false;
}
uint32_t token() { return strtoul(server.arg("token").c_str(), nullptr, 10); }
long number(const char *name) { return server.hasArg(name) ? server.arg(name).toInt() : -1; }

void setup() {
  pinMode(RUN_PIN, OUTPUT);
  digitalWrite(RUN_PIN, LOW);
  pinMode(ARM_PIN, INPUT_PULLUP);
  ledcAttach(SPEED_PIN, PWM_HZ, PWM_BITS);
  ledcWrite(SPEED_PIN, 0);
  WiFi.softAP(AP_NAME, AP_PASSWORD);

  server.on("/", HTTP_GET, [] { server.send(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, [] { reply(); });
  server.on("/api/arm", HTTP_POST, [] {
    if (!fromPage()) return;
    const uint32_t fresh = esp_random() | 1;
    update();
    if (control.arm(switchOn(), millis(), fresh)) reply(200, fresh);
    else reply(409);
  });
  server.on("/api/stop", HTTP_POST, [] {   // anyone on the network may stop
    if (!fromPage()) return;
    control.stop();
    update();
    reply();
  });
  server.on("/api/beat", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    reply(control.beat(token(), millis()) ? 200 : 409);
  });
  server.on("/api/set", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    const bool ok = control.owns(token()) &&
                    wind.set(millis(), number("mode"), number("level"), number("cap"), number("ramp"));
    reply(ok ? 200 : 409);
  });
  server.on("/api/gust", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    reply(control.owns(token()) && wind.gust(millis()) ? 200 : 409);
  });
  server.on("/api/record", HTTP_POST, [] {
    if (!fromPage()) return;
    update();
    reply(control.owns(token()) && wind.record(millis(), number("on") == 1) ? 200 : 409);
  });
  const char *headers[] = {"X-FX"};
  server.collectHeaders(headers, 1);
  server.begin();
  enableLoopWDT();                  // reboot into the stopped state if the loop hangs
}

void loop() {
  server.handleClient();
  static uint32_t last = 0;
  if (millis() - last >= 20) {
    last = millis();
    update();
  }
}

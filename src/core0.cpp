#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <core0.h>
#include <config.h>
#include <global.h>
#include <LittleFS.h>
#include <Preferences.h> // Library untuk menyimpan data permanen


// --- Variabel Global ---
const char* ssid = "TD_UNESA";
const char* password = "UNESA_JUARA";

bool mode_aman = false;

constexpr int NEO_PIN = 48;
constexpr int NEO_PIXEL = 1;

bool set_min = false, set_max = false;
bool dpad_up = false, dpad_down = false, dpad_left = false, dpad_right = false;

// --- Status indikator ---
int status_dpad_up = 1, status_dpad_down = 1, status_dpad_left = 1, status_dpad_right = 1, status_dpad_center = 1;
int status_btn_operasi = 1;
int status_kalibrasi_up = 1, status_kalibrasi_down = 1, status_set_min = 1, status_set_max = 1;
int status_mode_aman = 1;

Adafruit_NeoPixel pixels(NEO_PIXEL, NEO_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);
Preferences prefs; // Objek Preferences


// =========================================================================
// Fungsi untuk menyimpan semua nilai kalibrasi servo ke NVS (memori permanen)
// =========================================================================
void simpanKalibrasi() {
  prefs.begin("servo-kal", false); // Buka namespace "servo-kal" mode read/write
  
  prefs.putInt("s1_min", servoDepan.min);
  prefs.putInt("s1_max", servoDepan.max);
  
  prefs.putInt("s2_min", servoBelakang.min);
  prefs.putInt("s2_max", servoBelakang.max);
  
  prefs.putInt("s3_min", servoKaki.min);
  prefs.putInt("s3_max", servoKaki.max);
  
  prefs.end(); 
  Serial.println("Konfigurasi servo berhasil disimpan!");
}

// =========================================================================
// Fungsi untuk memuat semua nilai kalibrasi servo dari NVS
// =========================================================================
void muatKalibrasi() {
  prefs.begin("servo-kal", true);
  
  servoDepan.min = prefs.getInt("s1_min", 0);
  servoDepan.max = prefs.getInt("s1_max", 180);
  
  servoBelakang.min = prefs.getInt("s2_min", 0);
  servoBelakang.max = prefs.getInt("s2_max", 180);
  
  servoKaki.min = prefs.getInt("s3_min", 0);
  servoKaki.max = prefs.getInt("s3_max", 180);

  prefs.end();
  Serial.println("Konfigurasi servo berhasil dimuat.");
  Serial.printf("Servo Depan: Min=%d, Max=%d\n", servoDepan.min, servoDepan.max);
  Serial.printf("Servo Belakang: Min=%d, Max=%d\n", servoBelakang.min, servoBelakang.max);
  Serial.printf("Servo Kaki: Min=%d, Max=%d\n", servoKaki.min, servoKaki.max);
}

// --- Handler Server ---
void handleUpdate() {
  for (int i = 0; i < server.args(); i++) {
    String argName = server.argName(i);
    String argValue = server.arg(i);
    if (argName == "mode_aman") {
      mode_aman = (argValue == "1");
      status_mode_aman = 0; 
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleTrigger() {
  for (int i = 0; i < server.args(); i++) {
    String argName = server.argName(i);
    String argValue = server.arg(i);

    if (argName == "opsi") {
      if (argValue == "operasi") opsi_mode = MODE_OPERASI;
      else if (argValue == "kalibrasi") opsi_mode = MODE_KALIBRASI;
      else opsi_mode = MODE_IDLE;
    }
    else if (argName.startsWith("dpad_")) {
      bool val = (argValue == "1");
      if (argName == "dpad_up") dpad_up_active = val;
      else if (argName == "dpad_down") dpad_down_active = val;
      else if (argName == "dpad_left") dpad_left_active = val;
      else if (argName == "dpad_right") dpad_right_active = val;
      else if (argName == "dpad_center") { if (val) { dpad_OK = true; status_dpad_center = 0; } }
    }
    else if (argName == "btn_operasi") { btn_operasi = true; status_btn_operasi = 0; }
    else if (argName == "kalibrasi_slider") { kalibrasi_slider = argValue.toInt(); }
    else if (argName == "set_min") { set_min = true; status_set_min = 0; }
    else if (argName == "set_max") { set_max = true; status_set_max = 0; }
    else if (argName == "servo") { servo_selected = argValue.toInt(); }
  }

  if (set_min) {
    switch (servo_selected) {
      case 1: servoDepan.min = kalibrasi_slider; break;
      case 2: servoBelakang.min = kalibrasi_slider; break;
      case 3: servoKaki.min = kalibrasi_slider; break;
    }
    simpanKalibrasi(); 
    set_min = false; 
  }
  
  if (set_max) {
    switch (servo_selected) {
      case 1: servoDepan.max = kalibrasi_slider; break;
      case 2: servoBelakang.max = kalibrasi_slider; break;
      case 3: servoKaki.max = kalibrasi_slider; break;
    }
    simpanKalibrasi(); 
    set_max = false; 
  }
  
  server.send(200, "text/plain", "Trigger received");
}

void handleStatus() {
  String modeStr;
  switch (opsi_mode) {
    case MODE_OPERASI: modeStr = "operasi"; break;
    case MODE_KALIBRASI: modeStr = "kalibrasi"; break;
    default: modeStr = "idle"; break;
  }

  String json = "{";
  json += "\"mode_aman\":" + String(mode_aman ? 1 : 0) + ",";
  json += "\"opsi_mode\":\"" + modeStr + "\",";
  json += "\"dpad_up\":" + String(dpad_up_active ? 1 : 0) + ",";
  json += "\"dpad_down\":" + String(dpad_down_active ? 1 : 0) + ",";
  json += "\"dpad_left\":" + String(dpad_left_active ? 1 : 0) + ",";
  json += "\"dpad_right\":" + String(dpad_right_active ? 1 : 0) + ",";
  json += "\"dpad_center\":" + String(status_dpad_center) + ",";
  json += "\"btn_operasi\":" + String(status_btn_operasi) + ",";
  json += "\"kalibrasi_up\":" + String(status_kalibrasi_up) + ",";
  json += "\"kalibrasi_down\":" + String(status_kalibrasi_down) + ",";
  json += "\"set_min\":" + String(status_set_min) + ",";
  json += "\"set_max\":" + String(status_set_max) + ",";
  json += "\"servo_selected\":" + String(servo_selected) + ",";
  json += "\"kalibrasi_slider\":" + String(kalibrasi_slider) + ",";
  json += "\"servo_depan_min\":" + String(servoDepan.min) + ",";
  json += "\"servo_depan_max\":" + String(servoDepan.max) + ",";
  json += "\"servo_belakang_min\":" + String(servoBelakang.min) + ",";
  json += "\"servo_belakang_max\":" + String(servoBelakang.max) + ",";
  json += "\"servo_kaki_min\":" + String(servoKaki.min) + ",";
  json += "\"servo_kaki_max\":" + String(servoKaki.max);
  json += "}";
  
  server.send(200, "application/json", json);
}

void handleRoot() {
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    server.send(404, "text/plain", "File Not Found");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

void ledTask(void *pvParameters) {
  pixels.begin();
  pixels.setBrightness(20);
  pixels.clear();
  pixels.show();

  for (;;) {
    if (!mode_aman) {
      pixels.setPixelColor(0, pixels.Color(255, 255, 0)); // Kuning
    } 
    else {
      switch (opsi_mode) {
        case MODE_OPERASI:
          pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // Hijau
          break;
        case MODE_KALIBRASI:
          pixels.setPixelColor(0, pixels.Color(255, 0, 0)); // Merah
          break;
        default:
          pixels.setPixelColor(0, pixels.Color(0, 0, 255)); // Biru
          break;
      }
    }
    pixels.show();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void webTask(void *pvParameters){
  Serial.begin(115200);
  muatKalibrasi();
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed!");
    return;
  }
  WiFi.softAP(ssid, password);
  Serial.print("AP started. IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/update", HTTP_GET, handleUpdate);
  server.on("/trigger", HTTP_GET, handleTrigger);
  server.on("/status", HTTP_GET, handleStatus);

  server.begin();
  for (;;) {
    server.handleClient();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void bacaTask(void *pvParameters){
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <ESP32Servo.h>
#include <Preferences.h>

// --- Konfigurasi Jaringan ---
const char* ssid = "DEWO_HAWKEYE_UNESA";
const char* password = "HAWKEYEPASTIBISA";


WebServer server(80);
Preferences prefs;
// --- Servo ---
Servo servo1, servo2, servo3;
const int servoPin1 = 1;  // Servo depan
const int servoPin2 = 37;  // Servo belakang
const int servoPin3 = 38;  // Servo kaki
const int MOTOR1_IN1 = 42; // Depan Kanan Atas
const int MOTOR1_IN2 = 41; // Depan Kiri Atas
const int MOTOR2_IN3 = 40; // Belakang Kanan Atas
const int MOTOR2_IN4 = 39; // Belakang Kiri Atas

// --- Batas servo (diset via tombol) ---
int servo1Min, servo1Max;
int servo2Min, servo2Max;
int servo3Min, servo3Max;

// --- Slider Kalibrasi ---
int kalibrasi_slider = 90;

// --- Variabel Mode & Opsi ---
bool mode_aman = false;
String opsi_mode = "";

// --- Flag Trigger UI ---
bool btn_operasi = false;
bool dpad_OK = false;
bool set_min = false, set_max = false;
int servo_selected = 1;
bool dpad_up_active = false, dpad_down_active = false, dpad_left_active = false, dpad_right_active = false;

// --- Status Operasi ---
volatile bool statusOperasi = false;
volatile bool statusKaki = false;

volatile bool operasi_berjalan = false;
volatile bool operasi_kaki = false;
volatile bool servo1_selesai = true;   
volatile bool servo2_selesai = true;
volatile bool servo3_selesai = true;
// --- Status indikator ---
int status_btn_operasi = 1;
int status_set_min = 1, status_set_max = 1;
int status_mode_aman = 1;
int status_dpad_center = 1;
int status_kalibrasi_up = 1, status_kalibrasi_down = 1;
int status_dpad_up = 1, status_dpad_down = 1, status_dpad_left = 1, status_dpad_right = 1;

// --- Queue untuk operasi ---
// QueueHandle_t operasiQueue;
QueueHandle_t servo1Queue;
QueueHandle_t servo2Queue;
QueueHandle_t servo3Queue;

#define MOTOR_STOP 0
#define MOTOR_CW   1 // Clockwise (Maju)
#define MOTOR_CCW  -1 // Counter-Clockwise (Mundur)

// --- Struct event ---
struct OperasiEvent {
  bool trigger;
  int servoId; // 1 atau 2
};

void simpanKalibrasi(int servo_selected) {
  prefs.begin("servo-kal", false); // Buka namespace "servo-kal" mode read/write

  switch (servo_selected) {
    case 1: // Servo 1
      prefs.putInt("s1_min", servo1Min);
      prefs.putInt("s1_max", servo1Max);
      Serial.println("Konfigurasi Servo 1 berhasil disimpan!");
      break;

    case 2: // Servo 2
      prefs.putInt("s2_min", servo2Min);
      prefs.putInt("s2_max", servo2Max);
      Serial.println("Konfigurasi Servo 2 berhasil disimpan!");
      break;

    case 3: // Servo 3
      prefs.putInt("s3_min", servo3Min);
      prefs.putInt("s3_max", servo3Max);
      Serial.println("Konfigurasi Servo 3 berhasil disimpan!");
      break;

    default: 
      Serial.println("Servo tidak valid!");
      break;
  }

  prefs.end();
}


void muatKalibrasi() {
  prefs.begin("servo-kal", true);
  
  servo1Min = prefs.getInt("s1_min", 1500);
  servo1Max = prefs.getInt("s1_max", 1500);
  
  servo2Min = prefs.getInt("s2_min", 1500);
  servo2Max = prefs.getInt("s2_max", 1500);
  
  servo3Min = prefs.getInt("s3_min", 1500);
  servo3Max = prefs.getInt("s3_max", 1500);

  prefs.end();
  Serial.println("Konfigurasi servo berhasil dimuat!");
}

// --- Fungsi smooth move ---
void moveServoSmooth(Servo &s, int from, int to, int step = 5, int delayMs = 5) {
  if (from < to) {
    for (int pos = from; pos <= to; pos += step) {
      s.writeMicroseconds(pos);
      vTaskDelay(pdMS_TO_TICKS(delayMs));
    }
  } else {
    for (int pos = from; pos >= to; pos -= step) {
      s.writeMicroseconds(pos);
      vTaskDelay(pdMS_TO_TICKS(delayMs));
    }
  }
}

// --- Task Servo1 ---
void taskServo1(void *pvParameters) {
  static bool menujuMax = true;
  OperasiEvent evt;
  for (;;) {
    // UBAH BARIS DI BAWAH INI
    if (xQueueReceive(servo1Queue, &evt, portMAX_DELAY)) { 
      if (evt.trigger) { // Tidak perlu lagi cek servoId
        int current = servo1.readMicroseconds();
        int target = menujuMax ? servo1Max : servo1Min;
        Serial.printf("[Servo1] Gerak ke %dus\n", target);
        moveServoSmooth(servo1, current, target);
        menujuMax = !menujuMax;
        
        servo1_selesai = true;
        Serial.println("[Servo1] Selesai.");
      }
    }
  }
}

// --- Task Servo2 ---
void taskServo2(void *pvParameters) {
  static bool menujuMax = true;
  OperasiEvent evt;
  for (;;) {
    // UBAH BARIS DI BAWAH INI
    if (xQueueReceive(servo2Queue, &evt, portMAX_DELAY)) {
      if (evt.trigger) { // Tidak perlu lagi cek servoId
        int current = servo2.readMicroseconds();
        int target = menujuMax ? servo2Max : servo2Min;
        Serial.printf("[Servo2] Gerak ke %dus\n", target);
        moveServoSmooth(servo2, current, target);
        menujuMax = !menujuMax;
        
        servo2_selesai = true;
        Serial.println("[Servo2] Selesai.");
      }
    }
  }
}

void taskServo3(void *pvParameters) {
  static bool menujuMax = true;
  OperasiEvent evt;
  for (;;) {
    if (xQueueReceive(servo3Queue, &evt, portMAX_DELAY)) {
      if (evt.trigger) {
        int current = servo3.readMicroseconds();
        int target = menujuMax ? servo3Max : servo3Min;
        Serial.printf("[Servo3] Gerak ke %dus\n", target);
        moveServoSmooth(servo3, current, target);
        menujuMax = !menujuMax;
        
        servo3_selesai = true; // Set flag selesai
        Serial.println("[Servo3] Selesai.");
      }
    }
  }
}
// --- Handler untuk update mode aman ---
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

// --- Handler untuk trigger aksi ---
void handleTrigger() {
  for (int i = 0; i < server.args(); i++) {
    String argName = server.argName(i);
    String argValue = server.arg(i);

      if (argName.startsWith("dpad_")) {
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
  
  server.send(200, "text/plain", "Trigger received");
}


// --- Handler untuk status indikator UI ---
void handleStatus() {
  String json = "{";
  json += "\"mode_aman\":" + String(mode_aman ? 1 : 0) + ",";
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
  json += "\"servo_depan_min\":" + String(servo1Min) + ",";
  json += "\"servo_depan_max\":" + String(servo1Max) + ",";
  json += "\"servo_belakang_min\":" + String(servo2Min) + ",";
  json += "\"servo_belakang_max\":" + String(servo2Max) + ",";
  json += "\"servo_kaki_min\":" + String(servo3Min) + ",";
  json += "\"servo_kaki_max\":" + String(servo3Max);
  json += "}";
  
  server.send(200, "application/json", json);
}

// --- Handler untuk halaman utama ---
void handleRoot() {
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    server.send(404, "text/plain", "File Not Found");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

// IKI SING DIKIRIM NANG RASPI
void kirimTask(void *pvParameters) {
  for (;;) {
    Serial.print(statusOperasi ? "1" : "0");
    Serial.print(",");
    Serial.println(statusKaki ? "1" : "0");
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void webtask(void *pvParameters) {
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
  static bool dpad_up_prev = false, dpad_down_prev = false, dpad_left_prev = false, dpad_right_prev = false;
  for (;;) {
    server.handleClient();

    if (dpad_up_active) { // Maju
        digitalWrite(MOTOR1_IN1, HIGH); digitalWrite(MOTOR1_IN2, LOW);
        digitalWrite(MOTOR2_IN3, HIGH); digitalWrite(MOTOR2_IN4, LOW);
        // Serial.println("Maju");
      } else if (dpad_down_active) { // Mundur
        digitalWrite(MOTOR1_IN1, LOW); digitalWrite(MOTOR1_IN2, HIGH);
        digitalWrite(MOTOR2_IN3, LOW); digitalWrite(MOTOR2_IN4, HIGH);
        // Serial.println("Mundur");
      } else if (dpad_left_active) { // Belok Kiri
        digitalWrite(MOTOR1_IN1, LOW); digitalWrite(MOTOR1_IN2, HIGH);
        digitalWrite(MOTOR2_IN3, HIGH); digitalWrite(MOTOR2_IN4, LOW);
        // Serial.println("Belok Kiri");
      } else if (dpad_right_active) { // Belok Kanan
        digitalWrite(MOTOR1_IN1, HIGH); digitalWrite(MOTOR1_IN2, LOW);
        digitalWrite(MOTOR2_IN3, LOW); digitalWrite(MOTOR2_IN4, HIGH);
        // Serial.println("Belok Kanan");
      } else { // Stop
        digitalWrite(MOTOR1_IN1, LOW); digitalWrite(MOTOR1_IN2, LOW);
        digitalWrite(MOTOR2_IN3, LOW); digitalWrite(MOTOR2_IN4, LOW);
        // Serial.println("Stop");
      }
    // Servo ikut slider (kalibrasi manual)
    static int last_slider = kalibrasi_slider;
    if (kalibrasi_slider != last_slider) {
      last_slider = kalibrasi_slider;
      int us = map(kalibrasi_slider, 0, 180, 500, 2500);
      if (servo_selected == 1) servo1.writeMicroseconds(us);
      else if (servo_selected == 2) servo2.writeMicroseconds(us);
      else if (servo_selected == 3) servo3.writeMicroseconds(us);
      Serial.printf("Servo %d -> angle %d° -> %dus\n", servo_selected, kalibrasi_slider, us);
    }

    // Set MIN/MAX
    if (set_min) {
  int us = map(kalibrasi_slider, 0, 180, 500, 2500);

  switch (servo_selected) {
    case 1: servo1Min = us; break;
    case 2: servo2Min = us; break;
    case 3: servo3Min = us; break;
    default: Serial.println("Servo tidak valid!"); break;
  }

  simpanKalibrasi(servo_selected);
  Serial.printf("Set MIN (servo %d) = %dus\n", servo_selected, us);
  vTaskDelay(pdMS_TO_TICKS(300));
  set_min = false; 
  status_set_min = 1;
}

if (set_max) {
  int us = map(kalibrasi_slider, 0, 180, 500, 2500);

  switch (servo_selected) {
    case 1: servo1Max = us; break;
    case 2: servo2Max = us; break;
    case 3: servo3Max = us; break;
    default: Serial.println("Servo tidak valid!"); break;
  }

  simpanKalibrasi(servo_selected);
  Serial.printf("Set MAX (servo %d) = %dus\n", servo_selected, us);
  vTaskDelay(pdMS_TO_TICKS(300));
  set_max = false; 
  status_set_max = 1;
}

    // Operasi toggle MIN <-> MAX
    // --- Logika Operasi Servo ---

    // 1. Cek trigger dari UI untuk MEMULAI operasi
    if (btn_operasi) {
      if (!operasi_berjalan) {
        Serial.println("Memulai operasi servo...");
        operasi_berjalan = true;
        status_btn_operasi = 0;
        
        servo1_selesai = false;
        servo2_selesai = false;

        // Kirim event ke masing-masing task servo (GANTI BAGIAN INI)
        OperasiEvent evt = { true, 0 }; // servoId tidak relevan lagi, tapi struct butuh diisi
        xQueueSend(servo1Queue, &evt, 0);
        xQueueSend(servo2Queue, &evt, 0);
        
        Serial.println("Event operasi telah dikirim ke masing-masing servo");
      }
      statusOperasi = !statusOperasi;
      btn_operasi = false; 
    }

    // 2. Cek apakah operasi yang sedang berjalan sudah SELESAI
    if (operasi_berjalan) {
      if (servo1_selesai && servo2_selesai) { // Cek apakah kedua servo sudah melapor selesai
        Serial.println("Semua servo telah selesai bergerak.");
        operasi_berjalan = false; // Tandai operasi selesai
        status_btn_operasi = 1;   // Update status UI ke "siap"
      }
    }

    if (dpad_OK) {
      if (!operasi_kaki) { // Cek flag khusus operasi kaki
        Serial.println("Memulai operasi servo kaki...");
        operasi_kaki = true;
        status_dpad_center = 0; // Status sudah di set di handleTrigger, ini penegasan
        
        servo3_selesai = false; // Reset flag selesai servo 3

        OperasiEvent evt = { true, 0 };
        xQueueSend(servo3Queue, &evt, 0);
        Serial.println("Event operasi telah dikirim ke Servo3");
      }
      statusKaki = !statusKaki;
      dpad_OK = false; // Reset trigger
    }

    // 2. Cek apakah operasi kaki sudah selesai
    if (operasi_kaki) {
      if (servo3_selesai) {
        Serial.println("Servo kaki telah selesai bergerak.");
        operasi_kaki = false; // Tandai operasi selesai
        status_dpad_center = 1;      // Update status UI ke "siap"
      }
    }

    status_mode_aman = 1;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}


void setup() {
  Serial.begin(115200);
  
  Serial.println("HTTP server started");
  muatKalibrasi();

  // Servo attach
  pinMode(MOTOR1_IN1, OUTPUT);
  pinMode(MOTOR1_IN2, OUTPUT);
  pinMode(MOTOR2_IN3, OUTPUT);
  pinMode(MOTOR2_IN4, OUTPUT);
  servo1.attach(servoPin1, 500, 2500);
  servo2.attach(servoPin2, 500, 2500);
  servo3.attach(servoPin3, 500, 2500);
  Serial.println("Mengatur servo ke posisi awal (1500us)...");
  servo1.writeMicroseconds(600);
  servo2.writeMicroseconds(600);
  servo3.writeMicroseconds(2000);
  vTaskDelay(pdMS_TO_TICKS(500));

  // Buat queue
  // operasiQueue = xQueueCreate(10, sizeof(OperasiEvent));
  servo1Queue = xQueueCreate(5, sizeof(OperasiEvent)); // Cukup ukuran kecil
  servo2Queue = xQueueCreate(5, sizeof(OperasiEvent));
  servo3Queue = xQueueCreate(5, sizeof(OperasiEvent));

  // Buat task
  xTaskCreatePinnedToCore(webtask, "WebTask", 8192, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(kirimTask, "KirimTask", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskServo1, "TaskServo1", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskServo2, "TaskServo2", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(taskServo3, "TaskServo3", 4096, NULL, 1, NULL, 1);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}

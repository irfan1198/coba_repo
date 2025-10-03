    #include <ESP32Servo.h>
    #include <global.h>
    #include <core1.h>

    Servo myservoDepan;
    Servo myservoBelakang;
    Servo myservoKaki;

    int currentPos; 

    static int def_kalibrasi = 1450;

    static bool isMovingOperasi = false; // Tanda apakah servo operasi sedang bergerak
    static int targetDepan, targetBelakang; // Posisi tujuan
    static int currentDepan, currentBelakang; // Posisi saat ini

    // --- Untuk Gerakan Kaki ---
    static bool isMovingKaki = false; // Tanda apakah servo kaki sedang bergerak
    static int targetKaki; // Posisi tujuan
    static int currentKaki; // Posisi saat ini

    // Variabel status (flag) untuk logika toggle
    bool statusOperasiMenujuMax_depan = true;
    bool statusOperasiMenujuMax_belakang = true;
    bool statusKakiMenujuMax = true;

    // 🔹 Tambahan variabel step size (bisa diubah sesuai kebutuhan kecepatan)
    static const int stepSize = 5;


    int clamp(int value, int minVal, int maxVal) {
        if (value < minVal) return minVal;
        if (value > maxVal) return maxVal;
        return value;
    }


    void moveServoSmooth(Servo &servo, int target, int step = 5, int delayMs = 10, int minVal = 500, int maxVal = 2400) {
        int currentPos = servo.readMicroseconds();
        
        // Clamp target agar tidak keluar batas
        target = clamp(target, minVal, maxVal);

        if (currentPos < target) {
            for (int pos = currentPos; pos <= target; pos += step) {
                servo.writeMicroseconds(clamp(pos, minVal, maxVal));
                vTaskDelay(pdMS_TO_TICKS(delayMs));
            }
        } else {
            for (int pos = currentPos; pos >= target; pos -= step) {
                servo.writeMicroseconds(clamp(pos, minVal, maxVal));
                vTaskDelay(pdMS_TO_TICKS(delayMs));
            }
        }
    }


    void handleSliderMovement() {
        // Variabel untuk menampung nilai yang sudah dikonversi ke microseconds
        int mappedValue;

        // Pilih servo mana yang akan digerakkan berdasarkan variabel global
        switch (servo_selected) {
        case 1: // Servo Depan
            mappedValue = map(kalibrasi_slider, 0, 180, DEFAULT_uS_LOW, DEFAULT_uS_HIGH);
            moveServoSmooth(myservoDepan, mappedValue);
            break;

        case 2: // Servo Belakang
            mappedValue = map(kalibrasi_slider, 0, 180, DEFAULT_uS_LOW, DEFAULT_uS_HIGH);
            moveServoSmooth(myservoBelakang, mappedValue);
            break;

        case 3: // Servo Kaki
            mappedValue = map(kalibrasi_slider, 0, 180, DEFAULT_uS_LOW, DEFAULT_uS_HIGH);
            moveServoSmooth(myservoKaki, mappedValue);
            break;

        default:
            // nggak ada servo dipilih
            break;
        }
    }

    void handleServoBelakangMovement() {
        // Trigger hanya kalau tombol ditekan dan belum ada operasi jalan
    if (btn_operasi && !isMovingOperasi) {
        // Tentukan target Depan
        targetDepan = statusOperasiMenujuMax_depan ? servoDepan.max : servoDepan.min;
        // Tentukan target Belakang
        targetBelakang = statusOperasiMenujuMax_belakang ? servoBelakang.max : servoBelakang.min;

        Serial.printf("Gerak Operasi -> Depan:%d Belakang:%d\n", targetDepan, targetBelakang);

        // Kunci operasi agar tidak bisa dipicu lagi
        isMovingOperasi = true;

        // Toggle arah untuk next call
        statusOperasiMenujuMax_depan    = !statusOperasiMenujuMax_depan;
        statusOperasiMenujuMax_belakang = !statusOperasiMenujuMax_belakang;

        btn_operasi = false; // reset input

        // Jalankan gerakan smooth (jalan paralel karena beda task)
        moveServoSmooth(myservoDepan,    targetDepan,    stepSize, 10, servoDepan.min,    servoDepan.max);
        moveServoSmooth(myservoBelakang, targetBelakang, stepSize, 10, servoBelakang.min, servoBelakang.max);
    }

    // --- Cek apakah keduanya sudah sampai target ---
    if (isMovingOperasi) {
        int posDepan    = myservoDepan.readMicroseconds();
        int posBelakang = myservoBelakang.readMicroseconds();

        if (posDepan == targetDepan && posBelakang == targetBelakang) {
            isMovingOperasi = false; // buka lock
            Serial.println("Gerak Operasi selesai ✅ tombol aktif lagi.");
        }
    }
    }

    void handleServoDepanMovement() {
        // Pemicu Gerakan
        if (btn_operasi && !isMovingOperasi) {
            if (statusOperasiMenujuMax_depan) {
                targetDepan    = servoDepan.max;
                Serial.println("Gerak Operasi -> Menuju MAX");
            } else {
                targetDepan    = servoDepan.min;
                Serial.println("Gerak Operasi -> Menuju MIN");
            }

            // Jalankan gerakan smooth untuk kedua servo
            moveServoSmooth(myservoDepan, targetDepan, stepSize, 10, servoDepan.min, servoDepan.max);

            // Toggle status & reset flag
            statusOperasiMenujuMax_depan = !statusOperasiMenujuMax_depan;
            btn_operasi = false;
        }
    }


    void handleKakiMovement() {
        // Pemicu Gerakan
        if (dpad_OK && !isMovingKaki) {
            if (statusKakiMenujuMax) {
                targetKaki = servoKaki.max;
                Serial.println("Gerak Kaki -> Menuju MAX");
            } else {
                targetKaki = servoKaki.min;
                Serial.println("Gerak Kaki -> Menuju MIN");
            }

            // Jalankan gerakan smooth untuk servo kaki
            moveServoSmooth(myservoKaki, targetKaki, stepSize, 10, servoKaki.min, servoKaki.max);

            // Toggle status & reset flag
            statusKakiMenujuMax = !statusKakiMenujuMax;
            dpad_OK = false;
        }
    }


    void transformasiBelakangTask(void *pvParameters){
        myservoBelakang.attach(servoPin::belakang);
        myservoBelakang.writeMicroseconds(def_kalibrasi);
        for (;;) {
            handleServoBelakangMovement();
            handleSliderMovement();
            if (!isMovingOperasi) {
            }
            vTaskDelay(pdMS_TO_TICKS(20)); // Delay singkat untuk mengurangi beban CPU
        }
    }

    void transformasiDepanTask(void *pvParameters){
        myservoDepan.attach(servoPin::depan);
        myservoDepan.writeMicroseconds(def_kalibrasi);
        for (;;) {
            handleServoDepanMovement();
            handleSliderMovement();
            if (!isMovingOperasi) {
            }
            vTaskDelay(pdMS_TO_TICKS(20)); // Delay singkat untuk mengurangi beban CPU
        }
    }

    void kakiTask(void *pvParameters){
        myservoKaki.attach(servoPin::kaki);
        myservoKaki.writeMicroseconds(DEFAULT_uS_LOW);
        for (;;) {
            handleKakiMovement();
            handleSliderMovement();
            // Jika tidak dalam mode operasi atau kalibrasi, pastikan servo diam di posisi netral
            if (!isMovingKaki) {
                // bisa tambahkan posisi netral kalau mau
            }
            vTaskDelay(pdMS_TO_TICKS(20)); // Delay singkat untuk mengurangi beban CPU
        }
    }

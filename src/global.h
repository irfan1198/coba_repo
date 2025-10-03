#pragma once
#include <Arduino.h>

namespace servoPin {
    constexpr int depan = 1;
    constexpr int belakang = 2;
    constexpr int kaki = 38;
}

namespace motorPin {
    constexpr int DKA = 42; // Depan Kanan Atas
    constexpr int DKI = 41; // Depan Kiri Atas
    constexpr int BKA = 40; // Belakang Kanan Atas
    constexpr int BKI = 39; // Belakang Kiri Atas
}

struct servos{
  int min;
  int max;
};

extern volatile servos servoDepan, servoBelakang, servoKaki;
extern volatile int kalibrasi_slider;

extern volatile bool dpad_up_active, dpad_down_active, dpad_left_active, dpad_right_active;
extern volatile bool dpad_OK;
extern volatile bool btn_operasi;

extern volatile int servo_selected; // 1: Depan, 2: Belakang, 3: Kaki

enum Mode {
    MODE_IDLE,
    MODE_OPERASI,
    MODE_KALIBRASI
};

extern volatile Mode opsi_mode;
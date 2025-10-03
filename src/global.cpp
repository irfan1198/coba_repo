#include<global.h>

volatile servos servoDepan, servoBelakang, servoKaki;
volatile int kalibrasi_slider = 90;
volatile bool dpad_up_active = false, dpad_down_active = false, dpad_left_active = false, dpad_right_active = false;
volatile bool dpad_OK = false;
volatile bool btn_operasi = false;

volatile int servo_selected;

volatile Mode opsi_mode = MODE_IDLE;




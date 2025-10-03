#include <Arduino.h>
#include <config.h>
#include <global.h>
#include <core0.h>
#include <core1.h>

void setup(){
  Serial.begin(115200);
  // IMUqueue = xQueueCreate(1, sizeof(dataIMU));
  // Remotequeue = xQueueCreate(1, sizeof(remote));

  xTaskCreatePinnedToCore(webTask, "webTask", 4096, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(ledTask, "ledTask", 2048, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(bacaTask, "bacaTask", 2048, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(transformasiDepanTask, "transformasiTask", 4096, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(transformasiBelakangTask, "transformasiTask", 4096, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(kakiTask, "kakiTask", 4096, NULL, 3, NULL, 1);
}

void loop(){

}


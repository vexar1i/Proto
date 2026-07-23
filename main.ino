#include <Arduino.h>

#define TEST_BRIGHTNESS 3

void initMatrixController(uint8_t intensity);
void drawNormalFace();

void setup() {
  Serial.begin(115200);
  initMatrixController(TEST_BRIGHTNESS);
  drawNormalFace();
}

void loop(){

} 
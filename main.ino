#include <Arduino.h>

#define TEST_BRIGHTNESS 3

// Saving the faces state for an switch between different faces and the blinking eyse in the right face
#define DefaultFace 0x00
#define NormalFace 0x01
#define OwOFace 0x02
#define UwUFace 0x03
#define HappyFace 0x04
#define AngyFace 0x05

unsigned char currentFace = DefaultFace;

void initMatrixController(uint8_t intensity);
void drawNormalFace();
void drawDefaultFace();

void setup() {
  Serial.begin(115200);
  initMatrixController(TEST_BRIGHTNESS);
  startup_sequence();
  intteruptSetup();

  Serial.println("Setup complete.");
}

void loop() {
    drawBlinkFrame(currentFace);
    delay(5000); // Main loop delay, adjust as needed (mainly for blinking time control)
}
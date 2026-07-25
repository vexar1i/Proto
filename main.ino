#include <Arduino.h>

#define TEST_BRIGHTNESS 3

enum class faceState {
    DefaultFace,
    NormalFace,
    OwOFace,
    UwUFace,
    HappyFace,
    AngyFace
};

faceState currentFace = faceState::DefaultFace;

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
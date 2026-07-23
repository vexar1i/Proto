#include <Arduino.h>

#define TEST_BRIGHTNESS 3

// Saving the faces state for an switch between different faces and the blinking eyse in the right face
#define DefaultFace 0x00
#define NormalFaceEntry 0x01
#define NormalFace 0x02
#define OwOFaceEntry 0x03
#define OwOFace 0x04

unsigned char currentFace = DefaultFace;

void initMatrixController(uint8_t intensity);
void drawNormalFace();
void drawDefaultFace();

void setup() {
  Serial.begin(115200);
  initMatrixController(TEST_BRIGHTNESS);
  intteruptSetup();
  drawDefaultFace();

  Serial.println("Setup complete.");
}

void loop(){
    switch (currentFace) {
    case DefaultFace:
        drawDefaultFace();
        delay(1000);
        currentFace = NormalFaceEntry;
        break;

    case NormalFaceEntry:
        drawNormalFace();
        delay(1000);
        currentFace = NormalFace;
        break;
    
    case NormalFace:
        drawBlinkFrame();
        delay(2000);
        break;

    default:
        drawDefaultFace();
        delay(1000);
        currentFace = DefaultFace;
        break;
    }
}
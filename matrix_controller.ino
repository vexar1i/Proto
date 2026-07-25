#include "MD_MAX72xx.h"
#include "faces_arduino.h"
#include <SPI.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 14

// Hardware ESP32
// CLK Pin -> 18 (SCK)
// Data Pin -> 21 (MOSI)
#define DATA_PIN 21
#define CLK_PIN 18
#define CS_PIN 5

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

void initMatrixController(uint8_t intensity)
{
  SPI.begin(CLK_PIN, -1, DATA_PIN, CS_PIN);
  mx.begin();

  if (intensity > 15)
    intensity = 15;

  mx.control(MD_MAX72XX::INTENSITY, intensity);
  mx.clear();
}

void setBrightness(uint8_t intensity)
{
  if (intensity > 15)
    intensity = 15;

  mx.control(MD_MAX72XX::INTENSITY, intensity);
}

void setMatrix(uint8_t device, const byte bitmap[8])
{
  if (device >= MAX_DEVICES)
    return;

  for (uint8_t row = 0; row < 8; row++)
  {
    mx.setRow(device, row, bitmap[row]);
  }
}

void clearMatrix(uint8_t device)
{
  if (device >= MAX_DEVICES)
    return;

  mx.clear(device);
}

void setMatrixPixel(uint8_t device, uint8_t row, uint8_t col, bool state)
{
  if (device >= MAX_DEVICES || row > 7 || col > 7)
    return;

  mx.setPoint(row, (device * 8) + col, state);
}

void clearMatrixRange(uint8_t startDevice, uint8_t matrixCount)
{
  for (uint8_t device = 0; device < matrixCount; device++)
  {
    clearMatrix(startDevice + device);
  }
}

void drawBitMatrix(uint8_t startDevice, const uint8_t *matrix, uint8_t width)
{
  if (width == 0 || (width % 8) != 0)
    return;

  uint8_t matrixCount = width / 8;
  uint8_t packedRows[MAX_DEVICES][8] = {0};

  for (uint8_t row = 0; row < 8; row++)
  {
    for (uint8_t col = 0; col < width; col++)
    {
      if (matrix[(row * width) + col] == 0)
        continue;

      uint8_t matrixIndex = col / 8;
      uint8_t localCol = col % 8;
      packedRows[matrixIndex][row] |= (1U << localCol);
    }
  }

  for (uint8_t matrixIndex = 0; matrixIndex < matrixCount; matrixIndex++)
  {
    uint8_t device = startDevice + matrixIndex;
    if (device >= MAX_DEVICES)
      continue;

    for (uint8_t row = 0; row < 8; row++)
      mx.setRow(device, row, packedRows[matrixIndex][row]);
  }
}

uint8_t remapMatrixIndex(uint8_t startDevice, uint8_t matrixIndex, uint8_t matrixCount)
{
  if (startDevice == 10 && matrixCount == 4)
    return matrixCount - 1 - matrixIndex;

  if (startDevice == 9 && matrixCount == 8)
    return matrixCount - 1 - matrixIndex;

  if (startDevice == 4 && matrixCount == 2)
    return matrixCount - 1 - matrixIndex;

  return matrixIndex;
}

bool remapPixelForDevice(uint8_t startDevice, uint8_t matrixIndex, uint8_t &localRow, uint8_t &localCol)
{
  if (startDevice <= 3)
  {
    localRow = 7 - localRow;
    localCol = 7 - localCol;
    return true;
  }

  if (startDevice >= 10)
  {
    localRow = 7 - localRow;
    return true;
  }

  if (startDevice <= 9 && startDevice >= 8)
  {
    localCol = 7 - localCol;
    return true;
  }

  if (startDevice == 7)
  {
    localCol = 7 - localCol;
    return true;
  }

  (void)matrixIndex;
  return true;
}

void convertLayoutToBitmap(const uint8_t *layout, uint8_t *bitmap, uint8_t width, uint8_t startDevice)
{
  if (width == 0 || (width % 8) != 0)
    return;

  uint8_t matrixCount = width / 8;

  for (uint16_t index = 0; index < static_cast<uint16_t>(8) * width; index++)
    bitmap[index] = 0;

  for (uint8_t row = 0; row < 8; row++)
  {
    for (uint8_t col = 0; col < width; col++)
    {
      uint8_t matrixIndex = col / 8;
      uint8_t localCol = col % 8;
      uint8_t localRow = row;
      uint8_t targetMatrix = remapMatrixIndex(startDevice, matrixIndex, matrixCount);

      remapPixelForDevice(startDevice, matrixIndex, localRow, localCol);

      uint8_t targetCol = (targetMatrix * 8) + localCol;
      bitmap[(localRow * width) + targetCol] = layout[(row * width) + col];
    }
  }
}

void drawConvertedBitMatrix(uint8_t startDevice, const uint8_t *layout, uint8_t width)
{
  if (width == 0 || (width % 8) != 0)
    return;

  uint8_t matrixCount = width / 8;
  if ((startDevice + matrixCount) > MAX_DEVICES)
    return;

  uint8_t packedRows[MAX_DEVICES][8] = {0};

  for (uint8_t row = 0; row < 8; row++)
  {
    for (uint8_t col = 0; col < width; col++)
    {
      if (layout[(row * width) + col] == 0)
        continue;

      uint8_t matrixIndex = col / 8;
      uint8_t localCol = col % 8;
      uint8_t localRow = row;
      uint8_t targetMatrix = remapMatrixIndex(startDevice, matrixIndex, matrixCount);

      remapPixelForDevice(startDevice, matrixIndex, localRow, localCol);
      packedRows[targetMatrix][localRow] |= (1U << localCol);
    }
  }

  for (uint8_t matrixIndex = 0; matrixIndex < matrixCount; matrixIndex++)
  {
    uint8_t device = startDevice + matrixIndex;
    for (uint8_t row = 0; row < 8; row++)
      mx.setRow(device, row, packedRows[matrixIndex][row]);
  }
}

void drawDefaultFace()
{
  drawConvertedBitMatrix(0, &DEFAULT_MOUTH_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &DEFAULT_EYE_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &DEFAULT_NOSE_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &DEFAULT_NOSE_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &DEFAULT_EYE_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &DEFAULT_MOUTH_8x32[0][0], 32);
}

void drawNormalFace()
{
  drawConvertedBitMatrix(0, &normal_mouth_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &normal_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &normal_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &normal_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &normal_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &normal_mouth_8x32[0][0], 32);
}

void drawOwOFace()
{
  drawConvertedBitMatrix(0, &OwO_mouth_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &OwO_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &OwO_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &OwO_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &OwO_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &OwO_mouth_8x32[0][0], 32);
}

void drawUwUFace()
{
  drawConvertedBitMatrix(0, &UwU_mouth_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &UwU_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &UwU_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &UwU_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &UwU_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &UwU_mouth_8x32[0][0], 32);
}

void drawHappyFace()
{
  drawConvertedBitMatrix(0, &Happy_mouth_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &Happy_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &Happy_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &Happy_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &Happy_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &Happy_mouth_8x32[0][0], 32);
}

void drawAngyFace()
{
  drawConvertedBitMatrix(0, &Angy_mouth_8x32[0][0], 32);
  drawConvertedBitMatrix(4, &Angy_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &Angy_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &Angy_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &Angy_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &Angy_mouth_8x32[0][0], 32);
}

void startup_sequence()
{
  // Displays a startup message
  // Eyes and Mouth show an X while the mouth shows this:
  // 1. Powerd by
  // 2. Cutie Ashien

  // first drwaing the eys and nose (X) and then the mouth (Powered by)
  drawConvertedBitMatrix(4, &startup_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(6, &startup_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(7, &startup_nose_8x8[0][0], 8);
  drawConvertedBitMatrix(8, &startup_eye_8x16[0][0], 16);
  drawConvertedBitMatrix(10, &POWERED_8x32[0][0], 32);
  drawConvertedBitMatrix(0, &BY_8x32[0][0], 32);
  delay(4000);
  // then drawing the mouth (Cutie Ashien)
  drawConvertedBitMatrix(10, &CUTIE_8x32[0][0], 32);
  drawConvertedBitMatrix(0, &ASHIEN_8x32[0][0], 32);
}

void drawBlinkFrame(faceState f)
{
  switch (f)
  {
    case faceState::NormalFace:
      for (uint8_t blinkFrame = 0; blinkFrame < 15; blinkFrame++)
      {
        drawConvertedBitMatrix(4, &blink_steps_normal[blinkFrame][0][0], 16);
        drawConvertedBitMatrix(8, &blink_steps_normal[blinkFrame][0][0], 16);
        delay(25);
      }
      break;

    case faceState::OwOFace:
      for (uint8_t blinkFrame = 0; blinkFrame < 15; blinkFrame++)
      {
        drawConvertedBitMatrix(4, &blink_steps_OwO[blinkFrame][0][0], 16);
        drawConvertedBitMatrix(8, &blink_steps_OwO[blinkFrame][0][0], 16);
        delay(25);
      }
      break;

    case faceState::UwUFace:
      for (uint8_t blinkFrame = 0; blinkFrame < 15; blinkFrame++)
      {
        drawConvertedBitMatrix(4, &blink_steps_UwU[blinkFrame][0][0], 16);
        drawConvertedBitMatrix(8, &blink_steps_UwU[blinkFrame][0][0], 16);
        delay(25);
      }
      break;

    case faceState::AngyFace:
      for (uint8_t blinkFrame = 0; blinkFrame < 15; blinkFrame++)
      {
        drawConvertedBitMatrix(4, &blink_steps_angy[blinkFrame][0][0], 16);
        drawConvertedBitMatrix(8, &blink_steps_angy[blinkFrame][0][0], 16);
        delay(25);
      }
      break;

    default:
      break;
  }
}
const int HallEffectSensorPinky = 34; // Pin for the hall effect sensor for the pinky finger
const int HallEffectSensorRing = 35; // Pin for the hall effect sensor for the ring finger
const int HallEffectSensorMiddle = 32; // Pin for the hall effect sensor for the middle finger
const int HallEffectSensorIndex = 33; // Pin for the hall effect sensor for the index finger

volatile uint8_t fingerMask = 0; // Bitmask to track which fingers are pressed

#define PINKY  0x01
#define RING   0x02
#define MIDDLE 0x04
#define INDEX  0x08

void CheckFingerCombination()
{
    bool pinky  = digitalRead(HallEffectSensorPinky);
    bool ring   = digitalRead(HallEffectSensorRing);
    bool middle = digitalRead(HallEffectSensorMiddle);
    bool index  = digitalRead(HallEffectSensorIndex);

    // Change HIGH/LOW depending on your Hall sensors
    bool allReleased =
        !pinky &&
        !ring &&
        !middle &&
        !index;

    if (!allReleased)
        return;

    // Everything is released -> evaluate combo

    switch(fingerMask)
    {
        case PINKY:
            Serial.println("Pinky finger detected!");
            break;
    
        case RING:
            Serial.println("Ring finger detected!");
            drawAngyFace();
            currentFace = faceState::AngyFace; // Change to AngyFace when ring finger is detected
            break;

        case MIDDLE:
            Serial.println("Middle finger detected!");
            drawHappyFace();
            currentFace = faceState::HappyFace; // Change to HappyFace when middle finger is detected
            break;

        case INDEX:
            Serial.println("Index finger detected!");
            drawNormalFace();
            currentFace = faceState::NormalFace; // Change to UwUFace when index finger is detected
            break;

        case PINKY | RING:
            Serial.println("Pinky + Ring fingers detected!");
            drawUwUFace();
            currentFace = faceState::UwUFace; // Change to UwUFace when pinky and ring fingers are detected
            break;

        case PINKY | MIDDLE:
            Serial.println("Pinky + Middle fingers detected!");
            drawOwOFace();
            currentFace = faceState::OwOFace; // Change to OwOFace when pinky and middle fingers are detected
            break;

        case PINKY | INDEX:
            Serial.println("Pinky + Index fingers detected!");
            break;

        case RING | MIDDLE:
            Serial.println("Ring + Middle fingers detected!");
            break;

        case RING | INDEX:
            Serial.println("Ring + Index fingers detected!");
            break;

        case MIDDLE | INDEX:
            Serial.println("Middle + Index fingers detected!");
            break;
  
        case PINKY | RING | MIDDLE:
            Serial.println("Pinky + Ring + Middle fingers detected!");
            break;

        case PINKY | RING | INDEX:
            Serial.println("Pinky + Ring + Index fingers detected!");
            break;

        case PINKY | MIDDLE | INDEX:
            Serial.println("Pinky + Middle + Index fingers detected!");
            break;

        case RING | MIDDLE | INDEX:
            Serial.println("Ring + Middle + Index fingers detected!");
            break;

        case PINKY | RING | MIDDLE | INDEX:
            Serial.println("Pinky + Ring + Middle + Index fingers detected!");
            break;

        default:
            Serial.println("No valid finger combination detected.");
            currentFace = faceState::DefaultFace; // Reset to DefaultFace if no valid combination is detected
            drawDefaultFace();
            break;
    }

    fingerMask = 0; // Reset the finger mask after processingq
}

void checkHallEffectSensors()
{
    float pinky  = digitalRead(HallEffectSensorPinky);
    float ring   = digitalRead(HallEffectSensorRing);
    float middle = digitalRead(HallEffectSensorMiddle);
    float index  = digitalRead(HallEffectSensorIndex);

    if (pinky > 0.5) {
        if ((fingerMask & PINKY) == 0) {
            fingerMask |= PINKY;
            Serial.println("Pinky finger detected!");
        }
        else {
            Serial.println("Pinky finger already detected, ignoring duplicate.");
        }
    }
    if (ring > 0.5){
        if ((fingerMask & RING) == 0) {
            fingerMask |= RING;
            Serial.println("Ring finger detected!");
        }
        else {
            Serial.println("Ring finger already detected, ignoring duplicate.");
        }
    }
    if (middle > 0.5) {
        if ((fingerMask & MIDDLE) == 0) {
            fingerMask |= MIDDLE;
            Serial.println("Middle finger detected!");
        }
        else {
            Serial.println("Middle finger already detected, ignoring duplicate.");
        }
    }
    if (index > 0.5)  {
        if ((fingerMask & INDEX) == 0) {
            fingerMask |= INDEX;
            Serial.println("Index finger detected!");
        }
        else {
            Serial.println("Index finger already detected, ignoring duplicate.");
        }
    }

    if (fingerMask != 0) {
        CheckFingerCombination(); // Call the function to check the finger combination
    }

}

void intteruptSetup() {
    pinMode(HallEffectSensorPinky, INPUT);
    pinMode(HallEffectSensorRing, INPUT);
    pinMode(HallEffectSensorMiddle, INPUT);
    pinMode(HallEffectSensorIndex, INPUT);
    
    xTaskCreatePinnedToCore(
        [](void *param) { // Lambda function for the task
            while (true) { // Infinite loop to continuously check the sensors
                checkHallEffectSensors(); // Check the state of the hall effect sensors
                vTaskDelay(10 / portTICK_PERIOD_MS); // Check every 10 ms
            } 
        },
        "SensorCheckTask", // Task name
        2048, // Stack size
        NULL, // Task parameter
        1, // Task priority
        NULL, // Task handle
        0 // Pin the task to core 0
    );
}
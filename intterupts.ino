const int HallEffectSensorPinky = 34; // Pin for the hall effect sensor for the pinky finger
const int HallEffectSensorRing = 35; // Pin for the hall effect sensor for the ring finger
const int HallEffectSensorMiddle = 32; // Pin for the hall effect sensor for the middle finger
const int HallEffectSensorIndex = 33; // Pin for the hall effect sensor for the index finger

hw_timer_t *timer = NULL; // Timer for handling interrupts (Null means no timer is currently assigned)

volatile uint8_t fingerMask = 0;
volatile bool waitingForRelease = false;

#define PINKY  0x01
#define RING   0x02
#define MIDDLE 0x04
#define INDEX  0x08

void IRAM_ATTR timerISR()
{
    if (!waitingForRelease)
        return;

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
            currentFace = AngyFace; // Change to AngyFace when ring finger is detected
            break;

        case MIDDLE:
            Serial.println("Middle finger detected!");
            drawHappyFace();
            currentFace = HappyFace; // Change to HappyFace when middle finger is detected
            break;

        case INDEX:
            Serial.println("Index finger detected!");
            drawNormalFace();
            currentFace = NormalFace; // Change to UwUFace when index finger is detected
            break;

        case PINKY | RING:
            Serial.println("Pinky + Ring fingers detected!");
            drawUwUFace();
            currentFace = UwUFace; // Change to UwUFace when pinky and ring fingers are detected
            break;

        case PINKY | MIDDLE:
            Serial.println("Pinky + Middle fingers detected!");
            drawOwOFace();
            currentFace = OwOFace; // Change to OwOFace when pinky and middle fingers are detected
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
            currentFace = DefaultFace; // Reset to DefaultFace if no valid combination is detected
            drawDefaultFace();
            break;
    }

    fingerMask = 0;
    waitingForRelease = false;
}

void IRAM_ATTR isr_pinky() {
  // Handle the interrupt for the pinky finger
  fingerMask |= PINKY;
  waitingForRelease = true;
  Serial.println("Pinky finger detected!");
}

void IRAM_ATTR isr_ring() {
  // Handle the interrupt for the ring finger
  fingerMask |= RING;
  waitingForRelease = true;
  Serial.println("Ring finger detected!");
}

void IRAM_ATTR isr_middle() {
  // Handle the interrupt for the middle finger
  fingerMask |= MIDDLE;
  waitingForRelease = true;
  Serial.println("Middle finger detected!");
}

void IRAM_ATTR isr_index() {
  // Handle the interrupt for the index finger
  fingerMask |= INDEX;
  waitingForRelease = true;
  Serial.println("Index finger detected!");
}

void intteruptSetup() {
  pinMode(HallEffectSensorPinky, INPUT_PULLUP);
  pinMode(HallEffectSensorRing, INPUT_PULLUP);
  pinMode(HallEffectSensorMiddle, INPUT_PULLUP);
  pinMode(HallEffectSensorIndex, INPUT_PULLUP);

  timer = timerBegin(1000000); // Initialize timer at 1 MHz resolution
  timerAttachInterrupt(timer, &timerISR); // Attach the timer ISR
  timerAlarm(timer, 3000000, true, 0); // Set alarm to trigger every 3 seconds
    
  // isr only triggering if specific value is detected on an hall effect sensor, in this case LOW (0V)
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorPinky), isr_pinky, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorRing), isr_ring, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorMiddle), isr_middle, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorIndex), isr_index, RISING);
}
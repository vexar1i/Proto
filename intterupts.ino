const int HallEffectSensorPinky = 34; // Pin for the hall effect sensor for the pinky finger
const int HallEffectSensorRing = 35; // Pin for the hall effect sensor for the ring finger
const int HallEffectSensorMiddle = 32; // Pin for the hall effect sensor for the middle finger
const int HallEffectSensorIndex = 33; // Pin for the hall effect sensor for the index finger

hw_timer_t *timer = NULL; // Timer for handling interrupts (Null means no timer is currently assigned)

bool pinkyDetected = false;
bool ringDetected = false;
bool middleDetected = false;
bool indexDetected = false;

void IRAM_ATTR timerISR() {
    if (pinkyDetected) {
        Serial.println("Pinky finger detected!");
    }
    
    if (ringDetected) {
        Serial.println("Ring finger detected!");
    }

    if (middleDetected) {
        Serial.println("Middle finger detected!");
    }
    
    if (indexDetected) {
        Serial.println("Index finger detected!");
    }

    pinkyDetected = false;
    ringDetected = false;
    middleDetected = false;
    indexDetected = false;
    Serial.println("Timer interrupt triggered!");
}

void IRAM_ATTR isr_pinky() {
  // Handle the interrupt for the pinky finger
  pinkyDetected = true; // Set the pinkyDetected flag to true
  Serial.println("Pinky finger detected!");
}

void IRAM_ATTR isr_ring() {
  // Handle the interrupt for the ring finger
  ringDetected = true; // Set the ringDetected flag to true
  Serial.println("Ring finger detected!");
}

void IRAM_ATTR isr_middle() {
  // Handle the interrupt for the middle finger
  middleDetected = true; // Set the middleDetected flag to true
  Serial.println("Middle finger detected!");
}

void IRAM_ATTR isr_index() {
  // Handle the interrupt for the index finger
  indexDetected = true; // Set the indexDetected flag to true
  Serial.println("Index finger detected!");
}

void intteruptSetup() {
  pinMode(HallEffectSensorPinky, INPUT_PULLUP);
  pinMode(HallEffectSensorRing, INPUT_PULLUP);
  pinMode(HallEffectSensorMiddle, INPUT_PULLUP);
  pinMode(HallEffectSensorIndex, INPUT_PULLUP);

  timer = timerBegin(1000000); // Initialize timer at 1 MHz resolution
  timerAttachInterrupt(timer, &timerISR); // Attach the timer ISR
  timerAlarm(timer, 1000000, true, 0); // Set alarm to trigger every 1 second
    
  // isr only triggering if specific value is detected on an hall effect sensor, in this case LOW (0V)
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorPinky), isr_pinky, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorRing), isr_ring, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorMiddle), isr_middle, RISING);
  attachInterrupt(digitalPinToInterrupt(HallEffectSensorIndex), isr_index, RISING);
}
const int HallEffectSensorPinky = 34; // Pin for the hall effect sensor for the pinky finger
const int HallEffectSensorRing = 35; // Pin for the hall effect sensor for the ring finger
const int HallEffectSensorMiddle = 32; // Pin for the hall effect sensor for the middle finger
const int HallEffectSensorIndex = 33; // Pin for the hall effect sensor for the index finger

void IRAM_ATTR isr_pinky() {
  // Handle the interrupt for the pinky finger
  Serial.println("Pinky finger detected!");
}

void IRAM_ATTR isr_ring() {
  // Handle the interrupt for the ring finger
  Serial.println("Ring finger detected!");
}

void IRAM_ATTR isr_middle() {
  // Handle the interrupt for the middle finger
  Serial.println("Middle finger detected!");
}

void IRAM_ATTR isr_index() {
  // Handle the interrupt for the index finger
  Serial.println("Index finger detected!");
}

void intteruptSetup() {
    pinMode(HallEffectSensorPinky, INPUT_PULLUP);
    pinMode(HallEffectSensorRing, INPUT_PULLUP);
    pinMode(HallEffectSensorMiddle, INPUT_PULLUP);
    pinMode(HallEffectSensorIndex, INPUT_PULLUP);
    
    // isr only triggering if specific value is detected on an hall effect sensor, in this case LOW (0V)
    attachInterrupt(digitalPinToInterrupt(HallEffectSensorPinky), isr_pinky, RISING);
    attachInterrupt(digitalPinToInterrupt(HallEffectSensorRing), isr_ring, RISING);
    attachInterrupt(digitalPinToInterrupt(HallEffectSensorMiddle), isr_middle, RISING);
    attachInterrupt(digitalPinToInterrupt(HallEffectSensorIndex), isr_index, RISING);
}
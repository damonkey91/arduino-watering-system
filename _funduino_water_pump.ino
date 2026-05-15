#include <avr/sleep.h>
#include <RTClib.h>

RTC_DS3231 rtc;

const int relayPin = 14;
const int buttonPin = 3;
const int rtcInterruptPin = 2;
const int moisturePin = A2;

const unsigned long pumpDuration = 900000; // 15 minutes
const int moistureTrigger = 750; // dry 893, wet 536, 40% trigger 750 

volatile bool forceWatering = false;
unsigned long timeStartedWatering = 0;
volatile bool pumpStarted = false;

void setup() {
  Serial.begin(9600);

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW); // Relay off by default
  
  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(moisturePin, INPUT);

    // Initialize the RTC
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    while (1);
  }

  // Clear any existing alarms
  rtc.writeSqwPinMode(DS3231_OFF);
  rtc.clearAlarm(1);
  rtc.clearAlarm(2);

  attachInterrupt(digitalPinToInterrupt(rtcInterruptPin), wakeUpISR, FALLING);
  
  delay(1000); // Wait for 1 second for power and button to stabilize
  attachInterrupt(digitalPinToInterrupt(buttonPin), forceWateringISR, FALLING);

  Serial.println("System initialized.");
}

void loop() {
  waterIfNeeded();

  if(!pumpStarted){
    Serial.println("Go to sleep");
    Serial.flush();
    resetRtcAlarm();
    goToSleep();
  }
 
}

void waterIfNeeded()
{
  if (forceWatering)
  {
    Serial.println("Force watering");
    tooDry();
    timeStartedWatering = millis();
    forceWatering = false;
    startPump();
  }

   if (!pumpStarted && tooDry())
  {
    timeStartedWatering = millis();
    startPump();
  }

  if (timeStartedWatering + pumpDuration < millis())
  {
    stopPump();
  }
}

bool tooDry()
{
  // Check soil moisture
    int moistureLevel = analogRead(moisturePin);
    Serial.println("Moisture level: ");
    Serial.println(moistureLevel);
    
    bool isTooDry = moistureLevel > moistureTrigger;
    if(isTooDry)
    {
      Serial.println("Moisture level low.");
    }
    else
    {
      Serial.println("Moisture level sufficient. No need to water.");
    }
    return isTooDry;
}

void startPump()
{
  digitalWrite(relayPin, HIGH); // Turn on relay
  pumpStarted = true;
  Serial.println("Pump started.");
}

void stopPump()
{
  digitalWrite(relayPin, LOW);  // Turn off relay
  pumpStarted = false;
  Serial.println("Pump stopped.");
}

void wakeUpISR() {
}

void forceWateringISR() {
  // Check that pump isn't started when pressing button
  if (!pumpStarted) {
    forceWatering = true; // Set the flag
  }
}

void resetRtcAlarm()
{
  // Reset the RTC alarm for another 8 hours
    rtc.clearAlarm(1);
    rtc.clearAlarm(2);

    DateTime now = rtc.now();
    DateTime alarmTime = now + TimeSpan(8 * 60 * 60);
    rtc.setAlarm1(alarmTime, DS3231_A1_Date);
}

// Function to configure sleep mode and enter sleep
void goToSleep() {
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  noInterrupts();
  interrupts();
  sleep_cpu();
  sleep_disable();
}

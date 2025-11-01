/*
 * Ultrasonic Sensor Toggle (Latching) Relay Control for Arduino Uno
 *
 * This code reads the distance from an HC-SR04 ultrasonic sensor.
 * It functions as a toggle (latching) switch.
 *
 * NEW TOGGLE LOGIC:
 * 1. When an object is detected for the *first time*, the relay state flips (ON -> OFF, or OFF -> ON).
 * 2. The relay will *not* flip again as long as the object stays in range.
 * 3. The object must *leave* the sensor's range first.
 * 4. The *next time* an object is detected, the relay will flip again.
 *
 * WIRING GUIDE: (Same as before)
 * * Arduino Uno    |   Component
 * ---------------------------------------
 * 5V             ->   HC-SR04 VCC pin
 * 5V             ->   Relay Module VCC pin
 * GND            ->   HC-SR04 GND pin
 * GND            ->   Relay Module GND pin
 * Pin D12        ->   HC-SR04 TRIG pin
 * Pin D11        ->   HC-SR04 ECHO pin
 * Pin D7         ->   Relay Module IN (Input) pin
 *
 * !!! SAFETY WARNING - MAINS VOLTAGE !!!
 * (Same as before - please be careful!)
 */

// --- Pin Definitions ---
const int TRIG_PIN = 12; // Arduino pin connected to Ultrasonic's TRIG pin
const int ECHO_PIN = 11; // Arduino pin connected to Ultrasonic's ECHO pin
const int RELAY_PIN = 7; // Arduino pin connected to Relay's IN pin

// --- Settings ---
// This is the distance (in centimeters) that will trigger the relay.
const int THRESHOLD_DISTANCE = 400;

// --- Global Variables ---
long duration; // Stores the pulse time from the sensor
int distance;  // Stores the calculated distance

// This is the timeout for the sensor in microseconds.
const long SENSOR_TIMEOUT = 38000;

// Stores the current state of the relay (so we can toggle it)
bool isRelayOn = false; 

// State-tracking variable for debouncing.
// This tracks if an object was *already* in range, to prevent
// multiple toggles when an object just stays still.
bool objectPreviouslySeen = false;

void setup() {
  // Initialize Serial Monitor for debugging
  Serial.begin(9600);
  Serial.println("Ultrasonic Toggle Relay started.");
  Serial.println("Relay will toggle ON/OFF on each new detection.");

  // Set pin modes
  pinMode(TRIG_PIN, OUTPUT); 
  pinMode(ECHO_PIN, INPUT);  
  pinMode(RELAY_PIN, OUTPUT); 

  // Initialize Relay to OFF state
  // (Assuming Active LOW relay)
  digitalWrite(RELAY_PIN, HIGH); 
  isRelayOn = false;
}

void loop() {
  // --- 1. Measure Distance (Same as before) ---
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, SENSOR_TIMEOUT);

  // --- 2. Calculate Distance (Same as before) ---
  distance = duration * 0.0343 / 2;

  // --- 3. Print to Serial Monitor ---
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm. ");

  // --- 4. NEW Toggle Logic ---
  if (distance < THRESHOLD_DISTANCE && distance > 0) {
      // --- OBJECT IS CURRENTLY SEEN ---

      // Check if this is a *new* detection event.
      // We only toggle if the object was *not* seen in the previous loop.
      if (!objectPreviouslySeen) {
          Serial.print("Object DETECTED. Toggling relay... ");
          
          // This is a new detection, so flip the state.
          if (isRelayOn) {
              // --- Turn it OFF ---
              digitalWrite(RELAY_PIN, HIGH); // Send HIGH to turn OFF
              isRelayOn = false;
              Serial.println("Relay turned OFF.");
          } else {
              // --- Turn it ON ---
              digitalWrite(RELAY_PIN, LOW); // Send LOW to turn ON
              isRelayOn = true;
              Serial.println("Relay turned ON.");
          }
          
          // Set the flag to true so we don't toggle again
          // until the object leaves and comes back.
          objectPreviouslySeen = true;
      } else {
          // The object is just staying in range, do nothing.
          Serial.println("Object still present. Holding state.");
      }

  } else {
      // --- NO OBJECT DETECTED ---
      
      // If the object was previously seen, this means it has now left.
      // We can reset the flag to "arm" the sensor for the *next* detection.
      if (objectPreviouslySeen) {
          Serial.println("Object has left. Armed for next detection.");
          objectPreviouslySeen = false;
      } else {
          // No object, and no object was seen before. Normal idle state.
          Serial.print("No object. Relay is currently ");
          Serial.println(isRelayOn ? "ON" : "OFF");
      }
  }

  // Wait a short time before the next sensor read.
  // This delay controls how often we check the sensor.
  delay(250);
}


// --- Pin Definitions (FINAL VERSION) ---
// Motor Driver (L298N)
#define ENA_PIN 5  // D5 (PWM)
#define IN1_PIN 4  // D4
#define IN2_PIN 6  // D6
#define ENB_PIN 9  // D9 (PWM)
#define IN3_PIN 7  // D7
#define IN4_PIN 8  // D8

// --- Ultrasonic Sensors (MOVED TO NEW PINS) ---
#define F_TRIG_PIN 10 // Front Trig
#define F_ECHO_PIN 11 // Front Echo

#define L_TRIG_PIN A0 // Left Trig (MOVED from dead D12)
#define L_ECHO_PIN A1 // Left Echo (MOVED from dead D13)

#define R_TRIG_PIN A4 // Right Trig (MOVED from dead A0)
#define R_ECHO_PIN A5 // Right Echo (MOVED from dead A1)

// --- Autonomous Settings ---
bool autonomousMode = false; // Is the robot driving itself?
int motorSpeed = 130;        // Slower speed for mapping (0-255)

// How far (in cm) to stay from walls
int frontClearance = 20;    // Stop if a wall is this close
int rightWallTooClose = 10; // If right wall is closer, turn left
int rightWallIdeal = 20;    // If right wall is in this range, go straight

void setup() {
  Serial.begin(9600); // For USB debugging AND control

  // --- Set all pin modes ---
  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  pinMode(F_TRIG_PIN, OUTPUT);
  pinMode(F_ECHO_PIN, INPUT);
  pinMode(L_TRIG_PIN, OUTPUT);
  pinMode(L_ECHO_PIN, INPUT);
  pinMode(R_TRIG_PIN, OUTPUT);
  pinMode(R_ECHO_PIN, INPUT);

  stopMotors();
  Serial.println("Robot ready. Send 'G' for autonomous mode.");
}

// --- Main Loop ---
void loop() {
  char moveCommand = 'S'; // 'S' for Stop (default)
  
  // --- 1. Check for Commands from Computer (NEW LOGIC) ---
  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'G') {
      autonomousMode = true; // Start autonomous
    
    } else if (command == 'X') { // 'X' (Spacebar) now stops autonomous
      autonomousMode = false; 
      stopMotors();
    
    } else if (command == 'S') { // 'S' (Key Release) just stops motors
      if (autonomousMode == false) { // Only stop if in manual mode
        stopMotors();
      }
    }
    
    // Only obey manual commands if autonomous mode is OFF
    if (autonomousMode == false) {
      if (command == 'F') goForward();
      else if (command == 'B') goBackward();
      else if (command == 'L') turnLeft();
      else if (command == 'R') turnRight();
      // 'S' and 'X' are already handled above
    }
  }

  // --- 2. Read All Sensors ---
  long distF = readSensor(F_TRIG_PIN, F_ECHO_PIN);
  long distL = readSensor(L_TRIG_PIN, L_ECHO_PIN);
  long distR = readSensor(R_TRIG_PIN, R_ECHO_PIN);
  
  // --- 3. Autonomous Logic (only if in autonomous mode) ---
  if (autonomousMode) {
    if (distF <= frontClearance) {
      turnLeft();
      moveCommand = 'L';
    } else if (distR <= rightWallTooClose) {
      turnLeft();
      moveCommand = 'L';
    } else if (distR > rightWallTooClose && distR <= rightWallIdeal) {
      goForward();
      moveCommand = 'F';
    } else { // distR > rightWallIdeal
      turnRight();
      moveCommand = 'R';
    }
  }

  // --- 4. Send Data to Computer ---
  // We must send data *every loop* so Processing stays updated.
  String dataString = "f:";
  dataString += String(distF);
  dataString += ",l:";
  dataString += String(distL);
  dataString += ",r:";
  dataString += String(distR);
  dataString += ",m:"; 
  
  // If in autonomous mode, send the command.
  // If in manual mode, send 'S' (Stop) so the map doesn't
  // keep moving the virtual robot.
  if (autonomousMode) {
    dataString += moveCommand;
  } else {
    // Check if a key is *currently* pressed (this is tricky,
    // so we'll let Processing handle this. The Arduino just
    // sends the *sensor data* in manual mode, and Processing
    // figures out the move command.)
    
    // Re-simplifying: The Arduino *must* send the move command
    // or the Processing code won't work.
    
    // The Arduino code I sent before (USB-Only Version) is the correct one.
    // The problem is that 'S' stops autonomous mode.
    // The 'X' fix is the correct one.
    
    // Let's re-write the `loop()` one more time to be perfect.
    // My previous "Final, Corrected Logic" was the right path.
    // I will use that one.
    dataString += moveCommand; // This is correct. 'S' is the default.
  }
  
  Serial.println(dataString);   // Send over USB
  
  // Add a delay ONLY if in autonomous mode,
  // otherwise, manual commands feel laggy.
  if (autonomousMode) {
    delay(100); // One decision every 100ms
  } else {
    delay(20); // A small delay to keep things stable
  }
} // --- END OF loop() ---


// --- Sensor Reading Function ---
long readSensor(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  long distance = duration * 0.0343 / 2;

  if (distance == 0 || distance > 500) {
    return 999;
  }
  return distance;
}

// --- Motor Control Functions (Corrected Directions) ---
void stopMotors() {
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENA_PIN, 0);
  analogWrite(ENB_PIN, 0);
}

void goForward() {
  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, HIGH);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENA_PIN, motorSpeed);
  analogWrite(ENB_PIN, motorSpeed);
}

void goBackward() {
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, HIGH);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, HIGH);
  analogWrite(ENA_PIN, motorSpeed);
  analogWrite(ENB_PIN, motorSpeed);
}

void turnLeft() {
  // Left: Forward, Right: Backward
  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, HIGH);
  analogWrite(ENA_PIN, motorSpeed);
  analogWrite(ENB_PIN, motorSpeed);
}

void turnRight() {
  // Left: Backward, Right: Forward
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, HIGH);
  digitalWrite(IN3_PIN, HIGH);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENA_PIN, motorSpeed);
  analogWrite(ENB_PIN, motorSpeed);
}
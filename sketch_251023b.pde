// FIX 1: The import must be 'websockets.*' (plural 's')
import websockets.*; 
import java.util.concurrent.ConcurrentHashMap;

// This is the CORRECT class name for this library
WebsocketClient websocket;

// Robot's virtual state on the map
float robotX, robotY;
float robotAngle; // In degrees

// Robot's speed (pixels per move) and turn angle
float moveSpeed = 4.0;
float turnAngle = 5.0; // In degrees

// Store latest sensor values (thread-safe)
ConcurrentHashMap<String, Integer> sensorData = new ConcurrentHashMap<>();

void setup() {
  size(800, 800);
  
  // Start the robot in the middle, facing up
  robotX = width / 2;
  robotY = height / 2;
  robotAngle = -90; // -90 degrees = "up" in Processing coordinates

  // Set initial data
  sensorData.put("f", 0);
  sensorData.put("l", 0);
  sensorData.put("r", 0);

  // Set map background
  background(20);
  strokeWeight(2);

  // Connect to the robot WebSocket server
  // This is the CORRECT initialization
  websocket = new WebsocketClient(this, "ws://192.168.4.1/ws");
  
  println("Connecting to robot... Use W/A/S/D to drive, SPACE to stop.");
}

void draw() {
  // --- 1. Update Robot Position ---
  if (keyPressed) {
    if (key == 'w' || key == 'W') {
      robotX += cos(radians(robotAngle)) * moveSpeed;
      robotY += sin(radians(robotAngle)) * moveSpeed;
    } else if (key == 's' || key == 'S') {
      robotX -= cos(radians(robotAngle)) * moveSpeed;
      robotY -= sin(radians(robotAngle)) * moveSpeed;
    } else if (key == 'a' || key == 'A') {
      robotAngle -= turnAngle;
    } else if (key == 'd' || key == 'D') {
      robotAngle += turnAngle;
    }
  }

  // --- 2. Plot Sensor Data ---
  int distF = sensorData.get("f");
  int distL = sensorData.get("l");
  int distR = sensorData.get("r");

  float mapScale = 2.0; // pixels per cm (adjust as needed)

  // Front sensor (red)
  if (distF < 500) {
    float wallX = robotX + cos(radians(robotAngle)) * (distF * mapScale);
    float wallY = robotY + sin(radians(robotAngle)) * (distF * mapScale);
    stroke(255, 0, 0);
    point(wallX, wallY);
  }

  // Left sensor (green)
  if (distL < 500) {
    float leftAngle = robotAngle - 90;
    float wallX = robotX + cos(radians(leftAngle)) * (distL * mapScale);
    float wallY = robotY + sin(radians(leftAngle)) * (distL * mapScale);
    stroke(0, 255, 0);
    point(wallX, wallY);
  }

  // Right sensor (blue)
  if (distR < 500) {
    float rightAngle = robotAngle + 90;
    float wallX = robotX + cos(radians(rightAngle)) * (distR * mapScale);
    float wallY = robotY + sin(radians(rightAngle)) * (distR * mapScale);
    stroke(0, 100, 255);
    point(wallX, wallY);
  }

  // --- 3. Draw Robot ---
  pushMatrix();
  fill(20, 40);
  noStroke();
  rect(0, 0, width, height); // fade old trails
  
  translate(robotX, robotY);
  rotate(radians(robotAngle));
  
  fill(255, 255, 0);
  stroke(0);
  beginShape();
  vertex(15, 0);
  vertex(-10, -8);
  vertex(-10, 8);
  endShape(CLOSE);
  popMatrix();
}

// --- Key Press Events ---
void keyPressed() {
  // This is the CORRECT send method for this library
  if (key == 'w' || key == 'W') websocket.sendMessage("F");
  else if (key == 's' || key == 'S') websocket.sendMessage("B");
  else if (key == 'a' || key == 'A') websocket.sendMessage("L");
  else if (key == 'd' || key == 'D') websocket.sendMessage("R");
  else if (key == ' ') websocket.sendMessage("S"); // Stop
}

void keyReleased() {
  // This is the CORRECT send method for this library
  websocket.sendMessage("S");
}

// --- WebSocket Events ---
// This is the CORRECT callback function for this library
void webSocketEvent(String msg) {
  // Called automatically when message received
  // println(msg);

  JSONObject json = parseJSONObject(msg);
  if (json != null) {
    if (json.hasKey("f")) sensorData.put("f", json.getInt("f"));
    if (json.hasKey("l")) sensorData.put("l", json.getInt("l"));
    if (json.hasKey("r")) sensorData.put("r", json.getInt("r"));
  }
}

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ==========================================
// 1. ตั้งค่าเครือข่าย WiFi
// ==========================================
const char* ssid = "immimi"; 
const char* password = "123456789";
WebServer server(80);

// ==========================================
// 2. ตั้งค่าขา Pin ต่างๆ
// ==========================================
// --- Ultrasonic Sensor ---
const int trigPin = 5;
const int echoPin = 18; // ตามโค้ดล่าสุดของคุณ

// --- มอเตอร์ (L298N) ---
const int in1Pin = 21;  // **เปลี่ยนจาก 18 เป็น 21 เพื่อไม่ให้ชนกับ Echo**
const int in2Pin = 19;
const int in3Pin = 22; 
const int in4Pin = 23;

// --- Servo ---
Servo neckServo;
const int servoPin = 15;

// ==========================================
// 3. ตัวแปรควบคุม
// ==========================================
float smoothDistance = 0; 
const int safeDistance = 25; // ระยะปลอดภัยที่รถจะหยุด (ซม.)

// ==========================================
// ฟังก์ชันจัดการหน้า Web Server
// ==========================================
void handleRoot() {
  String html = "<!DOCTYPE html><html>";
  html += "<head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";
  html += "<title>Petty Robot</title>";
  html += "<style>body { font-family: Arial; text-align: center; margin-top: 50px; background-color: #f0f8ff; }";
  html += "h1 { color: #333; } .dist { font-size: 50px; color: #ff4500; font-weight: bold; }</style>";
  html += "<script>setTimeout(function(){location.reload()}, 1000);</script>";
  html += "</head><body>";
  
  html += "<h1>มุมมองของ Petty</h1>";
  
  if (smoothDistance > 0 && smoothDistance < 400) {
    html += "<p>ระยะห่างจากสิ่งกีดขวาง:</p>";
    html += "<p class=\"dist\">" + String(smoothDistance, 2) + " cm</p>"; 
  } else {
    html += "<p class=\"dist\" style=\"color: red;\">Out of range!</p>";
  }
  
  html += "</body></html>";
  server.send(200, "text/html", html);
}

// ==========================================
// ฟังก์ชัน Setup
// ==========================================
void setup() {
  Serial.begin(115200);

  // ตั้งค่า Pin
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);
  pinMode(in3Pin, OUTPUT);
  pinMode(in4Pin, OUTPUT);

  // ตั้งค่า Servo
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  neckServo.setPeriodHertz(50);
  neckServo.attach(servoPin, 500, 2400);
  neckServo.write(90); // มองตรง
  stopMotors();

  // เชื่อมต่อ WiFi
  Serial.println();
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP()); 
  
  // เริ่ม Web Server
  server.on("/", handleRoot);
  server.begin();
  Serial.println("Web server started!");
  delay(2000);
}

// ==========================================
// ฟังก์ชัน Loop หลัก
// ==========================================
void loop() {
  server.handleClient(); // จัดการ Web Server

  // อ่านระยะและคำนวณ Smooth Distance สำหรับหน้าเว็บและเดินหน้า
  float currentDistance = getRawDistance();
  if (currentDistance > 0 && currentDistance < 400) {
    smoothDistance = (currentDistance * 0.3) + (smoothDistance * 0.7);
  }

  // --- ระบบหลบหลีกสิ่งกีดขวาง ---
  if (smoothDistance > safeDistance) {
    moveForward();
  } else {
    stopMotors();
    Serial.println("Obstacle Detected! Scanning...");
    smartDelay(500); // ใช้ smartDelay แทน delay เพื่อไม่ให้เว็บค้าง

    // มองขวา
    neckServo.write(0);
    smartDelay(700); 
    float rightDistance = getRawDistance();
    
    // มองซ้าย
    neckServo.write(180);
    smartDelay(700);
    float leftDistance = getRawDistance();

    // กลับมามองตรง
    neckServo.write(90);
    smartDelay(500);

    // ตัดสินใจเลือกทาง
    if (rightDistance > leftDistance && rightDistance > safeDistance) {
      turnRight();
      smartDelay(800);
    } else if (leftDistance > rightDistance && leftDistance > safeDistance) {
      turnLeft();
      smartDelay(800);
    } else {
      moveBackward();
      smartDelay(1000);
      turnRight();
      smartDelay(1000);
    }
    stopMotors();
    smartDelay(200);
  }
}

// ==========================================
// ฟังก์ชันช่วยเหลือต่างๆ (Helper Functions)
// ==========================================

// ฟังก์ชันอ่านระยะทางดิบจาก Ultrasonic
float getRawDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000); // ใส่ Timeout 30ms ป้องกันการค้าง
  if (duration == 0) return 400; // ถ้าไม่เจออะไรให้ตีว่าทางโล่ง (400cm)
  return duration * 0.034 / 2;
}

// ฟังก์ชัน Delay แบบไม่บล็อก Web Server
void smartDelay(int ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    server.handleClient(); // ให้เว็บทำงานต่อได้ระหว่างรอ
    delay(10);
  }
}

// --- ฟังก์ชันควบคุมล้อ ---
void moveForward() {
  digitalWrite(in1Pin, LOW);  digitalWrite(in2Pin, HIGH);
  digitalWrite(in3Pin, LOW);  digitalWrite(in4Pin, HIGH);
}
void moveBackward() {
  digitalWrite(in1Pin, HIGH); digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, HIGH); digitalWrite(in4Pin, LOW);
}
void turnRight() {
  digitalWrite(in1Pin, LOW);  digitalWrite(in2Pin, HIGH);
  digitalWrite(in3Pin, HIGH); digitalWrite(in4Pin, LOW);
}
void turnLeft() {
  digitalWrite(in1Pin, HIGH); digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, LOW);  digitalWrite(in4Pin, HIGH);
}
void stopMotors() {
  digitalWrite(in1Pin, LOW);  digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, LOW);  digitalWrite(in4Pin, LOW);
}
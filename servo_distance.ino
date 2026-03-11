#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ==========================================
// 1. ตั้งค่า Wi-Fi & Web Server
// ==========================================
const char* ssid = "immimi"; 
const char* password = "123456789";
WebServer server(80);

// ==========================================
// 2. ตั้งค่า Ultrasonic
// ==========================================
const int trigPin = 5;
const int echoPin = 18;
float smoothDistance = 0; 

// ==========================================
// 3. ตั้งค่า Servo
// ==========================================
Servo neckServo;  
const int servoPin = 15; 
unsigned long previousMillis = 0; // ตัวแปรนาฬิกาจับเวลา
int servoStep = 0; // ตัวแปรเก็บลำดับท่าทาง (0-3)

// ------------------------------------------
// ฟังก์ชันสร้างหน้าเว็บ (ทำงานเมื่อมือถือโหลดหน้าเว็บ)
// ------------------------------------------
void handleRoot() {
  String html = "<!DOCTYPE html><html>";
  html += "<head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";
  html += "<title>Petty Robot</title>";
  html += "<style>body { font-family: Arial; text-align: center; margin-top: 50px; background-color: #f0f8ff; }";
  html += "h1 { color: #333; } .dist { font-size: 50px; color: #ff4500; font-weight: bold; }</style>";
  html += "<script>setTimeout(function(){location.reload()}, 1000);</script>";
  html += "</head><body>";
  
  html += "<h1>👁️ มุมมองของ Petty</h1>";
  
  if (smoothDistance > 0 && smoothDistance < 400) {
    html += "<p>ระยะห่างจากสิ่งกีดขวาง:</p>";
    html += "<p class=\"dist\">" + String(smoothDistance, 2) + " cm</p>"; 
  } else {
    html += "<p class=\"dist\" style=\"color: red;\">Out of range!</p>";
  }
  
  html += "</body></html>";
  server.send(200, "text/html", html);
}

// ------------------------------------------
// ตั้งค่าเริ่มต้น (ทำงานครั้งเดียวตอนเปิดเครื่อง)
// ------------------------------------------
void setup() {
  Serial.begin(115200);
  
  // -- Setup Ultrasonic --
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // -- Setup Servo --
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  neckServo.setPeriodHertz(50); 
  neckServo.attach(servoPin, 500, 2400); 
  neckServo.write(90); // หันหน้าตรงตอนเริ่ม
  
  // -- Setup Wi-Fi --
  Serial.println();
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("🌐 IP สำหรับเปิดหน้าเว็บ: ");
  Serial.println(WiFi.localIP()); 
  
  server.on("/", handleRoot);
  server.begin();
  Serial.println("Web server started!");
  
  delay(1000); // รอให้ไฟนิ่งก่อนเริ่ม loop
}

// ------------------------------------------
// การทำงานหลัก (ทำซ้ำๆ ตลอดเวลา)
// ------------------------------------------
void loop() {
  // 1. ให้ Server คอยตอบสนองหน้าเว็บ (ต้องห้ามมี delay นานๆ มาขวาง)
  server.handleClient();

  // 2. อ่านค่า Ultrasonic
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // ใส่ Timeout 30000 (30ms) เพื่อไม่ให้บอร์ดค้างเวลามองไม่เห็นอะไร
  long duration = pulseIn(echoPin, HIGH, 30000); 
  float currentDistance = duration * 0.034 / 2;

  if (currentDistance > 0 && currentDistance < 400) {
    smoothDistance = (currentDistance * 0.3) + (smoothDistance * 0.7);
  }

  // 3. ควบคุม Servo ด้วย millis() แทน delay()
  unsigned long currentMillis = millis(); // ดูเวลาปัจจุบัน
  
  // ถ้าเวลาผ่านไปครบ 1000 มิลลิวินาที (1 วินาที) ให้ขยับคอ 1 สเต็ป
  if (currentMillis - previousMillis >= 1000) {
    previousMillis = currentMillis; // รีเซ็ตนาฬิกา
    
    if (servoStep == 0) {
      Serial.println("มองขวา (0 องศา)");
      neckServo.write(0);
      servoStep = 1;
    } 
    else if (servoStep == 1) {
      Serial.println("มองตรง (90 องศา)");
      neckServo.write(90);
      servoStep = 2;
    } 
    else if (servoStep == 2) {
      Serial.println("มองซ้าย (180 องศา)");
      neckServo.write(180);
      servoStep = 3;
    } 
    else if (servoStep == 3) {
      Serial.println("มองตรง (90 องศา)");
      neckServo.write(90);
      servoStep = 0; // วนกลับไปท่าแรกใหม่
    }
  }

  // Delay สั้นๆ เพื่อไม่ให้บอร์ดทำงานหนักเกินไป
  delay(20); 
}
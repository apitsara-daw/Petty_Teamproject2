#include <ESP32Servo.h>

Servo neckServo;  // สร้างตัวแปรตั้งชื่อให้ Servo ว่า neckServo

const int servoPin = 15; // ขาสัญญาณที่เราต่อไว้ (GPIO 15)

void setup() {
  Serial.begin(115200);
  
  // ESP32 จำเป็นต้องจอง Timer ให้ PWM (Library จัดการให้)
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  
  // ตั้งค่าความถี่มาตรฐานสำหรับ Servo ทั่วไปคือ 50Hz
  neckServo.setPeriodHertz(50); 
  
  // แนบขา GPIO และตั้งค่า Pulse Width ขั้นต่ำ-สูงสุด (500-2400 คือค่ามาตรฐานของ Servo SG90)
  neckServo.attach(servoPin, 500, 2400); 
  
  Serial.println("Petty's Neck Initialized!");
  
  // สั่งให้หันหน้าตรงตอนเริ่มทำงาน
  neckServo.write(90); 
  delay(1000);
}

void loop() {
  Serial.println("มองขวา (0 องศา) -> สแกนหาทางออก");
  neckServo.write(0);
  delay(1000); // ต้องมี Delay ให้เวลา Servo หันคอไปถึงจุดนั้นด้วย

  Serial.println("มองตรง (90 องศา)");
  neckServo.write(90);
  delay(1000);

  Serial.println("มองซ้าย (180 องศา) -> สแกนหาทางออก");
  neckServo.write(180);
  delay(1000);

  Serial.println("มองตรง (90 องศา)");
  neckServo.write(90);
  delay(1000);
}
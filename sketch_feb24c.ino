#include <WiFi.h>
#include <WebServer.h>
#include <HCSR04.h>
const char* ssid = "immimi"; 
const char* password = "123456789";
const int trigPin = 5;
const int echoPin = 18;

float smoothDistance = 0; 
WebServer server(80);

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
    html += "<p class=\"dist\">" + String(smoothDistance, 2) + " cm</p>"; // โชว์ทศนิยม 2 ตำแหน่ง
  } else {
    html += "<p class=\"dist\" style=\"color: red;\">Out of range!</p>";
  }
  
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.println();
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP()); 
  server.on("/", handleRoot);
  server.begin();
  Serial.println("Web server started!");
}


void loop() {
  server.handleClient();
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
 long duration = pulseIn(echoPin, HIGH);
  float currentDistance = duration * 0.034 / 2;

  if (currentDistance > 0 && currentDistance < 400) {
    smoothDistance = (currentDistance * 0.3) + (smoothDistance * 0.7);
  }

  Serial.print("Smoothed Distance: ");
  Serial.print(smoothDistance);
  Serial.println(" cm");
  
  delay(100); 
}
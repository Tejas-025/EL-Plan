// STEP2_SERVO_AND_MOTORS.ino
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESP32Servo.h>

#define SERVO_PIN 18

#define MOTOR_A_IN1 27
#define MOTOR_A_IN2 26
#define MOTOR_A_EN  14

#define MOTOR_B_IN1 25
#define MOTOR_B_IN2 33
#define MOTOR_B_EN  32

const char* ssid = "RC_CAR_CONTROL";
const char* password = "12345678";

IPAddress local_IP(192, 168, 4, 2);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiUDP udp;
const unsigned int udpPort = 4210;

Servo steeringServo;

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n=== STEP 2: SERVO + MOTORS ===");
  
  // Servo
  steeringServo.setPeriodHertz(50);
  steeringServo.attach(SERVO_PIN);
  steeringServo.write(90);
  Serial.println("✓ Servo ready");
  
  // Motors
  pinMode(MOTOR_A_IN1, OUTPUT);
  pinMode(MOTOR_A_IN2, OUTPUT);
  pinMode(MOTOR_B_IN1, OUTPUT);
  pinMode(MOTOR_B_IN2, OUTPUT);
  
  ledcAttach(MOTOR_A_EN, 5000, 8);
  ledcAttach(MOTOR_B_EN, 5000, 8);
  
  digitalWrite(MOTOR_A_IN1, LOW);
  digitalWrite(MOTOR_A_IN2, LOW);
  digitalWrite(MOTOR_B_IN1, LOW);
  digitalWrite(MOTOR_B_IN2, LOW);
  ledcWrite(MOTOR_A_EN, 0);
  ledcWrite(MOTOR_B_EN, 0);
  
  Serial.println("✓ Motors ready");
  
  // WiFi
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi: " + WiFi.localIP().toString());
  udp.begin(udpPort);
  Serial.println("Ready!\n");
}

void loop() {
  int packetSize = udp.parsePacket();
  
  if (packetSize == 6) {
    uint8_t buf[6];
    udp.read(buf, 6);
    
    if (buf[0] == 170 && buf[5] == 85) {
      
      // Get steering from byte 1
      int steeringByte = buf[1];
      
      // Get motor speed from bytes 2 and 3
      int speedHigh = buf[2];
      int speedLow = buf[3];
      int motorSpeed = ((speedHigh << 8) | speedLow) - 255;
      
      // Apply steering to servo
      steeringServo.write(180 - steeringByte);
      
      // Apply speed to motors
      if (motorSpeed > 0) {
        // Forward
        digitalWrite(MOTOR_A_IN1, HIGH);
        digitalWrite(MOTOR_A_IN2, LOW);
        digitalWrite(MOTOR_B_IN1, HIGH);
        digitalWrite(MOTOR_B_IN2, LOW);
        ledcWrite(MOTOR_A_EN, motorSpeed);
        ledcWrite(MOTOR_B_EN, motorSpeed);
        
      } else if (motorSpeed < 0) {
        // Reverse
        int positiveSpeed = -motorSpeed;  // Make positive
        digitalWrite(MOTOR_A_IN1, LOW);
        digitalWrite(MOTOR_A_IN2, HIGH);
        digitalWrite(MOTOR_B_IN1, LOW);
        digitalWrite(MOTOR_B_IN2, HIGH);
        ledcWrite(MOTOR_A_EN, positiveSpeed);
        ledcWrite(MOTOR_B_EN, positiveSpeed);
        
      } else {
        // Stop
        digitalWrite(MOTOR_A_IN1, LOW);
        digitalWrite(MOTOR_A_IN2, LOW);
        digitalWrite(MOTOR_B_IN1, LOW);
        digitalWrite(MOTOR_B_IN2, LOW);
        ledcWrite(MOTOR_A_EN, 0);
        ledcWrite(MOTOR_B_EN, 0);
      }
      
      Serial.print("Servo: ");
      Serial.print(steeringByte);
      Serial.print("° | Motors: ");
      Serial.println(motorSpeed);
    }
  }
  
  delay(10);
}
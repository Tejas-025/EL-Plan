// ESP8266_Transmitter.ino
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

// WiFi Configuration
const char* ssid = "RC_CAR_CONTROL";      // Create own AP
const char* password = "12345678";         // Password (min 8 chars)

// UDP Configuration
WiFiUDP udp;
const char* esp32_ip = "192.168.4.2";     // ESP32 IP address
const unsigned int udpPort = 4210;         // Port to send to

// Packet structure
struct ControlPacket {
  uint8_t startByte;    // 0xAA
  uint8_t steering;     // 0-180
  uint8_t speedHigh;    // Speed high byte
  uint8_t speedLow;     // Speed low byte
  uint8_t checksum;     // Checksum
  uint8_t endByte;      // 0x55
};

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== ESP8266 Transmitter ===");
  
  // Setup WiFi Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  udp.begin(udpPort);
  Serial.println("UDP started");
  Serial.println("Waiting for data from PC...\n");
}

void loop() {
  // Check if data available from Serial (PC)
  if (Serial.available() >= sizeof(ControlPacket)) {
    ControlPacket packet;
    
    // Read packet
    Serial.readBytes((char*)&packet, sizeof(ControlPacket));
    
    // Validate packet
    if (packet.startByte == 0xAA && packet.endByte == 0x55) {
      uint8_t calcChecksum = (packet.steering + packet.speedHigh + packet.speedLow) & 0xFF;
      
      if (calcChecksum == packet.checksum) {
        // Valid packet - send via UDP to ESP32
        udp.beginPacket(esp32_ip, udpPort);
        udp.write((uint8_t*)&packet, sizeof(ControlPacket));
        udp.endPacket();
        
        // Debug output
        int16_t speed = (packet.speedHigh << 8 | packet.speedLow) - 255;
        Serial.printf("Sent -> Steering: %3d | Speed: %4d\n", packet.steering, speed);
      }
    }
  }
  
  delay(10);  // Small delay
}
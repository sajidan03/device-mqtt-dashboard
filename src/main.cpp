#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>

// =================== KONFIGURASI ===================
#define WIFISSID "sajidan"
#define PASSWORD "satuduatigas"

// HIVEMQ CLOUD (gunakan SSL)
#define MQTT_SERVER "d76c79eda9fe4d37971d86d00d00c2a9.s1.eu.hivemq.cloud"
#define MQTT_PORT 8883  // Port SSL

// KREDENSIAL HIVEMQ CLOUD
#define MQTT_USER "sajidan"
#define MQTT_PASS "Sajidan3528"

// PIN SENSOR DAN RELAY
#define DHTPIN 14
#define DHTTYPE DHT11
#define MAGNET_PIN 32
#define RELAY1_PIN 25
#define RELAY2_PIN 26

// TOPIK SESUAI BACKEND FLASK
#define TOPIC_CONTROL "control/relay"      // Untuk menerima perintah kontrol
#define TOPIC_MONITOR_SUHU "monitor/suhu"  // Untuk mengirim data suhu/kelembaban
#define TOPIC_MONITOR_MAGNET "monitor/magnet" // Untuk mengirim status magnet
#define TOPIC_STATUS "device/status"       // Untuk status device

// =================== OBJEK ===================
WiFiClientSecure espClient;
PubSubClient mqttClient(espClient);
DHT dht(DHTPIN, DHTTYPE);

// =================== VARIABEL ===================
bool relay1State = false;
bool relay2State = false;
bool lastMagnetState = HIGH;
unsigned long lastSensorPublish = 0;
unsigned long lastMagnetPublish = 0;

// =================== FUNGSI KONEKSI WIFI ===================
void connectWiFi() {
  Serial.println();
  Serial.println("==================================================");
  Serial.println("🔗 CONNECTING TO WIFI");
  Serial.println("==================================================");
  Serial.print("SSID: ");
  Serial.println(WIFISSID);
  Serial.print("Password: ");
  Serial.println("********");
  
  WiFi.begin(WIFISSID, PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
    if (attempts % 10 == 0) Serial.println();
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n\n✅ WIFI CONNECTED!");
    Serial.println("--------------------------------------------------");
    Serial.print("📶 IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("📶 Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("📶 MAC Address: ");
    Serial.println(WiFi.macAddress());
    Serial.println("==================================================");
  } else {
    Serial.println("\n\n❌ WIFI CONNECTION FAILED!");
    Serial.println("Please check:");
    Serial.println("1. WiFi SSID and password");
    Serial.println("2. WiFi router is on");
    Serial.println("3. ESP32 is in range");
    Serial.println("==================================================");
  }
}

// =================== SETUP SSL ===================
void setupSSL() {
  // Setup SSL certificate untuk HiveMQ Cloud
  espClient.setInsecure(); // Accept all certificates (untuk testing)
  
  Serial.println("🔐 SSL/TLS Configured (Insecure mode for testing)");
}

// =================== MQTT CALLBACK ===================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // Convert payload to string
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.println();
  Serial.println("📨 MQTT MESSAGE RECEIVED");
  Serial.println("--------------------------------------------------");
  Serial.print("Topic: ");
  Serial.println(topic);
  Serial.print("Payload: ");
  Serial.println(message);
  Serial.println("--------------------------------------------------");
  
  // Parse JSON message
  if (String(topic) == TOPIC_CONTROL) {
    try {
      // Cari relay1 dalam JSON
      int relay1Index = message.indexOf("\"relay1\":");
      if (relay1Index != -1) {
        String relay1Value = message.substring(relay1Index + 9, relay1Index + 12);
        relay1Value.trim();
        if (relay1Value.indexOf("1") != -1) {
          relay1State = true;
          digitalWrite(RELAY1_PIN, LOW); // ACTIVE LOW
          Serial.println("✅ RELAY 1: ON");
          
          // Publish status update
          String status = "{\"relay1\":1,\"device\":\"esp32\",\"timestamp\":\"" + String(millis()) + "\"}";
          mqttClient.publish(TOPIC_STATUS, status.c_str());
        } else if (relay1Value.indexOf("0") != -1) {
          relay1State = false;
          digitalWrite(RELAY1_PIN, HIGH); // ACTIVE LOW
          Serial.println("✅ RELAY 1: OFF");
          
          // Publish status update
          String status = "{\"relay1\":0,\"device\":\"esp32\",\"timestamp\":\"" + String(millis()) + "\"}";
          mqttClient.publish(TOPIC_STATUS, status.c_str());
        }
      }
      
      // Cari relay2 dalam JSON
      int relay2Index = message.indexOf("\"relay2\":");
      if (relay2Index != -1) {
        String relay2Value = message.substring(relay2Index + 9, relay2Index + 12);
        relay2Value.trim();
        if (relay2Value.indexOf("1") != -1) {
          relay2State = true;
          digitalWrite(RELAY2_PIN, LOW); // ACTIVE LOW
          Serial.println("✅ RELAY 2: ON");
          
          // Publish status update
          String status = "{\"relay2\":1,\"device\":\"esp32\",\"timestamp\":\"" + String(millis()) + "\"}";
          mqttClient.publish(TOPIC_STATUS, status.c_str());
        } else if (relay2Value.indexOf("0") != -1) {
          relay2State = false;
          digitalWrite(RELAY2_PIN, HIGH); // ACTIVE LOW
          Serial.println("✅ RELAY 2: OFF");
          
          // Publish status update
          String status = "{\"relay2\":0,\"device\":\"esp32\",\"timestamp\":\"" + String(millis()) + "\"}";
          mqttClient.publish(TOPIC_STATUS, status.c_str());
        }
      }
      
      // Simple commands (backward compatibility)
      if (message == "R1=1" || message == "ON1") {
        relay1State = true;
        digitalWrite(RELAY1_PIN, LOW);
        Serial.println("✅ RELAY 1: ON (Simple Command)");
        mqttClient.publish(TOPIC_STATUS, "{\"relay1\":1}");
      }
      else if (message == "R1=0" || message == "OFF1") {
        relay1State = false;
        digitalWrite(RELAY1_PIN, HIGH);
        Serial.println("✅ RELAY 1: OFF (Simple Command)");
        mqttClient.publish(TOPIC_STATUS, "{\"relay1\":0}");
      }
      else if (message == "R2=1" || message == "ON2") {
        relay2State = true;
        digitalWrite(RELAY2_PIN, LOW);
        Serial.println("✅ RELAY 2: ON (Simple Command)");
        mqttClient.publish(TOPIC_STATUS, "{\"relay2\":1}");
      }
      else if (message == "R2=0" || message == "OFF2") {
        relay2State = false;
        digitalWrite(RELAY2_PIN, HIGH);
        Serial.println("✅ RELAY 2: OFF (Simple Command)");
        mqttClient.publish(TOPIC_STATUS, "{\"relay2\":0}");
      }
      else if (message == "STATUS") {
        // Kirim status lengkap
        String status = "{\"device\":\"esp32\",\"relay1\":" + String(relay1State ? 1 : 0) + 
                       ",\"relay2\":" + String(relay2State ? 1 : 0) + 
                       ",\"timestamp\":\"" + String(millis()) + "\"}";
        mqttClient.publish(TOPIC_STATUS, status.c_str());
        Serial.print("📤 Status sent to ");
        Serial.println(TOPIC_STATUS);
      }
      
    } catch (...) {
      Serial.println("❌ Error parsing JSON message");
    }
  }
  
  Serial.println("--------------------------------------------------");
}

// =================== CONNECT MQTT ===================
void connectMQTT() {
  Serial.println();
  Serial.println("==================================================");
  Serial.println("☁️ CONNECTING TO HIVEMQ CLOUD");
  Serial.println("==================================================");
  Serial.print("Server: ");
  Serial.println(MQTT_SERVER);
  Serial.print("Port: ");
  Serial.println(MQTT_PORT);
  Serial.print("Username: ");
  Serial.println(MQTT_USER);
  Serial.print("Password: ");
  Serial.println("********");
  
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  
  // Buat Client ID unik
  String clientId = "ESP32-SmartHome-" + String(WiFi.macAddress());
  
  int attempts = 0;
  while (!mqttClient.connected() && attempts < 10) {
    attempts++;
    Serial.print("Attempt ");
    Serial.print(attempts);
    Serial.print("/10... ");
    
    if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("✅ SUCCESS!");
      
      // Subscribe ke topic control
      if (mqttClient.subscribe(TOPIC_CONTROL)) {
        Serial.print("📥 Subscribed to: ");
        Serial.println(TOPIC_CONTROL);
      } else {
        Serial.println("❌ Failed to subscribe");
      }
      
      // Publish connection status
      String connectMsg = "{\"device\":\"esp32\",\"status\":\"connected\",\"ip\":\"" + 
                         WiFi.localIP().toString() + "\",\"mac\":\"" + 
                         WiFi.macAddress() + "\",\"timestamp\":\"" + 
                         String(millis()) + "\"}";
      mqttClient.publish(TOPIC_STATUS, connectMsg.c_str());
      
      Serial.println("==================================================");
      return;
      
    } else {
      Serial.print("❌ Failed (rc=");
      Serial.print(mqttClient.state());
      Serial.print("): ");
      
      // Error codes
      switch(mqttClient.state()) {
        case -4: Serial.println("Connection timeout"); break;
        case -2: Serial.println("Connection failed"); break;
        case 1: Serial.println("Bad protocol"); break;
        case 2: Serial.println("Bad client ID"); break;
        case 3: Serial.println("Server unavailable"); break;
        case 4: Serial.println("Bad username/password"); break;
        case 5: Serial.println("Not authorized"); break;
        default: Serial.println("Unknown error"); break;
      }
      
      if (attempts < 10) {
        Serial.println("Retrying in 5 seconds...");
        delay(5000);
      }
    }
  }
  
  if (!mqttClient.connected()) {
    Serial.println("\n❌ Could not connect to MQTT broker");
    Serial.println("Please check:");
    Serial.println("1. Internet connection");
    Serial.println("2. HiveMQ credentials");
    Serial.println("3. Port 8883 is open (SSL)");
    Serial.println("==================================================");
  }
}

// =================== KIRIM DATA SENSOR SUHU ===================
void publishSensorData() {
  if (!mqttClient.connected()) return;
  
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  // Handle NaN values
  if (isnan(humidity)) humidity = 0.0;
  if (isnan(temperature)) temperature = 0.0;
  
  // Format JSON sesuai dengan backend Flask
  String jsonData = "{";
  jsonData += "\"temperature\":" + String(temperature, 1) + ",";
  jsonData += "\"humidity\":" + String(humidity, 1) + ",";
  jsonData += "\"device\":\"esp32\",";
  jsonData += "\"timestamp\":\"" + String(millis()) + "\"";
  jsonData += "}";
  
  if (mqttClient.publish(TOPIC_MONITOR_SUHU, jsonData.c_str())) {
    Serial.print("🌡️ Sensor data published: ");
    Serial.print("Temp=");
    Serial.print(temperature, 1);
    Serial.print("°C, Hum=");
    Serial.print(humidity, 1);
    Serial.println("%");
  } else {
    Serial.println("❌ Failed to publish sensor data");
  }
}

// =================== KIRIM DATA MAGNET ===================
void publishMagnetData() {
  if (!mqttClient.connected()) return;
  
  int magnetState = digitalRead(MAGNET_PIN);
  
  // Hanya publish jika state berubah
  if (magnetState != lastMagnetState) {
    lastMagnetState = magnetState;
    
    // Format JSON sesuai dengan backend Flask
    // Note: magnetState = LOW berarti pintu tertutup (magnet aktif)
    // magnetState = HIGH berarti pintu terbuka (magnet tidak aktif)
    String jsonData = "{";
    jsonData += "\"magnet\":" + String(magnetState == LOW ? 1 : 0) + ",";
    jsonData += "\"status\":\"" + String(magnetState == LOW ? "closed" : "open") + "\",";
    jsonData += "\"device\":\"esp32\",";
    jsonData += "\"timestamp\":\"" + String(millis()) + "\"";
    jsonData += "}";
    
    if (mqttClient.publish(TOPIC_MONITOR_MAGNET, jsonData.c_str())) {
      Serial.print("🧲 Magnet data published: ");
      Serial.println(magnetState == LOW ? "CLOSED (1)" : "OPEN (0)");
    } else {
      Serial.println("❌ Failed to publish magnet data");
    }
  }
}

// =================== PUBLISH RELAY STATUS ===================
void publishRelayStatus() {
  if (!mqttClient.connected()) return;
  
  String jsonData = "{";
  jsonData += "\"relay1\":" + String(relay1State ? 1 : 0) + ",";
  jsonData += "\"relay2\":" + String(relay2State ? 1 : 0) + ",";
  jsonData += "\"device\":\"esp32\",";
  jsonData += "\"timestamp\":\"" + String(millis()) + "\"";
  jsonData += "}";
  
  // Publish ke topic control/relay untuk update status
  if (mqttClient.publish(TOPIC_CONTROL, jsonData.c_str())) {
    Serial.print("⚡ Relay status published: ");
    Serial.print("R1=");
    Serial.print(relay1State ? "ON" : "OFF");
    Serial.print(", R2=");
    Serial.println(relay2State ? "ON" : "OFF");
  }
}

// =================== SETUP ===================
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n======================================================================");
  Serial.println("🚀 ESP32 SMART HOME - HIVEMQ CLOUD INTEGRATION");
  Serial.println("👤 User: sajidan");
  Serial.println("🔗 Topics:");
  Serial.println("  • control/relay    → Receive relay commands");
  Serial.println("  • monitor/suhu     → Send temperature/humidity");
  Serial.println("  • monitor/magnet   → Send door status");
  Serial.println("  • device/status    → Send device status");
  Serial.println("======================================================================");
  
  // Setup GPIO
  pinMode(MAGNET_PIN, INPUT_PULLUP);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  
  // Initialize relays OFF (ACTIVE LOW)
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  
  Serial.println("\n🔧 INITIALIZATION SEQUENCE:");
  Serial.println("--------------------------------------------------");
  
  // Test relays
  Serial.println("1. Testing relays...");
  for (int i = 0; i < 2; i++) {
    digitalWrite(RELAY1_PIN, LOW);
    digitalWrite(RELAY2_PIN, LOW);
    delay(300);
    digitalWrite(RELAY1_PIN, HIGH);
    digitalWrite(RELAY2_PIN, HIGH);
    delay(300);
  }
  Serial.println("✅ Relay test complete");
  
  // Initialize DHT sensor
  Serial.println("2. Initializing DHT11 sensor...");
  dht.begin();
  delay(1000);
  Serial.println("✅ DHT11 initialized");
  
  // Read initial sensor values
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  Serial.print("   Initial reading: Temp=");
  Serial.print(temp, 1);
  Serial.print("°C, Hum=");
  Serial.print(hum, 1);
  Serial.println("%");
  
  // Read magnet initial state
  lastMagnetState = digitalRead(MAGNET_PIN);
  Serial.print("   Magnet initial state: ");
  Serial.println(lastMagnetState == LOW ? "CLOSED" : "OPEN");
  
  // Setup SSL
  Serial.println("3. Configuring SSL/TLS...");
  setupSSL();
  Serial.println("✅ SSL configured");
  
  // Connect to WiFi
  Serial.println("4. Connecting to WiFi...");
  connectWiFi();
  
  // Connect to MQTT
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("5. Connecting to HiveMQ Cloud...");
    connectMQTT();
  }
  
  Serial.println("\n======================================================================");
  Serial.println("✅ SYSTEM READY");
  Serial.println("📋 Device Information:");
  Serial.print("   MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("   IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("   MQTT Status: ");
  Serial.println(mqttClient.connected() ? "Connected" : "Disconnected");
  Serial.println("======================================================================");
  
  // Initial publish
  if (mqttClient.connected()) {
    delay(1000);
    publishSensorData();
    delay(500);
    publishMagnetData();
    delay(500);
    publishRelayStatus();
  }
}

// =================== LOOP ===================
void loop() {
  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    static unsigned long lastReconnect = 0;
    unsigned long now = millis();
    
    if (now - lastReconnect > 10000) { // Try every 10 seconds
      lastReconnect = now;
      Serial.println("\n⚠️ MQTT disconnected. Reconnecting...");
      
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi also disconnected. Reconnecting WiFi first...");
        connectWiFi();
      }
      
      connectMQTT();
      
      if (mqttClient.connected()) {
        // Resend initial data
        publishSensorData();
        delay(500);
        publishMagnetData();
        delay(500);
        publishRelayStatus();
      }
    }
  } else {
    mqttClient.loop();
  }
  
  // Publish sensor data every 30 seconds
  static unsigned long lastSensorTime = 0;
  unsigned long now = millis();
  
  if (mqttClient.connected()) {
    if (now - lastSensorTime >= 30000) { // Every 30 seconds
      lastSensorTime = now;
      publishSensorData();
    }
    
    // Check magnet status every 5 seconds
    static unsigned long lastMagnetTime = 0;
    if (now - lastMagnetTime >= 5000) { // Every 5 seconds
      lastMagnetTime = now;
      publishMagnetData();
    }
    
    // Publish relay status every 60 seconds
    static unsigned long lastRelayStatusTime = 0;
    if (now - lastRelayStatusTime >= 60000) { // Every 60 seconds
      lastRelayStatusTime = now;
      publishRelayStatus();
    }
  }
  
  // Small delay to prevent watchdog timer issues
  delay(100);
}
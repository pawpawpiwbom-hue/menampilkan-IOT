#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22
#define RELAY_PIN 26
#define LED_PWM_PIN 2

const char* ssid = "tselhome-4F7E";       // Ganti dengan Nama Wi-Fi
const char* password = "AA03A3BD81M"; // Ganti dengan Password Wi-Fi
const char* mqtt_server = "192.168.8.106";  // IP Laptop kamu

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastMsg = 0;

void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  // Kontrol Relay (GPIO 26)
  if (String(topic) == "iot/2410010291/aktuator/relay") {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
    }
  }

  // Kontrol PWM LED (GPIO 2)
  if (String(topic) == "iot/2410010291/aktuator/pwm") {
    int pwmValue = message.toInt();
    analogWrite(LED_PWM_PIN, pwmValue);
  }
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Client_2410010291")) {
      client.subscribe("iot/2410010291/aktuator/relay");
      client.subscribe("iot/2410010291/aktuator/pwm");
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PWM_PIN, OUTPUT);
  dht.begin();
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Kirim data suhu DHT22 setiap 3 detik
  unsigned long now = millis();
  if (now - lastMsg > 3000) {
    lastMsg = now;
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      client.publish("iot/2410010291/sensor/suhu", String(temp).c_str());
    }
  }
}
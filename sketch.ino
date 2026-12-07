
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

// ---------------- BROCHES ----------------
#define DHT_PIN 4
#define DHT_TYPE DHT22

#define LED_VERTE 18
#define LED_ROUGE 2
#define BUTTON_PIN 25

// ---------------- CAPTEUR ----------------
DHT dht(DHT_PIN, DHT_TYPE);

// ---------------- WIFI ----------------
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ---------------- MQTT ----------------
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "iotmonitor/monprojet/temperature";

WiFiClient espClient;
PubSubClient client(espClient);

// ---------------- VARIABLES ----------------
bool testMode = false;
bool lastButtonState = HIGH;
bool alerte = false;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

unsigned long lastPublish = 0;
const unsigned long interval = 2000;

// ---------------- WIFI ----------------
void setup_wifi() {
  Serial.print("Connexion au WiFi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connecte !");
  Serial.print("Adresse IP : ");
  Serial.println(WiFi.localIP());
}

// ---------------- MQTT ----------------
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connexion MQTT...");

    String clientId = "ESP32-" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("MQTT connecte !");
    } else {
      Serial.print("Echec MQTT, code : ");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

// ---------------- BOUTON ----------------
void checkButton() {
  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    static bool buttonState = HIGH;

    if (reading != buttonState) {
      buttonState = reading;

      if (buttonState == LOW) {
        testMode = !testMode;

        if (testMode) {
          Serial.println("MODE TEST ACTIVE !");
        } else {
          Serial.println("MODE NORMAL ACTIVE !");
        }
      }
    }
  }

  lastButtonState = reading;
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(LED_VERTE, LOW);
  digitalWrite(LED_ROUGE, LOW);

  dht.begin();

  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);

  Serial.println("Systeme IoT demarre !");
  Serial.println("Mode NORMAL actif.");
}

// ---------------- LOOP ----------------
void loop() {

  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  checkButton();

  if (millis() - lastPublish >= interval) {
    lastPublish = millis();

    float temperature = dht.readTemperature();
    float humidite = dht.readHumidity();

    if (isnan(temperature) || isnan(humidite)) {
      Serial.println("Erreur lecture DHT22 !");
      return;
    }

    Serial.println("\n--------------------------");
    Serial.print("Temperature : ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidite : ");
    Serial.print(humidite);
    Serial.println(" %");

    // -------- GESTION DES LED --------

    if (testMode) {

      digitalWrite(LED_VERTE, LOW);
      digitalWrite(LED_ROUGE, HIGH);

      alerte = true;

      Serial.println("ALERTE : MODE TEST !");

    }

    else if (temperature >= 20 && temperature <= 30) {

      digitalWrite(LED_VERTE, HIGH);
      digitalWrite(LED_ROUGE, LOW);

      alerte = false;

      Serial.println("Temperature normale : LED VERTE allumee");

    }

    else if (temperature > 30) {

      digitalWrite(LED_VERTE, LOW);
      digitalWrite(LED_ROUGE, HIGH);

      alerte = true;

      Serial.println("ALERTE : Temperature trop elevee !");

    }

    else {

      digitalWrite(LED_VERTE, LOW);
      digitalWrite(LED_ROUGE, LOW);

      alerte = false;

      Serial.println("Temperature inferieure a 20 C");

    }

    // -------- PUBLICATION MQTT --------

    String message = "{";
    message += "\"deviceId\":\"esp32-labo-01\",";
    message += "\"temperature\":" + String(temperature, 1) + ",";
    message += "\"unit\":\"C\",";
    message += "\"alert\":";
    message += (alerte ? "true" : "false");
    message += "}";

    Serial.print("MQTT : ");
    Serial.println(message);

    client.publish(mqtt_topic, message.c_str());
  }
}

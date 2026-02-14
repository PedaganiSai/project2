#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* ---------- OLED CONFIG ---------- */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

/* ---------- SLOT SENSORS (ACTIVE LOW) ---------- */
#define SLOT1_PIN 16
#define SLOT2_PIN 17
#define SLOT3_PIN 5
#define SLOT4_PIN 18

/* ---------- IN / OUT SENSORS ---------- */
#define IN_SENSOR  25
#define OUT_SENSOR 26

#define MAX_SLOTS 4

int count = 0;
int lastInState  = HIGH;
int lastOutState = HIGH;

/* ---------- WIFI ---------- */
const char* ssid = "sai";
const char* password = "12345678";

/* ---------- MQTT ---------- */
const char* mqtt_server = "broker.hivemq.com";
WiFiClient espClient;
PubSubClient client(espClient);

/* ---------- MQTT TOPICS ---------- */
const char* slotTopics[4] = {
  "parking/slot1",
  "parking/slot2",
  "parking/slot3",
  "parking/slot4"
};

const char* topicCount     = "parking/count";
const char* topicAvailable = "parking/available";
const char* topicStatus    = "parking/status";

/* ---------- WIFI ---------- */
void setupWiFi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

/* ---------- MQTT ---------- */
void connectMQTT() {
  while (!client.connected()) {
    client.connect("ESP32_Parking_Final");
  }
}

/* ---------- OLED UPDATE ---------- */
void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("SMART PARKING");

  display.setCursor(0, 16);
  display.print("Total: ");
  display.println(MAX_SLOTS);

  display.setCursor(0, 26);
  display.print("Occupied: ");
  display.println(count);

  display.setCursor(0, 36);
  display.print("Available: ");
  display.println(MAX_SLOTS - count);

  display.setCursor(0, 50);
  if (count == 0)
    display.println("STATUS: EMPTY");
  else if (count == MAX_SLOTS)
    display.println("STATUS: FULL");
  else
    display.println("STATUS: AVAILABLE");

  display.display();
}

/* ---------- MQTT PUBLISH ---------- */
void publishData(int slots[]) {
  for (int i = 0; i < 4; i++) {
    client.publish(slotTopics[i], slots[i] == LOW ? "1" : "0");
  }

  client.publish(topicCount, String(count).c_str());
  client.publish(topicAvailable, String(MAX_SLOTS - count).c_str());

  if (count == 0)
    client.publish(topicStatus, "EMPTY");
  else if (count == MAX_SLOTS)
    client.publish(topicStatus, "FULL");
  else
    client.publish(topicStatus, "AVAILABLE");
}

void setup() {
  Serial.begin(115200);

  /* ---- USE INPUT_PULLUP (IMPORTANT FIX) ---- */
  pinMode(SLOT1_PIN, INPUT_PULLUP);
  pinMode(SLOT2_PIN, INPUT_PULLUP);
  pinMode(SLOT3_PIN, INPUT_PULLUP);
  pinMode(SLOT4_PIN, INPUT_PULLUP);

  pinMode(IN_SENSOR,  INPUT_PULLUP);
  pinMode(OUT_SENSOR, INPUT_PULLUP);

  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  setupWiFi();
  client.setServer(mqtt_server, 1883);
  connectMQTT();

  updateOLED();
}

void loop() {
  if (!client.connected()) connectMQTT();
  client.loop();

  /* ---- SLOT STATUS ---- */
  int slots[4];
  slots[0] = digitalRead(SLOT1_PIN);
  slots[1] = digitalRead(SLOT2_PIN);
  slots[2] = digitalRead(SLOT3_PIN);
  slots[3] = digitalRead(SLOT4_PIN);

  /* ---- IN / OUT COUNTING ---- */
  int inState  = digitalRead(IN_SENSOR);
  int outState = digitalRead(OUT_SENSOR);

  if (lastInState == HIGH && inState == LOW && count < MAX_SLOTS) {
    count++;
    updateOLED();
  }

  if (lastOutState == HIGH && outState == LOW && count > 0) {
    count--;
    updateOLED();
  }

  lastInState  = inState;
  lastOutState = outState;

  publishData(slots);

  delay(200);  // debounce + stability
}

#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Pin Setup ---
#define DHTPIN 7
#define DHTTYPE DHT11
#define RELAY_PIN 8     // Relay connected to pin 8
#define BUZZER_PIN 9    // Active buzzer connected to pin 9

// --- OLED Setup ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_I2C_ADDRESS 0x3C  // or 0x3D (check with I2C scanner)
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Sensor ---
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);

  // Initialize relay pin
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Fan OFF initially

  // Initialize buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Buzzer OFF initially

  // Initialize DHT sensor
  dht.begin();

  // Initialize OLED display
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // Stop if OLED initialization fails
  }

  oled.display();
  delay(1000);     
  oled.clearDisplay();
}

void loop() {
  // Read temperature and humidity
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // Check if readings are valid
  if (isnan(temperature) || isnan(humidity)) {
    oled.clearDisplay();
    oled.setCursor(0, 0);
    oled.print("DHT Read Failed");
    oled.display();
    delay(1000);
    return;
  }

  // --- Fan Control Logic ---
  if (temperature >= 32.0) {
    digitalWrite(RELAY_PIN, HIGH);  // Fan ON
  } else {
    digitalWrite(RELAY_PIN, LOW);   // Fan OFF
  }

  // --- Buzzer Alert Logic (intermittent beep) ---
  if (temperature >= 35.0) {
    digitalWrite(BUZZER_PIN, HIGH); // Buzzer ON
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);  // Buzzer OFF
    delay(200);
  } else {
    digitalWrite(BUZZER_PIN, LOW);  // Buzzer OFF
  }

  // --- OLED Display ---
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print("Temp: ");
  oled.print(temperature);
  oled.println(" C");

  oled.setCursor(0, 10);
  oled.print("Hum: ");
  oled.print(humidity);
  oled.println(" %");

  oled.setCursor(0, 20);
  oled.print("Fan: ");
  oled.println((temperature >= 32.0) ? "ON" : "OFF");

  oled.setCursor(0, 30);
  oled.print("Buzzer: ");
  oled.println((temperature >= 35.0) ? "ON" : "OFF");

  oled.display();

  delay(200);  // Reduce delay so buzzer beeps smoothly
}

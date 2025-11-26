#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoBLE.h>

// --- Pin Setup ---
#define DHTPIN 7
#define DHTTYPE DHT11
#define RELAY_PIN 8     // Relay connected to pin 8
#define BUZZER_PIN 9    // Active buzzer connected to pin 9

// --- OLED Setup ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_I2C_ADDRESS 0x3C
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Sensor ---
DHT dht(DHTPIN, DHTTYPE);

// --- BLE Service & Characteristics ---
BLEService fanService("180A");                // Custom Service
BLEFloatCharacteristic tempChar("2A6E", BLERead | BLENotify);  // Temperature
BLEFloatCharacteristic humChar("2A6F", BLERead | BLENotify);   // Humidity
BLEByteCharacteristic fanChar("2A57", BLERead | BLEWrite);     // Fan Control

bool manualFanControl = false;  // Manual override flag

void setup() {
  Serial.begin(115200);

  // Pin setup
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize DHT
  dht.begin();

  // Initialize OLED
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  oled.display();
  delay(1000);
  oled.clearDisplay();

  // Initialize BLE
  if (!BLE.begin()) {
    Serial.println("Starting BLE failed!");
    while (1);
  }
  BLE.setLocalName("ArduinoFan");
  BLE.setAdvertisedService(fanService);

  fanService.addCharacteristic(tempChar);
  fanService.addCharacteristic(humChar);
  fanService.addCharacteristic(fanChar);
  BLE.addService(fanService);

  fanChar.writeValue((byte)0);  // Default OFF

  BLE.advertise();
  Serial.println("BLE device active, waiting for connections...");
}

void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    while (central.connected()) {
      readAndControl();
    }
  } else {
    readAndControl();  // Keep running even if BLE not connected
  }
}

void readAndControl() {
  // Read sensor values
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    oled.clearDisplay();
    oled.setCursor(0, 0);
    oled.print("DHT Error");
    oled.display();
    delay(500);
    return;
  }

  // Send BLE updates
  tempChar.writeValue(temperature);
  humChar.writeValue(humidity);

  // Fan control: manual override if fanChar is written
  if (fanChar.written()) {
    manualFanControl = true;  // Enable manual mode
    byte fanState;
    fanChar.readValue(fanState);
    digitalWrite(RELAY_PIN, fanState ? HIGH : LOW);
  }

  if (!manualFanControl) {
    // Auto fan control
    if (temperature >= 32.0) {
      digitalWrite(RELAY_PIN, HIGH); // Fan ON
    } else {
      digitalWrite(RELAY_PIN, LOW);  // Fan OFF
    }
  }

  // Buzzer intermittent alert if >=35°C
  if (temperature >= 35.0) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }

  // Display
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
  oled.println(digitalRead(RELAY_PIN) ? "ON" : "OFF");

  oled.setCursor(0, 30);
  oled.print("Buzzer: ");
  oled.println((temperature >= 35.0) ? "ON" : "OFF");

  oled.display();
}

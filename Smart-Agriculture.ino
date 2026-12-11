 #define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Agriculture System"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

#define SOIL_PIN 34
#define LDR_PIN 35
#define DHT_PIN 4
#define DHT_TYPE DHT11
#define RELAY_PIN 26

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT_TYPE);
BlynkTimer timer;

const int SOIL_DRY_RAW = 4095;
const int SOIL_WET_RAW = 1200;

const int DRY_LIMIT = 35;
const int WET_LIMIT = 65;

int soilRaw = 0;
int soilPercent = 0;
int lightRaw = 0;

float temperature = 0;
float humidity = 0;

bool dhtOK = false;
bool pumpStatus = false;

String soilCondition = "DRY";

unsigned long lastLCDChange = 0;
unsigned long lastLCDRefresh = 0;

int lcdPage = 0;

int readSoil() {
  long total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(SOIL_PIN);
    delay(5);
  }

  return total / 10;
}

void readSensors() {

  soilRaw = readSoil();

  if (soilRaw == 0) {
    soilPercent = 0;
  } else {
    soilPercent = map(soilRaw, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100);
    soilPercent = constrain(soilPercent, 0, 100);
  }

  lightRaw = analogRead(LDR_PIN);

  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  dhtOK = !isnan(temperature) && !isnan(humidity);

  if (soilPercent < DRY_LIMIT) {

    soilCondition = "DRY";
    pumpStatus = true;

    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, LOW);

  } else if (soilPercent <= WET_LIMIT) {

    soilCondition = "MODERATE";
    pumpStatus = false;

    pinMode(RELAY_PIN, INPUT);

  } else {

    soilCondition = "WET";
    pumpStatus = false;

    pinMode(RELAY_PIN, INPUT);
  }

  Serial.println("----------------------");

  Serial.print("Soil Raw: ");
  Serial.println(soilRaw);

  Serial.print("Soil Moisture: ");
  Serial.print(soilPercent);
  Serial.print("% (");
  Serial.print(soilCondition);
  Serial.println(")");

  Serial.print("Pump Status: ");
  Serial.println(pumpStatus ? "ON" : "OFF");

  if (dhtOK) {
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    Serial.println("DHT11 Reading Error");
  }

  Serial.print("Light: ");
  Serial.println(lightRaw);

  if (Blynk.connected()) {

    Blynk.virtualWrite(V0, soilPercent);

    if (dhtOK) {
      Blynk.virtualWrite(V1, temperature);
      Blynk.virtualWrite(V2, humidity);
    }

    Blynk.virtualWrite(V3, lightRaw);
    Blynk.virtualWrite(V5, pumpStatus ? 1 : 0);
  }
}

void updateLCD() {

  if (millis() - lastLCDChange >= 4000) {
    lastLCDChange = millis();
    lcdPage++;

    if (lcdPage > 3) {
      lcdPage = 0;
    }
  }

  if (millis() - lastLCDRefresh >= 500) {

    lastLCDRefresh = millis();
    lcd.clear();

    if (lcdPage == 0) {

      lcd.setCursor(0, 0);
      lcd.print("Moist:");
      lcd.print(soilPercent);
      lcd.print("% R:");
      lcd.print(soilRaw);

      lcd.setCursor(0, 1);
      lcd.print("Soil: ");
      lcd.print(soilCondition);

    } else if (lcdPage == 1) {

      lcd.setCursor(0, 0);
      lcd.print("Temperature:");

      lcd.setCursor(0, 1);

      if (dhtOK) {
        lcd.print(temperature, 1);
        lcd.print((char)223);
        lcd.print("C");
      } else {
        lcd.print("DHT11 Error");
      }

    } else if (lcdPage == 2) {

      lcd.setCursor(0, 0);
      lcd.print("Humidity:");

      lcd.setCursor(0, 1);

      if (dhtOK) {
        lcd.print(humidity, 1);
        lcd.print("%");
      } else {
        lcd.print("DHT11 Error");
      }

    } else {

      lcd.setCursor(0, 0);
      lcd.print("Pump: ");
      lcd.print(pumpStatus ? "ON" : "OFF");

      lcd.setCursor(0, 1);
      lcd.print("Light:");
      lcd.print(lightRaw);
    }
  }
}

void setup() {

  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(SOIL_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  pinMode(RELAY_PIN, INPUT);

  dht.begin();
  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Smart Agriculture");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);

  Blynk.config(BLYNK_AUTH_TOKEN);

  Serial.println("Connecting to WiFi...");

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 15000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi Connected!");
    Serial.println(WiFi.localIP());
    Blynk.connect(10000);
  } else {
    Serial.println("WiFi Connection Failed.");
  }

  timer.setInterval(2000L, readSensors);

  readSensors();
}

void loop() {

  if (Blynk.connected()) {
    Blynk.run();
  }

  timer.run();
  updateLCD();
}

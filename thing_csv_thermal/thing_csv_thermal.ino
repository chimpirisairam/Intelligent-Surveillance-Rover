/*
===========================================================
ESP32 + AMG8833 + BME688 + ST7735 TFT
SMART HUMAN + AIR QUALITY DETECTION SYSTEM
===========================================================

FINAL UPDATED LOGIC
-----------------------------------------------------------
- Human detection using AMG8833
- Improved blob detection
- Reduced false alarms
- Adaptive thresholding
- Hot object filtering
- Possible CO / smoke indication
- TFT monitoring
- WiFi JSON API

===========================================================
WEB ROUTES
-----------------------------------------------------------

/           -> Server status
/data       -> Thermal pixels
/bme        -> BME688 data
/all        -> Full system JSON

===========================================================
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <WebServer.h>

#include <Wire.h>
#include <SPI.h>

#include <TFT_eSPI.h>

#include <Adafruit_AMG88xx.h>

#include <Adafruit_Sensor.h>

#include <Adafruit_BME680.h>

// ======================================================
// WIFI
// ======================================================

const char* ssid = "DANy";
const char* password = "12345678";

// ======================================================
// THINGSPEAK
// ======================================================

const char* thingSpeakServer =
  "http://api.thingspeak.com/update";

String writeAPIKey =
  "TRVO8ZD31ZISRQDV";

unsigned long lastThingSpeakUpdate = 0;

const unsigned long thingSpeakInterval = 15000;


// ======================================================
// WEB SERVER
// ======================================================

WebServer server(80);

// ======================================================
// TFT
// ======================================================

TFT_eSPI tft = TFT_eSPI();

// ======================================================
// SENSORS
// ======================================================

Adafruit_AMG88xx amg;

Adafruit_BME680 bme;

// ======================================================
// ARRAYS
// ======================================================

float pixels[64];

float interpolated[32][32];

// ======================================================
// DETECTION VARIABLES
// ======================================================

bool humanDetected = false;

bool strongHuman = false;

bool hotObject = false;

bool adaptiveHotMode = false;

bool possibleCO = false;

int blobSize = 0;

float maxTemp = 0;

float roomTemp = 0;

float thresholdTemp = 0;

String humanStatus = "NO HUMAN";

String airQualityStatus = "NORMAL";

// ======================================================
// ROOT PAGE
// ======================================================

void handleRoot() {

  String page = "";

  page += "ESP32 SMART DETECTOR\n";
  page += "Routes:\n";
  page += "/data -> Thermal Pixels\n";
  page += "/bme -> BME688 Data\n";
  page += "/all -> Full System JSON\n";

  server.send(
    200,
    "text/plain",
    page
  );
}

// ======================================================
// SEND THERMAL PIXELS
// ======================================================

void handleData() {

  amg.readPixels(pixels);

  String json = "[";

  for(int i = 0; i < 64; i++) {

    json += String(pixels[i], 1);

    if(i < 63) {

      json += ",";
    }
  }

  json += "]";

  server.sendHeader(
    "Access-Control-Allow-Origin",
    "*"
  );

  server.send(
    200,
    "application/json",
    json
  );
}

// ======================================================
// SEND BME DATA
// ======================================================

void handleBME() {

  if (!bme.performReading()) {

    server.send(
      500,
      "text/plain",
      "BME688 ERROR"
    );

    return;
  }

  String json = "{";

  json += "\"temperature\":";
  json += String(bme.temperature, 1);
  json += ",";

  json += "\"humidity\":";
  json += String(bme.humidity, 1);
  json += ",";

  json += "\"pressure\":";
  json += String(bme.pressure / 100.0, 1);
  json += ",";

  json += "\"gas\":";
  json += String(bme.gas_resistance / 1000.0, 1);

  json += "}";

  server.sendHeader(
    "Access-Control-Allow-Origin",
    "*"
  );

  server.send(
    200,
    "application/json",
    json
  );
}

// ======================================================
// SEND COMPLETE DATA
// ======================================================

void handleAll() {

  String json = "{";

  // PIXELS

  json += "\"pixels\":[";

  for(int i = 0; i < 64; i++) {

    json += String(pixels[i], 1);

    if(i < 63) {

      json += ",";
    }
  }

  json += "],";

  // SENSOR DATA

  json += "\"temperature\":";
  json += String(bme.temperature, 1);
  json += ",";

  json += "\"humidity\":";
  json += String(bme.humidity, 1);
  json += ",";

  json += "\"pressure\":";
  json += String(bme.pressure / 100.0, 1);
  json += ",";

  json += "\"gas\":";
  json += String(bme.gas_resistance / 1000.0, 1);
  json += ",";

  // DETECTION DATA

  json += "\"blob\":";
  json += String(blobSize);
  json += ",";

  json += "\"maxTemp\":";
  json += String(maxTemp, 1);
  json += ",";

  json += "\"human\":\"";
  json += humanStatus;
  json += "\",";

  json += "\"air\":\"";
  json += airQualityStatus;
  json += "\"";

  json += "}";

  server.sendHeader(
    "Access-Control-Allow-Origin",
    "*"
  );

  server.send(
    200,
    "application/json",
    json
  );
}

// ======================================================
// INTERPOLATION
// ======================================================

void interpolateImage() {

  for (int y = 0; y < 32; y++) {

    for (int x = 0; x < 32; x++) {

      float gx =
        ((float)x / 31.0) * 7.0;

      float gy =
        ((float)y / 31.0) * 7.0;

      int gxi = (int)gx;

      int gyi = (int)gy;

      float tx = gx - gxi;

      float ty = gy - gyi;

      if (gxi >= 7) gxi = 6;

      if (gyi >= 7) gyi = 6;

      float c00 =
        pixels[gyi * 8 + gxi];

      float c10 =
        pixels[gyi * 8 + (gxi + 1)];

      float c01 =
        pixels[(gyi + 1) * 8 + gxi];

      float c11 =
        pixels[(gyi + 1) * 8 + (gxi + 1)];

      float value =

        c00 * (1 - tx) * (1 - ty) +

        c10 * tx * (1 - ty) +

        c01 * (1 - tx) * ty +

        c11 * tx * ty;

      interpolated[y][x] = value;
    }
  }
}

// ======================================================
// ANALYZE THERMAL DATA
// ======================================================

void analyzeThermalData() {

  humanDetected = false;

  strongHuman = false;

  hotObject = false;

  possibleCO = false;

  blobSize = 0;

  maxTemp = -100;

  roomTemp = bme.temperature;

  // ==================================================
  // ADAPTIVE THRESHOLD
  // ==================================================

  if(roomTemp > 35) {

    adaptiveHotMode = true;

    thresholdTemp = roomTemp + 2;
  }

  else {

    adaptiveHotMode = false;

    thresholdTemp = roomTemp + 3;
  }

  // ==================================================
  // THERMAL SCAN
  // ==================================================

  for (int y = 0; y < 32; y++) {

    for (int x = 0; x < 32; x++) {

      float temp = interpolated[y][x];

      // MAX TEMP

      if(temp > maxTemp) {

        maxTemp = temp;
      }

      // HUMAN HOT PIXELS

      if(temp > roomTemp + 1) {

        blobSize++;
      }
    }
  }

  // ==================================================
  // HOT OBJECT DETECTION
  // ==================================================

  if(maxTemp > 45 &&
     blobSize < 80) {

    hotObject = true;

    humanDetected = false;

    strongHuman = false;

    humanStatus = "HOT OBJECT";
  }

  // ==================================================
  // STRONG HUMAN
  // ==================================================

  else if(blobSize >= 80) {

    hotObject = false;

    humanDetected = true;

    strongHuman = true;

    humanStatus = "STRONG HUMAN";
  }

  // ==================================================
  // LIKELY HUMAN
  // ==================================================

  else if(blobSize >= 25) {

    hotObject = false;

    humanDetected = true;

    strongHuman = false;

    humanStatus = "LIKELY HUMAN";
  }

  // ==================================================
  // NO HUMAN
  // ==================================================

  else {

    hotObject = false;

    humanDetected = false;

    strongHuman = false;

    humanStatus = "NO HUMAN";
  }

  // ==================================================
  // AIR QUALITY
  // ==================================================

  float gasK =
    bme.gas_resistance / 1000.0;

  if(gasK < 8) {

    possibleCO = true;

    airQualityStatus =
      "HEAVY SMOKE";
  }

  else if(gasK < 18) {

    possibleCO = true;

    airQualityStatus =
      "POSSIBLE CO";
  }

  else if(gasK < 35) {

    airQualityStatus =
      "BAD AIR";
  }

  else {

    airQualityStatus =
      "NORMAL";
  }

  // ==================================================
  // SERIAL DEBUG
  // ==================================================

  Serial.println("================================");

  Serial.print("Room Temp: ");
  Serial.println(roomTemp);

  Serial.print("Threshold: ");
  Serial.println(thresholdTemp);

  Serial.print("Blob Size: ");
  Serial.println(blobSize);

  Serial.print("Max Temp: ");
  Serial.println(maxTemp);

  Serial.print("Human Status: ");
  Serial.println(humanStatus);

  Serial.print("Gas(K): ");
  Serial.println(gasK);

  Serial.print("Air Quality: ");
  Serial.println(airQualityStatus);

  Serial.println("================================");
}

// ======================================================
// PROCESS DETECTION
// ======================================================

void processThermalDetection() {

  amg.readPixels(pixels);

  interpolateImage();

  analyzeThermalData();
}

// ======================================================
// TFT DISPLAY
// ======================================================

void drawDisplay() {

  if (!bme.performReading()) {

    return;
  }

  tft.fillScreen(TFT_BLACK);

  tft.setTextSize(1);

  // TITLE

  tft.setTextColor(
    TFT_CYAN,
    TFT_BLACK
  );

  tft.setCursor(5, 5);

  tft.print("SMART DETECTOR");

  tft.drawFastHLine(
    0,
    18,
    128,
    TFT_WHITE
  );

  // TEMP

  tft.setTextColor(
    TFT_WHITE,
    TFT_BLACK
  );

  tft.setCursor(2, 30);

  tft.print("TEMP:");
  tft.print(bme.temperature, 1);
  tft.print("C");

  // HUMIDITY

  tft.setCursor(2, 48);

  tft.print("HUM :");
  tft.print(bme.humidity, 1);
  tft.print("%");

  // PRESSURE

  tft.setCursor(2, 66);

  tft.print("PRS :");
  tft.print(bme.pressure / 100.0, 0);

  // GAS

  tft.setCursor(2, 84);

  tft.print("GAS :");
  tft.print(
    bme.gas_resistance / 1000.0,
    1
  );

  // BLOB

  tft.setCursor(2, 102);

  tft.print("BLOB:");
  tft.print(blobSize);

  // HUMAN STATUS

  tft.setCursor(2, 120);

  if(hotObject) {

    tft.setTextColor(
      TFT_RED,
      TFT_BLACK
    );
  }

  else if(strongHuman) {

    tft.setTextColor(
      TFT_GREEN,
      TFT_BLACK
    );
  }

  else if(humanDetected) {

    tft.setTextColor(
      TFT_YELLOW,
      TFT_BLACK
    );
  }

  else {

    tft.setTextColor(
      TFT_CYAN,
      TFT_BLACK
    );
  }

  tft.print(humanStatus);

  // AIR QUALITY

  tft.setCursor(2, 138);

  if(possibleCO) {

    tft.setTextColor(
      TFT_RED,
      TFT_BLACK
    );
  }

  else {

    tft.setTextColor(
      TFT_YELLOW,
      TFT_BLACK
    );
  }

  tft.print(airQualityStatus);

  // MODE

  tft.setCursor(2, 156);

  tft.setTextColor(
    TFT_MAGENTA,
    TFT_BLACK
  );

  if(adaptiveHotMode) {

    tft.print("HOT ENV");
  }

  else {

    tft.print("NORMAL");
  }
}

// ======================================================
// BOOT SCREEN
// ======================================================

void showBootScreen() {

  tft.fillScreen(TFT_BLACK);

  tft.setTextColor(TFT_CYAN);

  tft.setTextSize(2);

  tft.drawString(
    "SMART",
    18,
    35
  );

  tft.setTextColor(TFT_YELLOW);

  tft.drawString(
    "DETECTOR",
    5,
    65
  );

  tft.setTextSize(1);

  tft.setTextColor(TFT_GREEN);

  tft.drawString(
    "HUMAN + AIR",
    18,
    105
  );
}


// ======================================================
// THINGSPEAK UPLOAD
// ======================================================

void uploadToThingSpeak() {

  if(WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;

  String url =
    String(thingSpeakServer) +
    "?api_key=" + writeAPIKey +
    "&field1=" + String(bme.temperature,1) +
    "&field2=" + String(bme.humidity,1) +
    "&field3=" + String(bme.pressure/100.0,1) +
    "&field4=" + String(bme.gas_resistance/1000.0,1) +
    "&field5=" + String(blobSize) +
    "&field6=" + String(maxTemp,1) +
    "&field7=" + String(humanDetected ? 1 : 0) +
    "&field8=" + String(hotObject ? 1 : 0);

  http.begin(url);

  int httpCode = http.GET();

  Serial.print("ThingSpeak HTTP: ");
  Serial.println(httpCode);

  http.end();
}

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("BOOTING...");

  // I2C

  Wire.begin(21, 22);

  // TFT

  tft.init();

  tft.setRotation(0);

  showBootScreen();

  // AMG8833

  if(!amg.begin()) {

    Serial.println("AMG FAIL");

    while(1);
  }

  Serial.println("AMG8833 OK");

  // BME688

  if(!bme.begin()) {

    Serial.println("BME FAIL");

    while(1);
  }

  Serial.println("BME688 OK");

  // BME SETTINGS

  bme.setTemperatureOversampling(
    BME680_OS_8X
  );

  bme.setHumidityOversampling(
    BME680_OS_2X
  );

  bme.setPressureOversampling(
    BME680_OS_4X
  );

  bme.setGasHeater(
    320,
    150
  );

  // WIFI

  WiFi.begin(
    ssid,
    password
  );

  Serial.print("Connecting");

  while(WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi Connected");

  Serial.print("IP Address: ");

  Serial.println(WiFi.localIP());

  // WEB ROUTES

  server.on("/", handleRoot);

  server.on("/data", handleData);

  server.on("/bme", handleBME);

  server.on("/all", handleAll);

  // START SERVER

  server.begin();

  Serial.println("HTTP SERVER STARTED");

  tft.fillScreen(TFT_BLACK);

  Serial.println("SYSTEM READY");
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  server.handleClient();

  processThermalDetection();

  drawDisplay();

  if(millis() - lastThingSpeakUpdate >
     thingSpeakInterval) {

    lastThingSpeakUpdate = millis();

    uploadToThingSpeak();
  }

  delay(100);
}
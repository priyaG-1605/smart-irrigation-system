
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// =====================================================
// PIN CONFIGURATION
// =====================================================

#define SOIL_PIN 33
#define RELAY_PIN 26

// =====================================================
// WIFI CONFIGURATION
// =====================================================

const char* ssid = "XXXXXXXXXXXX";
const char* password = "XXXXXXXX";

// =====================================================
// SOIL SENSOR CALIBRATION
// =====================================================

const int SOIL_DRY = 4095;
const int SOIL_WET = 1500;

// =====================================================
// SOIL HYSTERESIS THRESHOLDS
// =====================================================

const int DRY_THRESHOLD = 30;
const int WET_THRESHOLD = 60;

// =====================================================
// RELAY LOGIC
// =====================================================
// Active LOW relay
// LOW  = ON
// HIGH = OFF

#define RELAY_ON  LOW
#define RELAY_OFF HIGH

// =====================================================
// THINGSPEAK CONFIGURATION
// =====================================================

const char* writeAPIKey = "XXXXXXXXXX";

const unsigned long THINGSPEAK_INTERVAL = 20000;

// =====================================================
// PUMP SAFETY SETTINGS
// =====================================================

unsigned long pumpStartTime = 0;
bool safetyCooldownActive = false;
unsigned long safetyCooldownStart = 0;

const unsigned long MAX_PUMP_RUNTIME =
    5UL * 60UL * 1000UL;

const unsigned long PUMP_COOLDOWN =
    10UL * 60UL * 1000UL;

// =====================================================
// SYSTEM VARIABLES
// =====================================================

bool pumpState = false;

unsigned long lastThingSpeakUpdate = 0;

// =====================================================
// CONNECT TO WI-FI
// =====================================================

void connectWiFi()
{
  Serial.println();
  Serial.println("========================================");
  Serial.println("CONNECTING TO WI-FI");
  Serial.println("========================================");

  WiFi.begin(ssid, password);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 30)
  {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("Wi-Fi Connected!");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  }
  else
  {
    Serial.println("Wi-Fi Connection Failed!");
  }
}

// =====================================================
// READ RAW SOIL SENSOR
// =====================================================

int readSoilRaw()
{
  return analogRead(SOIL_PIN);
}

// =====================================================
// CONVERT RAW ADC TO SOIL MOISTURE %
// =====================================================

int convertSoilToPercentage(int soilRaw)
{
  int moisture = map(
    soilRaw,
    SOIL_DRY,
    SOIL_WET,
    0,
    100
  );

  moisture = constrain(moisture, 0, 100);

  return moisture;
}

// =====================================================
// TURN PUMP ON
// =====================================================

void pumpON()
{
  if (!pumpState)
  {
    digitalWrite(RELAY_PIN, RELAY_ON);

    pumpState = true;
    pumpStartTime = millis();

    Serial.println("PUMP STATUS : ON");
  }
}

// =====================================================
// TURN PUMP OFF
// =====================================================

void pumpOFF()
{
  digitalWrite(RELAY_PIN, RELAY_OFF);

  if (pumpState)
  {
    Serial.println("PUMP STATUS : OFF");
  }

  pumpState = false;
}

// =====================================================
// IRRIGATION DECISION
// =====================================================

void controlIrrigation(int soilMoisture)
{
  Serial.println();
  Serial.println("========================================");
  Serial.println("IRRIGATION DECISION");
  Serial.println("========================================");

  // MAXIMUM CONTINUOUS PUMP RUNTIME

  if (pumpState &&
      millis() - pumpStartTime >= MAX_PUMP_RUNTIME)
  {
    Serial.println("SAFETY: Maximum pump runtime reached.");

    pumpOFF();

    safetyCooldownActive = true;
    safetyCooldownStart = millis();
  }

  // CHECK SAFETY COOLDOWN

  if (safetyCooldownActive &&
      millis() - safetyCooldownStart >= PUMP_COOLDOWN)
  {
    safetyCooldownActive = false;

    Serial.println("Pump safety cooldown completed.");
  }

  // SOIL IS WET: PUMP OFF

  if (soilMoisture >= WET_THRESHOLD)
  {
    Serial.println("SOIL CONDITION : WET");
    Serial.println("No irrigation required.");

    pumpOFF();
  }

  // SOIL IS DRY: IRRIGATION REQUIRED

  else if (soilMoisture < DRY_THRESHOLD)
  {
    Serial.println("SOIL CONDITION : DRY");

    if (safetyCooldownActive)
    {
      Serial.println(
        "Pump safety cooldown active; pump remains OFF."
      );

      pumpOFF();
    }
    else
    {
      Serial.println("Irrigation required.");
      pumpON();
    }
  }

  // MEDIUM SOIL MOISTURE: HYSTERESIS

  else
  {
    Serial.println("SOIL CONDITION : MEDIUM");
    Serial.println("HYSTERESIS REGION : 30% - 59%");

    if (safetyCooldownActive)
    {
      Serial.println(
        "Safety cooldown active; pump remains OFF."
      );

      pumpOFF();
    }
    else if (pumpState)
    {
      Serial.println("Maintaining previous state: pump ON.");
    }
    else
    {
      Serial.println("Maintaining previous state: pump OFF.");
    }
  }

  Serial.println("========================================");
}

// =====================================================
// SEND DATA TO THINGSPEAK
// =====================================================

void sendToThingSpeak(
    int soilMoisture,
    int soilRaw)
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println();
    Serial.println("Wi-Fi disconnected.");
    Serial.println("ThingSpeak update skipped.");

    return;
  }

  Serial.println();
  Serial.println("========================================");
  Serial.println("SENDING DATA TO THINGSPEAK");
  Serial.println("========================================");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url =
      "https://api.thingspeak.com/update?";

  url += "api_key=";
  url += writeAPIKey;

  // FIELD 1 = SOIL MOISTURE %

  url += "&field1=";
  url += String(soilMoisture);

  // FIELD 2 = RAW SOIL ADC

  url += "&field2=";
  url += String(soilRaw);

  // FIELD 7 = PUMP STATUS
  // 0 = OFF
  // 1 = ON

  url += "&field7=";
  url += String(pumpState ? 1 : 0);

  Serial.println("Sending data...");

  if (http.begin(client, url))
  {
    int httpCode = http.GET();

    Serial.print("ThingSpeak HTTP Code: ");
    Serial.println(httpCode);

    if (httpCode == HTTP_CODE_OK)
    {
      String response = http.getString();

      Serial.print("ThingSpeak Entry ID: ");
      Serial.println(response);

      if (response != "0")
      {
        Serial.println("ThingSpeak Update SUCCESS!");
      }
      else
      {
        Serial.println("ThingSpeak Update FAILED!");
      }
    }
    else
    {
      Serial.println("ThingSpeak HTTP request failed.");
    }

    http.end();
  }
  else
  {
    Serial.println("Could not connect to ThingSpeak.");
  }

  Serial.println("========================================");
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("========================================");
  Serial.println("SMART SOIL IRRIGATION SYSTEM");
  Serial.println("WEATHER API DISABLED");
  Serial.println("========================================");

  // PIN INITIALIZATION

  pinMode(SOIL_PIN, INPUT);

  // Set OFF output level before enabling output mode.

  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);

  pumpState = false;

  // CONNECT TO WI-FI

  connectWiFi();

  Serial.println();
  Serial.println("SYSTEM READY!");
  Serial.println("========================================");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
  // CHECK WI-FI

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println();
    Serial.println("Wi-Fi disconnected.");

    connectWiFi();
  }

  // READ SOIL SENSOR

  int soilRaw = readSoilRaw();

  int soilMoisture =
      convertSoilToPercentage(soilRaw);

  // PRINT SENSOR DATA

  Serial.println();
  Serial.println("========================================");
  Serial.println("SENSOR DATA");
  Serial.println("========================================");

  Serial.print("Soil Raw ADC    : ");
  Serial.println(soilRaw);

  Serial.print("Soil Moisture   : ");
  Serial.print(soilMoisture);
  Serial.println(" %");

  // IRRIGATION DECISION

  controlIrrigation(soilMoisture);

  // DISPLAY CURRENT PUMP STATUS

  Serial.print("Pump Status     : ");
  Serial.println(pumpState ? "ON" : "OFF");

  // SEND DATA TO THINGSPEAK EVERY 20 SECONDS

  if (millis() - lastThingSpeakUpdate >=
      THINGSPEAK_INTERVAL)
  {
    sendToThingSpeak(
      soilMoisture,
      soilRaw
    );

    lastThingSpeakUpdate = millis();
  }

  // WAIT 3 SECONDS

  delay(3000);
}

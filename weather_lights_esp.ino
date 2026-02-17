#define RED_PIN   14
#define GREEN_PIN 12
#define BLUE_PIN  13

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <time.h>
#define TZ_INFO "EST5EDT,M3.2.0,M11.1.0"

StaticJsonDocument<6000> doc;

const char* ssid = "Pumpkin's House";
const char* password = "T!mTheBea4ver";

const char* url =
  "http://api.open-meteo.com/v1/forecast"
  "?latitude=42.367663562056485"
  "&longitude=-71.09187727167387"
  "&hourly=precipitation_probability"
  "&timezone=America%2FNew_York"
  "&forecast_days=2";

int thresh = 30;

// ---------------------- TIMERS ----------------------
unsigned long lastApiTime = 0;                   // <-- timer for 30-min API
const unsigned long apiInterval = 30 * 60 * 1000; // 30 min
unsigned long lastBlink = 0;                     // <-- timer for blinking
bool ledOn = false;                              // <-- current LED state

// ---------------------- WEATHER DATA ----------------------
JsonArray probs;
int currentIndex = 0;
int maxIdx = 0;
int idx0, idx1, idx2, idx3, idx4, idx5, idx6, idx7, idx8, idx9;
int idx10, idx11, idx12, idx13, idx14, idx15, idx16, idx17, idx18;

void initTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  setenv("TZ", TZ_INFO, 1);
  tzset();

  time_t now;
  while ((now = time(nullptr)) < 100000) {
    delay(200);
  }
}

String getCurrentTimeISO() {
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  char buf[20];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:00", &timeinfo);
  return String(buf);
}

time_t parseISO8601(const char* iso) {
  struct tm tm;
  memset(&tm, 0, sizeof(tm));
  strptime(iso, "%Y-%m-%dT%H:%M", &tm);
  tm.tm_isdst = -1;
  return mktime(&tm);
}

void setColor(int r, int g, int b) {
  analogWrite(RED_PIN, r);
  analogWrite(GREEN_PIN, g);
  analogWrite(BLUE_PIN, b);
}

void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected, skipping API call");
    return;
  }

  WiFiClient client;
  client.setTimeout(30000);              // <-- ADD (30s socket timeout)

  HTTPClient http;
  http.setTimeout(30000);                // <-- ADD (30s HTTP timeout)
  http.setReuse(false);                  // <-- ADD (avoid stale sockets)

  Serial.println("\nRequesting weather data...");
  http.begin(client, url);

  yield();                               // <-- ADD (feed watchdog)

  int httpCode = http.GET();             // <-- THIS was hanging

  yield();                               // <-- ADD

  Serial.print("HTTP code: ");           // <-- ADD
  Serial.println(httpCode);

  if (httpCode <= 0) {                   // <-- ADD
    Serial.print("HTTP failed: ");
    Serial.println(http.errorToString(httpCode));
    http.end();
    return;
  }

  if (httpCode != 200) {
    Serial.printf("HTTP error: %d\n", httpCode);
    http.end();
    return;
  }

  String payload = http.getString();
  http.end();

  DeserializationError error = deserializeJson(doc, payload);
  if (error) {
    Serial.print("JSON parse failed: ");
    Serial.println(error.c_str());
    return;
  }

  JsonArray times = doc["hourly"]["time"];
  probs = doc["hourly"]["precipitation_probability"];

  if (times.size() == 0 || probs.size() == 0) {
    Serial.println("Invalid JSON data");
    return;
  }

  time_t firstTime = parseISO8601(times[0]);
  time_t now = time(nullptr);

  currentIndex = (now - firstTime) / 3600;
  maxIdx = probs.size() - 1;
  currentIndex = constrain(currentIndex, 0, maxIdx);

  idx0 = min(currentIndex,  maxIdx);
  idx1 = min(currentIndex + 1,  maxIdx);
  idx2 = min(currentIndex + 2,  maxIdx);
  idx3 = min(currentIndex + 3,  maxIdx);
  idx4 = min(currentIndex + 4,  maxIdx);
  idx5 = min(currentIndex + 5,  maxIdx);
  idx6 = min(currentIndex + 6,  maxIdx);
  idx7 = min(currentIndex + 7,  maxIdx);
  idx8 = min(currentIndex + 8,  maxIdx);
  idx9 = min(currentIndex + 9,  maxIdx);
  idx10 = min(currentIndex + 10, maxIdx);
  idx11 = min(currentIndex + 11, maxIdx);
  idx12 = min(currentIndex + 12, maxIdx);
  idx13 = min(currentIndex + 13, maxIdx);
  idx14 = min(currentIndex + 14, maxIdx);
  idx15 = min(currentIndex + 15, maxIdx);
  idx16 = min(currentIndex + 16, maxIdx);
  idx17 = min(currentIndex + 17, maxIdx);
  idx18 = min(currentIndex + 18, maxIdx);

  Serial.println("Weather data updated"); // <-- ADD
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  Serial.println();
  Serial.println("Connecting to WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  initTime();
  Serial.println("Time synchronized");

  fetchWeather(); // <-- initial fetch
  lastApiTime = millis(); // <-- initialize API timer
}

void loop() {
  unsigned long now = millis();

  // ---------------------- API TIMER ----------------------
  if (now - lastApiTime >= apiInterval) {  // <-- call API every 30 min
    fetchWeather();
    lastApiTime = now;
  }

  // ---------------------- LED LOGIC ----------------------
  bool blinking = false;
  if ((int)probs[currentIndex] > thresh) {
    blinking = true;  // blink blue for current rain
  }

  if (!blinking) {
    if (probs[idx1] > thresh || probs[idx2] > thresh || probs[idx3] > thresh) {
      setColor(0, 0, 255);  // Blue
    } else if (probs[idx4] > thresh || probs[idx5] > thresh || probs[idx6] > thresh) {
      setColor(0, 255, 0);  // Green
    } else if (probs[idx7] > thresh || probs[idx8] > thresh || probs[idx9] > thresh ||
               probs[idx10] > thresh || probs[idx11] > thresh || probs[idx12] > thresh) {
      setColor(255, 40, 0);  // Yellow
    } else if (probs[idx13] > thresh || probs[idx14] > thresh || probs[idx15] > thresh ||
               probs[idx16] > thresh || probs[idx17] > thresh || probs[idx18] > thresh) {
      setColor(255, 0, 0);  // Red
    } else {
      setColor(0, 0, 0);    // Off
    }
  }

  // ---------------------- BLINK CURRENT ----------------------
  if (blinking) {
    if (now - lastBlink >= 1000) {  // <-- 1 sec interval
      ledOn = !ledOn;                // <-- toggle LED state
      lastBlink = now;
      if (ledOn) setColor(0, 0, 255);  // Blue on
      else setColor(0, 0, 0);          // Blue off
    }
  }

  // ---------------------- DEBUG ----------------------
  Serial.println("--------------------------------");
  Serial.print("Current time: ");
  Serial.println(getCurrentTimeISO());
  Serial.printf("Rain now:  %d%%\n",  (int)probs[currentIndex]);
  Serial.println("All probabilities:");
  for (int i = 0; i < 43; i++) {
    Serial.print(i);
    Serial.print(": ");
    Serial.println((int)probs[i]);
  }
  Serial.println("--------------------------------");

  delay(50);  // <-- small delay to prevent crazy loop spinning
}

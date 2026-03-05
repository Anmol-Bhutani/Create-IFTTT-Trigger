#include <WiFiNINA.h>
#include <ArduinoHttpClient.h>
#include <TimeLib.h> // You need to install this library via Arduino IDE

const int LIGHT_SENSOR = A0;
const int THRESHOLD_SUN_SHINING = 2500;
const int THRESHOLD_SUN_HIDING = 500;
const int REQUIRED_THRESHOLD_READING_COUNT = 10;

bool isSunShining = false;
int sunShiningReadingCount = 0;
int sunHidingReadingCount = 0;
double numTotalHoursSpentInSun = 0;

int lastReading;
time_t timeWhenSunBeganToShine;

// IFTTT settings
char serverAddress[] = "maker.ifttt.com";
String apiKey = "your_IFTTT_key";
String sunShiningEvent = "sunlight_detected";
String sunHidingEvent = "sunlight_stopped";
String dailySummaryEvent = "daily_summary";

WiFiClient wifi;
HttpClient client = HttpClient(wifi, serverAddress, 80);

void setup() {
  pinMode(LIGHT_SENSOR, INPUT);

  // Connect to Wi-Fi
  WiFi.begin("MercMir", "130321");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
  }
}

void loop() {
  int lightLevel = analogRead(LIGHT_SENSOR);

  if (!isSunShining && lightLevel >= THRESHOLD_SUN_SHINING) {
    sunShiningReadingCount++;
    if (sunShiningReadingCount == REQUIRED_THRESHOLD_READING_COUNT) {
      isSunShining = true;
      timeWhenSunBeganToShine = now();
      sunShiningReadingCount = 0;
      sendIFTTTRequest(sunShiningEvent);
    }
  } else if (isSunShining && lightLevel <= THRESHOLD_SUN_HIDING) {
    sunHidingReadingCount++;
    if (sunHidingReadingCount == REQUIRED_THRESHOLD_READING_COUNT) {
      isSunShining = false;

      double timeDiffInSeconds = difftime(now(), timeWhenSunBeganToShine);
      double timeDiffInHours = timeDiffInSeconds / 3600;
      numTotalHoursSpentInSun += timeDiffInHours;

      sunHidingReadingCount = 0;
      sendIFTTTRequest(sunHidingEvent);
    }
  }

  lastReading = lightLevel;

  // Check daily summary at a specific hour (e.g., 19:00)
  if (hour() == 19 && minute() == 0) {
    sendIFTTTRequest(dailySummaryEvent, String(round(numTotalHoursSpentInSun)));
    numTotalHoursSpentInSun = 0;
    delay(60000); // Ensure this doesn't trigger multiple times in the same minute
  }

  delay(1000); // Adjust this delay as needed
}

void sendIFTTTRequest(String event, String value = "") {
  String path = "/trigger/" + event + "/with/key/" + apiKey;
  if (value.length() > 0) {
    path += "?value1=" + value;
  }
  
  client.get(path);

  int statusCode = client.responseStatusCode();
  String response = client.responseBody();
}

#include "net.h"
#include "secrets.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

// ---------- Network ----------

void connectWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected: " + WiFi.localIP().toString());
}

// Returns the response body, or "" on failure
String fetchBody(const String &url) {
  WiFiClientSecure client;
  client.setInsecure(); // TEMPORARY: doesn't verify the server
  HTTPClient http;
  http.begin(client, url);
  int status = http.GET();
  String body;
  if (status == 200)
    body = http.getString();
  else
    Serial.printf("HTTP status: %d\n", status);
  http.end();
  return body;
}

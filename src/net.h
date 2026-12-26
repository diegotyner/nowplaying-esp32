#pragma once
#include <Arduino.h>

void connectWifi();
// Returns the response body, or "" on failure
String fetchBody(const String &url);

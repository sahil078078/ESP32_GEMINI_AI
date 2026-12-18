#include "credentials.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
const char *const wifiName = WIFI_SSID;
const char *const wifiPassword = WIFI_PASSWORD;
const char *const geminiKey = GEMINI_API_KEY;

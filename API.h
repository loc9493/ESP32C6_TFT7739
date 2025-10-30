#include "Common.h"
extern WebServer server;


void handleRoute() {
  server.on("/led", HTTP_POST, control_led);
  server.on("/tft", HTTP_POST, control_tft);
  server.on("/list", HTTP_POST, listLittleFS);
  server.on("/image", HTTP_POST, parseImage, handleFileUpload);
  server.begin();
}
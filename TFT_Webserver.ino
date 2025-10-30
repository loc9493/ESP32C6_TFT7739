#include <WiFi.h>
#include <Adafruit_GFX.h>    // Core graphics library
#include <Adafruit_ST7789.h> // Hardware-specific library for ST7789
#include <SPI.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_SPIFlash.h>    // SPI / QSPI flash library
#include "FS.h"
#include <SPIFFS_ImageReader.h>
#include <SPIFFS.h>
#include <HTTPClient.h>
#include "API.h"
#include "Common.h"
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
const uint8_t ledPin = LED_BUILTIN;

#if defined(ARDUINO_FEATHER_ESP32) // Feather Huzzah32
  #define TFT_CS         20
  #define TFT_RST        18
  #define TFT_DC         19

#elif defined(ESP8266)
  #define TFT_CS         4
  #define TFT_RST        16
  #define TFT_DC         5

#else
  // For the breakout board, you can use any 2 or 3 pins.
  // These pins will also work for the 1.8" TFT shield.
  #define TFT_CS        15
  #define TFT_RST        22 // Or set to -1 and connect to Arduino RESET pin
  #define TFT_DC         23
#endif

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
const char* url  = "http://192.168.3.100:8080/api/log";

WebServer server(80);
float p = 3.1415926;
// Setup WIFI
const char* ssid = "Neil_AC";
const char* password = "08102018";
IPAddress ip;                    // the IP address of your shield

// Adafruit_ImageReader reader(LittleFS); // Image-reader, pass in flash filesys
File fsUploadFile;
// Image reader
SPIFFS_ImageReader reader;

void initWiFi() {
//////  WiFi.mode(WIFI_STA);/Users/loc9493/Documents/Arduino/TFT_Webserver/List_LittleFS.h
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(1000);
  }
  ip = WiFi.localIP();
}

// void handleRoute() {
//   server.on("/led", HTTP_POST, control_led);
//   server.on("/tft", HTTP_POST, control_tft);
//   server.on("/list", HTTP_POST, listLittleFS);
//   server.on("/image", HTTP_POST, parseImage, handleFileUpload);
//   server.begin();
// }

void setup_fs() {
  // Initialise LittleFS
  if (!SPIFFS.begin(true)) {
    Serial.println("LittleFS initialisation failed!");
    tft.println("FS init fails");
    return;
  }
}

void setup(void) {
  Serial.begin(115200);
  tft.init(240, 320);           // Init ST7789 320x240
  initWiFi();
  handleRoute();
  tftPrintTest();
  setup_fs();
}

void loop() {
  server.handleClient();
}

void control_tft() {
  JsonDocument doc = parseBody();
  const String content = doc["content"];
  const int x = doc["x"];
  const int y = doc["y"];
  if (x >= 0) {
    tft.setCursor(x, y);
    tft.println(content);
  } else {
    tft.println(content);
  }
	sendLog(content);
  okresponse();
}

void control_led() {
  JsonDocument doc = parseBody();
  String uri = server.uri();
  uri += server.method();
  const bool status = doc["status"];
  const String color = doc["color"];

  uri += status == true ? "True" : "False";
  const int brightness = status == true ? RGB_BRIGHTNESS : 0;
  neopixelWriteHexWithBrightness(RGB_BUILTIN, color, brightness);
  

  server.send(200, "text/html", uri);
}

void parseImage() {
  // Adafruit_Image img;
  // stat = reader.loadBMP("/wales.bmp", img);
  
  okresponse();
}

/// Parse body to JSON
JsonDocument parseBody() {
  JsonDocument doc;
  String body = server.arg("plain");

  // Deserialize the JSON document
  DeserializationError error = deserializeJson(doc, body);
  if (error) {
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.c_str());
    server.send(400, "text/html", error.c_str());
    throw 1;
  }
  return doc;
}

void sendLog(const String& msg) {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(url);                 // uses TLS; ESP32 core handles CA bundle
  http.addHeader("Content-Type", "application/json");

  // You can add more fields if you want (e.g., level, device, etc.)
  String payload = "{\"logs\": [{\"log\": {\"value\": \""+ msg +"\"} }],\"source\":\"machine identifier\"}";
  int code = http.POST(payload);
	tft.println(String(code));
  // Optional: check code for 200/2xx
  http.end();
}

void tftPrintTest() {
  tft.setTextWrap(true);
  tft.fillScreen(ST77XX_BLACK);
  tft.setRotation(2);
  tft.setCursor(0, 0);
  tft.setTextColor(ST77XX_RED);
  tft.setTextSize(2);
  tft.println(ip);
  tft.setTextColor(ST77XX_YELLOW);
}









void handleFileUpload() {
  if (server.uri() != "/image") {
    return;
  }
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    String filename = upload.filename;
    tft.println("Hellll");
    if (!filename.startsWith("/")) {
      filename = "/" + filename;
    }
    
    fsUploadFile = SPIFFS.open(filename, FILE_WRITE);
    filename = String();
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    //DBG_OUTPUT_PORT.print("handleFileUpload Data: "); DBG_OUTPUT_PORT.println(upload.currentSize);
    if (fsUploadFile) {
      fsUploadFile.write(upload.buf, upload.currentSize);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (fsUploadFile) {
      fsUploadFile.close();
    }
    tft.println(upload.totalSize);
  }
}

void readFileToUint16Array(const char* filename, uint16_t* buffer, size_t maxElements) {
    File file = SPIFFS.open(filename, "r");
    
    if (!file) {
        Serial.println("Failed to open file for reading");
        return;
    }
    
    size_t fileSize = file.size();
    size_t elementsToRead = min(fileSize / 2, maxElements); // 2 bytes per uint16_t
    
    Serial.print("File size: ");
    Serial.print(fileSize);
    Serial.print(" bytes, reading ");
    Serial.print(elementsToRead);
    Serial.println(" uint16_t elements");
    
    // Read file data into buffer
    size_t bytesRead = file.read((uint8_t*)buffer, elementsToRead * 2);
    
    if (bytesRead != elementsToRead * 2) {
        Serial.println("Warning: Could not read complete file");
    }
    
    file.close();
    Serial.println("File read complete");
}

void okresponse() {
  server.send(200, "text/html", "done");
}

/// Format color HEX To RGB
struct Color {
  uint8_t red;
  uint8_t green;
  uint8_t blue;
  
  Color(uint8_t r, uint8_t g, uint8_t b) : red(r), green(g), blue(b) {}
  Color(const String& hex) {
    hexToRGB(hex, red, green, blue);
  }
};

// Convert hex string to RGB values
void hexToRGB(const String& hexColor, uint8_t& red, uint8_t& green, uint8_t& blue) {
  String hex = hexColor;
  
  // Remove # if present
  if (hex.startsWith("#")) {
    hex = hex.substring(1);
  }
  
  // Handle 3-character hex (e.g., "F0A" -> "FF00AA")
  if (hex.length() == 3) {
    hex = String(hex[0]) + hex[0] + hex[1] + hex[1] + hex[2] + hex[2];
  }
  
  // Ensure we have 6 characters
  if (hex.length() != 6) {
    red = green = blue = 0;
    return;
  }
  
  // Convert hex string to RGB
  red = strtol(hex.substring(0, 2).c_str(), NULL, 16);
  green = strtol(hex.substring(2, 4).c_str(), NULL, 16);
  blue = strtol(hex.substring(4, 6).c_str(), NULL, 16);
}
// Brightness adjustment
void neopixelWriteHexWithBrightness(uint8_t pin, const String& hexColor, float brightness) {
  uint8_t red, green, blue;
  hexToRGB(hexColor, red, green, blue);
  
  // Apply brightness (0.0 to 1.0)
  brightness = constrain(brightness, 0.0, 1.0);
  red = (uint8_t)(red * brightness);
  green = (uint8_t)(green * brightness);
  blue = (uint8_t)(blue * brightness);
  
  neopixelWrite(pin, red, green, blue);
}

void renderImage() {
	JsonDocument doc = parseBody();
  const String name = doc["name"];
  fs::File root = SPIFFS.open(name, "r");
  if (!root) {
    server.send(200, "text/html", "file not found");
    return;
  }
}

void listLittleFS() {
  JsonDocument doc = parseBody();
  String name = doc["name"];
  char fname[ name.length() + 1 ];
  name.toCharArray(fname, sizeof(fname));
  fs::File root = SPIFFS.open(name, "r");
  if (!root) {
    server.send(200, "text/html", "file not found");
    return;
  }
  reader.drawBMP(fname, tft, 0, 0);
  okresponse();
  delay(1000);
}


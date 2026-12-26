#include "wifi.h"
#include "WiFiS3.h"
#include "secret.h"
#include "led.h"
#include "color.h"
#include "matrix.h"
#include <WiFiUdp.h>
#include "ota_udp.h"
#define NO_OTA_NETWORK // ArduinoOTA is created below, with our own udp
#include <ArduinoOTA.h>

ArduinoOTAMdnsClass<WiFiServer, WiFiClient, OtaUDP<WiFiUDP>> ArduinoOTA;

#define FPS 40
#define FRAME_DELAY 1000 / FPS
uint32_t wifiPrevFrame = 0;
#define IP_TIMEOUT 10000

// Browsers open connections in advance and send a request later or never. So never wait for a client
// (the leds freeze) and do not hurry to close it (the request is lost): look at them one by one
#define CLIENTS 4
#define CLIENT_TIMEOUT 5000 // of silence

// every poll talks to the wifi module, so do it less often than the frames
#define OTA_POLL_DELAY 100
uint32_t otaPrevPoll = 0;

char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
int keyIndex = 0;
int status = WL_IDLE_STATUS;

void (*getCommandHandler)(String getHeader);

WiFiServer server(80);

// Every WiFiClient has a buffer of 1 KB, but copies share it
WiFiClient noClient;

#define LINE_MAX_LENGTH 200 // commands are shorter, and the rest of the headers is not needed

struct HttpClient {
  WiFiClient client = noClient;
  bool active = false;
  uint32_t lastData = 0;
  String line; // the current line of the request
  bool sendStatus = false;
};
HttpClient httpClients[CLIENTS];
uint8_t nextHttpClient = 0;

void printWifiStatus() {
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI):");
  Serial.print(rssi);
  Serial.println(" dBm");
}

// Upload from Arduino IDE over the network, see README
void otaSetup() {
  #if defined(SECRET_OTA_PASS)
    ArduinoOTA.onStart([]() {
      showSymbol(MATRIX_SYMBOL_HOURGLASS);
    });
    ArduinoOTA.onError([](int code, const char *message) {
      showSymbol(MATRIX_SYMBOL_OFF);
      Serial.print("ota error ");
      Serial.print(code);
      Serial.print(" ");
      Serial.println(message);
    });
    ArduinoOTA.begin(WiFi.localIP(), "xmas-tree", SECRET_OTA_PASS, InternalStorage);
  #endif
}

void otaLoop() {
  #if defined(SECRET_OTA_PASS)
    uint32_t currentTime = millis();
    if (currentTime - otaPrevPoll < OTA_POLL_DELAY) {
      return;
    }
    otaPrevPoll = currentTime;
    ArduinoOTA.poll(); // receives the whole sketch and restarts the board
  #endif
}

// The module can report "connected" before it has an address
bool waitForIP() {
  uint32_t startTime = millis();
  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    if (millis() - startTime > IP_TIMEOUT) {
      return false;
    }
    delay(100);
  }
  return true;
}

void wifiSetup(void (*getCommandHandlerFunc)(String getHeader)) {
  getCommandHandler = getCommandHandlerFunc;

  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    while (true);
  }

  String fv = WiFi.firmwareVersion();
  if (fv < WIFI_FIRMWARE_LATEST_VERSION) {
    Serial.println("Please upgrade the firmware");
  }

  bool isConnected = false;
  while (!isConnected) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    status = WiFi.begin(ssid, pass); // waits up to 10 seconds
    isConnected = status == WL_CONNECTED && waitForIP();
  }
  server.begin();
  otaSetup();
  printWifiStatus();
}

String getStatusJson() {
  LedMode mode = ledGetMode();
  ColorSettings color = colorGetSettings();
  String json = "{\"on\":" + String(mode.isOn ? 1 : 0);
  json += ",\"brightness\":" + String(mode.brightness);
  json += ",\"speed\":" + String(mode.speed);
  json += ",\"mode\":" + String(mode.mode);
  json += ",\"preset\":" + String(mode.preset);
  json += ",\"presetMode\":" + String(mode.presetMode);
  json += ",\"presetColor\":{\"red\":" + String(mode.presetColor.red);
  json += ",\"green\":" + String(mode.presetColor.green);
  json += ",\"blue\":" + String(mode.presetColor.blue);
  json += "},\"correction\":{\"red\":" + String(color.correction.red);
  json += ",\"green\":" + String(color.correction.green);
  json += ",\"blue\":" + String(color.correction.blue);
  json += "},\"gamma\":" + String(color.gamma, 1);
  json += ",\"shuffle\":" + String(mode.shuffle ? 1 : 0);
  json += "}\r\n";
  return json;
}

// In one piece: every print() is a separate slow command for the wifi module
void sendResponse(WiFiClient &client, bool sendStatus) {
  String response = "HTTP/1.1 200 OK\r\nConnection: close\r\n";
  if (sendStatus) {
    response += "Content-Type: application/json\r\nAccess-Control-Allow-Origin: *\r\n\r\n";
    response += getStatusJson();
  } else {
    response += "Content-Type: text/text\r\n\r\nok\r\n";
  }
  client.print(response);
  client.flush();
  delay(1);
}

void closeHttpClient(HttpClient &http) {
  http.client.stop();
  http.client = noClient;
  http.active = false;
  http.line = "";
}

void acceptHttpClient() {
  WiFiClient client = server.available();
  if (!client) {
    return;
  }
  HttpClient *place = &httpClients[0];
  for (uint8_t i = 0; i < CLIENTS; i++) {
    HttpClient &http = httpClients[i];
    if (http.active && http.client == client) {
      return; // already here
    }
    // a free place or the most silent client
    if (place->active && (!http.active || (int32_t)(http.lastData - place->lastData) < 0)) {
      place = &http;
    }
  }
  if (place->active) {
    closeHttpClient(*place);
  }
  place->client = client;
  place->active = true;
  place->lastData = millis();
  place->line = "";
  place->sendStatus = false;
}

// Reads everything that has come, but does not wait for the rest
void readHttpClient(HttpClient &http) {
  if (!http.client.available()) {
    if (millis() - http.lastData > CLIENT_TIMEOUT) {
      closeHttpClient(http);
    }
    return;
  }
  http.lastData = millis();
  while (http.client.available()) {
    char c = http.client.read();
    if (c == '\n') {
      if (http.line.length() == 0) { // the end of the request
        sendResponse(http.client, http.sendStatus);
        closeHttpClient(http);
        return;
      }
      http.line = "";
    } else if (c != '\r') {
      if (http.line.length() < LINE_MAX_LENGTH) {
        http.line += c;
      }
    } else if (http.line.startsWith("GET /status")) {
      http.sendStatus = true;
    } else if (http.line.startsWith("GET /")) {
      getCommandHandler(http.line + "&");
    }
  }
}

void wifiLoop() {
  otaLoop();
  uint32_t currentTime = millis();
  if (wifiPrevFrame + FRAME_DELAY > currentTime) {
    return;
  }
  wifiPrevFrame = currentTime;

  acceptHttpClient();
  // One client at a time: every look is a command for the wifi module
  for (uint8_t i = 0; i < CLIENTS; i++) {
    HttpClient &http = httpClients[nextHttpClient];
    nextHttpClient = (nextHttpClient + 1) % CLIENTS;
    if (http.active) {
      readHttpClient(http);
      break;
    }
  }
}

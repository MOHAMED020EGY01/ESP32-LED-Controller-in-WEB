#include <WiFi.h>
#include <WebServer.h>
// ===================== Configuration =====================
const char *ssid = "your_ssid_here";
const char *password = "your_password_here";

// Network Settings
IPAddress local_IP(192, 168, 1, 200);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8); // Added DNS for better connectivity if needed

// Pins - Changed Latch from 2 to 15 to avoid Boot Strapping issues if possible
// If you must use 2, ensure it's not pulled HIGH during boot.
const int dataPin = 5;
const int clockPin = 4;
const int latchPin = 12;

// Global State
volatile bool stopSequence = false;

const int rowLeds = 2;
const int colLeds = 8;
uint8_t leds[rowLeds] = {0};

WebServer server(80);

// ===================== Hardware Control =====================
void setLedBit(int input, bool off = false)
{
  if (input < 0 || input >= (rowLeds * colLeds))
    return;

  int row = input / colLeds;
  int col = input % colLeds;
  !off ? leds[row] |= (1 << col) : leds[row] &= ~(1 << col);
}

void updateShiftRegister(int input = -1, bool off = false)
{
  if (input != -1)
  {
    setLedBit(input, off);
  }
  digitalWrite(latchPin, LOW);

  for (int r = rowLeds - 1; r >= 0; r--)
  {
    uint8_t val = leds[r];

    shiftOut(dataPin, clockPin, MSBFIRST, val);
  }
  digitalWrite(latchPin, HIGH);
}

// ===================== API Handlers =====================

// Helper to add CORS headers to any response
void addCorsHeaders()
{
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

// Handle Browser Preflight Requests (OPTIONS method)
void handleOptions()
{
  addCorsHeaders();
  server.send(204); // No Content
}

void sendJsonResponse(int code, String message)
{
  addCorsHeaders();
  server.send(code, "application/json", message);
}
void ledOn()
{
  if (server.hasArg("id"))
  {
    int id = server.arg("id").toInt(); // Note: invalid text returns 0

    // Ensure strictly basic validation
    if (id >= 0 && id < 16)
    {
      updateShiftRegister(id);
      sendJsonResponse(200, "{\"success\":true, \"state\":\"ON\", \"id\":" + String(id) + "}");
      return;
    }
  }
  sendJsonResponse(400, "{\"error\":\"invalid or missing id\"}");
}

void ledOff()
{
  if (server.hasArg("id"))
  {
    int id = server.arg("id").toInt();
    if (id >= 0 && id < 16)
    {
      updateShiftRegister(id, true);
      sendJsonResponse(200, "{\"success\":true, \"state\":\"OFF\", \"id\":" + String(id) + "}");
      return;
    }
  }
  sendJsonResponse(400, "{\"error\":\"invalid or missing id\"}");
}

void allOn()
{
  for (int i = 0; i < rowLeds; i++)
  {
    leds[i] = 0xFF; // Set all bits to 1 (ON)
  }
  updateShiftRegister();
  sendJsonResponse(200, "{\"success\":true, \"action\":\"all_on\"}");
}

void allOff()
{
  for (int i = 0; i < rowLeds; i++)
  {
    leds[i] = 0x00; // Set all bits to 0 (OFF)
  }
  updateShiftRegister();
  sendJsonResponse(200, "{\"success\":true, \"action\":\"all_off\"}");
}

void handleNotFound()
{
  if (server.method() == HTTP_OPTIONS)
  {
    handleOptions();
  }
  else
  {
    sendJsonResponse(404, "{\"error\":\"Not Found\"}");
  }
}
void rgb() {
  if (!server.hasArg("id")) {
    sendJsonResponse(400, "{\"error\":\"missing id parameter\"}");
    return;
  }

  int stopCount = server.arg("id").toInt();
  if (stopCount <= 0) {
    sendJsonResponse(400, "{\"error\":\"id must be a positive integer\"}");
    return;
  }
  stopSequence = false;
  sendJsonResponse(200, "{\"success\":true, \"action\":\"RGB_STARTED\"}");

  for (int cycle = 0; cycle < stopCount; cycle++) {
    for (int r = 0; r < rowLeds; r++) {
      for (int c = 0; c < colLeds; c++) {
        if (stopSequence) {
          Serial.println("Sequence stopped by user.");
          return;
        }
        leds[r] = (1 << c);
        updateShiftRegister();
        delay(250);
        leds[r] &= ~(1 << c);
        updateShiftRegister();
      }
    }
  }
}
void stopRgb() {
  stopSequence = true;
  for (int i = 0; i < rowLeds; i++) leds[i] = 0;
  updateShiftRegister();
  sendJsonResponse(200, "{\"success\":true, \"action\":\"STOPPED\"}");
}
// ===================== Setup =====================
void setup()
{
  Serial.begin(115200);

  // Hardware Init
  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);

  // Initial State (Off)
  updateShiftRegister();

  // WiFi Setup
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS))
  {
    Serial.println("STA Failed to configure");
  }

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  // Timeout for WiFi connection (10 seconds)
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000)
  {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("\nConnected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  }
  else
  {
    Serial.println("\nFailed to connect. Running in offline mode.");
  }

  // Server Routes

  server.on("/on", HTTP_GET, ledOn);
  server.on("/off", HTTP_GET, ledOff);
  server.on("/allOn", HTTP_GET, allOn);
  server.on("/allOff", HTTP_GET, allOff);
  server.on("/RGB", HTTP_GET, rgb);
  server.on("/stop", HTTP_GET, stopRgb);
  // Handle 404 and OPTIONS
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("HTTP server started");
}

// ===================== Loop =====================
void loop()
{
  server.handleClient();
}
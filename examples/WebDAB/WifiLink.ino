/*
  WifiLink tab  (UNO R4 WiFi and ESP32 boards)
  ------------
  Joins your WiFi network and runs a tiny web server:

    http://<radio address>/              sends the web page (from webpage.h)
    http://<radio address>/api?c=status  runs a command (see the Commands tab)
                                         and sends back the JSON reply

  Your WiFi name and password go in the arduino_secrets.h tab.
*/

#ifdef USE_WIFI

#include "arduino_secrets.h"
#include "webpage.h"

WiFiServer webServer(80);     // port 80 = normal web pages
WiFiClient *browser = NULL;   // the browser we're talking to right now
bool       wifiConfigured = false;
unsigned long lastWifiTry = 0;

// ----------------------------------------------------------------------------
//  Joining the WiFi
// ----------------------------------------------------------------------------
void wifiStart()
{
  // Has someone filled in arduino_secrets.h?
  wifiConfigured = strcmp(SECRET_SSID, "your-wifi-name") != 0;
  if (!wifiConfigured)
  {
    Serial.println(F("WiFi not set up - put your WiFi name and password in arduino_secrets.h"));
    Serial.println(F("You can still use WebDAB.html over USB."));
    return;
  }
  wifiConnect();
}

void wifiConnect()
{
  lastWifiTry = millis();
  Serial.print(F("Joining WiFi "));
  Serial.println(SECRET_SSID);

#if defined(ARDUINO_ARCH_ESP32)
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(RADIO_NAME);           // the name your router sees
  WiFi.begin(SECRET_SSID, SECRET_PASS);
  // On the ESP32 begin() returns straight away, so wait up to 15 seconds here
  for (uint8_t i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(250);
#else
  WiFi.setHostname(RADIO_NAME);           // the name your router sees
  WiFi.begin(SECRET_SSID, SECRET_PASS);   // waits up to about 10 seconds
#endif

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println(F("WiFi not connected yet - will try again in 30 seconds"));
    return;
  }

  // The address can read 0.0.0.0 for a moment after joining
  for (uint8_t i = 0; i < 20 && WiFi.localIP() == IPAddress(0, 0, 0, 0); i++) delay(250);
  webServer.begin();
  mdnsStart();            // Mdns tab: answer to  webdab.local
  wifiPrintAddress();
}

void wifiPrintAddress()
{
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.print(F("WebDAB is ready: open  http://"));
    Serial.print(RADIO_NAME);
    Serial.print(F(".local  or  http://"));
    Serial.print(WiFi.localIP());
    Serial.println(F("  in your browser"));
  }
  else
  {
    Serial.println(F("WiFi is not connected"));
  }
}

// ----------------------------------------------------------------------------
//  Called from loop(): answer the browser, or rejoin the WiFi if it dropped
// ----------------------------------------------------------------------------
void wifiUpdate()
{
  if (!wifiConfigured) return;

  if (WiFi.status() != WL_CONNECTED)
  {
    if (millis() - lastWifiTry > 30000) wifiConnect();
    return;
  }

  mdnsUpdate();           // Mdns tab: is anyone asking for webdab.local?

  // A new connection object for each request (the WiFiS3 library works best this way)
#if defined(ARDUINO_ARCH_ESP32)
  WiFiClient client = webServer.accept();
#else
  WiFiClient client = webServer.available();
#endif
  if (!client) return;
  browser = &client;
  answerBrowser();
  browser = NULL;
}

// ----------------------------------------------------------------------------
//  Answering one request from the browser
// ----------------------------------------------------------------------------
void answerBrowser()
{
  // The first line of a request looks like:  GET /api?c=status HTTP/1.1
  char line[128];
  if (!readRequestLine(line, sizeof(line)) || strncmp(line, "GET ", 4) != 0)
  {
    browser->stop();
    return;
  }

  char *path = line + 4;               // skip "GET "
  char *space = strchr(path, ' ');     // cut off " HTTP/1.1"
  if (space) *space = '\0';

  if (strcmp(path, "/") == 0)
  {
    sendPage();
  }
  else if (strncmp(path, "/api?c=", 7) == 0)
  {
    char command[64];
    urlDecode(path + 7, command, sizeof(command));
    runCommand(command);               // Commands tab
    sendReply("application/json", reply, replyLength, 200);
  }
  else
  {
    sendReply("text/plain", "Not found", 9, 404);
  }
  browser->stop();
}

// Read the first line of the request, then skip the rest (the "headers")
bool readRequestLine(char *line, size_t size)
{
  size_t n = 0;
  bool gotLine = false;
  unsigned long start = millis();

  while (browser->connected() && millis() - start < 1000)
  {
    if (!browser->available()) continue;
    char c = browser->read();
    if (c == '\n') { gotLine = true; break; }
    if (c != '\r' && n < size - 1) line[n++] = c;
  }
  line[n] = '\0';

  start = millis();
  while (browser->available() && millis() - start < 200) browser->read();
  return gotLine;
}

// Web addresses replace spaces with %20 or +. Turn them back into spaces.
void urlDecode(const char *from, char *to, size_t size)
{
  size_t n = 0;
  while (*from && *from != '&' && n < size - 1)
  {
    if (*from == '+') { to[n++] = ' '; from++; }
    else if (*from == '%' && from[1] && from[2])
    {
      char hex[3] = { from[1], from[2], '\0' };
      to[n++] = (char)strtol(hex, NULL, 16);
      from += 3;
    }
    else to[n++] = *from++;
  }
  to[n] = '\0';
}

// Send a reply. Each write to the WiFi module takes a while on the R4,
// so we send the whole thing in as few writes as possible.
void sendReply(const char *type, const char *body, size_t length, int code)
{
  char header[200];
  int n = snprintf(header, sizeof(header),
                   "HTTP/1.1 %d %s\r\n"
                   "Content-Type: %s\r\n"
                   "Content-Length: %u\r\n"
                   "Cache-Control: no-store\r\n"
                   "Connection: close\r\n\r\n",
                   code, code == 200 ? "OK" : "Not Found", type, (unsigned)length);
  browser->write((const uint8_t *)header, n);
  browser->write((const uint8_t *)body, length);
}

// The web page is big, so send it in 2 KB pieces
void sendPage()
{
  size_t length = strlen(WEBPAGE);
  char header[160];
  int n = snprintf(header, sizeof(header),
                   "HTTP/1.1 200 OK\r\n"
                   "Content-Type: text/html; charset=utf-8\r\n"
                   "Content-Length: %u\r\n"
                   "Connection: close\r\n\r\n", (unsigned)length);
  browser->write((const uint8_t *)header, n);

  for (size_t i = 0; i < length; i += 2048)
  {
    size_t piece = (length - i > 2048) ? 2048 : (length - i);
    browser->write((const uint8_t *)WEBPAGE + i, piece);
  }
}

#endif  // USE_WIFI

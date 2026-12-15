/*
  ============================================================================
   WebDAB - control your DAB Shield radio from a web page
   AVIT Research Ltd - dabshield.com
  ============================================================================

   What it does
   ------------
   Turns an Arduino + DAB Shield into a DAB radio that you control from a
   web browser on your phone, tablet or computer:
     - scan for stations, pick one from a list
     - volume and mute
     - see the station's text, signal strength and more
     - see the song's artist and title, when the station sends them (DL+)

   Two ways to connect
   -------------------
   1. WiFi  (Arduino UNO R4 WiFi, or an ESP32 board such as the WeMos D1 R32)
      Put your WiFi name and password in the "arduino_secrets.h" tab.
      Then open  http://webdab.local  in any browser on your network.
      (If that doesn't work - some Android phones - use the number address
      shown on the Serial Monitor at 115200 baud, e.g. http://192.168.1.50)

   2. USB   (any board, e.g. Arduino UNO R4 Minima or UNO R4 WiFi)
      Open the file "WebDAB.html" (it's in this sketch's folder) in Chrome
      or Edge, press "Connect USB" and pick your Arduino's port.
      (Close the Serial Monitor first - only one program can use the port.)

   You can also type commands straight into the Serial Monitor.
   Type  help  to see them.

   How the sketch is laid out (the tabs along the top of the Arduino IDE)
   ----------------------------------------------------------------------
     WebDAB      - this tab: settings, setup() and loop()
     Commands    - the commands both the web page and you can send
     Radio       - talks to the DAB Shield: scanning, tuning, volume
     Storage     - remembers your stations and volume when the power is off
     Mdns        - lets you use the name  webdab.local  (WiFi only)
     (Mdns, WifiLink and Storage have small ESP32 parts marked ARDUINO_ARCH_ESP32)
     UsbLink     - reads commands arriving over the USB cable
     WifiLink    - joins your WiFi and runs a small web server
     webpage.h   - the web page itself (made from WebDAB.html by
                   tools/make-webpage.mjs - only needed if you change the page)
     arduino_secrets.h - your WiFi name and password

   Version history
   ---------------
   v0.1 11/12/2026 - first version: stations, scan, tune, volume, mute, text
   v0.2 11/12/2026 - USB (Web Serial) as well as WiFi, beginner layout
   v0.3 11/12/2026 - multiplex view, Pro tone controls, http://webdab.local
   v1.0 15/12/2026 - first release with the library (v2.2.0): artist and title (DL+),
                     accented letters shown correctly in every DAB character set,
                     "tune 5" is now "play 5" (DABApp's "tune" means a frequency),
                     ESP32 boards (WeMos D1 R32) as well as the UNO R4 WiFi
*/

#include <SPI.h>
#include <EEPROM.h>
#include <DABShield.h>

// ----------------------------------------------------------------------------
//  Settings you might want to change
// ----------------------------------------------------------------------------

// WiFi is switched on automatically for the UNO R4 WiFi and ESP32 boards.
// To use USB only, put  //  in front of the  #define USE_WIFI  line.
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_ARCH_ESP32)
#define USE_WIFI
#endif

#ifdef USE_WIFI
#if defined(ARDUINO_ARCH_ESP32)
#include <WiFi.h>      // the ESP32's WiFi library
#include <ESPmDNS.h>   // ...and its "webdab.local" name finder
#else
#include <WiFiS3.h>    // the UNO R4 WiFi's WiFi library
#endif
#endif

// The radio's name on your network: open  http://webdab.local  in a browser.
// Use letters, numbers and - only. Give each radio its own name if you have two.
#define RADIO_NAME "webdab"

#if defined(ARDUINO_ARCH_ESP32)
const byte DAB_CS_PIN = 12;      // the DAB Shield's SPI "chip select" pin (pin 8 on an UNO = 12 on a WeMos D1 R32)
#else
const byte DAB_CS_PIN = 8;       // the DAB Shield's SPI "chip select" pin
#endif
const long SERIAL_SPEED = 115200; // Serial Monitor speed (baud)
#define MAX_STATIONS 48           // how many stations we can remember

// DAB Shield Pro speaker amp - set this to match how your speakers are wired:
//   SPEAKER_STEREO  two speakers, left and right
//   SPEAKER_DIFF    one speaker across both amp outputs (louder) - it plays the
//                   LEFT channel only. Headphones are not affected by this setting.
//   SPEAKER_NONE    speaker amp off (headphones / line out only)
#define SPEAKER_OUTPUT SPEAKER_STEREO

// ----------------------------------------------------------------------------
//  Things the whole sketch shares (used by the other tabs)
// ----------------------------------------------------------------------------

DAB Dab;   // the DAB Shield library

// One radio station, found by a scan
struct Station {
  uint8_t  freq;        // which DAB block it is on (0 = 5A ... 37 = 13F)
  uint32_t sid;         // the station's Service ID
  uint32_t comp;        // the station's Component ID
  char     label[17];   // the station's name (up to 16 letters)
  uint8_t  charset;     // the character set the name is in (see the library)
};

Station  stations[MAX_STATIONS];   // the station list
uint8_t  numStations = 0;          // how many are in the list
char     blockNames[DAB_FREQS][17];// the multiplex name for each DAB block
uint8_t  blockCharset[DAB_FREQS];  // the character set of each multiplex name
int16_t  current = -1;             // the station playing (-1 = none)
uint8_t  volume = 40;              // volume, 0 (quiet) to 63 (loud)
bool     muted = false;
bool     monoSound = false;        // true = left and right mixed together (headphones too)
uint16_t listVersion = 1;          // goes up by one when the list changes,
                                   // so the web page knows to reload it

// Tone controls - only on the DAB Shield Pro, which has an audio processor
int8_t   bass = 0;                 // -12 to +12 (dB)
int8_t   mid = 0;
int8_t   treble = 0;

int16_t  scanBlock = -1;          // DAB block being scanned (-1 = not scanning)
uint8_t  scanFound = 0;            // stations found so far in this scan

DABTime  dabTime;                  // the time sent by the broadcaster
bool     haveTime = false;         // true once we've got it

int16_t  tuneRequest = -1;        // a station the web page asked for
                                   // (we tune in loop(), after replying)

// Replies to the web page are built up in here (as JSON text)
char     reply[4096];
size_t   replyLength = 0;

// ----------------------------------------------------------------------------
//  setup() runs once when the Arduino starts
// ----------------------------------------------------------------------------
void setup()
{
  Serial.begin(SERIAL_SPEED);
  delay(1500);   // give the Serial Monitor a moment to connect
  Serial.println(F("\nAVIT WebDAB v1.0 - type  help  for commands"));

  loadSettings();    // Storage tab: get our saved stations, volume and tone
  radioStart();      // Radio tab: wake up the DAB Shield

  if (numStations == 0)
  {
    Serial.println(F("No stations saved yet - scanning (this takes a minute or two)"));
    startScan();
  }
  else
  {
    Serial.print(numStations);
    Serial.println(F(" stations saved"));
    playStation(current >= 0 ? current : 0);
  }

#ifdef USE_WIFI
  wifiStart();       // WifiLink tab: join your WiFi network
#endif
}

// ----------------------------------------------------------------------------
//  loop() runs over and over, forever
// ----------------------------------------------------------------------------
void loop()
{
  Dab.task();          // let the DAB library collect station text etc.

#if defined(ARDUINO_ARCH_ESP32)
  // Some ESP32 boards (e.g. WeMos D1 R32 copies) have a USB chip that keeps
  // re-sending old data after the port is closed and opened again, until the
  // board sends something new. A zero byte every 10 ms stops that; the web
  // page and the Serial Monitor ignore it.
  static unsigned long lastKeepAlive = 0;
  if (millis() - lastKeepAlive >= 10) { lastKeepAlive = millis(); Serial.write((uint8_t)0); }
#endif

  radioUpdate();       // Radio tab: carry on scanning, refresh the signal info

  if (tuneRequest >= 0)    // the web page picked a station
  {
    playStation(tuneRequest);
    tuneRequest = -1;
  }

  usbUpdate();         // UsbLink tab: any commands over USB?

#ifdef USE_WIFI
  wifiUpdate();        // WifiLink tab: any web page requests?
#endif
}

/*
  Mdns tab  (UNO R4 WiFi and ESP32 boards)
  --------
  Lets you open the radio as  http://webdab.local  instead of typing its
  number address (like 192.168.1.50), which can change.

  How it works: when a computer or phone wants to find "webdab.local", it
  shouts the question to every device on the network (this is called
  mDNS - "multicast DNS"). This tab listens for that question and, when it
  hears our name, answers with our address.

  Works on Windows 10/11, Mac, iPhone/iPad and Linux. Some Android phones
  don't ask mDNS questions - use the number address there.

  To change the name (e.g. if you have two radios), change RADIO_NAME in
  the WebDAB tab.
*/

#ifdef USE_WIFI

#if defined(ARDUINO_ARCH_ESP32)

// The ESP32 has mDNS built in, so we just switch it on.
void mdnsStart()
{
  MDNS.end();
  MDNS.begin(RADIO_NAME);
  MDNS.addService("http", "tcp", 80);
}

void mdnsUpdate() {}   // the ESP32 answers by itself

#else   // UNO R4 WiFi: answer the mDNS questions ourselves

WiFiUDP mdns;                                  // mDNS uses UDP messages...
const IPAddress MDNS_GROUP(224, 0, 0, 251);    // ...sent to this group address
const uint16_t  MDNS_PORT = 5353;              // ...on this port
uint8_t mdnsPacket[300];

// Start listening for mDNS questions (called when the WiFi connects)
void mdnsStart()
{
  mdns.stop();
  mdns.beginMulticast(MDNS_GROUP, MDNS_PORT);
  mdnsAnswer();          // tell everyone our address straight away
}

// Called from loop(): is there a question for us?
void mdnsUpdate()
{
  int size = mdns.parsePacket();
  if (size <= 0) return;
  if (size > (int)sizeof(mdnsPacket)) size = sizeof(mdnsPacket);
  int n = mdns.read(mdnsPacket, size);
  if (n < 12) return;                          // too short to be a DNS message

  // The first 12 bytes are the "header"
  bool isQuestion = (mdnsPacket[2] & 0x80) == 0;
  int  questions  = (mdnsPacket[4] << 8) | mdnsPacket[5];
  if (!isQuestion) return;

  int pos = 12;
  for (int q = 0; q < questions && pos < n; q++)
  {
    // Read the name being asked about, e.g. "webdab.local"
    char name[64];
    pos = mdnsReadName(n, pos, name, sizeof(name));
    if (pos < 0 || pos + 4 > n) return;

    uint16_t type = (mdnsPacket[pos] << 8) | mdnsPacket[pos + 1];
    pos += 4;                                  // skip the type and class

    // Type 1 = "what's your address?", 255 = "tell me everything"
    if ((type == 1 || type == 255) && mdnsIsOurName(name))
    {
      mdnsAnswer();
      return;
    }
  }
}

// Names come as pieces: 6"webdab" 5"local" 0. Join them with dots.
// Returns the position after the name, or -1 if we can't read it.
int mdnsReadName(int n, int pos, char *name, int nameSize)
{
  int length = 0;
  while (pos < n)
  {
    uint8_t part = mdnsPacket[pos++];
    if (part == 0) break;                      // end of the name
    if ((part & 0xC0) == 0xC0) return -1;      // shortened name - not for us
    if (length > 0 && length < nameSize - 1) name[length++] = '.';
    for (int i = 0; i < part && pos < n; i++, pos++)
      if (length < nameSize - 1) name[length++] = mdnsPacket[pos];
  }
  name[length] = '\0';
  return pos;
}

// Is it "<RADIO_NAME>.local"? (capital letters don't matter)
bool mdnsIsOurName(const char *name)
{
  char ours[40];
  snprintf(ours, sizeof(ours), "%s.local", RADIO_NAME);
  return strcasecmp(name, ours) == 0;
}

// Send "webdab.local is at 192.168.x.x" to everyone
void mdnsAnswer()
{
  IPAddress ip = WiFi.localIP();
  uint8_t reply[64];
  int p = 0;

  // Header: an answer (0x84 0x00), with 1 record
  const uint8_t header[12] = { 0, 0, 0x84, 0, 0, 0, 0, 1, 0, 0, 0, 0 };
  memcpy(reply, header, 12);
  p = 12;

  // The name: <RADIO_NAME> then "local"
  uint8_t len = strlen(RADIO_NAME);
  reply[p++] = len;
  memcpy(reply + p, RADIO_NAME, len);
  p += len;
  reply[p++] = 5;
  memcpy(reply + p, "local", 5);
  p += 5;
  reply[p++] = 0;

  // Type 1 (address), class 1 with the "cache flush" bit, keep for 120 seconds
  const uint8_t info[10] = { 0, 1, 0x80, 1, 0, 0, 0, 120, 0, 4 };
  memcpy(reply + p, info, 10);
  p += 10;

  // The address itself
  for (int i = 0; i < 4; i++) reply[p++] = ip[i];

  mdns.beginPacket(MDNS_GROUP, MDNS_PORT);
  mdns.write(reply, p);
  mdns.endPacket();
}

#endif  // ARDUINO_ARCH_ESP32

#endif  // USE_WIFI

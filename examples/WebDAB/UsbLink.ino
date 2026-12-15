/*
  UsbLink tab
  -----------
  Reads commands that arrive over the USB cable, one line at a time.
  They come from the WebDAB.html page (using "Web Serial" in Chrome/Edge)
  or from you typing in the Serial Monitor.

  The reply is one line of JSON. Lines that don't start with { are just
  messages for people, and the web page ignores them.
*/

char    usbLine[64];        // the command being typed / received
uint8_t usbLength = 0;
bool    usbLastCR = false;  // was the last character a carriage return?

void usbUpdate()
{
  while (Serial.available())
  {
    char c = Serial.read();

    // A line ends with Enter: the Serial Monitor can send "carriage return" (\r),
    // "new line" (\n) or both, so take either - but count \r\n as one Enter.
    bool afterCR = usbLastCR;
    usbLastCR = (c == '\r');
    if (c == '\n' && afterCR) continue;
    if (c != '\r' && c != '\n')      // not the end of the line yet
    {
      if (usbLength < sizeof(usbLine) - 1) usbLine[usbLength++] = c;
      continue;
    }

    // A whole line has arrived
    usbLine[usbLength] = '\0';
    usbLength = 0;
    if (usbLine[0] == '\0')            // just Enter: say we're here
    {                                  // (this also stops the WeMos USB fault - see WebDAB tab)
      Serial.println(F("WebDAB ready - type  help  for commands"));
      continue;
    }

    if (strcmp(usbLine, "help") == 0)
    {
      printHelp();
    }
    else if (strcmp(usbLine, "ip") == 0)
    {
      printAddress();
    }
    else
    {
      runCommand(usbLine);   // Commands tab
      Serial.println(reply);
    }
  }
}

void printHelp()
{
  Serial.println(F("Commands:"));
  Serial.println(F("  status      station, text and signal"));
  Serial.println(F("  stations    the station list (numbered from 0)"));
  Serial.println(F("  play 5      play station 5 from the list"));
  Serial.println(F("  vol 40      volume 0-63  (volume 40 works too)"));
  Serial.println(F("  mute 1      mute (mute 0 = unmute)"));
  Serial.println(F("  mono 1      mono sound, headphones too (mono 0 = stereo)"));
  Serial.println(F("  scan        search for stations again"));
  if (Dab.Pro)
  {
    Serial.println(F("  bass 3      bass, mid or treble: -12 to 12"));
  }
  Serial.println(F("  ip          show the web address (WiFi boards)"));
  Serial.println(F("(Set the Serial Monitor to 'Newline' so it sends Enter.)"));
}

void printAddress()
{
#ifdef USE_WIFI
  wifiPrintAddress();
#else
  Serial.println(F("This board has no WiFi - use WebDAB.html over USB"));
#endif
}

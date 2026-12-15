/*
  Commands tab
  ------------
  The web page controls the radio by sending short text commands.
  The same commands work over USB and over WiFi, and you can type them
  into the Serial Monitor yourself:

    status       how the radio is doing (station, text, signal...)
    stations     the list of stations
    play 5       play station number 5 from the list (the "stations" list)
    vol 40       set the volume (0 to 63) - "volume 40" works too
    mute 1       mute (mute 0 to unmute)
    mono 1       mono sound, headphones too (mono 0 = stereo)
    scan         search for stations again
    bass 3       bass, mid or treble, -12 to 12   (DAB Shield Pro only)

  Each command gets one line back in JSON, a simple text format that
  web pages understand, for example:
    {"vol":40,"mute":false}
*/

// ----------------------------------------------------------------------------
//  Small helpers that add text to the reply
// ----------------------------------------------------------------------------
void replyStart()
{
  replyLength = 0;
  reply[0] = '\0';
}

void add(const char *text)
{
  while (*text && replyLength < sizeof(reply) - 1)
    reply[replyLength++] = *text++;
  reply[replyLength] = '\0';
}

void addNumber(long n)
{
  char buf[12];
  ltoa(n, buf, 10);
  add(buf);
}

// Add UTF-8 text in "quotes", making any awkward characters safe for JSON.
// Accented letters (bytes 0x80 and up) go through unchanged: JSON is UTF-8.
void addText(const char *text, size_t maxLength)
{
  add("\"");
  for (size_t i = 0; i < maxLength && text[i]; i++)
  {
    uint8_t c = (uint8_t)text[i];
    char buf[8];
    if (c == '"' || c == '\\')       { buf[0] = '\\'; buf[1] = c; buf[2] = '\0'; }
    else if (c < 0x20)               { strcpy(buf, " "); }      // control codes -> space
    else                             { buf[0] = c; buf[1] = '\0'; }
    add(buf);
  }
  add("\"");
}

// Add text from the radio, which can be in any DAB character set.
// The library turns it into UTF-8 first (one letter can become up to 3 bytes).
void addDabText(const char *text, uint8_t charset)
{
  char utf8[DAB_MAX_SERVICEDATA_LEN * 3 + 1];
  Dab.convertText(utf8, sizeof(utf8), text, charset);
  addText(utf8, sizeof(utf8));
}

void addTrueFalse(bool b)
{
  add(b ? "true" : "false");
}

// ----------------------------------------------------------------------------
//  The replies
// ----------------------------------------------------------------------------

// {"scan":-1,"cur":3,"label":"BBC Radio 2","dls":"Now playing...",
//  "artist":"Adele","title":"Hello", ...}      (artist and title only with DL+)
void replyStatus()
{
  replyStart();
  add("{\"scan\":");      addNumber(scanBlock);
  add(",\"scanTotal\":"); addNumber(DAB_FREQS);
  add(",\"found\":");     addNumber(scanning() ? scanFound : numStations);
  add(",\"list\":");      addNumber(listVersion);
  add(",\"cur\":");       addNumber(current);
  add(",\"vol\":");       addNumber(volume);
  add(",\"mute\":");      addTrueFalse(muted);
  add(",\"mono\":");      addTrueFalse(monoSound);
  add(",\"pro\":");       addTrueFalse(Dab.Pro);
#ifdef USE_WIFI
  // The WiFi address, so the USB page can show where else to find the radio
  if (WiFi.status() == WL_CONNECTED)
  {
    char ip[20];
    IPAddress a = WiFi.localIP();
    sprintf(ip, "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
    add(",\"ip\":\"");    add(ip);
    add("\",\"name\":\""); add(RADIO_NAME); add(".local\"");
  }
#endif
  if (Dab.Pro)
  {
    add(",\"bass\":");    addNumber(bass);
    add(",\"mid\":");     addNumber(mid);
    add(",\"treble\":");  addNumber(treble);
  }

  if (!scanning() && current >= 0)
  {
    uint8_t f = stations[current].freq;
    add(",\"label\":");   addDabText(stations[current].label, stations[current].charset);
    add(",\"freq\":");    addNumber(f);
    add(",\"ens\":");     addDabText(blockNames[f], blockCharset[f]);
    add(",\"dls\":");     addDabText(Dab.ServiceData, Dab.ServiceDataCharset);
#ifdef DAB_DLPLUS
    // Artist and title (DL+): the library keeps them as UTF-8 already
    if (Dab.Artist[0]) { add(",\"artist\":"); addText(Dab.Artist, DAB_DLPLUS_LEN); }
    if (Dab.Title[0])  { add(",\"title\":");  addText(Dab.Title, DAB_DLPLUS_LEN); }
#endif
    add(",\"rssi\":");    addNumber(Dab.signalstrength);
    add(",\"snr\":");     addNumber(Dab.snr);
    add(",\"quality\":"); addNumber(Dab.quality);
    add(",\"bitrate\":"); addNumber(Dab.bitrate);
    add(",\"rate\":");    addNumber(Dab.samplerate);
    add(",\"dabplus\":"); addTrueFalse(Dab.dabplus);
    add(",\"mode\":");    addNumber(Dab.mode);
    add(",\"pty\":");     addNumber(Dab.pty);
    if (haveTime)
    {
      char t[24];
      sprintf(t, "%04u-%02u-%02u %02u:%02u", dabTime.Year, dabTime.Months,
              dabTime.Days, dabTime.Hours, dabTime.Minutes);
      add(",\"time\":\""); add(t); add("\"");
    }
  }
  add("}");
}

// {"list":2,"st":[{"l":"BBC Radio 1","f":29}, ...],    (f = DAB block)
//  "ens":[{"f":29,"n":"BBC National DAB"}, ...]}       (the multiplexes found)
void replyStations()
{
  replyStart();
  add("{\"list\":"); addNumber(listVersion);
  add(",\"st\":[");
  for (uint8_t i = 0; i < numStations; i++)
  {
    if (i > 0) add(",");
    add("{\"l\":"); addDabText(stations[i].label, stations[i].charset);
    add(",\"f\":"); addNumber(stations[i].freq);
    add("}");
  }
  add("],\"ens\":[");
  bool first = true;
  for (uint8_t b = 0; b < DAB_FREQS; b++)
  {
    if (blockNames[b][0] == '\0') continue;   // nothing found on this block
    if (!first) add(",");
    first = false;
    add("{\"f\":"); addNumber(b);
    add(",\"n\":"); addDabText(blockNames[b], blockCharset[b]);
    add("}");
  }
  add("]}");
}

void replyError(const char *message)
{
  replyStart();
  add("{\"error\":");
  addText(message, 64);
  add("}");
}

// ----------------------------------------------------------------------------
//  Run one command, e.g. "play 5". The answer is left in reply[].
// ----------------------------------------------------------------------------
void runCommand(const char *command)
{
  // Split it into the word and the number after it (if any)
  char word[12];
  long number = 0;
  bool hasNumber = false;
  uint8_t n = 0;
  while (*command == ' ') command++;
  while (*command && *command != ' ' && n < sizeof(word) - 1) word[n++] = *command++;
  word[n] = '\0';
  while (*command == ' ') command++;
  if (*command == '-' || isdigit(*command))
  {
    number = atol(command);
    hasNumber = true;
  }

  if (strcmp(word, "status") == 0)
  {
    replyStatus();
  }
  else if (strcmp(word, "stations") == 0)
  {
    replyStations();
  }
  else if (strcmp(word, "play") == 0)
  {
    if (scanning())                              replyError("busy scanning");
    else if (!hasNumber || number < 0 || number >= numStations) replyError("no such station");
    else
    {
      tuneRequest = number;   // loop() tunes after this reply has gone
      replyStart();
      add("{\"ok\":true}");
    }
  }
  else if (strcmp(word, "vol") == 0 || strcmp(word, "volume") == 0)
  {
    if (!hasNumber || number < 0 || number > 63) { replyError("volume is 0 to 63"); return; }
    muted = false;
    setVolume(number);
    saveSettings(false);
    replyStatus();
  }
  else if (strcmp(word, "mute") == 0)
  {
    muted = (number == 1);
    setVolume(volume);
    replyStatus();
  }
  else if (strcmp(word, "mono") == 0)
  {
    monoSound = (number == 1);
    Dab.mono(monoSound);
    saveSettings(false);
    replyStatus();
  }
  else if (strcmp(word, "scan") == 0)
  {
    startScan();
    replyStatus();
  }
  // Tone: DAB Shield Pro only
  else if (strcmp(word, "bass") == 0 || strcmp(word, "mid") == 0 || strcmp(word, "treble") == 0)
  {
    if (!Dab.Pro)                                    { replyError("needs a DAB Shield Pro"); return; }
    if (!hasNumber || number < -12 || number > 12)  { replyError("tone is -12 to 12"); return; }
    if (word[0] == 'b') bass = number;
    else if (word[0] == 'm') mid = number;
    else treble = number;
    setTone();
    saveTone();
    replyStatus();
  }
  else
  {
    replyError("unknown command - type help");
  }
}

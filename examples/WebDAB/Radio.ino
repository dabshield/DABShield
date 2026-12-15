/*
  Radio tab
  ---------
  Everything that talks to the DAB Shield:
    - starting it up
    - scanning all the DAB blocks for stations
    - tuning to a station, volume and mute
    - reading the signal strength, station text and time
*/

// (scanBlock, scanFound, dabTime and haveTime are in the WebDAB tab,
//  because the Commands tab uses them too.)

// During a scan we search one block each time round loop(),
// so the web page keeps working.
Station scanList[MAX_STATIONS];   // stations found so far in this scan

unsigned long lastRefresh = 0;   // when we last read the signal info (ms)

// ----------------------------------------------------------------------------
//  The DAB library calls this to send bytes to the shield over SPI.
//  Every DAB Shield sketch needs one.
// ----------------------------------------------------------------------------
void DABSpiMsg(unsigned char *data, uint32_t len)
{
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAB_CS_PIN, LOW);
  SPI.transfer(data, len);
  digitalWrite(DAB_CS_PIN, HIGH);
  SPI.endTransaction();
}

// The library calls this when new station text arrives.
// We don't need to do anything: the text waits in Dab.ServiceData
// until the web page asks for it.
void newStationText(void) {}

#ifdef DAB_DLPLUS
// The library calls this when the artist or title changes (DL+).
// Again nothing to do: they wait in Dab.Artist and Dab.Title.
// (DL+ is switched off on the UNO R3, which has too little memory.)
void newSong(void) {}
#endif

// ----------------------------------------------------------------------------
//  Start the DAB Shield
// ----------------------------------------------------------------------------
void radioStart()
{
  pinMode(DAB_CS_PIN, OUTPUT);
  digitalWrite(DAB_CS_PIN, HIGH);
  SPI.begin();

  Dab.setCallback(newStationText);
#ifdef DAB_DLPLUS
  Dab.setDLPlusCallback(newSong);
#endif
  Dab.speaker(SPEAKER_OUTPUT);   // the Pro's speaker amp (set in the WebDAB tab)
  Dab.begin(0);    // 0 = DAB  (1 would be FM)

  if (Dab.error != 0)
  {
    Serial.print(F("DAB Shield not found - error "));
    Serial.println(Dab.error);
    return;
  }
  Serial.print(Dab.Pro ? F("DAB Shield Pro: Si") : F("DAB Shield: Si"));
  Serial.print(Dab.PartNo);
  Serial.print(F(", firmware "));
  Serial.print(Dab.VerMajor); Serial.print('.');
  Serial.print(Dab.VerMinor); Serial.print('.');
  Serial.println(Dab.VerBuild);

  setTone();
  Dab.mono(monoSound);   // mono or stereo sound (saved setting)
}

// Bass, mid and treble (DAB Shield Pro only - the library ignores them otherwise)
void setTone()
{
  if (!Dab.Pro) return;
  Dab.bass(bass);
  Dab.mid(mid);
  Dab.treble(treble);
}

// ----------------------------------------------------------------------------
//  Play station number i from our list
// ----------------------------------------------------------------------------
void playStation(int16_t i)
{
  if (i < 0 || i >= numStations) return;

  current = i;
  Dab.vol(0);   // quiet while we retune, so there's no "blip"
  Dab.tuneservice(stations[i].freq, stations[i].sid, stations[i].comp);
  setVolume(volume);
  saveSettings(false);   // remember it (Storage tab)

  Serial.print(F("Playing: "));
  Serial.println(stations[i].label);
}

// Set the volume (0-63). Mute wins: muted means silent whatever the volume.
void setVolume(uint8_t v)
{
  volume = v & 0x3F;
  if (scanBlock >= 0) return;          // stay silent during a scan
  Dab.vol(muted ? 0 : volume);
}

// ----------------------------------------------------------------------------
//  Scanning
// ----------------------------------------------------------------------------
void startScan()
{
  if (scanBlock >= 0) return;   // already scanning
  Dab.vol(0);
  scanFound = 0;
  scanBlock = 0;
}

bool scanning()
{
  return scanBlock >= 0;
}

// Copy a station name, without the spaces on the end
void copyName(char *to, const char *from)
{
  memcpy(to, from, 16);
  to[16] = '\0';
  for (int8_t k = 15; k >= 0 && to[k] == ' '; k--) to[k] = '\0';
}

// Search one DAB block for stations
void scanOneBlock()
{
  Dab.tune((uint8_t)scanBlock);
  blockNames[scanBlock][0] = '\0';
  blockCharset[scanBlock] = Dab.EnsembleCharset;

  if (Dab.servicevalid())   // found a multiplex on this block?
  {
    copyName(blockNames[scanBlock], Dab.Ensemble);

    for (uint8_t s = 0; s < Dab.numberofservices && scanFound < MAX_STATIONS; s++)
    {
      // Only keep radio stations (some services are data, not audio)
      Dab.status(Dab.service[s].ServiceID, Dab.service[s].CompID);
      if (Dab.type != SERVICE_AUDIO) continue;

      // Skip it if we already found it on another block
      bool already = false;
      for (uint8_t k = 0; k < scanFound; k++)
        if (scanList[k].sid == Dab.service[s].ServiceID) already = true;
      if (already) continue;

      Station &st = scanList[scanFound++];
      st.freq = (uint8_t)scanBlock;
      st.sid  = Dab.service[s].ServiceID;
      st.comp = Dab.service[s].CompID;
      copyName(st.label, Dab.service[s].Label);
      st.charset = Dab.service[s].Charset;
    }
  }

  scanBlock++;
  if (scanBlock >= (int16_t)DAB_FREQS) finishScan();
}

// All blocks searched: the new list replaces the old one
void finishScan()
{
  // Keep playing the same station if it's still in the new list
  uint32_t oldSid = (current >= 0) ? stations[current].sid : 0;

  memcpy(stations, scanList, sizeof(Station) * scanFound);
  numStations = scanFound;
  current = -1;
  for (uint8_t k = 0; k < numStations; k++)
    if (stations[k].sid == oldSid) current = k;
  if (current < 0 && numStations > 0) current = 0;

  scanBlock = -1;
  listVersion++;
  saveSettings(true);   // Storage tab

  Serial.print(F("Scan finished: "));
  Serial.print(numStations);
  Serial.println(F(" stations"));

  if (current >= 0) playStation(current);
  else setVolume(volume);
}

// ----------------------------------------------------------------------------
//  Called from loop()
// ----------------------------------------------------------------------------
void radioUpdate()
{
  if (scanning())
  {
    scanOneBlock();
    return;
  }

  // Once a second, read the signal strength, audio info and time
  if (millis() - lastRefresh > 1000 && current >= 0)
  {
    lastRefresh = millis();
    Dab.status();
    // Note: Dab.time() returns false when it WORKS (true means it failed)
    haveTime = !Dab.time(&dabTime) && dabTime.Year >= 2020;
  }
}

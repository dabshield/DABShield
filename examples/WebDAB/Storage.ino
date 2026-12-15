/*
  Storage tab
  -----------
  Saves the station list, the last station and the volume in the
  Arduino's EEPROM, which keeps its contents when the power is off.
  So after a power cut the radio comes back on the station you had.

  What goes where in the EEPROM:
    0-3   a "magic number" that says the data is ours
    4     how many stations
    5     the station that was playing
    6     the volume
    7     mono (1) or stereo sound
    8...  the stations, then the multiplex name for each DAB block,
          then the character set of each multiplex name,
          then the tone settings (DAB Shield Pro)
*/

const uint32_t SAVED_MAGIC = 0x57444233;   // "WDB3" - change it to force a rescan
const int      SAVED_STATIONS = 8;
const int      SAVED_BLOCKNAMES = SAVED_STATIONS + MAX_STATIONS * sizeof(Station);
const int      SAVED_CHARSETS = SAVED_BLOCKNAMES + DAB_FREQS * 17;
const int      SAVED_TONE = SAVED_CHARSETS + DAB_FREQS;
const uint8_t  TONE_SAVED = 0xA5;          // marks the tone settings as saved
const int      SAVED_SIZE = SAVED_TONE + 8;  // how much EEPROM we use

// Write one byte, but only if it has changed (EEPROM wears out if written too often)
void storeByte(int address, uint8_t value)
{
  if (EEPROM.read(address) != value) EEPROM.write(address, value);
}

// The ESP32 has no real EEPROM: it keeps a copy in memory and only writes
// it to flash when we call EEPROM.commit(). The UNO R4 writes straight away.
void storageStart()
{
#if defined(ARDUINO_ARCH_ESP32)
  EEPROM.begin(SAVED_SIZE);
#endif
}

void storageCommit()
{
#if defined(ARDUINO_ARCH_ESP32)
  EEPROM.commit();     // only writes the flash if something changed
#endif
}

// Keep a tone setting in range (EEPROM that's never been written reads 0xFF)
int8_t toneLimit(int8_t v)
{
  return (v < -12 || v > 12) ? 0 : v;
}

void saveTone()
{
  storeByte(SAVED_TONE, TONE_SAVED);
  storeByte(SAVED_TONE + 1, (uint8_t)bass);
  storeByte(SAVED_TONE + 2, (uint8_t)mid);
  storeByte(SAVED_TONE + 3, (uint8_t)treble);
  storageCommit();
}

void loadTone()
{
  if (EEPROM.read(SAVED_TONE) != TONE_SAVED) return;   // never saved
  bass   = toneLimit((int8_t)EEPROM.read(SAVED_TONE + 1));
  mid    = toneLimit((int8_t)EEPROM.read(SAVED_TONE + 2));
  treble = toneLimit((int8_t)EEPROM.read(SAVED_TONE + 3));
}

// Save the settings. withStations = true also saves the whole station list
// (we only need that after a scan - EEPROM wears out if written too often).
void saveSettings(bool withStations)
{
  EEPROM.put(0, SAVED_MAGIC);
  storeByte(4, numStations);
  storeByte(5, current < 0 ? 0xFF : (uint8_t)current);
  storeByte(6, volume);
  storeByte(7, monoSound ? 1 : 0);

  if (withStations)
  {
    for (uint8_t i = 0; i < numStations; i++)
      EEPROM.put(SAVED_STATIONS + i * sizeof(Station), stations[i]);
    for (uint8_t b = 0; b < DAB_FREQS; b++)
    {
      EEPROM.put(SAVED_BLOCKNAMES + b * 17, blockNames[b]);
      storeByte(SAVED_CHARSETS + b, blockCharset[b]);
    }
  }
  storageCommit();
}

// Load the settings. If there's nothing saved, numStations stays 0.
void loadSettings()
{
  storageStart();
  loadTone();

  uint32_t magic;
  EEPROM.get(0, magic);
  if (magic != SAVED_MAGIC) return;   // nothing saved yet

  numStations = EEPROM.read(4);
  if (numStations > MAX_STATIONS) numStations = 0;

  uint8_t c = EEPROM.read(5);
  current = (c < numStations) ? c : -1;
  volume = EEPROM.read(6) & 0x3F;
  monoSound = (EEPROM.read(7) == 1);

  for (uint8_t i = 0; i < numStations; i++)
    EEPROM.get(SAVED_STATIONS + i * sizeof(Station), stations[i]);
  for (uint8_t b = 0; b < DAB_FREQS; b++)
  {
    EEPROM.get(SAVED_BLOCKNAMES + b * 17, blockNames[b]);
    blockNames[b][16] = '\0';
    blockCharset[b] = EEPROM.read(SAVED_CHARSETS + b);
  }
}

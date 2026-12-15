# DABShield Library User Guide

This guide shows how to use the DABShield library to build your own DAB and FM radio with an Arduino. Every function has a short example. Three complete sketches are included that you can copy, upload and listen to straight away.

Library version 2.2.0.

## Contents

1. [How DAB radio works, in one minute](#1-how-dab-radio-works-in-one-minute)
2. [Wiring and pins](#2-wiring-and-pins)
3. [Your first DAB radio](#3-your-first-dab-radio)
4. [Your first FM radio](#4-your-first-fm-radio)
5. [Function reference](#5-function-reference)
6. [Information the library gives you](#6-information-the-library-gives-you)
7. [Slideshow pictures](#7-slideshow-pictures)
8. [DAB channel table](#8-dab-channel-table)
9. [Problems and answers](#9-problems-and-answers)

---

## 1. How DAB radio works, in one minute

FM is simple: one frequency carries one station. DAB works differently.

- A DAB transmitter sends a **multiplex**, also called an **ensemble**. One multiplex carries a group of stations, often 10 to 25 of them, on a single frequency. For example, "BBC National DAB" carries every BBC national station.
- Each station in the multiplex is called a **service**.
- DAB frequencies have names, such as **12B** or **11D**. There are 38 of them, and the library numbers them 0 to 37 (see the [channel table](#8-dab-channel-table)).

Listening to a DAB station always takes two steps:

```cpp
Dab.tune((uint8_t)29);  // 1. tune to the multiplex on channel 12B (number 29)
Dab.set_service(0);     // 2. pick a station from that multiplex's list
```

When you tune, the library reads the list of stations and puts it in `Dab.service[]`. Stations can also send:
- a line of text, such as the song title (called **DLS**)
- pictures (called **slideshow**)

The library collects both for you.

For a fuller explanation in plain English, including what names like 11D and 12B mean, see [How DAB works](https://dabshield.com/how-dab-works.html) on dabshield.com.

---

## 2. Wiring and pins

Plug the DAB Shield into an Arduino UNO or UNO R4, or into a WeMos D1 R32 (ESP32). The shield uses these pins:

| What it does | UNO / UNO R4 | WeMos D1 R32 (ESP32) | Set by |
|---|---|---|---|
| SPI chip select | D8 | GPIO 12 | your sketch |
| SPI clock / MISO / MOSI | D13 / D12 / D11 | GPIO 18 / 19 / 23 | your sketch (`SPI.begin()`) |
| Interrupt from the radio | D2 | GPIO 26 | library |
| Radio reset | D7 | GPIO 14 | library |
| Radio power on | D6 | GPIO 27 | library |
| I2C for the audio processor / amplifier | SDA / SCL | GPIO 21 / 22 | library |

On some boards the SPI pins are only on the 6-pin ICSP header, for example Arduino Zero/M0 and Due. The DABApp and DABLCD examples show how to drive SPI from ordinary pins on those boards (`DAB_SPI_BITBANG`).

### The one function you must write: `DABSpiMsg()`

The library doesn't control the SPI bus itself. Instead, whenever it wants to talk to the radio chip, it calls a function called `DABSpiMsg()` in your sketch. That way your sketch decides which chip-select pin to use, and the same SPI bus can be shared with a display.

Copy this into every sketch:

```cpp
#include <SPI.h>
#include <DABShield.h>

#if defined(ARDUINO_ARCH_ESP32)
const byte DAB_CS = 12;     // WeMos D1 R32
#else
const byte DAB_CS = 8;      // UNO / UNO R4
#endif

void DABSpiMsg(unsigned char *data, uint32_t len)
{
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAB_CS, LOW);
  SPI.transfer(data, len);  // sends data[] and puts the reply back in data[]
  digitalWrite(DAB_CS, HIGH);
  SPI.endTransaction();
}
```

Then, in `setup()`, before anything else that uses the radio:

```cpp
  pinMode(DAB_CS, OUTPUT);
  digitalWrite(DAB_CS, HIGH);
  SPI.begin();
```

You never call `DABSpiMsg()` yourself; the library does.

---

## 3. Your first DAB radio

This sketch searches every DAB channel, stops at the first multiplex it finds, prints the list of stations, and plays the first one. It prints the station's text as it arrives. Upload it, open the Serial Monitor at 115200 baud, and plug in headphones or speakers.

```cpp
#include <SPI.h>
#include <DABShield.h>

#if defined(ARDUINO_ARCH_ESP32)
const byte DAB_CS = 12;     // WeMos D1 R32: the shield's D8 is GPIO12
#else
const byte DAB_CS = 8;      // UNO / UNO R4
#endif

DAB Dab;                    // the radio

// The library calls this whenever it needs to talk to the radio chip.
void DABSpiMsg(unsigned char *data, uint32_t len)
{
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAB_CS, LOW);
  SPI.transfer(data, len);  // sends data[] and puts the reply back in data[]
  digitalWrite(DAB_CS, HIGH);
  SPI.endTransaction();
}

// The library calls this when the station sends new text.
void NewText()
{
  Serial.print(F("Text: "));
  Serial.println(Dab.ServiceData);
}

void setup()
{
  Serial.begin(115200);
  while (!Serial) {}

  pinMode(DAB_CS, OUTPUT);
  digitalWrite(DAB_CS, HIGH);
  SPI.begin();

  Dab.setCallback(NewText);
  Dab.begin();              // start in DAB mode
  if (Dab.error != 0)
  {
    Serial.println(F("DAB Shield not found - check it is plugged in"));
    while (true) {}
  }
  Dab.vol(40);              // 0 = silent, 63 = loudest

  // Try every DAB channel until we find one with stations on it.
  for (uint8_t ch = 0; ch < DAB_FREQS; ch++)
  {
    Dab.tune(ch);
    if (Dab.servicevalid() && Dab.numberofservices > 0)
    {
      Serial.print(F("Found "));
      Serial.print(Dab.Ensemble);
      Serial.print(F(" at "));
      Serial.print(Dab.freq_khz(ch));
      Serial.println(F(" kHz"));
      break;
    }
  }

  if (Dab.numberofservices == 0)
  {
    Serial.println(F("No DAB found - check the aerial"));
    while (true) {}
  }

  for (uint8_t i = 0; i < Dab.numberofservices; i++)
  {
    Serial.print(i);
    Serial.print(F(": "));
    Serial.println(Dab.service[i].Label);
  }

  Dab.set_service(0);       // play the first station in the list
  Serial.print(F("Playing "));
  Serial.println(Dab.service[0].Label);
}

void loop()
{
  Dab.task();               // must be called all the time: it collects the text
}
```

What to notice:
- `Dab.begin()` powers up the radio chip and loads its firmware. It takes about a second.
- `Dab.tune(ch)` tunes to a multiplex and fills in `Dab.Ensemble`, `Dab.numberofservices` and `Dab.service[]`.
- `Dab.set_service(0)` starts the audio.
- `Dab.task()` in `loop()` is what makes the text arrive. If `loop()` is busy elsewhere for a long time (for example with long `delay()` calls), text and pictures are missed.

---

## 4. Your first FM radio

The same shield is also an FM radio with RDS (the station name and text on FM). Type `u` or `d` in the Serial Monitor to search up or down.

```cpp
#include <SPI.h>
#include <DABShield.h>

#if defined(ARDUINO_ARCH_ESP32)
const byte DAB_CS = 12;
#else
const byte DAB_CS = 8;
#endif

DAB Dab;

void DABSpiMsg(unsigned char *data, uint32_t len)
{
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAB_CS, LOW);
  SPI.transfer(data, len);
  digitalWrite(DAB_CS, HIGH);
  SPI.endTransaction();
}

// Called when the RDS name or text changes.
void RdsChanged()
{
  Serial.print(Dab.ps);           // station name, 8 characters
  Serial.print(F("  "));
  Serial.println(Dab.ServiceData); // radio text
}

void ShowFrequency()
{
  Serial.print(Dab.freq / 100);    // freq is in 10 kHz steps: 9380 = 93.80 MHz
  Serial.print('.');
  Serial.print((Dab.freq % 100) / 10);
  Serial.println(F(" MHz"));
}

void setup()
{
  Serial.begin(115200);
  while (!Serial) {}

  pinMode(DAB_CS, OUTPUT);
  digitalWrite(DAB_CS, HIGH);
  SPI.begin();

  Dab.setCallback(RdsChanged);
  Dab.begin(1);                    // 1 = FM
  Dab.vol(40);

  Dab.tune((uint16_t)9380);        // 93.80 MHz
  ShowFrequency();
}

void loop()
{
  Dab.task();

  if (Serial.available())
  {
    char c = Serial.read();
    if (c == 'u') { Dab.seek(1, 1); ShowFrequency(); }  // seek up, wrap round
    if (c == 'd') { Dab.seek(0, 1); ShowFrequency(); }  // seek down
  }
}
```

> **`tune()` does two jobs.** Given a `uint8_t`, it tunes a DAB channel. Given a `uint16_t`, it tunes FM. A plain number such as `Dab.tune(29)` won't compile, because the compiler can't tell which one you mean. Write `Dab.tune((uint8_t)29)` for DAB and `Dab.tune((uint16_t)9380)` for FM. A variable declared as `uint8_t` or `uint16_t` works without the brackets.

---

## 5. Function reference

In the examples, `Dab` is the radio object, created once at the top of the sketch:

```cpp
DAB Dab;
```

### Quick reference

All the functions on one screen. Click a name for its full explanation and an example.

| Function | What it does |
|---|---|
| **Starting** | |
| [`Dab.begin()`](#dabbegin--dabbeginband) | Start the radio in DAB mode; `Dab.begin(1)` for FM |
| [`Dab.begin(band, int, reset, power)`](#dabbeginband-interruptpin-resetpin-powerpin) | The same, with your own control pins |
| [`Dab.end()`](#dabend) | Switch the radio off |
| [`Dab.task()`](#dabtask) | Call all the time in `loop()`: collects text and pictures |
| **DAB** | |
| [`Dab.tune((uint8_t)channel)`](#dabtunechannel-dab) | Tune a multiplex, channel 0–37, and read its station list |
| [`Dab.servicevalid()`](#dabservicevalid) | `true` if there's a usable DAB signal |
| [`Dab.set_service(number)`](#dabset_servicenumber) | Play a station from the list |
| [`Dab.tuneservice(channel, serviceID, compID)`](#dabtuneservicechannel-serviceid-componentid) | Go straight to a saved station (presets) |
| [`Dab.freq_khz(channel)`](#dabfreq_khzchannel) | A channel's frequency in kHz |
| **FM** | |
| [`Dab.tune((uint16_t)frequency)`](#dabtunefrequency-fm) | Tune FM, in 10 kHz steps (9380 = 93.8 MHz) |
| [`Dab.seek(direction, wrap)`](#dabseekdirection-wrap) | Search up (1) or down (0) for the next station |
| **Information** | |
| [`Dab.status()`](#dabstatus) | Update the signal and audio variables |
| [`Dab.status(serviceID, compID)`](#dabstatusserviceid-componentid) | The same, for a particular station |
| [`Dab.time(&t)`](#dabtimet) | Read the DAB date and time (UTC). Returns `false` when it worked |
| **Sound** | |
| [`Dab.vol(level)`](#dabvollevel) | Volume, 0 to 63 |
| [`Dab.mute(left, right)`](#dabmuteleft-right) | Mute either channel |
| [`Dab.mono(on)`](#dabmonoon) | Mono or stereo |
| [`Dab.speaker(output)`](#dabspeakeroutput-dab-shield-v3-only) | v3 only: `SPEAKER_NONE`, `SPEAKER_STEREO` or `SPEAKER_DIFF` |
| [`Dab.bass()`, `mid()`, `treble()`](#dabbasslevel-dabmidlevel-dabtreblelevel-dab-shield-v3-only) | v3 only: tone, −12 to +12 |
| [`Dab.digitalouput(on)`](#dabdigitalouputon-boards-before-v3-only) | Boards before v3: I2S digital audio output |
| **Text** | |
| [`Dab.printText(out, text, charset, format)`](#dabprinttextout-text-charset-format) | Print station names and text with the right letters (ü, é, ß…) |
| [`Dab.convertText(dest, size, text, charset, format)`](#dabconverttextdest-size-text-charset-format) | The same, into a char array of your own |
| **Callbacks** | |
| [`Dab.setCallback(function)`](#dabsetcallbackfunction) | Your function is called when new text or RDS arrives |
| [`Dab.setDLPlusCallback(function)`](#dabsetdlpluscallbackfunction-not-on-the-original-uno) | Not on the original UNO: called when the song title or artist changes |
| [`Dab.slideshow(buffer, size, function)`](#7-slideshow-pictures) | Your function is called with each slideshow picture |
| **Your sketch provides** | |
| [`DABSpiMsg(data, len)`](#the-one-function-you-must-write-dabspimsg) | Sends bytes to the radio chip over SPI |

And the variables you can read, e.g. `Dab.Ensemble` (full details in [section 6](#6-information-the-library-gives-you)):

| Group | Variables |
|---|---|
| [Multiplex and stations](#the-multiplex-and-its-stations-dab) | `Ensemble`, `EnsembleID`, `ECC`, `freq_index`, `numberofservices`, `service[n].Label`, `service[n].ServiceID`, `service[n].CompID`, `EnsembleCharset`, `service[n].Charset` |
| [Text](#text) | `ServiceData`, `ServiceDataCharset`, `Title`, `Artist`, `ps`, `pi`, `pty` |
| [Signal and audio](#signal-and-audio-updated-by-status) | `signalstrength`, `snr`, `quality`, `valid`, `freq`, `bitrate`, `samplerate`, `dabplus`, `mode`, `type` |
| [FM clock](#dabtimet) | `Year`, `Months`, `Days`, `Hours`, `Minutes` |
| [The radio](#the-radio-itself) | `error`, `Pro`, `PartNo`, `VerMajor`, `VerMinor`, `VerBuild`, `LibMajor`, `LibMinor` |

### Starting and stopping

#### `Dab.begin()` / `Dab.begin(band)`

Powers up the radio chip and loads its firmware. Call it once in `setup()`, after `SPI.begin()`.

| `band` | Mode |
|---|---|
| `0` (or no value) | DAB |
| `1` | FM |

```cpp
Dab.begin();      // DAB
Dab.begin(1);     // FM
```

To switch between DAB and FM later, call `begin()` again with the other band. It restarts the chip (about a second).

`begin()` also checks for the audio processor and speaker amplifier (every DAB Shield v3 has them; earlier boards don't) and sets `Dab.Pro` to `true` if it finds them. The name `Pro` dates from when a separate Pro version was planned. Afterwards, `Dab.error` is `0` if all went well.

```cpp
Dab.begin();
if (Dab.error != 0)
{
  Serial.println(F("Radio did not start"));
}
if (Dab.Pro)
{
  Serial.println(F("Audio processor and amplifier found"));
}
```

#### `Dab.begin(band, interruptPin, resetPin, powerPin)`

The same, but for when you've wired the shield's interrupt, reset and power pins to different Arduino pins (see [Wiring and pins](#2-wiring-and-pins)). The chip-select pin is set in your `DABSpiMsg()`, not here.

```cpp
Dab.begin(0, 3, 7, 6);   // DAB; interrupt on D3, reset on D7, power on D6
```

#### `Dab.end()`

Switches the radio chip off to save power. Call `begin()` to start it again.

```cpp
Dab.end();
```

#### `Dab.task()`

Collects the station text, RDS and pictures from the radio, and calls your callback functions when something new arrives. Put it in `loop()` and keep `loop()` moving.

```cpp
void loop()
{
  Dab.task();
  // ... the rest of your loop, without long delays
}
```

### DAB tuning

#### `Dab.tune(channel)` (DAB)

Tunes to a DAB multiplex. `channel` is a number from 0 to 37, not a frequency; see the [channel table](#8-dab-channel-table). For example, 12B is channel 29.

When it finishes, these are filled in:
- `Dab.Ensemble`: the multiplex name, e.g. "BBC National DAB"
- `Dab.numberofservices`: how many stations it carries
- `Dab.service[]`: the stations themselves
- `Dab.EnsembleID` and `Dab.ECC`: the multiplex's identity numbers

If nothing is on that channel, `numberofservices` is `0`.

```cpp
Dab.tune((uint8_t)29);            // 12B
Serial.println(Dab.Ensemble);
Serial.println(Dab.numberofservices);
```

The station list is sorted A to Z. So `service[3]` is always the same station on a given multiplex, unless the broadcaster adds or removes stations.

#### `Dab.servicevalid()`

Returns `true` if the radio is receiving a usable DAB signal on the current channel. It's useful when scanning:

```cpp
for (uint8_t ch = 0; ch < DAB_FREQS; ch++)
{
  Dab.tune(ch);
  if (Dab.servicevalid())
  {
    Serial.print(F("Multiplex on channel "));
    Serial.print(ch);
    Serial.print(F(": "));
    Serial.println(Dab.Ensemble);
  }
}
```

#### `Dab.set_service(number)`

Plays a station from the current multiplex's list. `number` is its position in `Dab.service[]`: 0, 1, 2 and so on. Always tune first, and check that the number is less than `Dab.numberofservices`.

```cpp
Dab.tune((uint8_t)29);
if (Dab.numberofservices > 2)
{
  Dab.set_service(2);             // third station in the list
}
```

#### `Dab.tuneservice(channel, serviceID, componentID)`

Goes straight to a station you saved earlier, for example a preset in EEPROM. It's quicker than `tune()` followed by `set_service()` because it skips reading the station list. Save these three values while a station is playing:

```cpp
// saving a preset
uint8_t  presetChannel = Dab.freq_index;
uint32_t presetService = Dab.service[2].ServiceID;
uint32_t presetComp    = Dab.service[2].CompID;

// recalling it later
Dab.tuneservice(presetChannel, presetService, presetComp);
```

Save the IDs, not the list position. IDs never change, but a list position can shift if a station is added to the multiplex.

> **Note:** after `tuneservice()`, `Dab.service[]` and `Dab.Ensemble` are empty, because the list wasn't read. If you need the list as well, use `tune()` then `set_service()`.

#### `Dab.freq_khz(channel)`

Returns a DAB channel's frequency in kHz, or `0` if the number is not a valid channel.

```cpp
Serial.println(Dab.freq_khz(29));   // 225648 (12B is 225.648 MHz)
```

`DAB_FREQS` is the number of channels (38).

### FM tuning

#### `Dab.tune(frequency)` (FM)

Tunes FM. The frequency is in steps of 10 kHz: **multiply MHz by 100**. So 87.5 MHz is `8750`, 93.8 MHz is `9380` and 107.9 MHz is `10790`. Call `Dab.begin(1)` first.

```cpp
Dab.tune((uint16_t)9380);           // 93.8 MHz
```

The RDS name and text are cleared when you tune, then fill in as they arrive.

#### `Dab.seek(direction, wrap)`

Searches for the next FM station and stops on it.
- `direction`: `1` = up, `0` = down.
- `wrap`: `1` = jump to the other end of the band when the end is reached; `0` = stop at the end.

It returns `true` if it found a station. The new frequency is in `Dab.freq`.

```cpp
if (Dab.seek(1, 1))
{
  Serial.println(Dab.freq);         // e.g. 9380
}
```

### Signal and station information

#### `Dab.status()`

Reads the latest signal and audio details into the `Dab` variables:

- **DAB:** `signalstrength`, `snr`, `quality`, `bitrate`, `samplerate`, `mode`, `dabplus`, `type` and `pty` for the station that's playing. Always returns `true`.
- **FM:** `signalstrength`, `snr`, `freq` and `valid`. Returns `true` if there's a station.

Call it now and then, e.g. once a second, not on every pass of `loop()`.

```cpp
Dab.status();
Serial.print(F("Signal "));
Serial.print(Dab.signalstrength);
Serial.print(F(" dBuV, quality "));
Serial.print(Dab.quality);
Serial.print(F("%, "));
Serial.print(Dab.bitrate);
Serial.println(Dab.dabplus ? F(" kbit/s DAB+") : F(" kbit/s DAB"));
```

#### `Dab.status(serviceID, componentID)`

The DAB version of `status()` for a particular station, rather than the one last chosen. Returns `false` in FM mode.

```cpp
Dab.status(Dab.service[0].ServiceID, Dab.service[0].CompID);
```

#### `Dab.time(&t)`

Reads the date and time broadcast on DAB into a `DABTime`. The time is UTC, so add an hour during British Summer Time.

> **Watch out:** `time()` returns `false` when it **worked**. It's an old quirk, kept so that existing sketches don't break.

```cpp
DABTime t;
if (Dab.time(&t) == false)          // false = success
{
  char text[20];
  sprintf(text, "%02d/%02d/%04d %02d:%02d", t.Days, t.Months, t.Year, t.Hours, t.Minutes);
  Serial.println(text);
}
```

On FM, the RDS clock arrives by itself in `Dab.Year`, `Dab.Months`, `Dab.Days`, `Dab.Hours` and `Dab.Minutes`, already converted to local time.

### Sound

#### `Dab.vol(level)`

Sets the volume from `0` (silent) to `63` (loudest).

```cpp
Dab.vol(40);
```

#### `Dab.mute(left, right)`

Mutes the left and/or right channel. `true` = muted.

```cpp
Dab.mute(true, true);     // silence
Dab.mute(false, false);   // sound back on
```

#### `Dab.mono(on)`

`true` mixes both channels into mono; `false` gives stereo. Mono can help on a weak FM station.

```cpp
Dab.mono(true);
```

#### `Dab.speaker(output)` (DAB Shield v3 only)

Chooses how the built-in 1 W class-D amplifier drives the speakers:

| Value | Use |
|---|---|
| `SPEAKER_NONE` | speakers off (headphones only) |
| `SPEAKER_STEREO` | two speakers, left and right |
| `SPEAKER_DIFF` | one speaker driven from both outputs, for more volume |

```cpp
Dab.speaker(SPEAKER_STEREO);
```

#### `Dab.bass(level)`, `Dab.mid(level)`, `Dab.treble(level)` (DAB Shield v3 only)

Tone controls, from `-12` to `+12`. `0` is flat.

Older boards (v2.x and earlier) have no speaker amplifier or tone controls, so `speaker()`, `bass()`, `mid()` and `treble()` do nothing on them. Your sketch still works unchanged, and `vol()` works on every board.

```cpp
Dab.bass(6);
Dab.treble(-3);
```

#### `Dab.digitalouput(on)` (boards before v3 only)

On boards before v3, turns on the digital audio (I2S) output on the shield's 4-pin header, for an external DAC or amplifier. (The spelling `digitalouput` is how the function has always been named.)

On a DAB Shield v3 you don't need it, and it does nothing: the 4-pin I2S connector always carries the digital audio, on its way from the radio chip to the audio processor.

```cpp
Dab.digitalouput(true);
```

### Letters and accents

Stations send names and text in one of a few character sets. Most UK stations use the older EBU Latin set; many others use UTF-8. If you print the text without converting it, letters such as ü, é or ß can come out as wrong symbols.

The library remembers which character set goes with each piece of text (`Dab.EnsembleCharset`, `Dab.service[n].Charset`, `Dab.ServiceDataCharset`). These two functions turn the text into what your display needs:

| Format | Use it for |
|---|---|
| `DAB_TEXT_UTF8` (the default) | the Serial Monitor, web pages, displays with UTF-8 fonts |
| `DAB_TEXT_PLAIN` | displays with plain letters only, such as most small LCDs and Adafruit GFX fonts: ü → u, ß → ss, € → EUR |
| `DAB_TEXT_EBU` | one byte per letter: ASCII plus the EBU Latin codes 0x80–0xFF, for your own table of display characters (DABLCD does this for its accented letters) |

#### `Dab.printText(out, text, charset, format)`

Prints straight to anything that can print: `Serial`, an LCD, a colour screen. It needs no extra memory, so it suits the original UNO.

```cpp
Dab.printText(Serial, Dab.ServiceData, Dab.ServiceDataCharset);
Dab.printText(lcd, Dab.service[i].Label, Dab.service[i].Charset, DAB_TEXT_PLAIN);
```

FM text (RDS) uses the same EBU Latin letters: `Dab.printText(Serial, Dab.ps, DAB_CHARSET_EBU);`

#### `Dab.convertText(dest, size, text, charset, format)`

The same, into a char array of your own. It never writes more than `size` bytes (including the final `'\0'`) and never cuts a letter in half. It returns the length of the new text.

```cpp
char name[17];
Dab.convertText(name, sizeof(name), Dab.Ensemble, Dab.EnsembleCharset, DAB_TEXT_PLAIN);
tft.drawString(name, 20, 20);
```

Tip: don't change `Dab.ServiceData` itself, for example to remove spaces. Convert it into your own array and change that: the library still needs the original for DL+.

### Callbacks: being told when something arrives

#### `Dab.setCallback(function)`

Gives the library a function of yours to call when:
- **DAB:** the station sends new text (`Dab.ServiceData`)
- **FM:** the RDS name or text changes (`Dab.ps`, `Dab.ServiceData`, `Dab.pi`, `Dab.pty`)

The function is called from inside `Dab.task()`, so it's safe to print or update a display there. Keep it short.

```cpp
void NewText()
{
  Serial.println(Dab.ServiceData);
}

void setup()
{
  // ... SPI set up ...
  Dab.setCallback(NewText);
  Dab.begin();
}
```

#### `Dab.setDLPlusCallback(function)` (not on the original UNO)

Many stations add DL+ tags to their text. The tags mark which part of the text is the song title and which part is the artist. The library puts them in `Dab.Title` and `Dab.Artist`, and calls your function when either one changes.

Both are always UTF-8. They are empty when the station doesn't send DL+, and they are cleared during news or talk, when the station says no song is playing.

```cpp
void NowPlaying()
{
  Serial.print(Dab.Artist);
  Serial.print(" - ");
  Serial.println(Dab.Title);
}

void setup()
{
  // ... SPI set up ...
  Dab.setCallback(NewText);
  Dab.setDLPlusCallback(NowPlaying);
  Dab.begin();
}
```

DL+ needs about 140 bytes of memory, more than the original UNO can spare, so it is left out there. If your sketch must also build for the original UNO, put the DL+ parts between `#ifdef DAB_DLPLUS` and `#endif`.

#### `Dab.slideshow(buffer, size, function)`

See [Slideshow pictures](#7-slideshow-pictures).

---

## 6. Information the library gives you

These are ordinary variables inside `Dab`: read them directly, e.g. `Dab.Ensemble`.

### The multiplex and its stations (DAB)

| Variable | What it holds | Example |
|---|---|---|
| `Ensemble` | multiplex name (16 characters) | `"BBC National DAB"` |
| `EnsembleID` | multiplex identity number | `0xCE15` |
| `ECC` | country code (UK = `0xE1`) | `0xE1` |
| `freq_index` | channel number currently tuned | `29` |
| `numberofservices` | how many stations are in `service[]` | `15` |
| `service[n].Label` | station name (16 characters) | `"BBC Radio 2"` |
| `service[n].ServiceID` | station identity, for presets | |
| `service[n].CompID` | component identity, for presets | |
| `service[n].Freq` | channel number of the station | |
| `EnsembleCharset` | character set of `Ensemble` (see [Letters and accents](#letters-and-accents)) | `DAB_CHARSET_EBU` |
| `service[n].Charset` | character set of the station name | `DAB_CHARSET_UTF8` |

The list holds up to 24 stations on the original UNO (to save memory) and 32 on other boards.

### Text

| Variable | What it holds |
|---|---|
| `ServiceData` | DAB: the station's text (DLS). FM: the RDS radio text |
| `ServiceDataCharset` | DAB: character set of `ServiceData` (FM text is always EBU Latin). See [Letters and accents](#letters-and-accents) |
| `Title`, `Artist` | DAB: song title and artist from DL+, always UTF-8 (not on the original UNO) |
| `ps` | FM: RDS station name (8 characters) |
| `pi` | FM: RDS station identity code |
| `pty` | programme type, 0–31 (e.g. 1 = News, 10 = Pop Music, 14 = Serious Classical) |

### Signal and audio (updated by `status()`)

| Variable | What it holds |
|---|---|
| `signalstrength` | signal level in dBµV |
| `snr` | signal-to-noise ratio in dB |
| `quality` | DAB only: reception quality in %. Below about 25% the sound breaks up |
| `valid` | FM: `true` if a station is tuned |
| `freq` | FM: current frequency in 10 kHz steps |
| `bitrate` | DAB: audio bit rate in kbit/s, e.g. 128 |
| `samplerate` | DAB: audio sample rate in Hz, e.g. 48000 |
| `dabplus` | DAB: `true` for DAB+, `false` for older DAB |
| `mode` | DAB: `MONO`, `STEREO`, `JOINT_STEREO` or `DUAL` |
| `type` | DAB: `SERVICE_AUDIO` or `SERVICE_DATA` |

### The radio itself

| Variable | What it holds |
|---|---|
| `error` | `0` if the last command worked; `0x80` = timed out or bad channel number |
| `Pro` | `true` when the board has the audio processor and amplifier (every v3 board) |
| `PartNo` | radio chip, e.g. `4684` |
| `VerMajor`, `VerMinor`, `VerBuild` | radio chip firmware version |
| `LibMajor`, `LibMinor` | library version |

---

## 7. Slideshow pictures

Some DAB stations send pictures alongside the audio: album covers, presenter photos or logos. The library puts each picture together and hands it to your function as a JPEG or PNG file in memory. Drawing it is up to your sketch. The **DABSlideShow** example does this on a 480 × 320 colour screen.

Pictures can be up to about 50 KB, so this needs a board with plenty of memory, such as the ESP32 (it won't fit on the original UNO).

```cpp
uint8_t picture[50 * 1024];        // pictures are put together in here

void NewPicture(uint8_t *image, uint32_t size, ImageType type)
{
  Serial.print(type == DAB_JPEG ? F("JPEG ") : F("PNG "));
  Serial.print(size);
  Serial.println(F(" bytes"));
  // Draw it now: the next picture reuses the same buffer.
}

void setup()
{
  // ... SPI set up ...
  Dab.slideshow(picture, sizeof(picture), NewPicture);
  Dab.begin();
}
```

How it works:
- Call `slideshow()` once, before tuning. Pass your buffer, its size and your function.
- `type` is `DAB_JPEG` or `DAB_PNG`.
- A picture bigger than the buffer is skipped.
- Your function is called from inside `Dab.task()`. Draw or copy the picture before returning, because the next one uses the same buffer.

Not every station sends pictures; many in the UK send none at all.

---

## 8. DAB channel table

The number to give `tune()` for each DAB channel:

| No. | Channel | MHz | No. | Channel | MHz |
|---|---|---|---|---|---|
| 0 | 5A | 174.928 | 19 | 9D | 208.064 |
| 1 | 5B | 176.640 | 20 | 10A | 209.936 |
| 2 | 5C | 178.352 | 21 | 10B | 211.648 |
| 3 | 5D | 180.064 | 22 | 10C | 213.360 |
| 4 | 6A | 181.936 | 23 | 10D | 215.072 |
| 5 | 6B | 183.648 | 24 | 11A | 216.928 |
| 6 | 6C | 185.360 | 25 | 11B | 218.640 |
| 7 | 6D | 187.072 | 26 | 11C | 220.352 |
| 8 | 7A | 188.928 | 27 | 11D | 222.064 |
| 9 | 7B | 190.640 | 28 | 12A | 223.936 |
| 10 | 7C | 192.352 | 29 | 12B | 225.648 |
| 11 | 7D | 194.064 | 30 | 12C | 227.360 |
| 12 | 8A | 195.936 | 31 | 12D | 229.072 |
| 13 | 8B | 197.648 | 32 | 13A | 230.784 |
| 14 | 8C | 199.360 | 33 | 13B | 232.496 |
| 15 | 8D | 201.072 | 34 | 13C | 234.208 |
| 16 | 9A | 202.928 | 35 | 13D | 235.776 |
| 17 | 9B | 204.640 | 36 | 13E | 237.488 |
| 18 | 9C | 206.352 | 37 | 13F | 239.200 |

In the UK, BBC National DAB is on 12B (29) everywhere, and the two national commercial multiplexes are mostly on 11D (27) and 11A (24). Local multiplexes vary by area. Search "DAB coverage" with your postcode to see which ones reach you.

---

## 9. Problems and answers

**"undefined reference to DABSpiMsg" when compiling**
Your sketch is missing the `DABSpiMsg()` function. Copy it from [Wiring and pins](#2-wiring-and-pins).

**`Dab.error` isn't 0 after `begin()`**
The library can't talk to the radio chip. Check that:
- the shield is pushed fully home
- `DAB_CS` matches your board (8 on an UNO, 12 on an ESP32)
- `SPI.begin()` is called before `Dab.begin()`

**No DAB stations found**
Fit the aerial and stand it upright, near a window if possible. DAB needs a better signal than FM. Scan all channels 0 to 37 rather than guessing.

**"call of overloaded 'tune(int)' is ambiguous" when compiling**
A plain number doesn't say whether you mean DAB or FM. Write `Dab.tune((uint8_t)29)` for DAB and `Dab.tune((uint16_t)9380)` for FM.

**Accented letters show as wrong symbols**
Print the text with [`Dab.printText()`](#dabprinttextout-text-charset-format) or [`Dab.convertText()`](#dabconverttextdest-size-text-charset-format) and the matching character set, rather than printing `Dab.ServiceData` or a label directly.

**No text or pictures arrive**
- `Dab.task()` must be called often from `loop()`; avoid long `delay()` calls.
- Call `setCallback()` and `slideshow()` before tuning.
- Not every station sends text or pictures.

**`time()` seems to fail**
It returns `false` when it worked (see [`Dab.time()`](#dabtimet)).

**The sound breaks up**
Check `Dab.quality` after `Dab.status()`. Below about 25% the signal is too weak: move the aerial.

---

More help, wiring diagrams and projects: [dabshield.com](https://www.dabshield.com/). The examples installed with the library (File → Examples → DABShield) are complete working radios: DABApp (serial console), DABLCD (character LCD), DABSlideShow and HybridRadio (colour touch screens).

////////////////////////////////////////////////////////////
// DAB Shield Example App
// AVIT Research Ltd
// v0.1 11/05/2017 - initial release
// v0.2 09/10/2017 - support for M0 etc.
// v0.3 17/10/2017 - Added Max Services to prevent overflow (Library only)
// v0.4 20/11/2017 - Added Version Info
// v0.5 23/11/2017 - Added More 'Getting Started' Debugging
// v0.6 23/11/2017 - support for Due etc.
// v0.7 27/11/2017 - Added Get Time support
// v0.8 06/12/2017 - Added FM/RDS Functionality
// v0.9 05/09/2019 - Enhanced FM functionality (seek/scan)
// v1.0 23/09/2020 - Added ESP32 D1 R32 Support
// v1.1 11/12/2020 - Added DAB Status, Mono and Mute
// v1.2 01/11/2021 - Added DAB Service Type, Dab/Dab+
// v2.0 27/02/2025 - Added Support for DAB Shield Pro
// v2.1 11/12/2026 - Station text no longer mixes with the prompt, status fixes
//                   (sample rate on UNO, quality %, kbps), works with DABApp.html (DABApp Console)
// v2.2 15/12/2026 - ESP32: sends an invisible NUL every 10 ms, which stops some boards' USB
//                   chips flooding the screen with repeated old text when the port is reopened
///////////////////////////////////////////////////////////

/*********  DAB SHIELD V3.0 **********/
// Setup up Speaker output.
#define SPEAKER_OUTPUT  SPEAKER_STEREO  //SPEAKER_NONE, SPEAKER_DIFF, SPEAKER_STEREO
// Note: SPEAKER_DIFF drives one speaker across both amp outputs (louder) - that speaker plays the
// LEFT channel only, so also use mono for the full sound. Headphones are not affected by this setting.

#include <SPI.h>
#include <DABShield.h>

//In order to compile for the UNO, all strings are put into flash (PROGRAM MEMORY)
const char pty_0[] PROGMEM =  "None";
const char pty_1[] PROGMEM =  "News";
const char pty_2[] PROGMEM =  "Current affairs";
const char pty_3[] PROGMEM =  "Information";
const char pty_4[] PROGMEM =  "Sport";
const char pty_5[] PROGMEM =  "Education";
const char pty_6[] PROGMEM =  "Drama";
const char pty_7[] PROGMEM =  "Culture";
const char pty_8[] PROGMEM =  "Science";
const char pty_9[] PROGMEM =  "Varied";
const char pty_10[] PROGMEM =  "Pop music";
const char pty_11[] PROGMEM =  "Rock music";
const char pty_12[] PROGMEM =  "Easy listening music";
const char pty_13[] PROGMEM =  "Light classical";
const char pty_14[] PROGMEM =  "Serious classical";
const char pty_15[] PROGMEM =  "Other music";
const char pty_16[] PROGMEM =  "Weather";
const char pty_17[] PROGMEM =  "Finance";
const char pty_18[] PROGMEM =  "Children’s programmes";
const char pty_19[] PROGMEM =  "Social Affairs";
const char pty_20[] PROGMEM =  "Religion";
const char pty_21[] PROGMEM =  "Phone In";
const char pty_22[] PROGMEM =  "Travel";
const char pty_23[] PROGMEM =  "Leisure";
const char pty_24[] PROGMEM =  "Jazz music";
const char pty_25[] PROGMEM =  "Country music";
const char pty_26[] PROGMEM =  "National music";
const char pty_27[] PROGMEM =  "Oldies music";
const char pty_28[] PROGMEM =  "Folk music";
const char pty_29[] PROGMEM =  "Documentary";
const char pty_30[] PROGMEM =  "Alarm test";
const char pty_31[] PROGMEM =  "Alarm";
const char *const pty[] PROGMEM = {pty_0,pty_1,pty_2,pty_3,pty_4,pty_5,pty_6,pty_7,pty_8,pty_9,pty_10,pty_11,pty_12,pty_13,pty_14,pty_15,pty_16,pty_17,pty_18,pty_19,pty_20,pty_21,pty_22,pty_23,pty_24,pty_25,pty_26,pty_27,pty_28,pty_29,pty_30,pty_31};

const char mode_0[] PROGMEM = "Dual";
const char mode_1[] PROGMEM = "Mono";
const char mode_2[] PROGMEM = "Stereo";
const char mode_3[] PROGMEM = "Joint Stereo";
const char *const audiomode[] PROGMEM = {mode_0,mode_1,mode_2,mode_3};

//#define DAB_SPI_BITBANG
//#define ANALOG_VOLUME

#ifdef ARDUINO_ARCH_SAMD
#define Serial SerialUSB
//Comment out the following line if using the ICSP connector (and modified DABShield).
#define DAB_SPI_BITBANG
#endif

#ifdef ARDUINO_ARCH_SAM
#define Serial SerialUSB
//Comment out the following line if using the ICSP connector (and modified DABShield).
#define DAB_SPI_BITBANG
#endif

DAB Dab;
//SPI Ports for BIT
#if defined(ARDUINO_ARCH_ESP32)
const byte slaveSelectPin = 12;
#else
const byte slaveSelectPin = 8;
#endif

#ifdef DAB_SPI_BITBANG
#if defined(ARDUINO_ARCH_ESP32)
const byte SCKPin = 18;
const byte MISOPin = 19;
const byte MOSIPin = 23;
#else
const byte SCKPin = 13;
const byte MISOPin = 12;
const byte MOSIPin = 11;
#endif
#endif

bool dabmode = true;
DABTime dabtime;
uint8_t vol = 63;
uint8_t service = 0;
bool serviceSelected = false;   // false after tune/scan until you pick a service
uint8_t freq = 0;

byte rxindex = 0;
char rxdata[32];

#ifdef DAB_DLPLUS
void SongInfo(void);
#endif

void setup() {

  //Intitialise the terminal
  Serial.begin(115200);
  while(!Serial);

  Serial.print(F("                    AVIT DAB 2017-26\n\n"));
  Serial.print(F("Tip: for buttons, station lists and presets, use the DABApp Console:\n"));
  Serial.print(F("     dabshield.com/dabapp.html in Chrome or Edge\n"));
  Serial.print(F("     (or DABApp.html in this example's folder).\n"));
  Serial.print(F("     Close the Serial Monitor first - only one program can use the port.\n\n"));
  
  //Enable SPI
#ifdef DAB_SPI_BITBANG
  pinMode(slaveSelectPin, OUTPUT);
  pinMode(SCKPin, OUTPUT);
  pinMode(MOSIPin, OUTPUT);
  pinMode(MISOPin, INPUT_PULLUP);
  digitalWrite(slaveSelectPin, HIGH);
#else 
  pinMode(slaveSelectPin, OUTPUT);
  digitalWrite(slaveSelectPin, HIGH);
  SPI.begin();
#endif  

  Serial.print(F("Initialising.....")); 
  
  //DAB Setup
  Dab.setCallback(ServiceData);
#ifdef DAB_DLPLUS
  Dab.setDLPlusCallback(SongInfo);   // artist and title, when the station sends DL+
#endif
  Dab.speaker(SPEAKER_OUTPUT);
  Dab.begin(0);

  if(Dab.error != 0)
  {
    Serial.print(F("ERROR: "));
    Serial.print(Dab.error);
    Serial.print(F("\nCheck DABShield is Connected and SPI Communications\n"));
  }
  else  
  {
    Serial.print(F("done\n\n")); 
    Help_Menu();
    Serial.print(F("DAB>"));
  }
}

static void print_prompt(void);

void ServiceData(void)
{
  // New station text can arrive while the prompt is waiting for you to type.
  // Start a fresh line for it, then put the prompt (and anything you had
  // already typed) back afterwards, so the two don't get mixed up.
  Serial.print(F("\n"));

  if (dabmode == true)
  {
    // The library keeps the station's character set; printText() turns it into
    // UTF-8, which the Serial Monitor and the DABApp page both show correctly.
    Dab.printText(Serial, Dab.ServiceData, Dab.ServiceDataCharset);
    Serial.print(F("\n"));
  }
  else
  {
    char statusstring[72];

	sprintf_P(statusstring, PSTR("%02d/%02d/%04d "), Dab.Days, Dab.Months, Dab.Year);
	Serial.print(statusstring);
	sprintf_P(statusstring, PSTR("%02d:%02d "),Dab.Hours, Dab.Minutes);
	Serial.print(statusstring);
	// RDS text uses the same EBU Latin letters as DAB
	Dab.printText(Serial, Dab.ps, DAB_CHARSET_EBU);
	Serial.print(F(" "));
	Dab.printText(Serial, Dab.ServiceData, DAB_CHARSET_EBU);
	Serial.print(F("\n"));
  }

  print_prompt();
  for (byte i = 0; i < rxindex; i++) Serial.print(rxdata[i]);
}

void loop() {
#if defined(ARDUINO_ARCH_ESP32)
  // Some ESP32 boards (e.g. WeMos D1 R32) have a copy USB chip that, when the port is
  // reopened, repeats old text over and over until the board sends something new.
  // A NUL byte every 10 ms ends that straight away. Terminals don't show NULs.
  static unsigned long lastKeepAlive = 0;
  if (millis() - lastKeepAlive >= 10)
  {
    lastKeepAlive = millis();
    Serial.write((uint8_t)0);
  }
#endif
  // put your main code here, to run repeatedly:

#ifdef ANALOG_VOLUME
  static int volumeADCFilter = -1;
  //Analogue Volume control...
  int volumeADC = analogRead(A1);  
  if (volumeADCFilter == -1)
    volumeADCFilter =  volumeADC;
  else
    volumeADCFilter += (volumeADC - volumeADCFilter) / 64;    
  
  byte vollimit = map(volumeADCFilter, 64, 1023, 0, 63);
  if(vollimit != vol)
  {
    vol = vollimit;
    Dab.vol(vol);
  }
#endif

  Dab.task();
  if (Serial.available() > 0)
  {
    rxdata[rxindex] = Serial.read();
    if (rxdata[rxindex] == '\r' || rxdata[rxindex] == '\n')  //return or linefeed
    {
      Serial.print(F("\n"));
      rxdata[rxindex] = '\0';

      process_command(rxdata);
      rxindex = 0;
    }
    else if (rxdata[rxindex] == '\b')  //backspace
    {
      if (rxindex > 0)
      {
        Serial.print(F("\b \b"));
        rxindex--;
      }
    }    
    else  //other char
    {
      Serial.print(rxdata[rxindex]);
      rxindex++;
      if (rxindex >= sizeof(rxdata) - 1)   // no room left: start again
      {
        rxindex = 0;
        Serial.print(F("\nCommand too long\n"));
        print_prompt();
      }
    }
  }
}

void Help_Menu(void)
{
  Serial.print(F("                        HELP\n")); 
  Serial.print(F("PartNo = Si"));
  Serial.print(Dab.PartNo);
  Serial.print(F("\n"));
  
  Serial.print(F("Firmware Version = "));
  Serial.print(Dab.VerMajor);
  Serial.print(F("."));
  Serial.print(Dab.VerMinor);
  Serial.print(F("."));
  Serial.print(Dab.VerBuild);
  Serial.print(F("\n"));
  
  Serial.print(F("________________________________________________________\n\n"));
  if (dabmode == true)
  {
    Serial.print(F("scan                     - scans for valid DAB ensembles\n"));
    Serial.print(F("tune <n>                 - tunes to frequency index\n"));
    Serial.print(F("service <ID>             - tunes to service ID\n"));
    Serial.print(F("info                     - displays the ensemble info\n"));
    Serial.print(F("time                     - displays the current DAB time\n"));
    Serial.print(F("fm                       - FM Mode\n"));
  }
  else
  {
    Serial.print(F("dab                      - DAB Mode\n"));
    Serial.print(F("tune <n>                 - tunes to frequency in kHz (87500 == 87.5MHz)\n"));
    Serial.print(F("seek <up/down>           - seeks to next station\n"));
    Serial.print(F("scan                     - lists available stations\n"));
  }
  Serial.print(F("volume <n>               - set volume 0 - 63\n"));
  Serial.print(F("mono                     - set audio mode to mono\n"));
  Serial.print(F("stereo                   - set audio mode to stereo\n"));
  Serial.print(F("mute <on/off/left/right> - mutes/unmutes audio\n"));
  Serial.print(F("status                   - displays audio/reception info\n"));
  Serial.print(F("help                     - displays this menu\n"));
  if(Dab.Pro == true)
  {
    Serial.print(F("speaker <on/off/stereo>  - enable/disable/dual speaker config\n"));
  Serial.print(F("bass <n>                 - set bass -12..0..12\n"));
  Serial.print(F("mid <n>                  - set mid -12..0..12\n"));
  Serial.print(F("treble <n>               - set treble -12..0..12\n"));
  }
  Serial.print(F("________________________________________________________\n\n"));
}

#ifdef DAB_DLPLUS
// Callback from the library when DL+ gives a new artist or title.
// (DL+ needs more memory than the original UNO has, so it is left out there.)
void SongInfo(void)
{
  // When a song ends the station clears artist and title: show "-" (the DABApp page clears its song line)
  if (Dab.Artist[0] == '\0' && Dab.Title[0] == '\0')
  {
    Serial.print(F("\nPlaying: -\n"));
    print_prompt();
    for (byte i = 0; i < rxindex; i++) Serial.print(rxdata[i]);
    return;
  }
  Serial.print(F("\nPlaying: "));
  Serial.print(Dab.Artist);               // DL+ text is always UTF-8
  if (Dab.Artist[0] && Dab.Title[0]) Serial.print(F(" - "));
  Serial.print(Dab.Title);
  Serial.print(F("\n"));
  print_prompt();
  for (byte i = 0; i < rxindex; i++) Serial.print(rxdata[i]);
}
#endif

static void print_prompt(void)
{
  Serial.print(dabmode == true ? F("DAB>") : F("FM>"));
}

void process_command(char *command)
{
  char *cmd;
  cmd = strtok(command, " \r");
  if (cmd == NULL)
  {
    return;
  }

  char *arg = strtok(NULL, " \r");
  bool requires_argument =
    strcmp_P(cmd, PSTR("tune")) == 0 ||
    strcmp_P(cmd, PSTR("service")) == 0 ||
    strcmp_P(cmd, PSTR("volume")) == 0 ||
    strcmp_P(cmd, PSTR("bass")) == 0 ||
    strcmp_P(cmd, PSTR("mid")) == 0 ||
    strcmp_P(cmd, PSTR("treble")) == 0 ||
    strcmp(cmd, "speaker") == 0 ||
    strcmp(cmd, "mute") == 0 ||
    strcmp(cmd, "seek") == 0;
  if (requires_argument && arg == NULL)
  {
    Serial.print(F("Missing command argument\n"));
    print_prompt();
    return;
  }

  if (strcmp_P(cmd, PSTR("tune")) == 0)
  {
    if(dabmode == true)
    {
      char *end;
      long freq_index = strtol(arg, &end, 10);
      if (*end == '\0' && freq_index >= 0 && freq_index < DAB_FREQS)
      {
        freq = (uint8_t)freq_index;
        service = 0;
        serviceSelected = false;
        Dab.tune(freq);
        Ensemble_Info();
      }
      else
      {
        Serial.print(F("DAB frequency index out of range\n"));
      }
    }
    else
    {
      uint32_t freqkhz = strtol(arg, NULL, 10);
      if((freqkhz >= 87500) && (freqkhz <= 107900))
      {
        Dab.tune((uint16_t)(freqkhz/10));
        FM_status();      
      }
      else if((freqkhz >= 8750) && (freqkhz <= 10790))
      {
        Dab.tune((uint16_t)freqkhz);      
        FM_status();
      }
      else
      {
        Serial.print(F("Freq not in range\n"));
      }
    }
  }
  else if (strcmp_P(cmd, PSTR("service")) == 0)
  {
    char *end;
    long service_index = strtol(arg, &end, 10);
    if (*end == '\0' && service_index >= 0 &&
        service_index < Dab.numberofservices && service_index < DAB_MAX_SERVICES)
    {
      service = (uint8_t)service_index;
      serviceSelected = true;
      Dab.set_service(service);
      Dab.printText(Serial, Dab.service[service].Label, Dab.service[service].Charset);
      Serial.print(F("\n"));
    }
    else
    {
      Serial.print(F("Service index out of range\n"));
    }
  }
  else if (strcmp_P(cmd, PSTR("volume")) == 0)
  {
    vol = (uint8_t)strtol(arg, NULL, 10);
    Dab.vol(vol);
  }
  else if (strcmp_P(cmd, PSTR("bass")) == 0)
  {
    int8_t level = (int8_t)strtol(arg, NULL, 10);
    Dab.bass(level);
  }
  else if (strcmp_P(cmd, PSTR("mid")) == 0)
  {
    int8_t level = (int8_t)strtol(arg, NULL, 10);
    Dab.mid(level);
  }
  else if (strcmp_P(cmd, PSTR("treble")) == 0)
  {
    int8_t level = (int8_t)strtol(arg, NULL, 10);
    Dab.treble(level);
  }
  else if (strcmp_P(cmd, PSTR("info")) == 0)
  {
    Ensemble_Info();
  }
  else if (strcmp_P(cmd, PSTR("scan")) == 0)
  {
    if(dabmode == true)
    {
      DAB_scan();
    }
    else
    {
      FM_scan();
    }
  }
  else if (strcmp(cmd, "fm") == 0)
  {
    Dab.begin(1);
    dabmode = false;
    Dab.tune((uint16_t)8750);
    Help_Menu();
  }  
  else if (strcmp(cmd, "dab") == 0)
  {
    Dab.begin(0);
    dabmode = true;
    serviceSelected = false;
    Help_Menu();
  }  
  else if (strcmp(cmd, "mono") == 0)
  {
    Dab.mono(true);
  }
  else if (strcmp(cmd, "stereo") == 0)
  {
    Dab.mono(false);
  }
  else if (strcmp(cmd, "speaker") == 0)
  {
    if(strcmp(arg, "off") == 0)
    {
      Dab.speaker(SPEAKER_NONE);  
    }
    else if(strcmp(arg, "on") == 0)
    {
      Dab.speaker(SPEAKER_DIFF);  // one speaker, louder - left channel only unless mono is on
    }
    if(strcmp(arg, "stereo") == 0)
    {
      Dab.speaker(SPEAKER_STEREO);  
    }
  }
  else if (strcmp(cmd, "mute") == 0)
  {
    if(strcmp(arg, "on") == 0)
    {
      Dab.mute(true, true);  
    }
    else if(strcmp(arg, "off") == 0)
    {
      Dab.mute(false, false);  
    }    
    else if(strcmp(arg, "left") == 0)
    {
      Dab.mute(true, false);  
    }    
    else if(strcmp(arg, "right") == 0)
    {
      Dab.mute(false, true);  
    }    
  }  
  else if (strcmp(cmd, "seek") == 0)
  {
    bool valid = false;
    if(strcmp(arg, "up") == 0)
    {
      valid = Dab.seek(1, 1);
    }
    else if(strcmp(arg, "down") == 0)
    {
      valid = Dab.seek(0, 1);
    }
    if(valid == true)
    {
      FM_status();      
    }
  }
  else if (strcmp(cmd, "status") == 0)
  {
    if(dabmode == true)
    { 
       DAB_status(); 
    }
    else
    {
    	FM_status(); 
  	}
  }
  else if (strcmp(cmd, "time") == 0)
  {
    char timestring[16];
    Dab.time(&dabtime);
    sprintf(timestring,"%02d/%02d/%02d ", dabtime.Days,dabtime.Months,dabtime.Year);
    Serial.print(timestring);
    sprintf(timestring,"%02d:%02d\n", dabtime.Hours,dabtime.Minutes);
    Serial.print(timestring);
  } 
  else if (strcmp(cmd, "help") == 0)
  {
    Help_Menu();
  }
  else
  {
    Serial.print(F("Unknown command\n"));
  }
  print_prompt();
}

void Ensemble_Info(void)
{
  char freqstring[32];
  uint8_t i;

  Serial.print(F("\n\nEnsemble Freq "));
  sprintf(freqstring, "%02d\t %03d.", Dab.freq_index, (uint16_t)(Dab.freq_khz(Dab.freq_index) / 1000));
  Serial.print(freqstring);
  sprintf(freqstring, "%03d MHz", (uint16_t)(Dab.freq_khz(Dab.freq_index) % 1000));
  Serial.print(freqstring);

  Serial.print(F("\n"));
  Dab.printText(Serial, Dab.Ensemble, Dab.EnsembleCharset);
  Serial.print(F("\n"));

  Serial.print(F("\nServices: \n"));
  Serial.print(F("ID\tName\n\n"));

  for (i = 0; i < Dab.numberofservices; i++)
  {
    Serial.print(i);
    Serial.print(F(":\t"));
    Dab.printText(Serial, Dab.service[i].Label, Dab.service[i].Charset);
    Dab.status(Dab.service[i].ServiceID, Dab.service[i].CompID);
    if(Dab.type == SERVICE_AUDIO)
    {
      Serial.print(F("\t dab"));    
      if(Dab.dabplus == true) 
      {
        Serial.print(F("+"));    
      }
    }
    else if(Dab.type == SERVICE_DATA)
    {
      Serial.print(F("\t data"));    
    }
    Serial.print(F("\n"));
  }
  Serial.print(F("\n"));
}

void DAB_scan(void)
{
  uint8_t freq_index;
  char freqstring[32];

  serviceSelected = false;   // the scan retunes, so no service is playing afterwards
  for (freq_index = 0; freq_index < DAB_FREQS; freq_index++)
  {
    Serial.print(F("\nScanning Freq "));
    sprintf(freqstring, "%02d\t %03d.", freq_index, (uint16_t)(Dab.freq_khz(freq_index) / 1000));
    Serial.print(freqstring);
    sprintf(freqstring, "%03d MHz", (uint16_t)(Dab.freq_khz(freq_index) % 1000));
    Serial.print(freqstring);
    Dab.tune(freq_index);
    if(Dab.servicevalid() == true)
    {
      Ensemble_Info();
    }
  }
  Serial.print(F("\n\n"));
}

void DAB_status(void)
{
  char dabstring[64];
  if (!serviceSelected)
  {
    Serial.print(F("No service selected - use  service <ID>  (see  info)\n"));
    return;
  }
  Dab.status();
  Dab.printText(Serial, Dab.service[service].Label, Dab.service[service].Charset);
  Serial.print(F("\n"));
  //sprintf_P(dabstring,PSTR("PTY = %S (%d)\n"), pgm_read_word(&pty[Dab.pty]), Dab.pty);
  //Serial.print(dabstring); 

  // %u (not %d): on the UNO %d only goes up to 32767, so 48000 Hz came out negative
  sprintf(dabstring,"Bit Rate = %u kbps, ", Dab.bitrate);
  Serial.print(dabstring);
  sprintf(dabstring,"Sample Rate = %u Hz, ", Dab.samplerate);
  Serial.print(dabstring); 
  //sprintf_P(dabstring,PSTR("Audio Mode = %S (%d)\n"), pgm_read_word(&audiomode[Dab.mode]), Dab.mode);
  //Serial.print(dabstring); 

  sprintf_P(dabstring, PSTR("Service Mode = %s\n"), Dab.dabplus == true ? PSTR("dab+") : PSTR("dab"));
  Serial.print(dabstring);
  
  sprintf(dabstring,"RSSI = %d, SNR = %d, Quality = %d%%", Dab.signalstrength, Dab.snr, Dab.quality);
  Serial.print(dabstring);
  Serial.print(F("\n"));
}

void FM_status(void)
{
  char freqstring[32];
  Dab.status();
  sprintf(freqstring, "Freq = %3d.", (uint16_t)Dab.freq / 100);
  Serial.print(freqstring);
  sprintf(freqstring, "%1d MHz : ", (uint16_t)(Dab.freq % 100)/10);
  Serial.print(freqstring);   
  sprintf(freqstring,"RSSI = %d, ",Dab.signalstrength);
  Serial.print(freqstring);
  sprintf(freqstring,"SNR = %d\n",Dab.snr);
  Serial.print(freqstring);
  sprintf(freqstring, "ECC: %x\n", Dab.ECC);
  Serial.print(freqstring);
}

void FM_scan(void)
{
  uint16_t startfreq = Dab.freq;
   
  Dab.vol(0);
  Dab.tune((uint16_t)8750);
  while(Dab.seek(1, 0) == true)
  {
    FM_status();
    if(Dab.freq == 10790)
      break;
  }
  Dab.tune(startfreq);
  Dab.vol(vol);
}

#ifdef DAB_SPI_BITBANG
void DABSpiMsg(unsigned char *data, uint32_t len)
{
  digitalWrite(SCKPin, LOW);
  digitalWrite (slaveSelectPin, LOW);
  for(uint32_t l=0; l<len; l++)
  {
    unsigned char spiByte = data[l];
    for (uint32_t i = 0; i < 8; i++)
    {
      digitalWrite(MOSIPin, (spiByte & 0x80) ? HIGH : LOW);
      delayMicroseconds(1);
      digitalWrite(SCKPin, HIGH);
      spiByte = (spiByte << 1) | digitalRead(MISOPin);
      digitalWrite(SCKPin, LOW);
      delayMicroseconds(1);
    }
    data[l] = spiByte;
  }
  digitalWrite (slaveSelectPin, HIGH);
}
#else
void DABSpiMsg(unsigned char *data, uint32_t len)
{
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));    //2MHz for starters...
  digitalWrite (slaveSelectPin, LOW);
  SPI.transfer(data, len);
  digitalWrite (slaveSelectPin, HIGH);
  SPI.endTransaction();
}
#endif

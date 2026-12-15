////////////////////////////////////////////////////////////
// DAB Shield Library
// AVIT Research Ltd
// v0.1 11/05/2017 - initial release
// v0.2 07/10/2017 - added support for M0
// v0.3 17/10/2017 - Added Max Services to prevent overflow
// v0.4 20/11/2017 - Added Version Info
// v0.7 27/11/2017 - Added Get DAB Time
// v0.8 06/12/2017 - Added FM/RDS
// v0.9 05/07/2018 - Added Faster DAB Tune
// v0.10 19/09/2018 - Removed Serial.print
// v0.11 06/09/2019 - Added FM seek and valid
// v0.12 17/12/2019 - Corrected DAB Freqs 
// v1.1.3 01/07/2020 - Updated Version Format for Arduino IDE Managed Libraries
// v1.4.0 10/12/2020 - Added Audio Status
// v1.5.0 01/11/2021 - Added DAB Service Type, Dab/Dab+
// v1.5.1 19/03/2022 - Fix ServiceID for AVR (UNO) compiler
// v1.5.2 18/10/2022 - Added EnsembleID and Extended Country Code 
// v1.5.3 02/05/2023 - Added Pin Assignemnts via begin command
// v2.0.0 27/02/2025 - Added Support for DAB Shield Pro
// v2.0.2 20/03/2025 - Added Auto detect of DAB Shield Pro
// v2.0.3 21/08/2025 - Added Local time offset / fix mono-stereo for Pro / clear pi/pty on tune (fm)
// v2.0.5 03/09/2025 - Fix for I2C First Transmission may be NCK'd of Wire already open (seen in WeMos M0)
// v2.0.6 27/02/2026 - Added End Command
// v2.1.0 11/05/2026 - Added Slideshow
// v2.1.3 25/06/2026 - Reduced the Polling rate
// v2.1.6 11/12/2026 - Faster begin(): shorter reset waits, flash SPI clock 20 MHz (about 0.4s quicker)
//                     Fix FM RDS date: month was off by one (December showed as 00/next year)
//                     DAB service list sorted A-Z, so service numbers no longer change on every tune
// v2.2.0 13/12/2026 - Character sets: the charset of each label and of the radio text is kept, and
//                     printText()/convertText() turn it into UTF-8, plain letters or EBU Latin
//                     DL+ (Dynamic Label Plus): Title and Artist from the radio text (not on the original UNO)
//                     DLS "remove label" command clears ServiceData
///////////////////////////////////////////////////////////
#ifndef DABShield_h
#define DABShield_h

#include "Arduino.h"

const PROGMEM uint32_t dab_freq[] = {174928, 176640, 178352, 180064, 181936, 183648, 185360, 187072, 188928, 190640, 192352, 194064, 195936, 197648, 199360, 201072,
                                     202928, 204640, 206352, 208064, 209936, 211648, 213360, 215072, 216928, 218640, 220352, 222064, 223936, 225648, 227360, 229072,
                                     230784, 232496, 234208, 235776, 237488, 239200
                                    };
#define DAB_FREQS (sizeof(dab_freq) / sizeof(dab_freq[0]))

#if defined (ARDUINO_AVR_UNO)
#define DAB_MAX_SERVICES		24
#else
#define DAB_MAX_SERVICES		32
#endif

#define DAB_MAX_SERVICEDATA_LEN	128

// DL+ (Title and Artist) needs about 140 bytes of RAM, more than the original UNO can spare.
#if !defined(ARDUINO_AVR_UNO)
#define DAB_DLPLUS
#define DAB_DLPLUS_LEN			64
#endif

// Character sets used by DAB for labels and radio text (ETSI TS 101 756).
#define DAB_CHARSET_EBU			0x00	// Complete EBU Latin based repertoire (most UK stations)
#define DAB_CHARSET_LATIN1		0x04	// ISO 8859-1
#define DAB_CHARSET_UCS2		0x06	// UCS-2: the library turns this into UTF-8 as it arrives
#define DAB_CHARSET_UTF8		0x0F	// UTF-8

// DL+ content types used by the library (ETSI TS 102 980 annex A).
#define DAB_DLPLUS_TITLE		1
#define DAB_DLPLUS_ARTIST		4

typedef enum _DABText
{
	DAB_TEXT_UTF8,		// UTF-8: Serial Monitor, web pages, displays with UTF-8 fonts
	DAB_TEXT_PLAIN,		// plain letters only (u-umlaut -> u, sharp s -> ss): small LCDs and Adafruit GFX fonts
	DAB_TEXT_EBU		// one byte per character: ASCII plus EBU Latin codes 0x80-0xFF (see DABLCD)
} DABText;

typedef enum _DABSpeaker
{
	SPEAKER_NONE,
	SPEAKER_DIFF,
	SPEAKER_STEREO
} DABSpeaker;

typedef enum _ServiceType
{
	SERVICE_NONE,
	SERVICE_AUDIO,
	SERVICE_DATA
} ServiceType;

typedef enum _AudioMode
{
	DUAL = 0,
	MONO,
	STEREO,
	JOINT_STEREO
} AudioMode;

typedef enum _ImageType
{
	DAB_GIF = 0,
	DAB_JPEG,
	DAB_BMP,
	DAB_PNG
} ImageType;

typedef struct _Services
{
  uint8_t   Freq;
  uint32_t  ServiceID;
  uint32_t  CompID;
  char      Label[17];
  uint8_t   Charset;
} DABService;

typedef struct _DABTime
{
  uint16_t  Year;
  uint8_t   Months;
  uint8_t	Days;
  uint8_t	Hours;
  uint8_t	Minutes;
  uint8_t	Seconds;
} DABTime;

class DAB {
    friend void irq(void);
  public:
    DAB();

    void task(void);
    void setCallback(void (*ServiceData)(void));
    void begin(void);
	void begin(uint8_t band);
	void begin(uint8_t band, byte _interruptPin, byte _DABResetPin, byte _PwrEn);
	void end(void);
    void tune(uint8_t freq_index);
	void tuneservice(uint8_t freq, uint32_t serviceID, uint32_t CompID);
	void tune(uint16_t freq_kHz);
	bool seek(uint8_t dir, uint8_t wrap);
	bool status(void);
	bool status(uint32_t serviceID, uint32_t compID);
	bool time(DABTime *time);
	void mono(bool enable);
	void mute(bool left, bool right);
	void speaker(DABSpeaker value);
	void bass(int8_t level);
	void mid(int8_t level);
	void treble(int8_t level);
	void digitalouput(bool enable);

    void set_service(uint8_t index);
	bool servicevalid(void);
    void vol(uint8_t vol);
    void servicedata(void);
    uint32_t freq_khz(uint8_t index);
	void slideshow(uint8_t *imagebuffer, uint32_t imagebuffersize, void (*Slideshow)(uint8_t *image, uint32_t size, ImageType type));

	// Text in any DAB character set, written as UTF-8, plain letters or EBU Latin.
	size_t printText(Print &out, const char *text, uint8_t charset, DABText format = DAB_TEXT_UTF8);
	size_t convertText(char *dest, size_t size, const char *text, uint8_t charset, DABText format = DAB_TEXT_UTF8);
#ifdef DAB_DLPLUS
	void setDLPlusCallback(void (*DLPlus)(void));
#endif
	
	uint16_t ECC;
	uint32_t EnsembleID;
    char Ensemble[17];
	uint8_t EnsembleCharset;
    char ServiceData[DAB_MAX_SERVICEDATA_LEN];
	uint8_t ServiceDataCharset;
#ifdef DAB_DLPLUS
	char	Title[DAB_DLPLUS_LEN];		// DL+ title, always UTF-8 ("" when not sent)
	char	Artist[DAB_DLPLUS_LEN];		// DL+ artist, always UTF-8 ("" when not sent)
#endif
	
	uint8_t error;

	uint8_t		freq_index;
    DABService	service[DAB_MAX_SERVICES];
    uint8_t		numberofservices = 0;
	uint8_t		ChipRevision;
	uint8_t		RomID;
	uint16_t	PartNo;
	uint8_t		VerMajor;
	uint8_t		VerMinor;
	uint8_t		VerBuild;
	uint8_t		LibMajor;
	uint8_t		LibMinor;
	bool		Pro;

	uint16_t	freq;
	int8_t		signalstrength;
	int8_t		snr;
	uint8_t		quality;
	bool		valid;

	uint16_t	bitrate;
	uint16_t	samplerate;
	ServiceType	type;
	AudioMode	mode;
	bool		dabplus;
	uint8_t		pty;

	DABSpeaker	speakeroutput;

	uint16_t	pi;
	char		ps[9];
	
	uint16_t	Year;
	uint8_t		Months;
	uint8_t		Days;
	uint8_t		Hours;
	uint8_t		Minutes;

	uint8_t		*imagebuffer;
	uint32_t	imagebuffersize;

  private:
    void (*_Callback)(void);
	void (*_Slideshow)(uint8_t *image, uint32_t size, ImageType type);
#ifdef DAB_DLPLUS
	void (*_DLPlus)(void);
	void dlplus_tags(const uint8_t *cmd, uint16_t len);
	uint8_t		dls_toggle;
	uint8_t		item_toggle;
#endif
	void text_reset(void);
    void DataService(void);
    void get_ensemble_info(void);
	void get_audio_info(void);
	void get_service_info(uint32_t serviceID);
	void get_subchan_info(uint32_t serviceID, uint32_t compID);
	void get_digrad_status(void);
    void parse_service_list(void);
	bool parse_service_list(bool first, uint8_t* data, uint16_t len);
    void parse_service_data(void);
	void si468x_get_part_info(void);
	void si468x_get_func_info(void);    
	void si468x_fm_rsq_status(void);
	void si468x_get_fm_rds_status(void);
	uint16_t decode_rds_group(uint16_t blockA, uint16_t blockB, uint16_t blockC, uint16_t blockD);
	bool		dab;
	uint32_t	serviceID;
	uint32_t	compID;

	uint8_t		last_text_ab_state;
	uint16_t	rdsdata;
};

//Function Must be supplied by the Application for SPI
extern void DABSpiMsg(unsigned char *data, uint32_t len);

#endif


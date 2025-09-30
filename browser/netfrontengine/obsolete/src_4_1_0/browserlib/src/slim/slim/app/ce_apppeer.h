/*
	ce_apppeer.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef CE_APPPEER_H
#define CE_APPPEER_H

#define FONTLIB_CONFIG_FONTDATA_MAX		128
#define FONTLIB_CONFIG_FONTSPEC_MAX		1024
#define FONTLIB_CONFIG_FONTFAMILY_MAX	32

SLIM_BEGIN_C_LINKAGE

/* Application Event */
enum {
	APP_EVENT_APPCONTROL = 0,
	APP_EVENT_IME,

	APP_EVENT_TELEPHONY,
	APP_EVENT_ADDRESSBOOK,
	APP_EVENT_MEDIAPLAYER,
	APP_EVENT_IrDA,
	APP_EVENT_BLUETOOTH,
	APP_EVENT_MMS,
	APP_EVENT_WAPPUSH,
	APP_EVENT_FLUSH_PAINT,

	APP_EVENT_EXTENDED_BASE = 0x10000,
	APP_EVENTS
};

/*
	Target Extention
	Step1. Extention ID  Append to fb_appeer.h
	Step2. Extention ID Append to this ENUM
	Step3. Check validity fb_appeer same ID
*/
enum {
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
	APP_EVENT_EXT_OPENURI,
	APP_EVENT_EXT_3PN_MULTICAST,
#endif /* CE-HTML Extension */
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
	APP_EVENT_EXT_TPM_TCPWRAPPER,
	APP_EVENT_EXT_TPM_AVCONTROL,
#endif /* SLIM_CONFIG_USE_TPLUGINMANAGER */
	APP_EVENT_EXTENDED
};
/*
enum {
	APP_APPCONTROL_START = 0,
	APP_APPCONTROL_STOP,
	APP_APPCONTROL_SUSPEND,
	APP_APPCONTROL_RESUME,
	APP_APPCONTROLS
};

enum {
	APP_EXTERNAL_ABORT = 0,
	APP_EXTERNAL_NORMAL,
	APP_EXTERNAL_CANCEL,
	APP_EXTERNALS
};
*/

slim_bool appNotifyStatePeer(slim_int in_originator, slim_int in_status, slim_int in_param);

/* UI Guidance Notify */
enum {
	APP_UIGUIDANCE_ENTER = 0,
	APP_UIGUIDANCE_SOFTKEY1,
	APP_UIGUIDANCE_SOFTKEY2,

	APP_UIGUIDANCE_CURSOR_LEFT = 0x100,
	APP_UIGUIDANCE_CURSOR_UP,
	APP_UIGUIDANCE_CURSOR_RIGHT,
	APP_UIGUIDANCE_CURSOR_DOWN,

	APP_UIGUIDANCE_ONLINE = 0x1000,
	APP_UIGUIDANCE_LOADING,
	APP_UIGUIDANCE_SECURE,
	APP_UIGUIDANCE_MAIL,
	APP_UIGUIDANCE_JAVA,

	APP_UIGUIDANCE_EXTENDED_BASE = 0x10000,

	APP_UIGUIDANCES
};

#define APP_UIGUIDANCE_STATE_ON      0x01
#define APP_UIGUIDANCE_STATE_OFF     0x00
#define APP_UIGUIDANCE_STATE_ENABLE  0x02
#define APP_UIGUIDANCE_STATE_DISABLE 0x00

void appNotifyUIGuidancePeer(slim_int in_type, slim_char *in_label, slim_int in_state, slim_int in_arg);

/* External IME */
enum {
	APP_EXIME_TYPE_AREA = 1,
	APP_EXIME_TYPE_FIELD = 2,
	APP_EXIME_TYPE_PASSWORD = 4,

	APP_EXIME_TYPES
};


#define APP_EXIME_USAGE_MISC APP_EXIME_USAGE_NONE
enum {
	APP_EXIME_USAGE_NONE = 0,
	APP_EXIME_USAGE_URL = 1,
	APP_EXIME_USAGE_ZEN_KANA,
	APP_EXIME_USAGE_HAN_KANA,
	APP_EXIME_USAGE_ALPHA,
	APP_EXIME_USAGE_NUM,

	APP_EXIME_USAGE_EXTENDED_BASE = 0x10000,

	APP_EXIME_USAGES
};

struct APPExIMEParam_ {
	slim_char *fTemplate;			/* template string */
	slim_int fCharset;				/* charset parameter */
	slim_int fMaxLength;			/* maximum length of strings acceptable */
	slim_char *fFormat;				/* string format restriction */

	slim_int fTextBoxCompoType;
	slim_int fTextBoxCompoUsage;

	slim_int fEchoChar;
	slim_int fSelectedRangeStart;
	slim_int fSelectedRangeEnd;
	slim_int fSelectedRangeDirection;
	TRect fTextBoxCompoRect;

	slim_int fFontID;
};
typedef struct APPExIMEParam_ APPExIMEParam;

slim_bool appExIMEStartPeer(APPExIMEParam *in_param);
slim_int appExIMEEndPeer(slim_int in_buflen, slim_char *out_buf);

struct APPContentData_ {
	slim_byte *fData;
	slim_int fDataLength;
	slim_char *fURL;
	slim_int fURLLength;
	slim_int fMIMEType;
	slim_int fCharSet;
};
typedef struct APPContentData_ APPContentData;

/* Telephony API */
#define	APP_TELEPHONY_NUMBER_SIZE	21	/* include nil terminate */

void appTelCallPeer(slim_char *in_number);
void appTelCallEndPeer(void);
void appTelNumPeer(slim_char *out_number);	/* out_number array size need over APP_TELEPHONY_NUMBER_SIZE. */

/* AddressBook API */
#define APP_ADDRESSBOOK_ADDRESS_SIZE	128
#define APP_ADDRESSBOOK_NICKNAME_SIZE	64

enum {
	APP_ADDRESSBOOK_TYPE_APPEND = 0,
	APP_ADDRESSBOOK_TYPE_SELECT,
	APP_ADDRESSBOOK_TYPE_SEARCH,

	APP_ADDRESSBOOK_TYPES
};

struct APPAddressBookParam_ {
	slim_int fAddressSize;		/* mail address buffer size */
	slim_char *fAddress;		/* mail address (NULL terminate) */
	slim_int fNicknameSize;		/* nickname buffer size */
	slim_char *fNickname;		/* nickname (NULL terminate) */
	slim_int fTelephoneSize;	/* telephone number buffer size */
	slim_char *fTelephone;		/* telephone number (NULL terminate) */
};
typedef struct APPAddressBookParam_ APPAddressBookParam;

slim_int appAddressBookStartPeer(slim_int in_type, APPAddressBookParam *in_param);
slim_int appAddressBookEndPeer(slim_int in_type, APPAddressBookParam *out_param);
void appAddressBookAbortPeer(void);

/* MediaPlayer API */
slim_int appMediaPlayerStartPeer(slim_char *in_path);
void appMediaPlayerEndPeer(void);
void appMediaPlayerAbortPeer(void);

/* IrDA API */
slim_int appIrDAStartPeer(slim_char *in_path);
void appIrDAEndPeer(void);
void appIrDAAbortPeer(void);

/* Bluetooth API */
slim_int appBluetoothStartPeer(slim_char *in_path);
void appBluetoothEndPeer(void);
void appBluetoothAbortPeer(void);

/* Messaging API */
enum {
	APP_MESSAGING_TYPE_MAILTO = 0,	/* mailto */
	APP_MESSAGING_TYPE_ATTACH,		/* attachment file */

	APP_MESSAGING_TYPES
};

slim_int appMessagingStartPeer(slim_int in_type, slim_char *in_param);
void appMessagingEndPeer(void);
void appMessagingAbortPeer(void);

/* ppp */
enum{
	APP_PPP_AUTHMETHOD_PAP = 0,
	APP_PPP_AUTHMETHOD_CHAP,
	APP_PPP_AUTHMETHOD_SERVER,
	APP_PPP_AUTHMETHODS
};

enum{
	APP_PPP_DIALTYPE_TONE = 0,
	APP_PPP_DIALTYPE_PULSE,
	APP_PPP_DIALTYPES
};

typedef	struct TPPPNetParam_	TPPPNetParam;
typedef struct TPPPConnectionParam_ TPPPConnectionParam;
typedef struct TNetIPAddr_	TNetIPAddr;

struct TNetIPAddr_{
	TNetIPAddr *fAlias;
	slim_int fFamily;		/* 4: IPv4  6: IPv6 ... */
	union {					/* Address spec */
		struct {
			slim_word fIPAddr;
			slim_word fNetmask;
			slim_word fBroadcast;
		} fIPv4;
		slim_ip_addr fIPv6;
	} fAddr;
};


struct TPPPConnectionParam_{
	slim_char *fOutsideLineCall;	/* outside line call */
	slim_char *fTelephoneNum;		/* telephone number */
	slim_char *fUser;				/* User */
	slim_char *fPassword;			/* Password */
	slim_int   fDialType;			/* Dial type (Tone/Pulse) */
	slim_int   fAuthMethod;			/* Auth Method (PAP/CHAP/SERVER) */
	slim_bool  fVJComp;				/* header compress (enable == slim_true) */
	TNetIPAddr *fAddr;				/* The IPAddress group assigned to Client (this pointer is effective to Disconnect) */
	slim_opaque fUserParam;			/* UserParam */
};

struct TPPPNetParam_{
	slim_ip_addr	fDns1;			/* PrimaryDNS adress */
	slim_ip_addr	fDns2;			/* SecondaryDNS address */
	slim_ip_addr	fClientIP;		/* Client IP address */
	slim_ip_addr	fServerIP;		/* Server IP address */
};

enum{
	APP_PPP_ERROR_GENERIC = -1, /* < 0 is an error value. - Values other than one Specify for every Interface. */
	APP_PPP_DORMANT = 0,		/* Line the state where it does not connect */
	APP_PPP_CONNECTING,
	APP_PPP_CONNECTED,
	APP_PPP_DISCONNECTING,
	APP_PPP_IOSLEEP_CONNECTING,
	APP_PPP_STATUS
};

slim_bool appPPPInitializePeer(void);
void      appPPPFinalizePeer(void);
slim_int  appPPPConnectPeer(TPPPConnectionParam *in_p);
void      appPPPDisconnectPeer(void);
slim_int  appPPPStatusPeer(void);
slim_bool appPPPLineStatusPeer(slim_int *out_idle, slim_int *out_connect_time);
slim_bool appPPPNetParamPeer(TPPPNetParam *out_param);


#ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER	/* slimFileSystemPeer */
/* file system */
slim_int appFileSystemOpenDirPeer(slim_char *in_path);
void appFileSystemCloseDirPeer(slim_int in_desc);
slim_dirent * appFileSystemReadDirPeer(slim_int in_desc);
void appFileSystemRewindDirPeer(slim_int in_desc);
slim_int appFileSystemStatPeer(slim_char *in_path, slim_stat *out_stat);
slim_int appFileSystemMkDirPeer(slim_char *in_path);
slim_int appFileSystemRmDirPeer(slim_char *in_path);
slim_int appFileSystemMkDirPeer(slim_char *in_path);
slim_int appFileSystemRmDirPeer(slim_char *in_path);
slim_int appFileSystemRenamePeer(slim_char *in_old, slim_char *in_new);

slim_int appFileSystemSpacePeer(slim_char *in_media, slim_word *out_total, slim_word *out_free);
slim_int appFileSystemStatusPeer(slim_char *in_meida);
enum{
	APP_FILESYSTEM_STATUS_OK = 0,	/* no problem */
	APP_FILESYSTEM_STATUS_NOCLEAR,	/* broken file system. need check fs! */
	APP_FILESYSTEM_STATUS_NOTFOUND, /* media not found */
	APP_FILESYSTEM_STATUS_CHECKING,	/* checking file system */
	APP_FILESYSTEM_STATUSS
};
slim_int appFileSystemCheckFsPeer(slim_char *in_media, slim_int in_numerator, slim_int *out_denominator);
void appFileSystemCheckFsAbortPeer(slim_char *in_media);

/* DRM */
enum{
	APP_DRM_FORWARD = 0,	/* forward lock */
	APP_DRM_PLAY,			/* play data */
	APP_DRM_DISPLAY,		/* display data */
	APP_DRM_EXECUTE,		/* execute data */
	APP_DRM_PRINT,			/* print data */
	APP_DRMS
};
#define APP_DRM_IS_DRM	APP_DRM_FORWARD

enum{
	APP_E_DRM_OK = 0,			/* success */
	APP_E_DRM_NOTFOUND = -1,	/* file not found */
	APP_E_DRM_NO_DRM = -2,		/* has not drm info */
	APP_E_DRMS
};

#define APP_DRM_FLAG_ENABLE_COUNT		0x001
#define APP_DRM_FLAG_ENABLE_START		0x002
#define APP_DRM_FLAG_ENABLE_END			0x004
#define APP_DRM_FLAG_ENABLE_INTERVAL	0x008

struct TDRMInfo_ {
	slim_int	fFlag;
	slim_int	fCount;
	slim_time	fStartTime;
	slim_time	fEndTime;
	slim_time	fInterval;
};
typedef struct TDRMInfo_	TDRMInfo;

slim_int appDRMOpenPeer(slim_char *in_file, slim_int in_flag, slim_int in_drm, slim_char *in_rights_xml, slim_int in_len);
slim_int appDRMInfoPeer(slim_char *in_file, slim_int in_drm, TDRMInfo *out_info);

#endif

#ifdef APP_CONFIG_USE_WAPPUSH_TERMINAL_ID
slim_char *appWAPPushTerminalIDPeer(void);
#else
#define appWAPPUSHTerminalIDPeer() (slim_nil)
#endif

slim_int appUploadSelectFilePeer(slim_char *out_filename);

#ifdef SLIM_CONFIG_USE_NETTV

/* PlayRomSound */
slim_bool appPlayRomSoundPeer(slim_int in_number);

/* Object tag */
slim_int appMediaPlayPeer(slim_byte *in_buf, slim_int in_buf_len, slim_char *in_mimetype, slim_int in_mimetype_len);
slim_bool appMediaPlaySetDataPeer(slim_int in_desc, slim_byte *in_buf, slim_int in_buf_len, slim_char *in_mimetype, slim_int in_mimetype_len);
void appMediaStopPeer(slim_int in_desc);

/* Printer */
slim_int appPrintPostURLPeer(slim_char *in_url, slim_int in_url_len);
slim_int appGetPrinterStatusPeer(slim_char *in_mime, slim_int in_mime_len);

/* Print URI */
#define GETPRINTER_PRINTURI_RESULT_AVAIL						1
#define GETPRINTER_PRINTURI_RESULT_IGNORE_NAN					-100
#define GETPRINTER_PRINTURI_RESULT_IGNORE_PARAM					-1
#define GETPRINTER_PRINTURI_RESULT_IGNORE_PRINTER				-2
#define GETPRINTER_PRINTURI_RESULT_IGNORE_PRINTER_BUFFER_FULL	-3
#define GETPRINTER_PRINTURI_RESULT_IGNORE_MECHANISM_ERROR		-4
#define GETPRINTER_PRINTURI_RESULT_IGNORE_MIMETYPE				-5

/* getPrinterStatus */
#define GETPRINTER_STATUS_RESULT_AVAIL_INET					2
#define GETPRINTER_STATUS_RESULT_AVAIL						1
#define GETPRINTER_STATUS_RESULT_IGNORE_WOULDBLOCK	-101
#define GETPRINTER_STATUS_RESULT_IGNORE_NAN					-100
#define GETPRINTER_STATUS_RESULT_IGNORE_PARAM				-1
#define GETPRINTER_STATUS_RESULT_IGNORE_PRINTER				-2
#define GETPRINTER_STATUS_RESULT_IGNORE_PRINTER_BUFFER_FULL	-3
#define GETPRINTER_STATUS_RESULT_IGNORE_MECHANISM_ERROR		-4
#define GETPRINTER_STATUS_RESULT_IGNORE_MIMETYPE			-5

#endif /* SLIM_CONFIG_USE_NETTV */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

/*--- Main Event Type --------------------------*/
enum {
	SLIM_PLUGIN_EVENT_CONNECTION,				/* Connection					*/
	SLIM_PLUGIN_EVENT_READ,						/* Read							*/
	SLIM_PLUGIN_EVENT_WRITE,					/* Write						*/
	SLIM_PLUGIN_EVENT_MAX
};

/*--- Sub Event Type For Connection ------------*/
enum {
	SLIM_PLUGIN_CONNECTED,						/* Connection is established	*/
	SLIM_PLUGIN_CONNECTION_FAILED,				/* Connection is not established*/
	SLIM_PLUGIN_DISCONNECTED					/* Stream is Disconnected		*/
};

/*--- Sub Event Type For Read ------------------*/
enum {
	SLIM_PLUGIN_READ_COMPLETE,					/* Reading stream is complete	*/
	SLIM_PLUGIN_READ_FAILED,					/* Reading stream is failed		*/
	SLIM_PLUGIN_READ_ENABLE						/* Stream can be read			*/
};

/*--- Sub Event Type For Write -----------------*/
enum {
	SLIM_PLUGIN_WRITE_COMPLETE,					/* Writing stream is complete	*/
	SLIM_PLUGIN_WRITE_FAILED,					/* Writing stream is failed		*/
	SLIM_PLUGIN_WRITE_ENABLE					/* Stream can be write			*/
};

#define SLIM_CEA_2014_A_MIME_MAX				16
#define SLIM_CEA_2014_A_FONT_NAME_MAX			64
#define SLIM_CEA_2014_A_FONT_RANGE_MAX			8
/* Total number of keys defined in Annex F of CEA-2014-A */
#define SLIM_CEA_2014_A_VK_MAX					169

struct TCEAFont_ {
	slim_int fType;
	slim_int fUnicoderange[SLIM_CEA_2014_A_FONT_RANGE_MAX];
	slim_char fName[SLIM_CEA_2014_A_FONT_NAME_MAX];
	/* Defaultsize should be:  */
	/* HD 24pixels ; SD 16pixels ; MD 9pixels */
};
typedef struct TCEAFont_ TCEAFont;


struct TCEACapability_ {
	slim_int fWidth;
	slim_int fHeight;
	slim_int fColors;
	slim_bool fHscroll;
	slim_bool fVscroll;
	slim_bool fPointer;
	slim_bool fSecuritySSL;
	slim_bool fSecurityTLS;
	slim_bool fDownloadHTTP;
	slim_bool fDownloadFTP;
	slim_bool fNotificationScripts;
	slim_bool fSaveRestore;

	slim_int fOverlay;
	slim_int fOverlayLocal;
	slim_int fMimeExtension [SLIM_CEA_2014_A_MIME_MAX];

	slim_int fVKey_length;
	slim_int fFont_length;

	slim_int *fVKey;
	TCEAFont *fFont;

};
typedef struct TCEACapability_ TCEACapability;


/* For <colors> (low | medium | high | truecolor) */
/* CEA-2014-A 5.2.1.a.4.c */
enum {
	CEA_COLORS_UNDEFINED,
	CEA_COLORS_LOW,
	CEA_COLORS_MEDIUM,
	CEA_COLORS_HIGH,
	CEA_COLORS_TRUECOLOR,
	CEA_COLORS
};

/* For <overlay> and <overlaylocal>  */
/* (none | on-off | global | per-pixel) */
/* CEA-2014-A 5.2.1.a.4.p */
enum {
	CEA_OVERLAY_UNDEFINED,
	CEA_OVERLAY_NONE,
	CEA_OVERLAY_ONOFF,
	CEA_OVERLAY_GLOBAL,
	CEA_OVERLAY_PERPIXEL,
	CEA_OVERLAYS
};


/* Key Codes */
/* CEA-2014-A Annex F*/
enum {
	CEA_VK_UNDEFINED = 0,
	CEA_VK_CANCEL = 3,
	CEA_VK_BACK_SPACE = 8,
	CEA_VK_TAB = 9,
	CEA_VK_CLEAR = 12,
	CEA_VK_ENTER = 13,
	CEA_VK_SHIFT = 16,
	CEA_VK_CONTROL = 17,
	CEA_VK_ALT = 18,
	CEA_VK_PAUSE = 19,
	CEA_VK_CAPS_LOCK = 20,
	CEA_VK_KANA = 21,
	CEA_VK_FINAL = 24,
	CEA_VK_KANJI = 25,
	CEA_VK_ESCAPE = 27,
	CEA_VK_CONVERT = 28,
	CEA_VK_NONCONVERT = 29,
	CEA_VK_ACCEPT = 30,
	CEA_VK_MODECHANGE = 31,
	CEA_VK_SPACE = 32,
	CEA_VK_PAGE_UP = 33,
	CEA_VK_PAGE_DOWN = 34,
	CEA_VK_END = 35,
	CEA_VK_HOME = 36,
	CEA_VK_LEFT = 37,
	CEA_VK_UP = 38,
	CEA_VK_RIGHT = 39,
	CEA_VK_DOWN = 40,
	CEA_VK_COMMA = 44,
	CEA_VK_PERIOD = 46,
	CEA_VK_SLASH = 47,
	CEA_VK_0 = 48,
	CEA_VK_1 = 49,
	CEA_VK_2 = 50,
	CEA_VK_3 = 51,
	CEA_VK_4 = 52,
	CEA_VK_5 = 53,
	CEA_VK_6 = 54,
	CEA_VK_7 = 55,
	CEA_VK_8 = 56,
	CEA_VK_9 = 57,
	CEA_VK_SEMICOLON = 59,
	CEA_VK_EQUALS = 61,
	CEA_VK_A = 65,
	CEA_VK_B = 66,
	CEA_VK_C = 67,
	CEA_VK_D = 68,
	CEA_VK_E = 69,
	CEA_VK_F = 70,
	CEA_VK_G = 71,
	CEA_VK_H = 72,
	CEA_VK_I = 73,
	CEA_VK_J = 74,
	CEA_VK_K = 75,
	CEA_VK_L = 76,
	CEA_VK_M = 77,
	CEA_VK_N = 78,
	CEA_VK_O = 79,
	CEA_VK_P = 80,
	CEA_VK_Q = 81,
	CEA_VK_R = 82,
	CEA_VK_S = 83,
	CEA_VK_T = 84,
	CEA_VK_U = 85,
	CEA_VK_V = 86,
	CEA_VK_W = 87,
	CEA_VK_X = 88,
	CEA_VK_Y = 89,
	CEA_VK_Z = 90,
	CEA_VK_OPEN_BRACKET = 91,
	CEA_VK_BACK_SLASH = 92,
	CEA_VK_CLOSE_BRACKET = 93,
	CEA_VK_NUMPAD0 = 96,
	CEA_VK_NUMPAD1 = 97,
	CEA_VK_NUMPAD2 = 98,
	CEA_VK_NUMPAD3 = 99,
	CEA_VK_NUMPAD4 = 100,
 	CEA_VK_NUMPAD5 = 101,
	CEA_VK_NUMPAD6 = 102,
	CEA_VK_NUMPAD7 = 103,
	CEA_VK_NUMPAD8 = 104,
	CEA_VK_NUMPAD9 = 105,
	CEA_VK_MULTIPLY = 106,
	CEA_VK_ADD = 107,
	CEA_VK_SEPARATER = 108,
	CEA_VK_SUBTRACT = 109,
	CEA_VK_DECIMAL = 110,
	CEA_VK_DIVIDE = 111,
	CEA_VK_F1 = 112,
	CEA_VK_F2 = 113,
	CEA_VK_F3 = 114,
	CEA_VK_F4 = 115,
	CEA_VK_F5 = 116,
	CEA_VK_F6 = 117,
	CEA_VK_F7 = 118,
	CEA_VK_F8 = 119,
	CEA_VK_F9 = 120,
	CEA_VK_F10 = 121,
	CEA_VK_F11 = 122,
	CEA_VK_F12 = 123,
	CEA_VK_DELETE = 127,
	CEA_VK_NUM_LOCK = 144,
	CEA_VK_SCROLL_LOCK = 145,
	CEA_VK_PRINTSCREEN = 154,
	CEA_VK_INSERT = 155,
	CEA_VK_HELP = 156,
	CEA_VK_META = 157,
	CEA_VK_BACK_QUOTE = 192,
	CEA_VK_QUOTE = 222,
	CEA_VK_RED = 403,
	CEA_VK_GREEN = 404,
	CEA_VK_YELLOW = 405,
	CEA_VK_BLUE = 406,
	CEA_VK_GREY = 407,
	CEA_VK_BROWN = 408,
	CEA_VK_POWER = 409,
	CEA_VK_DIMMER = 410,
	CEA_VK_WINK = 411,
	CEA_VK_REWIND = 412,
	CEA_VK_STOP = 413,
	CEA_VK_EJECT_TOGGLE = 414,
	CEA_VK_PLAY = 415,
	CEA_VK_RECORD = 416,
	CEA_VK_FAST_FWD = 417,
	CEA_VK_PLAY_SPEED_UP = 418,
	CEA_VK_PLAY_SPEED_DOWN = 419,
	CEA_VK_PLAY_SPEED_RESET = 420,
	CEA_VK_RECORD_SPEED_NEXT = 421,
	CEA_VK_GO_TO_START = 422,
	CEA_VK_GO_TO_END = 423,
	CEA_VK_PREV = 424,
	CEA_VK_NEXT = 425,
	CEA_VK_RANDOM_TOGGLE = 426,
	CEA_VK_CHANNEL_UP = 427,
	CEA_VK_CHANNEL_DOWN = 428,
	CEA_VK_STORE_FAVORITE_0 = 429,
	CEA_VK_STORE_FAVORITE_1 = 430,
	CEA_VK_STORE_FAVORITE_2 = 431,
	CEA_VK_STORE_FAVORITE_3 = 432,
	CEA_VK_RECALL_FAVORITE_0 = 433,
	CEA_VK_RECALL_FAVORITE_1 = 434,
	CEA_VK_RECALL_FAVORITE_2 = 435,
	CEA_VK_RECALL_FAVORITE_3 = 436,
	CEA_VK_CLEAR_FAVORITE_0 = 437,
	CEA_VK_CLEAR_FAVORITE_1 = 438,
	CEA_VK_CLEAR_FAVORITE_2 = 439,
	CEA_VK_CLEAR_FAVORITE_3 = 440,
	CEA_VK_SCAN_CHANNELS_TOGGLE = 441,
	CEA_VK_PINP_TOGGLE = 442,
	CEA_VK_SPLIT_SCREEN_TOGGLE = 443,
	CEA_VK_DISPLAY_SWAP = 444,
	CEA_VK_SCREEN_MODE_NEXT = 445,
	CEA_VK_VIDEO_MODE_NEXT = 446,
	CEA_VK_VOLUME_UP = 447,
	CEA_VK_VOLUME_DOWN = 448,
	CEA_VK_MUTE = 449,
	CEA_VK_SURROUND_MODE_NEXT = 450,
	CEA_VK_BALANCE_RIGHT = 451,
	CEA_VK_BALANCE_LEFT = 452,
	CEA_VK_FADER_FRONT = 453,
	CEA_VK_FADER_REAR = 454,
	CEA_VK_BASS_BOOST_UP = 455,
	CEA_VK_BASS_BOOST_DOWN = 456,
	CEA_VK_INFO = 457,
	CEA_VK_GUIDE = 458,
	CEA_VK_TELETEXT = 459,
	CEA_VK_SUBTITLE = 460,
	CEA_VK_BACK = 461,
	CEA_VK_MENU = 462,
	CEA_VK_PLAY_PAUSE = 463,
	CEA_VKEYS
};

/* For Unicode font's range  <font unicoderange="">  */
/* CEA-2014-A 5.2.1.a.4.f and http://www.evertype.com/standards/iso10646/ucs-collections.html*/ 
enum {
	CEA_FONT_RANGE_UNDEFINED = 0,
	CEA_FONT_RANGE_BASIC_LATIN = 1,			/* basic latin	0020-007E */
	CEA_FONT_RANGE_LATIN_1_SUPPLEMENT = 2,	/* latin-1 supplement	00A0-00FF */
	CEA_FONT_RANGE_LATIN_EXTENDED_A = 3,	/* latin extended-a	0100-017F */
	CEA_FONT_RANGE_LATIN_EXTENDED_B = 4,	/* latin extended-b	0180-024F */
	CEA_FONT_RANGE_IPA_EXTENSIONS = 5,		/* ipa extensions	0250-02AF */
	CEA_FONT_RANGE_SPACING_MODIFIER_LETTERS = 6,	/* spacing modifier letters	02B0-02FF */
	CEA_FONT_RANGE_COMBINING_DIACRITICAL_MARKS = 7,	/* combining diacritical marks	0300-036F */
	CEA_FONT_RANGE_BASIC_GREEK = 8,			/* basic greek	0370-03CF */
	CEA_FONT_RANGE_GREEK_SYMBOLS_AND_COPTIC = 9,	/* greek symbols and coptic	03D0-03FF */
	CEA_FONT_RANGE_CYRILLIC = 10,			/* cyrillic	0400-04FF */
	CEA_FONT_RANGE_ARMENIAN = 11,			/* armenian	0530-058F */
	CEA_FONT_RANGE_BASIC_HEBREW = 12,		/* basic hebrew	05D0-05EA */
	CEA_FONT_RANGE_HEBREW_EXTENDED = 13,	/* hebrew extended	0590-05CF, 05EB-05FF */
	CEA_FONT_RANGE_BASIC_ARABIC = 14,		/* basic arabic	0600-0652 */
	CEA_FONT_RANGE_ARABIC_EXTENDED = 15,	/* arabic extended	0653-06FF */
	CEA_FONT_RANGE_DEVANAGARI = 16,			/* devanagari	0900-097F, 200C-200D */
	CEA_FONT_RANGE_BENGALI = 17,			/* bengali	0980-09FF, 200C-200D */
	CEA_FONT_RANGE_GURMUKHI = 18,			/* gurmukhi	0A00-0A7F, 200C-200D */
	CEA_FONT_RANGE_GUJARATI = 19,			/* gujarati	0A80-0AFF, 200C-200D */
	CEA_FONT_RANGE_ORIYA = 20,				/* oriya	0B00-0B7F, 200C-200D */
	CEA_FONT_RANGE_TAMIL = 21,				/* tamil	0B80-0BFF, 200C-200D */
	CEA_FONT_RANGE_TELUGU = 22,				/* telugu	0C00-0C7F, 200C-200D */
	CEA_FONT_RANGE_KANNADA = 23,			/* kannada	0C80-0CFF, 200C-200D */
	CEA_FONT_RANGE_MALAYALAM = 24,			/* malayalam	0D00-0D7F, 200C-200D */
	CEA_FONT_RANGE_THAI = 25,				/* thai	0E00-0E7F */
	CEA_FONT_RANGE_LAO = 26,				/* lao	0E80-0EFF */
	CEA_FONT_RANGE_BASIC_GEORGIAN = 27,		/* basic georgian	10D0-10FF */
	CEA_FONT_RANGE_GEORGIAN_EXTENDED = 28,	/* georgian extended	10A0-10CF */
	CEA_FONT_RANGE_HANGUL_JAMO = 29,		/* hangul jamo	1100-11FF */
	CEA_FONT_RANGE_LATIN_EXTENDED_ADDITIONAL = 30,	/* latin extended additional	1E00-1EFF */
	CEA_FONT_RANGE_GREEK_EXTENDED = 31,		/* greek extended	1F00-1FFF */
	CEA_FONT_RANGE_GENERAL_PUNCTUATION = 32,	/* general punctuation	2000-206F */
	CEA_FONT_RANGE_SUPERSCRIPTS_AND_SUBSCRIPTS = 33,	/* superscripts and subscripts	2070-209F */
	CEA_FONT_RANGE_CURRENCY_SYMBOLS = 34,	/* currency symbols	20A0-20CF */
	CEA_FONT_RANGE_COMBINING_DIACRITICAL_MARKS_FOR_SYMBOLS = 35,	/* combining diacritical marks for symbols	20D0-20FF */
	CEA_FONT_RANGE_LETTERLIKE_SYMBOLS = 36,	/* letterlike symbols	2100-214F */
	CEA_FONT_RANGE_NUMBER_FORMS = 37,		/* number forms	2150-218F */
	CEA_FONT_RANGE_ARROWS = 38,				/* arrows	2190-21FF */
	CEA_FONT_RANGE_MATHEMATICAL_OPERATORS = 39,	/* mathematical operators	2200-22FF */
	CEA_FONT_RANGE_MISCELLANEOUS_TECHNICAL = 40,	/* miscellaneous technical	2300-23FF */
	CEA_FONT_RANGE_CONTROL_PICTURES = 41,	/* control pictures	2400-243F */
	CEA_FONT_RANGE_OPTICAL_CHARACTER_RECOGNITION = 42,	/* optical character recognition	2440-245F */
	CEA_FONT_RANGE_ENCLOSED_ALPHANUMERICS = 43,	/* enclosed alphanumerics	2460-24FF */
	CEA_FONT_RANGE_BOX_DRAWING = 44,		/* box drawing	2500-257F */
	CEA_FONT_RANGE_BLOCK_ELEMENTS = 45,		/* block elements	2580-259F */
	CEA_FONT_RANGE_GEOMETRIC_SHAPES = 46,	/* geometric shapes	25A0-25FF */
	CEA_FONT_RANGE_MISCELLANEOUS_SYMBOLS = 47,	/* miscellaneous symbols	2600-26FF */
	CEA_FONT_RANGE_DINGBATS = 48,			/* dingbats	2700-27BF */
	CEA_FONT_RANGE_CJK_SYMBOLS_AND_PUNCTUATION = 49,	/* cjk symbols and punctuation	3000-303F */
	CEA_FONT_RANGE_HIRAGANA = 50,			/* hiragana	3040-309F */
	CEA_FONT_RANGE_KATAKANA = 51,			/* katakana	30A0-30FF */
	CEA_FONT_RANGE_BOPOMOFO = 52,			/* bopomofo	3100-312F */
	CEA_FONT_RANGE_HANGUL_COMPATIBILITY_JAMO = 53,	/* hangul compatibility jamo	3130-318F */
	CEA_FONT_RANGE_CJK_MISCELLANEOUS = 54,	/* cjk miscellaneous	3190-319F */
	CEA_FONT_RANGE_ENCLOSED_CJK_LETTERS_AND_MONTHS = 55,	/* enclosed cjk letters and months	3200-32FF */
	CEA_FONT_RANGE_CJK_COMPATIBILITY = 56,	/* cjk compatibility	3300-33FF */
	CEA_FONT_RANGE_HANGUL = 57,				/* hangul	3400-3D2D */
	CEA_FONT_RANGE_HANGUL_SUPPLEMENTARY_A = 58,	/* hangul supplementary-a	3D2E-44B7 */
	CEA_FONT_RANGE_HANGUL_SUPPLEMENTARY_B = 59,	/* hangul supplementary-b	44B8-4DFF */
	CEA_FONT_RANGE_CJK_UNIFIED_IDEOGRAPHS = 60,	/* cjk unified ideographs	4E00-9FFF */
	CEA_FONT_RANGE_PRIVATE_USE_AREA = 61,	/* private use area	E000-F8FF */
	CEA_FONT_RANGE_CJK_COMPATIBILITY_IDEOGRAPHS = 62,	/* cjk compatibility ideographs	F900-FAFF */
	CEA_FONT_RANGE_ALPHABETIC_PRESENTATION_FORMS = 63,	/* alphabetic presentation forms	FB00-FB4F */
	CEA_FONT_RANGE_ARABIC_PRESENTATION_FORMS_A = 64,	/* arabic presentation forms-a	FB50-FDFF */
	CEA_FONT_RANGE_COMBINING_HALF_MARKS = 65,	/* combining half marks	FE20-FE2F */
	CEA_FONT_RANGE_CJK_COMPATIBILITY_FORMS = 66,	/* cjk compatibility forms	FE30-FE4F */
	CEA_FONT_RANGE_SMALL_FORM_VARIANTS = 67,	/* small form variants	FE50-FE6F */
	CEA_FONT_RANGE_ARABIC_PRESENTATION_FORMS_B = 68,	/* arabic presentation forms-b	FE70-FEFE */
	CEA_FONT_RANGE_HALFWIDTH_AND_FULLWIDTH_FORMS = 69,	/* halfwidth and fullwidth forms	FF00-FFEF */
	CEA_FONT_RANGE_SPECIALS	= 70,			/* specials	FFF0-FFFD */
	CEA_FONT_RANGE_HANGUL_EXTENDED = 71,	/* hangul extended	AC00-D7A3 */
	CEA_FONT_RANGE_ETHIOPIC = 73,			/* ethiopic	1200-137F */
	CEA_FONT_RANGE_UNIFIED_CANADIAN_ABORIGINAL_SYLLABICS = 74,	/* unified canadian aboriginal syllabics	1400-167F */
	CEA_FONT_RANGE_CHEROKEE = 75,			/* cherokee	13A0-13FF */
	CEA_FONT_RANGE_YI_SYLLABLES = 76,		/* yi syllables	A000-A48F */
	CEA_FONT_RANGE_YI_RADICALS = 77,		/* yi radicals	A490-A4CF */
	CEA_FONT_RANGE_BRAILLE_PATTERNS = 80,	/* braille patterns	2800-28FF */
	CEA_FONT_RANGE_CJK_UNIFIED_IDEOGRAPHS_EXTENSION_A = 81,	/* cjk unified ideographs extension a	3400-4DBF */
	CEA_FONT_RANGE_OGHAM = 82,				/* ogham	1680-169F */
	CEA_FONT_RANGE_RUNIC = 83,				/* runic	16A0-16FF */
	CEA_FONT_RANGE_SINHALA = 84,			/* sinhala	0D80-0DFF */
	CEA_FONT_RANGE_SYRIAC = 85,				/* syriac	0700-074F */
	CEA_FONT_RANGE_THAANA = 86,				/* thaana	0780-07BF */
	CEA_FONT_RANGE_BURMESE = 87,			/* burmese	1700-177F */
	CEA_FONT_RANGE_KHMER = 88,				/* khmer	1780-17FF */
	CEA_FONT_RANGE_BMP = 300,				/* bmp	0000-D7FF, E000-FFFD */
	CEA_FONT_RANGE_GREEK = 1001,			/*	greek	0370 - 03FF */
	CEA_FONT_RANGE_CHINESE_IDEOGRAPHS = 1002,	/* chinese ideographs	Chinese National Standard GB 18030-2000 */
	CEA_FONT_RANGE_KOREAN = 1003,			/* korean	AC00-D7AF */
	CEA_FONT_RANGE_JAPANESE = 1004,			/* japanese	4E00-9FBF */
	CEA_FONT_RANGES
};

/* For font's type  <font type="">  */
/* CEA-2014-A 5.2.1.a.4.f */
enum {
	CEA_FONT_TYPE_UNDEFINED,
	CEA_FONT_TYPE_SERIF,					/* serif	normal fonts with serifs */
	CEA_FONT_TYPE_SANS_SERIF,				/* sans-serif	normal fonts without serifs */
	CEA_FONT_TYPE_CURSIVE,					/* cursive	fonts that emulate handwriting */
	CEA_FONT_TYPE_FANTASY,					/* fantasy	decorative fonts, for titles, etc. */
	CEA_FONT_TYPE_MONOSPACE,				/* monospace	fixed-width fonts */
    CEA_FONT_TYPES
};

/* For Mime-types <mime-extensions> */
/* <mime-extensions version= is not supported> */
enum {
	CEA_MIME_UNDEFINED,
	CEA_MIME_TEXT_HTML,						/* text/html */
	CEA_MIME_APPLICATION_XHTML,				/* application/xhtml+xml */
	CEA_MIME_TEXT_PLAIN,					/* text/plain */
	CEA_MIME_TEXT_XML,						/* text/xml */
	CEA_MIME_APPLICATION_XML,				/* application/xml */
	CEA_MIME_IMAGE_GIF,						/* image/gif */
	CEA_MIME_IMAGE_JPEG,					/* image/jpeg */
	CEA_MIME_IMAGE_PJPEG,					/* image/pjpeg */
	CEA_MIME_IMAGE_PNG,						/* image/png */
	CEA_MIME_IMAGE_BMP,						/* image/bmp */
	CEA_MIME_VIDEO_X_MNG,					/* video/x-mng */
	CEA_MIME_TEXT_CSS,						/* text/css */
	CEA_MIME_TEXT_JAVASCRIPT,				/* text/javascript */
	CEA_MIME_APPLICATION_X_JAVASCRIPT,		/* application/x-javascript */
	CEA_MIME_APPLICATION_SMIL,				/* application/smil */
	CEA_MIME_MESSAGE_RFC822,				/* message/rfc822 */
	CEA_MIME_APPLICATION_OCTET_STREAM,		/* application/octet-stream */
	CEA_MIME_APPLICATION_X_GZIP,			/* application/x-gzip */

	CEA_MIME_MULTIPART_MIXED,				/* multipart/mixed */
	CEA_MIME_MULTIPART_RELATED,				/* multipart/related */
	CEA_MIME_MULTIPART_ALTERNATIVE,			/* multipart/alternative */
	CEA_MIME_MULTIPART_BYTERANGES,			/* multipart/byteranges */

	CEA_MIME_APPLICATION_RDF,				/* application/rdf+xml */
	CEA_MIME_APPLICATION_RSS,				/* application/rss+xml */
	CEA_MIME_APPLICATION_ATOM,				/* application/atom+xml */
	CEA_MIME_APPLICATION_OPML,				/* application/opml+xml */
	CEA_MIME_APPLICATION_X_NETCDF,			/* application/x-netcdf */
	CEA_MIME_APPLICATION_X_XBEL,			/* application/x-xbel */
	CEA_MIME_APPLICATION_X_URL,				/* application/x-url */

	CEA_MIME_TEXT_WML,						/* text/vnd.wap.wml */
	CEA_MIME_IMAGE_WBMP,					/* image/vnd.wap.wbmp */
	CEA_MIME_TEXT_WMLSCRIPT,				/* text/vnd.wap.wmlscript */
	CEA_MIME_APPLICATION_WBXML,				/* application/vnd.wap.wbxml */
	CEA_MIME_APPLICATION_WMLC,				/* application/vnd.wap.wmlc */
	CEA_MIME_APPLICATION_WMLSC,				/* application/vnd.wap.wmlsc */

	CEA_MIME_IMAGE_SVG,						/* image/svg+xml */
	CEA_MIME_APPLICATION_PDF,				/* application/pdf */
	CEA_MIME_APPLICATION_X_SHOCKWAVE_FLASH,	/* application/x-shockwave-flash */
	CEA_MIME_APPLICATION_FUTURESPLASH,		/* application/futuresplash */
	CEA_MIME_APPLICATION_X_DIRECTOR,		/* application/x-director */
	CEA_MIME_AUDIO_X_PN_REALAUDIO,			/* audio/x-pn-realaudio	*/
	CEA_MIME_APPLICATION_X_JAVA,			/* application/x-java */

	CEA_MIME_AUDIO_MIDI,					/* audio/midi */
	CEA_MIME_AUDIO_X_WAV,					/* audio/x-wav */
	CEA_MIME_AUDIO_X_AIFF,					/* audio/x-aiff */
	CEA_MIME_AUDIO_BASIC,					/* audio/basic */
	CEA_MIME_VIDEO_MPEG,					/* video/mpeg */
	CEA_MIME_AUDIO_MPEG,					/* audio/mpeg */

	CEA_MIME_APPLICATION_X_TAR,				/* application/x-tar */
	CEA_MIME_APPLICATION_ZIP,				/* application/zip */
	CEA_MIME_VIDEO_X_MSVIDEO,				/* video/x-msvideo */
	CEA_MIME_VIDEO_QUICKTIME,				/* video/quicktime */
	CEA_MIME_VIDEO_3GPP,					/* video/3gpp */
	CEA_MIME_VIDEO_3GPP2,					/* video/3gpp2 */
	CEA_MIME_AUDIO_3GPP,					/* audio/3gpp */
	CEA_MIME_AUDIO_3GPP2,					/* audio/3gpp2 */
	CEA_MIME_VIDEO_X_MS_WMV,				/* video/x-ms-wmv */
	CEA_MIME_VIDEO_X_MS_ASF,				/* video/x-ms-asf */
	CEA_MIME_VIDEO_X_MS_ASX,				/* video/x-ms-asx */
	CEA_MIME_VIDEO_X_MS_WVX,				/* video/x-ms-wvx */
	CEA_MIME_VIDEO_X_MS_WM,					/* video/x-ms-wm */
	CEA_MIME_AUDIO_X_MS_WMA,				/* audio/x-ms-wma */
	CEA_MIME_AUDIO_X_MS_WAX,				/* audio/x-ms-wax */
	CEA_MIME_AUDIO_X_GSM,					/* audio/x-gsm */
	CEA_MIME_TEXT_XSL,						/* text/xsl */
	CEA_MIME_IMAGE_TIFF,					/* image/tiff */
	CEA_MIME_IMAGE_X_ICON,					/* image/x-icon */
	CEA_MIME_IMAGE_X_XPIXMAP,				/* image/x-xpixmap */
	CEA_MIME_IMAGE_X_XBITMAP,				/* image/x-xbitmap */
	CEA_MIME_MODEL_VRML,					/* model/vrml */
	CEA_MIME_X_WORLD_X_VRML,				/* x-world/x-vrml */

	CEA_MIME_APPLICATION_WORD,				/* application/word */
	CEA_MIME_APPLICATION_X_WORD,			/* application/x-word */
	CEA_MIME_APPLICATION_MSWORD,			/* application/msword */
	CEA_MIME_APPLICATION_X_MSWORD,			/* application/x-msword */
	CEA_MIME_APPLICATION_VND_MS_WORD,		/* application/vnd.ms-word */
	CEA_MIME_APPLICATION_EXCEL,				/* application/excel */
	CEA_MIME_APPLICATION_X_EXCEL,			/* application/x-excel */
	CEA_MIME_APPLICATION_MSEXCEL,			/* application/msexcel */
	CEA_MIME_APPLICATION_X_MSEXCEL,			/* application/x-msexcel */
	CEA_MIME_APPLICATION_VND_MS_EXCEL,		/* application/vnd.ms-excel */
	CEA_MIME_TEXT_CSV,						/* text/csv	*/
	CEA_MIME_TEXT_COMMA_SEPARATED_VALUES,	/* text/comma-separated-values */
	CEA_MIME_APPLICATION_POWERPOINT,		/* application/powerpoint */
	CEA_MIME_APPLICATION_X_POWERPOINT,		/* application/x-powerpoint */
	CEA_MIME_APPLICATION_MSPOWERPOINT,		/* application/mspowerpoint */
	CEA_MIME_APPLICATION_X_MSPOWERPOINT,	/* application/x-mspowerpoint */
	CEA_MIME_APPLICATION_VND_MS_POWERPOINT,	/* application/vnd.ms-powerpoint */
	CEA_MIME_APP_OMA_DRM_MESSAGE,			/* application/vnd.oma.drm.message */
	CEA_MIME_APP_OMA_DRM_CONTENT,			/* application/vnd.oma.drm.content */
	CEA_MIMES
};

/* Type of URI (for OPENURI event or 3PN) to be retrieved by */
/* Application from DLNA, specified by slim_int in_type of */
/* ceaExtGetURIPeer(out_uri, in_max_length, in_type) */
enum {
	CEA_GETURI_TYPE_EVENT_URI,				/* OPENURI event  */
	CEA_GETURI_TYPE_3PN_MULTICAST,			/* Multicast Third Party Notification */
	CEA_GETURI_TYPES	
};

enum {
	CEA_3PN_POLLING_STATUS_BEGIN	/* Polling�J�n */
	, CEA_3PN_POLLING_STATUS_DISPLAY/* notification NotifyURL�\���J�n */
	, CEA_3PN_POLLING_STATUS_TIMEOUT/* Polling������Timeout�G���[���������A�ڑ����g���C��������l�𒴂��� */
	, CEA_3PN_POLLING_STATUS_NOMEM	/* Polling�����Ń������s���G���[���������� */
	, CEA_3PN_POLLING_STATUS_CANCEL	/* �T�[�o����notification URL "?cancel"�����M���� */
	, CEA_3PN_POLLING_STATUS_SAME	/* �T�[�o����last displayed notification�Ɠ���notificationID�����M���� */
	, CEA_3PN_POLLING_STATUS_END	/* Polling�I�� */
	, CEA_3PN_POLLING_STATUS
};

/* ceaExt3PNMultiCGetInfoPeer(in_type) */
enum {
	CEA_3PN_MULTICASE_INFO_TYPE_PRIORITY/* event levels */
	, CEA_3PN_MULTICASE_INFO_TYPE_NAME/* friendlyName */
	, CEA_3PN_MULTICASE_INFO_TYPES
};

/* Function prototypes */
slim_int ceaExtSetBrowserCapabilityPeer(TCEACapability *in_capability);
slim_int ceaExtGetUserAgentProfilePeer(slim_char *out_profile, slim_int in_max_length);
slim_int ceaExtGetURIPeer(slim_char *out_uri, slim_int in_max_length, slim_int in_type);

slim_int ceaExtGetFontInfoPeer(TCEAFont *out_fFont);
slim_int ceaExtGetFontInfoSizePeer(slim_int *out_fontsize);
slim_int ceaExtGetVKeyInfoPeer(slim_int *out_vkey);
slim_int ceaExtGetVKeyInfoSizePeer(slim_int *out_vkeysize);
slim_int ceaExtGetOverlayInfoPeer(slim_bool in_islocal, slim_int *out_type);

void ceaExt3PNPollingNotifyPeer(slim_int in_status);
slim_int ceaExt3PNMultiCGetInfoPeer(slim_char *out_info, slim_int in_type);

TColor waveExGetPeepHoleColorPeer(void);

#endif /* CE-HTML Extension */

SLIM_END_C_LINKAGE

#endif /* CE_APPPEER_H */

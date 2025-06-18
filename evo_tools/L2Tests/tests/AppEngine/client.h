/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
Newco Humax BCM 7356 HD PVRs
******************************************************************************/

#ifndef _CLIENT_H_
#define _CLIENT_H_

/*****************************************
           GENERAL SETTINGS
******************************************/

/*  DEFAULT BOX TYPE:
    The application needs to define the type of box used, whether
    its a cable box or a satellite box.
    values: SATELLITE_BOX for satellite box type and CABLE_BOX for cable type box
*/
#ifndef SATELLITE_BOX
    #define SATELLITE_BOX
#endif

#define CLIENT_SATELLITE_BOX                        (TRUE)
#define CLIENT_SI_MONITORING_ENABLED                (FALSE)
#define CLIENT_DEFAULT_PIN_CONTROL                  { 3, 10 }
#define CLIENT_PIN_CONTROL_TYPE_ORDER               {PIN_TYPE_CARD}
#define CLIENT_UPDATE_NVRAM_PARAMS_VERSION          (1)
#define CLIENT_DEFAULT_STARTUP_CHANNEL_NUM          (1)
#define CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER     {1}
#define CLIENT_OVERRIDE_TIMEOFFSET_FROM_TOT         (TRUE)
/* This is used to update new pin in case old pin is not known and new pin
is validated succesfully from cloud*/
#define CLIENT_MAGIC_PIN_CODE {0xfe, 0xfe, 0xfe, 0xfe}

/*  CLIENT_MAX_NUM_USERS
    This value defines the maximum number of users that
    will be supported by the application. These users will each
    have their own list of favourite services.

    NOTE:
    Engine supports MAX 20 favourite services and 5 MAX favourite users.
    Hence, not more that a max value of 5 should be defined here

    The max number of favourite services per user will be
    (20 / CLIENT_MAX_NUM_USERS). For e.g if 5 favourite users are defined ,
    then the max number of services that can be stored as favourites per
    user is 4.
*/
#define CLIENT_MAX_NUM_USERS                        (1)
#define CLIENT_ENABLE_ENHANCED_KEY_ON_BOOT_UP       (TRUE)

#define CLIENT_FAV_USER_NAMES   \
{   "Viewer 1", \
    "Viewer 2", \
    "Viewer 3", \
    "Viewer 4"  \
}

/* Favourite Db Refresh on BAT Update */
#define CLIENT_DB_REFRESH_ON_BROADCASTER_SERVICELIST_UPDATE {2, TRUE}

/*  CLIENT_NUM_SERVICES_WITH_EIT_SCH:
    This value is used during the initialisation of the EIT Services by the EPG Engines.
    If this number > half the number of EIT services supported by the Core, then only up
    to 4 days of schedule will be stored, otherwise up to 8 days will be stored.

    200 EIT Services supported by Core 3.1 currently (Feb. 2005).
*/
#define CLIENT_NUM_SERVICES_WITH_EIT_SCH                    (500)
/* CLIENT_BOUQUET_BASE_VALUE:
   The Default client bouqet  base value used to obtain the bouquet ID.
*/
#define CLIENT_BOUQUET_BASE_VALUE                           (0x0)
/* CLIENT_SUB_BOUQUET_BASE_VALUE:
   The  client sub bouqet  base offset value used to obtain the bouquet .
*/
#define CLIENT_SUB_BOUQUET_BASE_OFFSET                      (0x0000)
/* CLIENT_BOUQUET_BASE_OFFSET:
   The Default client bouqet  base value used to obtain the bouquet ID.
*/
#define CLIENT_BOUQUET_BASE_OFFSET                          (0x7FFF)
/* Aspect Ratio Refactoring*/
/* Set the below define to TRUE if display format is to be applied in PIG*/
#define CLIENT_ENABLE_DISPLAY_FORMAT_FOR_MINIMIZED_VIDEO_WITHIN_EPG (TRUE)
/* CLIENT_DEFAULT_BROADCASTER_NETWORK_TUNE_DURATION
    Default max duration where stb can tune to other network service.
*/
#define CLIENT_DEFAULT_BROADCASTER_NETWORK_TUNE_DURATION    (108000)
/*  CLIENT_NUM_DAYS_OF_EIT_SCH:
    This value holds the num of days of EIT Schedule
*/
#define CLIENT_NUM_DAYS_OF_EIT_SCH                          (8)
/*  CLIENT_DEFAULT_FIRST_FAV_PSEUDO:
    This is the channel number of the first channel in the favourites list.
*/
#define CLIENT_DEFAULT_FIRST_FAV_PSEUDO                     (900)
/* valid BAT pseudo channel number End value for Newco */
#define CLIENT_INVALID_PSEDUO_CHANNEL_NUMBER                (10000)
#define CLIENT_DEFAULT_HIDDEN_LCN_START_NUMBER              (CLIENT_INVALID_PSEDUO_CHANNEL_NUMBER-1)
#define CLIENT_FTA_BASE_CHANNEL_NO                          (1001)
/*  CLIENT_DEFAULT_LOCAL_TIME_OFFSET_MINS
    The default time offset value to be set in the NVRAM when the STB is powered up
    for the first time or set up is not done. For DBS 120.
*/
#define CLIENT_DEFAULT_LOCAL_TIME_OFFSET_MINS               (0)
/*  CLIENT_DEFAULT_BANNER_TIMEOUT_SECS:
    Default duration for which the banner should be displayed.
*/
#define CLIENT_DEFAULT_BANNER_TIMEOUT_SECS                  (5)
/*  CLIENT_DEFAULT_BOOKED_PROGRAM_ALERT_TIME:
    Default settings value before which the user would be notified of a booked prog.
*/
#define CLIENT_DEFAULT_BOOKED_PROGRAM_ALERT_TIME            (60)
/*  CLIENT_DEFAULT_AUTO_TUNE_OPTION:
    This is the default auto tune option to be set in the NVRAM when the STB is powered up
    for the first time or set up is not done.
*/
#define CLIENT_DEFAULT_AUTO_TUNE_OPTION                     (1)
/*  CLIENT_DEFAULT_NO_SUBTITLES_ON_SAME_AUDIO_OPTION:
    The default "no subtitle on same audio" option to be set in the NVRAM when the STB
    is powered up for the first time or set up is not done.
*/
#define CLIENT_DEFAULT_NO_SUBTITLES_ON_SAME_AUDIO_OPTION    (FALSE)
/*  CLIENT_DEFAULT_URGENT_MAIL_ON:
    Default value held on the NVRAM for urgent mail on/off
*/
#define CLIENT_DEFAULT_URGENT_MAIL_ON                       (TRUE)
/*  CLIENT_DEFAULT_BOX_LANG:
    Default value held on the NVRAM for box language
*/
#define CLIENT_DEFAULT_BOX_LANG         {'e','n','g' }
/*  DEFAULT AUDIO & SUBTITLES PREF LANGUAGE:
    Default audio pref1 & pref2 languages to be held with core.
*/
#define CLIENT_DEFAULT_AUDIO_PREF1_LANG         {'e', 'n', 'g' }
#define CLIENT_DEFAULT_AUDIO_PREF2_LANG         {'m', 'a', 'y' }
#define CLIENT_DEFAULT_AUDIO_PREF3_LANG         {'e', 'n', 'g' }
#define CLIENT_DEFAULT_SUBTITLE_PREF1_LANG      {'m', 'a', 'y' }
#define CLIENT_DEFAULT_SUBTITLE_PREF2_LANG      {'e', 'n', 'g' }
#define CLIENT_DEFAULT_SUBTITLE_PREF3_LANG      {'e', 'n', 'g' }
/*  CLIENT_DEFAULT_ASPECT_RATIO:
    Default tv Aspect Ratio
*/
#define CLIENT_DEFAULT_ASPECT_RATIO                          (TV_4_3)
/*  CLIENT_DEFAULT_PERCENTAGE_VOLUME_LEVEL:
    Default percentage volume level.
*/
#define CLIENT_DEFAULT_PERCENTAGE_VOLUME_LEVEL               (75)
/*  PARENTAL_RATING_OVERRIDE_TIMEOUT:
    Default time (in seconds) that parental lock is disabled for, to allow for surfing
    off an overridden channel. The timer starts when leaving any overridden channel.
*/
#define PARENTAL_RATING_OVERRIDE_TIMEOUT                     (120)
/*  BLOCKED_CHANNEL_OVERRIDE_TIMEOUT:
    Default time (in seconds) that parental block is disabled for, to allow for surfing
    off an overridden channel. The timer starts when leaving any overridden channel.
*/
#define CLIENT_BLOCKED_CHANNEL_OVERRIDE_TIMEOUT              (120)
/*  CLIENT_REMINDER_NOTIFY_TIME:
    Default reminder notify time before 120 Seconds
*/
#define CLIENT_REMINDER_NOTIFY_TIME                          (2* 60 * 1000)
/* Not used
#define CLIENT_MAX_FAV_SERVICES                              (100)
#define CLIENT_MAX_BLOCKED_SERVICES                          (100)
*/
#define CLIENT_DISABLE_EIT_SCH_NOTIFICATION                  (TRUE)
/* This is used to define set of keys for which the iapp will be exited, if iapp is not handling the key.
This is in addition to the default keys mapped in APPEngine */
#define CLIENT_INTERACTIVE_EXIT_KEY                          {0x000801c3, 0x000801c4, 0x000801c1, 0x000801c2,\
                                                              0x000801a2, 0x000801a1, 0x000801e1, 0x000801e2,\
                                                              0x00080908, 0x000801a0, 0x00080904, 0x00080903,\
                                                              0x00080902, 0x00080140, 0x000801f1, 0x00080130,\
                                                              0x00080180, 0x00080901, 0x00080905, 0x00080906,\
                                                              0x00080907, 0x00080923, 0x0008090A, 0x0008090B,\
                                                              0x0008090C, 0x0008090D, 0x0008090E, 0x0008091F,\
                                                              0x000803E4, 0x000A0004}
#if 0
/*
    FONTS USED FOR THIS CLIENT
*/
/* Following are the definitions of the fonts supported by EPG Engines */
extern  CORE_FONT STARF24_corefont;
extern  CORE_FONT lte50543_corefont;
extern  CORE_FONT tt0180c__corefont;
extern  CORE_FONT HelveticaWorld_Bold_corefont;
extern  CORE_FONT HelveticaWorld_Regular_corefont;

static ISO639 zho_lang = { {'z','h','o'} };
static ISO639 chi_lang = { {'c','h','i'} };

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
extern CORE_FONT Trebuc_t819_corefont;
extern CORE_FONT TamilOTS_t819_corefont;
extern CORE_FONT myingheibold18030ctd_t0819_corefont;
#define FEATURE_JVM_FONTS \
    ,{&Trebuc_t819_corefont,(UBYTE*)"Trebuchet MS",  CHARSET_UNICODE,    0,     FALSE,          TRUE}, \
    {&TamilOTS_t819_corefont,(UBYTE*)"Tamil OTS for NDS",  CHARSET_UNICODE,    0,     FALSE,          TRUE}, \
    {&myingheibold18030ctd_t0819_corefont, (UBYTE*)"MYingHeiGB18030C-Bold", CHARSET_UNICODE,    0,     FALSE,          TRUE}
#else
#define FEATURE_JVM_FONTS
#endif

#define CLIENT_FONT_DEFS \
    {&lte50543_corefont,              (UBYTE*)"TradeGothic",           CHARSET_UNICODE,    0,     FALSE,          TRUE},\
    {&STARF24_corefont,               (UBYTE*)"Star",                  CHARSET_ANSI,       28,    FALSE,          TRUE},\
    {&tt0180c__corefont,              (UBYTE*)"tt0180c_",              CHARSET_UNICODE,    28,    FALSE,          TRUE},\
    {&HelveticaWorld_Bold_corefont,   (UBYTE*)"Helvetica World Bold",  CHARSET_UNICODE,    0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,(UBYTE*)"Helvetica World",       CHARSET_UNICODE,    0,     FALSE,          TRUE}\
    FEATURE_JVM_FONTS

#define CLIENT_CC_FONTS \
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE},\
    {&HelveticaWorld_Regular_corefont,           (UBYTE*)"Helvetica World",  CHARSET_UNICODE,   0,     FALSE,          TRUE}

/* language, subtitle_font_flags, font, point_size, font_style, scaling_factor, justification, font_map*/
#define CLIENT_SUBTITLE_FONT_LIST \
        { &zho_lang,      (TTML_SUBTITLE | SUB_720X576_RESOLUTION | SUB_1280X720_RESOLUTION | SUB_1920X1080_RESOLUTION), (CORE_FONT*)&myingheibold18030ctd_t0819_corefont,  34, FONT_STYLE_ANY, SF_1_1, JFY_LEFT, NULL},\
        { &chi_lang,      (TTML_SUBTITLE | SUB_720X576_RESOLUTION | SUB_1280X720_RESOLUTION | SUB_1920X1080_RESOLUTION), (CORE_FONT*)&myingheibold18030ctd_t0819_corefont,  34, FONT_STYLE_ANY, SF_1_1, JFY_LEFT, NULL},\
        { NULL,      (TTML_SUBTITLE | SUB_720X576_RESOLUTION | SUB_1280X720_RESOLUTION | SUB_1920X1080_RESOLUTION), (CORE_FONT*)&lte50543_corefont,  34, FONT_STYLE_ANY, SF_1_1, JFY_LEFT, NULL},\
        { NULL, (DVB_TEXT_SUBTITLE | TELETEXT_SUBTITLE | SUB_720X576_RESOLUTION | SUB_1280X720_RESOLUTION | SUB_1920X1080_RESOLUTION), (CORE_FONT*)&STARF24_corefont, 34, FONT_STYLE_ANY, SF_1_1, JFY_LEFT, NULL}

#define CLIENT_SUBTITLE_FONTS_COUNT (4)
#endif

/*
SUBTITLE Font
This font is used for Subtitle display.
*/
//#define CLIENT_SUBTITLE_FONT ((FONT *)STARF24_corefont.font_ptr.bm_font) /* Font list is added. So this is not needed */
/*
CLIENT_SUBTITLE_SUPPORTED
This constant is used to enable or disable Subtitle support
*/
#define CLIENT_SUBTITLE_SUPPORTED                               (TRUE)

/*
    TUNING PARAMETERS AND ENTRY POINTS
*/
/*  CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX:
    Default entry point index to the list of Entry points.
*/
#define CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX                (0)

/*To support default configuration to shown on FTI screen as per requirement
setting default lnb mode to SUPER_LNB_DEVICE
{UNIVERSAL = 0 , SATCR = 1 , SUPER_LNB_DEVICE = 6}
in Storage.c, while reading from nvram the LNBMODE is incremented by 1
*/
#define CLIENT_DEFAULT_LNB_MODE (0)

/* Not used
    MAX_SATELLITE_NAME
    Max Length of satellite name

#define MAX_SATELLITE_NAME                                      (18)

  NDS_OUI_FOR_SSU
    This need to be defined for download spoofing
*/
#define NDS_OUI_FOR_SSU                                         (0x000DF9)
#define CLIENT_MAX_SATCR_USERBAND                               (4)
#define CLIENT_DEFAULT_USERBAND_FREQUENCIES                     {1210,1420,1680,2040}
#define CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP    {1,2,0,0}
#define CLIENT_MAX_NUM_OF_EDITABLE_ENTRY_POINT_SLOTS            (2)
#define CLIENT_EDITABLE_ENTRY_POINT_INDEX_LIST                  18,19
#define NUM_CA_SUBSCRIBER_ACCOUNTS                              (1)

/************************************************************************/
/*                For Dolby Digital Setting  DD :)                      */
/************************************************************************/
#define CLIENT_DEFAULT_IEC958_OUTPUT_PREF            (DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)
#define CLIENT_DEFAULT_DOLBYDIGITAL_ENABLE_STATUS    (DD_NOT_PREFERRED)
#define CLIENT_DEFAULT_DOLBYDIGITAL_OPMODE           (OPMODE_LINE_STEREO)
#define CLIENT_DEFAULT_HDMI_OUTPUT_PREF              (DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)

/*
    These are the refresh rate values
        RF_PASS_THROUGH = 0,        RF_29_97HZ      = 5,
        RF_25HZ         = 1,        RF_59_94HZ      = 6,
        RF_50HZ         = 2,        RF_24HZ         = 7,
        RF_30HZ         = 3,        RF_23_976HZ     = 8
        RF_60HZ         = 4,

    These are the Resolution values
        DR_PASS_THROUGH = 0,        DR_1280X720P            = 6,
        DR_640X480P     = 1,        DR_1920X1080I           = 7,
        DR_720X480I     = 2,        DR_1920X1080P           = 8,
        DR_720X480P     = 3,        DR_3840X2160P           = 9,
        DR_720X576I     = 4,        MAX_DISPLAY_RESOLUTIONS = 10,
        DR_720X576P     = 5,        DR_AUTO = 0xFE
        RESOLUTION_MASK = 0xF0      BIT_TO_SHIFT = 0x04

    576i =  RF_50HZ | (DR_720X576I   << BIT_TO_SHIFT) = 0x42
    576p =  RF_50HZ | (DR_720X576P   << BIT_TO_SHIFT) = 0x52
    720p =  RF_50HZ | (DR_1280X720P  << BIT_TO_SHIFT) = 0x62
    1080i = RF_50HZ | (DR_1920X1080I << BIT_TO_SHIFT) = 0x72
    1080p = RF_50HZ | (DR_1920X1080P << BIT_TO_SHIFT) = 0x82
*/

/************************************************************************
Auto EDID Resolution Support Priority list as per Customization document version 1.4
From highest prirority to lowest priority (P1 to P9)
************************************************************************/
#define CLIENT_EDID_RESOLUTION_PRIORITY_IN_AUTO_MODE            (0x92), \
                                                                (0x82), \
                                                                (0x72), \
                                                                (0x62), \
                                                                (0x52), \
                                                                (0x42)


/************************************************************************/
/* For Auto EDID Audio Support */
/************************************************************************/
#define CLIENT_EDID_DEFAULT_AUDIO_PREFERNCE DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF
#define CLIENT_EDID_AUDIO_PREFERENCE { \
DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF, \
DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF, \
DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF \
}

/************************************************************************/
/*  Network information for multiple network support(E.g FTA            */
/************************************************************************/
#define CLIENT_DEFAULT_DISEQC_MODE                  {DISEQC_MODE_A,DISEQC_MODE_B,DISEQC_MODE_C,DISEQC_MODE_D} /*KJP*/
#define CLIENT_DEFAULT_ACTIVE_NUM_OF_LNB            (1)
#define CLIENT_MAX_LNB_CONFIG                       (1)

/************************************************************************/
/* KBR - 28  satellites supported for third party channels              */
/************************************************************************/
/* KBR - keep both CLIENT_MAX_CLIENT_NETWORK & CLIENT_MAX_NETWORK_INFO_POINTS for same value */
#define CLIENT_MAX_NETWORK_INFO_POINTS              (1)
#define CLIENT_MAX_CLIENT_NETWORK                   (1)

/* {network_name, num_transponder, network_id, {tag, delivery_descriptor}, ts_list} */
#define CLIENT_NETWORK_INFO_DATA                                                            \
/* 01 */    {"Nilesat",         1, 1,  {0, {0x01137300,0x275000,0x070 ,0x01,3,0,0} },(TRANSPORT_STREAM *)&network_24_ts}

/******************************************************************/

    /* Transport Stream Object */
    /* ts_name,  {Fr, SR, o_p, mod,FEC, e_w_f, pol},    ts_extra_info,  ts_tid,     ts_nid */

/* 1. Nilesat   - TS LIST */
#define CLIENT_SATELLITE24_NILESAT_ENTRY_POINTS               \
    {"TS 1",         {0, {0x01137300,0x275000,0x070 ,0x0E,2 ,0, 0} }, 1, 1001, 1 }

#define CLIENT_AUTO_UPDATE_DEFAULT_ENTRY_POINT_INDEX         (TRUE)
#define CLIENT_AUTO_SCAN_STARTUP_SUPPORTED                   (TRUE)

#define CLIENT_HOME_TS_SCAN_VALIDATE_TABLES (STEP_SCAN_SELECT_TABLE_NIT | STEP_SCAN_SELECT_TABLE_SDTA)

#define CLIENT_DEFAULT_ADULT_FILTER_SETTING                  (FALSE)
#define CLIENT_IS_FIRST_TIME_INSTALLATION_REQUIRED           (TRUE)
#define CLIENT_AUTO_SCAN_ENABLED_ON_USER_ENTRY_POINTS        (TRUE)

/* {lo1, lo2, sw_point,invert, polarisation_mode}*/
#define CLIENT_DEFAULT_LNB_CONFIG_DATA          \
    {9750, 10600,11700,FALSE,VOLTAGE_MODE}

/*delivery_descriptor={ frequency, symbol_rate, orbital_position, modulation, FEC_inner, west_east_flag, polarisation}*/
/* {{tag, delivery_descriptor}, network_info_index} */
#define CLIENT_DEFAULT_NETWORK_CONFIG_DATA                  \
        {{0, {0x01248000,0x275000,0x50,0x01,3,1,1} }, 0}

/*[Vinita K] Not used in Engine #define MAX_CLIENT_NETWORK                                                  (1)*/

/* [Vinita K] Not Used in engine #define MAX_SATELLITES_NAME_LEN                                                (32)*/

/**************************************************
Default video stop mode is set to FZ_BLACK --> 1
    FZ_FRAME   = 0,
    FZ_BLACK   = 1,
    FZ_DEFAULT = 2
*****************************************************/
#define CLIENT_VIDEO_STOP_MODE  FZ_BLACK

/* To support Channel Stacking LNB*/
#define CLIENT_ENABLE_CHANNEL_STACKING_LNBF_SUPPORT   (TRUE)

#ifndef SIMULCRYPT_ON
/* USER defined PID values */
#define CLIENT_GET_TABLE_PID            (TRUE)
//adding 2 more pids to the list
#define CLIENT_MAX_TABLE_PID_INFO       (13)
#define CLIENT_TABLE_TYPE_PID_DATA  {NIT,      0x1010},\
                                    {SDT,      0x1011},\
                                    {SDTA,     0x1011},\
                                    {BAT,      0x1011},\
                                    {EIT_SCHED,0x1012},\
                                    {EIT_PF,   0x1012},\
                                    {EIT_REF,  0x1012},\
                                    {EIT_PFO,  0x1012},\
                                    {TOT,      0x1014},\
                                    {TDT,      0x1014},\
                                    {PDT,      0x1021},\
                                    {OCT,      0x1021},\
                                    {NDS_PDT_CA,0x1021}
#endif

/*************************************
These are the refresh rate values
AP_RF_PASS_THROUGH = 0
AP_RF_25HZ = 1
AP_RF_50HZ = 2
AP_RF_30HZ = 3
AP_RF_60HZ = 4
AP_RF_29_97HZ = 5
AP_RF_59_94HZ = 6
AP_RF_24HZ = 7
AP_RF_23_976HZ = 8
These are the resoulation values
AP_DR_PASS_THROUGH = 0
AP_DR_640X480P = 16
AP_DR_720X480I = 32
AP_DR_720X480P = 48
AP_DR_720X576I = 64
AP_DR_720X576P = 80
AP_DR_1280X720P = 96
AP_DR_1920X1080I = 112
AP_MAX_DISPLAY_RESOLUTIONS = 128
****************************************/
#define CLIENT_DEFAULT_VIDEO_MODE  (2 | 112)
/*******************************************/
/* AP_DR_720X576I | AP_RF_50HZ */
/* AP_DR_720X576P | AP_RF_50HZ */
/* AP_DR_1280X720P | AP_RF_50HZ */
/* AP_DR_1920X1080I | AP_RF_50HZ */
/*******************************************/
#define CLIENT_SUPPORTED_RESOLUTION     \
                                (0x22), \
                                (0x32), \
                                (0x42), \
                                (0x52), \
                                (0x62), \
                                (0x72), \
                                (0x82), \
                                (0x92)

#define CLIENT_HD_SUPPORT        (TRUE)
#define CLIENT_HD_ACTIVE_PORT    1
#define CLIENT_HD_ASPECT_RATIO   1
#define CLIENT_HD_DISPLAY_FORMAT 9
#define CLIENT_PREF_VIDEO_MODE     \
                        (6 | 96),  \
                        (4 | 96),  \
                        (5 | 80),  \
                        (8 | 128), \
                        (0 | 0),   \
                        (0 | 0),   \
                        (0 | 0),   \
                        (0 | 0)
#define CLIENT_DEFAULT_EPG_BUFFER {0,6,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
/*  CLIENT_DEFAULT_AUDIO_PREFERENCE_BY_TYPE:
    The default audio preference is given to TYPE, instead of language
*/
#define CLIENT_DEFAULT_AUDIO_PREFERENCE_BY_TYPE        (TRUE)
#define CLIENT_DEFAULT_SI_LANGUAGE_PREFERENCE          (TRUE)
#define CLIENT_DEFAULT_SI_LANG_DATA                    {'e','n','g'}
#define CLIENT_DEFAULT_CA_LANG                         {'e','n','g'}
#define NVRAM_NUM_CURRENCY_FORMAT                      (1)
#define CLIENT_GET_PPV_PASSWORD_STATUS                 (0)
/*  TRUE to enable subtitle, FALSE to disable subtitle */
#define  CLIENT_DVB_SUBTITLE_ENABLED                   (TRUE)
#define CLIENT_ENABLE_MULTIPLE_GO_FOR_SUBTITLE         (TRUE)
/*  TRUE to enable teletext, FALSE to disable teletext */
#define  CLIENT_DVB_TELETEXT_ENABLED                   (FALSE)
#define CLIENT_DEFAULT_TTXT_SUBTITLE_TRANS_LEVEL       (230)
/*  INCREASE_SUBGENRE_RANG: This is required, if the ALL sub genre value is not equal to ZERO and greater than DVB standard values. */
#define CLIENT_INCREASE_SUBGENRE_RANGE                 (TRUE)
#define CLIENT_DEFAULT_RES_LIST_SUPPORTED              1
/* Time stamp difference to enter into fast channel zap mode in milliseconds */
#define CLIENT_TIME_DURATION_FASTZAPPING               200
/* Time delay to tune in fast channel zap mode in milliseconds */
#define CLIENT_TIME_DELAY_FASTZAPPING                  1000
#define CLIENT_DEFAULT_TV_VIDEO_FORMAT                 (V_COMPOSITE_ONLY)
#define CLIENT_UPDATE_NVRAM_AUDIOCONTROL_SETTINGS      (FALSE)
#define CLIENT_MULTI_DIGITAL_AUDIO_PORTS_SUPPORTED     (TRUE)
/* The default SCART VCR video format     */
#define CLIENT_DEFAULT_VCR_VIDEO_FORMAT                (0)
/* Entries for LED Settings*/
#define CLIENT_LED_DECIMAL_MAP                          {-1,-1,1,1,-1,-1,-1,-1}
#define CLIENT_LED_EPG_CONTROL_ENABLED                  TRUE
/* Not used in IVP Profile , it is controlled through dCTAP filterLcnRange
#define CLIENT_MAX_DIGIT_CHANNEL_NUMBER                 4
*/
#define CLIENT_THIRD_PARTY_SERVICES_SUPPORT             (FALSE)
#define FLASH_RECORD_WRITE_THRESHOLD                    (100)
#define CLIENT_FFS_FTA_FILE_VERSION                     (1)
#define CLIENT_HOME_NETWORK_INFO_INDEX                  (0)
#define CLIENT_AUTO_STANDBY_FEATURE_ENABLED
/* Auto standby feature is active for 24 hours after 210 mins of inactivity (3.5 hours) */
#define CLIENT_DEFAULT_AUTO_STANDBY_SETTINGS            {1, 0000, 2359, 210, 1}
/* EPG block after 60 hour */
#define CLIENT_DEFAULT_USER_MONITORING_TARGET_TIME_DURATION_IN_HOUR     (60)
/* NVRAM update on every 300 min (5 hours) */
#define CLIENT_DEFAULT_USER_MONITORING_NVRAM_UPDATE_INTERVEL_IN_MINUTES (300)
/* SI monitoring settings
 * While user watching third party service for long time(here >23hrs), then it will
 * force STB to tune back to home service for subscription monitoring
 */
#define CLIENT_DEFALUT_SI_MONITORING_SETTINGS {0130, 0330, 2300, SI_MONITORING_INIT_STATE}
/*  CLIENT_DEFAULT_REGION_ID: Default region ID, used during setting the user values for the box */
#define CLIENT_DEFAULT_REGION_ID                            (0xFF)
/*  CLIENT_DEFAULT_BITRATE: Default average bit rate considered for the recording & also in estimating the duration of the recording. */
#define CLIENT_DEFAULT_BITRATE                              (3000000)
/*  CLIENT_CA_HOLE_SKIP_LENGTH: Default CA hole skip length in Seconds for the PPV event to skip on playback */
#define CLIENT_CA_HOLE_SKIP_LENGTH                          (121)
/*  CLIENT_DEFAULT_DELETION_MODE: Default disk event deletion mode as warning */
#define CLIENT_DEFAULT_DELETION_MODE                        (0)
/*  CLIENT_DEFAULT_RB_DURATION:Default RB file duration in milliSeconds */
#define CLIENT_DEFAULT_RB_DURATION                          (90 * 60 * 1000)
/*  CLIENT_DEFAULT_RECORD_START_TIME: Default record start guard time in Milli Seconds */
#define CLIENT_DEFAULT_RECORD_START_TIME                    (2 * 60 * 1000)
/*CLIENT_DEFAULT_RB_SERVICES: Default service types for which RB is allowed. Also refer SERVICE_TYPE_MASK in Locator.h*/
#define CLIENT_DEFAULT_RB_SERVICES         (0x00000001 | 0x00040000 | 0x00004000 | 0x20000000)
/*  CLIENT_DEFAULT_RECORD_END_TIME: Default record end guard time in Milli Seconds*/
#define CLIENT_DEFAULT_RECORD_END_TIME                      (5 * 60 * 1000)
/*  CLIENT_DEFAULT_RB_START_TIME:   Default RB start time */
#define CLIENT_DEFAULT_RB_START_TIME                        (10)
/* Timer to start the RB cleanup after channel zap */
#define CLIENT_RB_CLEANUP_START_TIME                        (1)
/*  CLIENT_DEFAULT_RECORD_ALLOWED_LATENCY: Default Record allowed latency in milliSeconds */
#define CLIENT_DEFAULT_RECORD_ALLOWED_LATENCY               (2 * 60 * 1000)
/* Not used  CLIENT_DEFAULT_NUM_ALLOWED_BOOKINGS: Default allowed explict num of bookings
#define CLIENT_DEFAULT_NUM_ALLOWED_PPV_BOOKINGS             (50)
#define CLIENT_DEFAULT_NUM_ALLOWED_NONPPV_BOOKINGS          (50)
#define CLIENT_DEFAULT_NUM_ALLOWED_BOOKINGS                 (CLIENT_DEFAULT_NUM_ALLOWED_NONPPV_BOOKINGS + CLIENT_DEFAULT_NUM_ALLOWED_PPV_BOOKINGS)
*/
/* CLIENT_DEFAULT_TUNER_CONFLICT_TIMEOUT: Default allowed timeout for tuner conflicts in seconds */
#define CLIENT_DEFAULT_TUNER_CONFLICT_TIMEOUT               (60)
/* CLIENT_DEFAULT_DISK_CONFLICT_MANUAL_MODE_TIMEOUT: Default allowed timeout for disk conflicts in seconds */
#define CLIENT_DEFAULT_DISK_CONFLICT_MANUAL_MODE_TIMEOUT    (180)
/* CLIENT_DEFAULT_DISK_CONFLICT_WARNING_MODE_TIMEOUT: Default allowed timeout for disk conflicts in seconds */
#define CLIENT_DEFAULT_DISK_CONFLICT_WARNING_MODE_TIMEOUT   (60)
/* Booking PRIORITIES as per PVR Software Architecture */
/* write the proper interface */
#define CLIENT_REMOTE_BOOKING_PRIORITY                      (5)
#define MANDATORY_SOFTWARE_DOWNLOAD_BOOKING_PRIORITY        (0x7)
#define USER_EXPLICIT_EVENT_BOOKING_PRIORITY                (0x5)
#define USER_RECURRING_EVENT_BOOKING_MAX_PRIORITY           (0xbfffffff)
#define USER_RECURRING_EVENT_BOOKING_MIN_PRIORITY           (0xb0000000)
#define RECURRING_EVENT_BOOKING_PRIORITY_RANGE  \
        (USER_RECURRING_EVENT_BOOKING_MAX_PRIORITY - USER_RECURRING_EVENT_BOOKING_MIN_PRIORITY)
#define PUSH_EVENT_BOOKING_MAX_PRIORITY                     (0x7fffffff)
#define PUSH_EVENT_BOOKING_MIN_PRIORITY                     (0x70000000)
#define PUSH_EVENT_BOOKING_PRIORITY_RANGE       \
        (PUSH_EVENT_BOOKING_MAX_PRIORITY - PUSH_EVENT_BOOKING_MIN_PRIORITY)
#define REVIEW_BUFFER_EVENT_BOOKING_PRIORITY                (3)
/* If conflicts to be notified to apllication So E_XPRIORITY_MID (5) is used - check */
#define CLIENT_DEFAULT_LIVE_PRIORITY                        (5)
#define CLIENT_PUSH_SERVICE_TYPE_MASK                       (0xFFFFFFFF)
/* As per Aravinda's suggestion*/
#define CLIENT_AUDIO_STEP_LEVEL                             (5)
/* This indicates total number of volume bars shown on screen.*/
#define CLIENT_AUDIO_STEP_COUNT                             (25)
#define CLIENT_JIT_WINDOW_DURATION                          (6*60*60)
#define CLIENT_QUICK_SEARCH_DURATION                        (5*60)
#define CLIENT_PUSH_CHANNEL_NO                              (CLIENT_INVALID_PSEDUO_CHANNEL_NUMBER)
#define CLIENT_PUSH_EXPIRATION_TIME                         (14* 24*60*60) //for 14 days (1 day = 24hr*60min*60sec)
#define CLIENT_NVRAM_RESET_MASK                             (29)
/* We do not want to save lastViewed channel in NVRAM  for IVP*/
#define CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM                 FALSE
/*   ADDED FOR AUTO_FEC */
#define CLIENT_AUTO_FEC_ENABLED                             TRUE
#define CLIENT_SOFTWARE_DOWNLOAD_STANDBY_WAIT_TIME          (60)
/*****************************************
         FEATURE RELATED SETTINGS
******************************************/
/* Entries for degraded mode*/
#define CLIENT_HDD_DEGRADED_MODE_SUPPORTED                  (TRUE)
/*****************************************
     End Of FEATURE RELATED SETTINGS
******************************************/
#define CLIENT_CA_MSG_PRIORITY_TABLE_SIZE                   (55)
#define CLIENT_CA_MSG_PRIORITY_TABLE_VALUE                                                            \
{                                                                                                     \
    /* CA (OSD) MSG number */                           /*CA message number */                        \
    { APP_CA_MSG_UNKNOWN,                           (UBYTE *)"APP_CA_MSG_UNKNOWN                 "},  \
                                                                                                      \
    /* EPGE OSD */                                                                                    \
    { APP_CA_MSG_TPPV_NOT_AUTHORISED,               (UBYTE *)"APP_CA_MSG_TPPV_NOT_AUTHORISED     " }, \
    { APP_CA_MSG_OSD_19,                            (UBYTE *)"APP_CA_MSG_OSD_19                  " }, \
    { APP_CA_MSG_OSD_20,                            (UBYTE *)"APP_CA_MSG_OSD_20                  " }, \
    { APP_CA_MSG_OSD_27,                            (UBYTE *)"APP_CA_MSG_OSD_27                  " }, \
    { APP_CA_MSG_OFFER_FREE_PREVIEW,                (UBYTE *)"APP_CA_MSG_OFFER_FREE_PREVIEW      " }, \
                                                                                                      \
    /* EPG OSD */                                                                                     \
    { APP_CA_MSG_THIRD_RECORDING_TUNER_CONFLICT,    (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL     " }, \
    { APP_CA_MSG_TUNER_CONFLICT,                    (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL     " }, \
    { APP_CA_MSG_DISK_CONFLICT,                     (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL     " }, \
    { APP_CA_MSG_OSD_23,                            (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL     " }, \
    { APP_CA_MSG_OSD_24,                            (UBYTE *)"APP_CA_MSG_PURCHASE_FAILED         " }, \
    { APP_CA_MSG_NO_PPV_CAPABILITY,                 (UBYTE *)"APP_CA_MSG_NO_PPV_CAPABILITY       " }, \
    { APP_CA_MSG_SERVICE_EXPIRED,                   (UBYTE *)"APP_CA_MSG_SERVICE_EXPIRED         " }, \
    { APP_CA_MSG_HARDWARE_FAILURE,                  (UBYTE *)"APP_CA_MSG_HARDWARE_FAILURE        " }, \
    { APP_CA_MSG_OFFER_ISU,                         (UBYTE *)"APP_CA_MSG_OFFER_ISU               " }, \
    { APP_CA_MSG_OFFER_PPV,                         (UBYTE *)"APP_CA_MSG_OFFER_PPV               " }, \
                                                                                                      \
    /* EPGE OSD */                                                                                    \
    { APP_CA_MSG_WAITING_FOR_APROVAL,               (UBYTE *)"APP_CA_MSG_WAITING_FOR_APROVAL     " }, \
    { APP_CA_MSG_NO_PURCHASE_INFO,                  (UBYTE *)"APP_CA_MSG_NO_PURCHASE_INFO        " }, \
                                                                                                      \
    /* EMM OSD */                                                                                     \
    { APP_CA_MSG_VIEWING_NOT_ALLOWED,               (UBYTE *)"APP_CA_MSG_VIEWING_NOT_ALLOWED     " }, \
    /* Purchase/Viewing problem OSD */                                                                \
    { APP_CA_MSG_SERVICE_BLOCKED,                   (UBYTE *)"APP_CA_MSG_SERVICE_BLOCKED         " }, \
    { APP_CA_MSG_BAD_IPPV_PACKET,                   (UBYTE *)"APP_CA_MSG_BAD_IPPV_PACKET         " }, \
    { APP_CA_MSG_END_OF_PURCHASE_WINDOW,             (UBYTE *)"APP_CA_MSG_END_OF_PURCHASE_WINDOW  " }, \
    { APP_CA_MSG_SPECIAL,                           (UBYTE *)"APP_CA_MSG_MSG_SPECIAL             " }, \
    { APP_CA_MSG_NO_CALLBACK_ABILITY,               (UBYTE *)"APP_CA_MSG_NO_CALLBACK_ABILITY     " }, \
    { APP_CA_MSG_INSUFFICIENT_CREDIT,               (UBYTE *)"APP_CA_MSG_INSUFFICIENT_CREDIT     " }, \
    { APP_CA_MSG_NO_ACCOUNT_SLOTS,                  (UBYTE *)"APP_CA_MSG_NO_ACCOUNT_SLOTS        " }, \
    { APP_CA_MSG_SPENDING_LIMIT_EXCEEDED,           (UBYTE *)"APP_CA_MSG_SPENDING_LIMIT_EXCEEDED " }, \
    { APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED,       (UBYTE *)"APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED"},\
    { APP_CA_MSG_SERVICE_BLACKED_OUT,               (UBYTE *)"APP_CA_MSG_SERVICE_BLACKED_OUT     " }, \
    { APP_CA_MSG_MASTER_STB_NOT_DEFINED,            (UBYTE *)"APP_CA_MSG_MASTER_STB_NOT_DEFINED  " }, \
    { APP_CA_MSG_NO_MASTER_STB_AUTH,                (UBYTE *)"APP_CA_MSG_NO_MASTER_STB_AUTH      " }, \
    { APP_CA_MSG_WRONG_VIEWING_CARD,                (UBYTE *)"APP_CA_MSG_WRONG_VIEWING_CARD      " }, \
    { APP_CA_MSG_INVALID_VIEWING_CA_PACKET,         (UBYTE *)"APP_CA_MSG_INVALID_VIEWING_CA_PACKET"}, \
    { APP_CA_MSG_CARD_NOT_AUTHORISED,               (UBYTE *)"APP_CA_MSG_CARD_NOT_AUTHORISED     " }, \
    { APP_CA_MSG_USE_NEW_CARD,                      (UBYTE *)"APP_CA_MSG_USE_NEW_CARD            " }, \
    { APP_CA_MSG_PARENTAL_RATING_EXCEEDED,          (UBYTE *)"APP_CA_MSG_PARENTAL_RATING_EXCEEDED" }, \
    { APP_CA_MSG_CHANNEL_BLOCKED,                   (UBYTE *)"APP_CA_MSG_CHANNEL_BLOCKED         " }, \
    { APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE,         (UBYTE *)"APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE"}, \
                                                                                                      \
    /* Unknown CA System ID */                                                                        \
    { APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID,              (UBYTE *)"APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID     "}, \
    /* EMM OSD */                                                                                     \
    { APP_CA_MSG_OVER_AIR_OSD,                      (UBYTE *)"APP_CA_MSG_OVER_AIR_OSD             "}, \
                                                                                                      \
    /* CARD OSD */                                                                                    \
    { APP_CA_MSG_CARD_CHAIN_COMPLETED,              (UBYTE *)"APP_CA_MSG_CARD_CHAIN_COMPLETED     "}, \
    { APP_CA_MSG_CARD_CHAIN_FAILED,                 (UBYTE *)"APP_CA_MSG_CARD_CHAIN_FAILED        "}, \
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD,    (UBYTE *)"APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD"},\
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW,    (UBYTE *)"APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW"},\
    { APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD,          (UBYTE *)"APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD "}, \
    { APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD,          (UBYTE *)"APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD "}, \
    { APP_CA_MSG_CARD_CHAIN_ONE_MOMENT,             (UBYTE *)"APP_CA_MSG_CARD_CHAIN_ONE_MOMENT    "}, \
    { APP_CA_MSG_CARD_CHAIN_INITIATING,             (UBYTE *)"APP_CA_MSG_CARD_CHAIN_INITIATING    "}, \
                                                                                                      \
    { APP_CA_MSG_WRONG_CARD_TYPE,                   (UBYTE *)"APP_CA_MSG_MSG_WRONG_CARD_TYPE      "}, \
    { APP_CA_MSG_CARD_INITIALISING,                 (UBYTE *)"APP_CA_MSG_CARD_INITIALISING        "}, \
    { APP_CA_MSG_CARD_INVALID,                      (UBYTE *)"APP_CA_MSG_CARD_INVALID             "}, \
    { APP_CA_MSG_SECURITY_PROBLEM ,                 (UBYTE *)"APP_CA_MSG_SECURITY_PROBLEM         "}, \
    { APP_CA_MSG_CHAINING_IN_PROGRESS,              (UBYTE *)"APP_CA_MSG_CHAINING_IN_PROGRESS     "}, \
    { APP_CA_MSG_INSERT_CARD,                       (UBYTE *)"APP_CA_MSG_INSERT_CARD              "}, \
    { APP_CA_MSG_CLEAR,                             (UBYTE *)"APP_CA_MSG_CLEAR                    "}  \
}

/*  Disk Power Management Featute (HDD Spindown) */
#define CLIENT_ENABLE_HDD_SPIN_DOWN_SUPPORT         (FALSE)
#define CLIENT_HDD_SPIN_DOWN_DEVICE_ID              (E_DEVICEMAN_DEVICE_DISK1)
#define CLIENT_VIDEO_DISPLAY_MODE                   (HORIZ_COMPRESSION)
/* define the default HD as 1 */
#define CLIENT_DEFAULT_TV_TYPE (1)
#define CLIENT_DEFAULT_BACKGROUND_COLOUR            {0, 128, 128, 0xD8} //black
#define CLIENT_TARGETTED_PUSH_GROUP_NAME_SOURCE     (PUSH_GROUP_NAME_SOURCE_SI)
#define CLIENT_CONSTRAIN_IMAGE_SIZE_PORT { { HDMI_AV_PORT, 0, 0}, { DVI_AV_PORT, 0,0},{ RGBHV_AV_PORT,0,0},{ SD_AV_PORT,0,0},{YPrPb_AV_PORT,0,0}}
// pseudo-pf enhancement
#define CLIENT_PSEUDO_EITPF_SCHEDULING_MODE (ENABLE_EITPF_BASED_ON_SDT_FLAG)
/* User Profile not required for IVP
#define CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER {\
                                                        {PROPERTY_ID_SURF_MODE, SURF_MODE_ALL},\
                                                        {PROPERTY_ID_HOH_SUBTITLE_FLAG,SUB_TYPE_NONE},\
                                                        {PROPERTY_ID_SUBTITLE_LANG,{'e','n','g'}},\
                                                        {PROPERTY_ID_SUBTITLE_DISPLAY_FLAG,SUB_TYPE_NORMAL_PREFERRED},\
                                                        {PROPERTY_ID_BANNER_DISPLAY_TIMEOUT,5},\
                                                        {PROPERTY_ID_REMINDER_NOTIFICATION_TIME,2*60},\
                                                        {PROPERTY_ID_TRICK_MODE_JUMP_DURATION,900}\
                                                      }
*/
#define CLIENT_FRONT_PANEL_DISPLAY_TYPE             (LED_FRONT_PANEL)
//#define CLIENT_FRONT_PANEL_TIME_DISPLAY_FORMAT      (0)
#define CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT    (FALSE)
#define CLIENT_DEFAULT_SCREENSAVER_SETTINGS         {0, 60, 1}
#define CLIENT_SKIN_SEQUENCE                        {SKIN_BASE_THEME, SKIN_BASE_DU}
#define CLIENT_DU_SAVABLE                           (TRUE)
/* CMDC releated */
#define CLIENT_OCT_SERVER_INFO_ORDER        {                                       \
                                                SERVER_TYPE_SNTP                    \
                                            }

#define CLIENT_DEFAULT_OCT_SERVERS_INFO     {                                       \
                                                {"time4.google.com", "123"}         \
                                            }
#define CLIENT_SERVER_PORT_OFFSET {0,0,0,0}
/*PDL related */
#define CLIENT_PPC_CONFIG_SUPPORT  (TRUE)

#define CLIENT_SERVER_PORT_OFFSET {1}
#define CLIENT_PPC_CONFIG \
 {  \
    1, \
       {{  0x00000008 ,  0x0000001E ,  0x00000003 }, \
         {   0x00000008 ,  0x0000001E ,  0x00000003 }} \
     }

#define CLIENT_ENABLE_OCT_ACQISITION_FROM_SATELLITE (TRUE)
#define CLIENT_OCT_CONFIG { 0UL, 0UL, 0UL, TRUE, TRUE }
#define CLIENT_CABLE_VOD_DEFAULT_ORIGINAL_NETWORK_ID  (1)
#define CLIENT_IP_CONFIG_SUPPORT  (TRUE)
/*
   CLIENT_IP_CONFIG
   Default Parameters required for IP Configuration
   Param1: IP Source
                IP_SOURCE_DHCP = 0
                IP_SOURCE_USER = 1
   Param2: IP Version
                IP_VERSION_NONE = 0
                IP_VERSION_IPV4 = 1
                IP_VERSION_IPV6 = 2
   Currently IPv4 address is used. DOGAN supports IPv6 also.
   Guidence for entering IPv4 address:
   Example: If the ip address is "10.201.44.221", then the value in the array should be
            {   0x0a, 0xc9, 0x2c, 0xdd, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
   Param3: IP Address
   Param4: Subnet Mask
   Param5: Default Gateway
   Param6: Primary DNS Server
   Param7: Secondary DNS Server
   added for PDL ----- sanjay
*/
#define CLIENT_IP_CONFIG                                                                \
    {   0,                                                   /* IP Soruce */            \
        1,                                                   /* IP Version */           \
        {   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* IP Address */           \
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},                            \
        {   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* Subnet Mask */          \
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},                            \
        {   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* Default Gateway */      \
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},                            \
        {   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* Primary DNS Server */   \
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},                            \
        {   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* Secondary DNS Server */ \
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},                            \
    }

#define CLIENT_RETURN_PATH_DETAILS {RPATH_MASK_ETHERNET|RPATH_MASK_INT_PSTN,"", 0, 40, 0, 0, 0, CS_NONE, 0, CFR_UNKNOWN, 0, {"user","password"}}

/* VALUE - KEY EVENT TYPE        */
/* 0x02  - KEY_EVENT_TYPE_LONG   */
/* 0x03  - KEY_EVENT_TYPE_REPEAT */
#define CLIENT_LONG_REPEAT_KEY_TABLE \
    {EV_IR_KEY_SELECT,          0x2} ,\
    {EV_IR_KEY_CANCEL,          0x2} ,\
    {EV_IR_KEY_UP,              0x2} ,\
    {EV_IR_KEY_DOWN,            0x2} ,\
    {EV_IR_KEY_LEFT,            0x2} ,\
    {EV_IR_KEY_RIGHT,           0x2} ,\
    {EV_IR_KEY_FASTFORWARD,     0x2} ,\
    {EV_IR_KEY_REWIND,          0x2} ,\
    {EV_IR_KEY_PAUSE,           0x2} ,\
    {EV_IR_KEY_PLAY,            0x2} ,\
    {EV_IR_KEY_STOP,            0x2}
#define CLIENT_LONG_KEY_DURATION      (2*1000) /*miliseconds*/
#define CLIENT_REPEAT_KEY_DURATION    (125) /*miliseconds*/
#define CLIENT_REPEAT_KEY_LATENCY     (250) /*miliseconds*/
#define CLIENT_KEY_REPEAT_PERIOD  {35,14} /*Latency,Duration*/

/* On enabling advance key feature, double key press issue observed on interactive applications as
   ITV applications treated key down and up for single key as two diff keys. To avoid this used the old
   legacy macro(CLIENT_IAPP_LEGACY_KEY_HANDLING_ENABLED) to disable the posting of two events to itv appln */
#define CLIENT_IAPP_LEGACY_KEY_HANDLING_ENABLED              (TRUE)

#if defined(FEATURE_UPNP_MEDIASERVER) && defined(DEBUG)
#define CLIENT_UPNP_MEDIASERVER_CONFIG_INFO\
    {(UBYTE *)"Videoscape",\
    (UBYTE *)"UPnP1.1 Compliant Media Server from NDS", \
     (UBYTE *)"Evolution Media Server",\
     (UBYTE *)"1.0",\
     (UBYTE *)"EvolutionMediaGateway",\
     {{"Evolution Media Client","Videoscape","Twisted PageGetter"}, 3}}

#else
#define CLIENT_UPNP_MEDIASERVER_CONFIG_INFO\
    {(UBYTE *)"Videoscape",\
    (UBYTE *)"UPnP1.1 Compliant Media Server from NDS", \
     (UBYTE *)"Evolution Media Server",\
     (UBYTE *)"1.0",\
     (UBYTE *)"EvolutionMediaGateway",\
    {{""},0}}
/*Making the client filter property as NULL here to make any Companion device to connect with STB.
    This is a temperory arrangement for the product as there is no confirmed CD client application available yet.*/
#endif

#define CLIENT_FEATURE_AUTHORIZATION_INFO {FEATURE_ID_REMOTE_UI, FEATURE_AUTHORIZATION_TYPE_NONE, {0, 0, 0}}
#define CLIENT_STB_FRIENDLY_NAME {"Astro Ultra Box ",STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_TRAILING_DIGITS}

#if defined(FEATURE_UPNP_MEDIASERVER)
#define LOCAL_UMS_SERVICE_BITMASK   (UPNP_SERVICES_MEDIASERVER_CDS | UPNP_SERVICES_MEDIASERVER_SRS | UPNP_SERVICES_MEDIASERVER_CM | UPNP_SERVICES_MEDIASERVER_AVT)
#else
#define LOCAL_UMS_SERVICE_BITMASK   (0)
#endif

#ifdef FEATURE_CONTEXT_SUPPORT
#define CLIENT_DEFAULT_CONTEXT_CONFIGURATION    {{TRUE, {{0,0,0,0},{0,0,0,0}},1,TRUE, TRUE, TRUE, TRUE, TRUE, TRUE}}
#endif

#define CLIENT_GET_DEFAULT_APP_URL              "/NDS/ih_qml_ui/K/main.qml"
#define CLIENT_BOOTUP_OSD_RESOLUTION             DR_1280X720P

#ifndef IP_MULTICAST

#define CLIENT_FRONTEND_TUNER_CONFIGURATION {{{SATELLITE_FRONTEND,2},2,2,0}}
#else
#define CLIENT_IPTV_NEWTS_TABLE_ARRAY_NULL  {TDT_TABLE,SDTA_TABLE,SDT_TABLE,NIT_TABLE,BAT_TABLE,TOT_TABLE,CDT_TABLE,OOB_TABLE,PDT_TABLE,EIT_TABLE,CAT_TABLE}
#define CLIENT_IPTV_UPDATE_COMMON_TABLE     {TDT_TABLE,SDTA_TABLE,SDT_TABLE,NIT_TABLE,BAT_TABLE,TOT_TABLE,CDT_TABLE,OOB_TABLE,PDT_TABLE,EIT_TABLE,CAT_TABLE}
#endif /* IP_MULTICAST */


/*START: EVOLUTION OTT DRM CMDC DETAILS */
#ifdef FEATURE_HYBRID_SERVICE_LIST
#define CLIENT_DEFAULT_FRONT_END_TYPE {0,2}
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#define CLIENT_BOUQUET_OFFSET_FOR_HYBRID (0)
#define CLIENT_DEFAULT_IP_TUNING_DATA   \
    {5601, 7, 1},       \
    {3700, 2, 1},       \
    {0,    0, 0},       \
    {0,    0, 0}
/*{hostname/ipaddress}*/
#define CLIENT_DEFAULT_IP_DESC      \
    {{"10.201.248.178"}         , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"config-oig"}             , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"oct.synamedia.com"}      , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"oct.synamedia.com"}      , {0, {0xFFFFFF, "IPV6"}}}
#else
#define CLIENT_BOUQUET_OFFSET_FOR_HYBRID (1)
#define CLIENT_DEFAULT_IP_TUNING_DATA   \
    {5600, 7, 1},       \
    {3700, 2, 1},       \
    {0,    0, 0},       \
    {0,    0, 0}
/*{hostname/ipaddress}*/
#define CLIENT_DEFAULT_IP_DESC      \
    {{"203.21.7.7"}             , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"config-oig"}             , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"oct.synamedia.com"}      , {0, {0xFFFFFF, "IPV6"}}}, \
    {{"oct.synamedia.com"}      , {0, {0xFFFFFF, "IPV6"}}}
#endif
/*SCGM SERVER INFO : Need to Check  */
#define CLIENT_OCT_SERVER_INFO_ORDER {SERVER_TYPE_SAC_SCGW}
/* At preset mysore tenent used */
#define CLIENT_DEFAULT_OCT_SERVERS_INFO     {                                       \
                                                {"sgw.astro.com.my","33222"},       \
                                                {"my.pool.ntp.org", "123"}         \
                                            }
#else
#define CLIENT_DEFAULT_FRONT_END_TYPE {5}   /* Default to Unicast deployment mode */
#ifdef IP_MULTICAST
/*{port number, stream_type, address_type(hostname/address)}*/
#define CLIENT_DEFAULT_IP_TUNING_DATA   \
    {1314,  3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50002, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50002, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50138, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50138, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50138, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}, \
    {50138, 3/*IP_STREAM_TYPE_SI_DATA*/, 0/*address type*/}
#define CLIENT_DEFAULT_IP_DESC      \
    {{"simulticast.hostname.com"}   , {0, {/*224.0.23.14*/0x0E1700E0, "IPV4"}}}, \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.118.254*/0xFE7612EF, "IPV4"}}},  \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.119.254*/0xFE7712EF, "IPV4"}}},  \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.119.10*/0x0A7712EF, "IPV4"}}},  \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.119.20*/0x147712EF, "IPV4"}}},  \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.119.21*/0x157712EF, "IPV4"}}}, \
    {{"simulticast.hostname.com"}   , {0, {/*239.18.119.22*/0x167712EF, "IPV4"}}}
/* MUlticast address type ,{{{{address type, {0xIPV4, "IPV6"}},/*port*/ /*size*/ /*index*/
#define CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO       \
 {/*CA_IP_GROUP_TAG_INFO*/ 0x81, \
    {{{{0/*address type*/, {/*224.0.23.14*/0x0E1700E0, "IPV6"}},\
      /*port*/ 1314}}, \
      /*size*/  1,\
      /*index*/0}\
 }, \
 {/*SI_IP_GROUP_TAG_INFO*/ 0x82, \
    {{{{0, {/*224.0.23.14*/0x0E1700E0, "IPV6"}}, \
    /*port*/ 1314}}, \
    /*size*/ 1,\
    /*index*/0}\
 }
#endif /* IP_MULTICAST */
#endif /* FEATURE_HYBRID_SERVICE_LIST */

#define CLIENT_DISABLE_EIT_SCH_NOTIFICATION (TRUE)
#define SNTP_SERVER_MODE (SNTP_SERVER_MODE_UNICAST)
#ifdef SNTP_SERVER_ADDR
#define UNICAST_SNTP_SERVER_DETAILS                          \
            {SNTP_SSA_UNSPECIFIED, 1, {{SNTP_SERVER_ADDR, FALSE, {SNTP_V_4, 123, 123, 10, 4}}}, _8_SECONDS}
#else
#define UNICAST_SNTP_SERVER_DETAILS                          \
            {SNTP_SSA_UNSPECIFIED, 1, {{"sg.pool.ntp.org", FALSE, {SNTP_V_4, 123, 123, 10, 4}}}, _8_SECONDS}
#endif /* SNTP_SERVER_ADDR */

/* Parental Configurations */
#ifdef FEATURE_MW_PARENTAL_HANDLING
#define CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA                TRUE
#define CLIENT_PARENTAL_HANDLE_BY_MW                            TRUE
/* {is_av_shown_on_timeOut, is_pr_enabled_for_FTA, wait time(in secs) for EIT-PF acquisition}*/
#define CLIENT_PARENTAL_RATING_CONFIG                           {TRUE, TRUE, 6}
#else
#define CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA                FALSE
#define CLIENT_ENABLE_SI_PARENTAL_RATING_FOR_FTA_SERVICE        TRUE
#define CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT                6000
#define CLIENT_SI_PARENTAL_SHOW_AV_ON_EITPF_TIMEOUT             TRUE
#endif

/* Card Less Feature */
#define IGNORE_CARD_MSGS                                        (IGNORE_CARD_MESSAGES_NONE)
#define CLIENT_XTV_SUPPORT_REQ_IN_CARD_LESS                     (FALSE)
#define CLIENT_GET_BOUQUET_ID_FROM_EPG                          (FALSE)
#define CLIENT_FEATURE_LIST_SUPPORTED_IN_CARD_LESS              {{FEATURE_ID_COMPANION_DEVICE, TRUE}}
/* Card Less Feature - END */
#define CLIENT_IMAGE_CONTENT_CONFIGURATION                      {3,2,2,1}

#if (defined(DVRLITE_ON) || defined(PDLLITE_ON))
/* for DVRLite and PDLLite features */
#define CLIENT_WHITE_LIST_UPDATE_ENABLED (FALSE)
#define CLIENT_XTVLITE_MIN_DISK_CAPACITY    (8)
#define CLIENT_MIN_RD_THROUGHPUT            10
#define CLIENT_MIN_WR_THROUGHPUT            10
#define CLIENT_STORAGE_DEVICE_GREEN_LIST_CHECK_ENABLED          (FALSE)
#define CLIENT_IS_CA_CALLBACK_SUPPORTED_ON_NO_SIGNAL            (TRUE)
/* Moved Whitelisted hard disk list to client.cfg */

/* for DVRLite */
/* USB Make          Capacity         VID       PID
1   Seagate             1TB          0x0BC2     0x2322
*/
#endif

/*General Settings EX default values*/
#define CLIENT_DEFAULT_USER_SUBTITLE_CC_PREFERENCE PREF_ENABLE_SUBTITLE
#define CLIENT_SUBTITLE_CC_PREFERENCE_ORDER {STANDARD_CC708,STANDARD_CC608,STANDARD_DVB_SUBTITLE,STANDARD_TXT_SUBTITLE,STANDARD_TTML_SUBTITLE}
#define CLIENT_SUBTITLE_TYPE_PREFERENCE SUB_TYPE_NORMAL_PREFERRED

#define CLIENT_DEFAULT_ENABLED_UPNP_DEVICE_SERVICES (0x100) /*VSO API device*/
#define CLIENT_FEATURE_AUTHORIZATION_INFO {{FEATURE_ID_VSOAPI_DEVICE, FEATURE_AUTHORIZATION_TYPE_NONE, {0}}, \
                                           {FEATURE_ID_DRM2DISK, FEATURE_AUTHORIZATION_TYPE_NONE, {0}}};
#define CLIENT_STB_FRIENDLY_NAME {"Astro Ultra Box ",STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_TRAILING_DIGITS}
/*Upnp configuration */
#define CLIENT_UPNP_MEDIASERVER_CONFIG_INFO\
    {(UBYTE *)"Videoscape",\
                (UBYTE *)"UPnP1.1 Compliant Media Server from NDS", \
     (UBYTE *)"Evolution Media Server",\
                (UBYTE *)"1.0",\
                (UBYTE *)"EvolutionMediaGateway",\
    {{""},0}}

#define CLIENT_LNB_22KHZ_TONE_ENABLED               (TRUE)
#define CLIENT_GET_AUDIO_DELAY                      (20)
#define CLIENT_DEFAULT_HDMI_AUDIO_DELAY             (20)
#define CLIENT_AUDIO_CONTROL_SUPPORTED              (TRUE)

#define CLIENT_DEFAULT_MODEM_CONFIG        \
 {5, 40, 4, 6, 14, 30, 90, 0, V_22_BIS_MOD, TONE_DIAL_MODE,    \
 NO_ERROR_CORRECTION,   NO_MODEM_FLOW_CONTROL, 0xFFF, 0}

/* Wi-Fi related configurations */
#ifdef WIFI_ON
#define CLIENT_WIFI_CONNECTION_CONFIGURATION        {500,5}
#define CLIENT_WIFI_TIMEOUT_TYPE_AND_DURATION       {0,30000}, \
                                                    {1, 30000}, \
                                                    {2,170000}
#define CLIENT_RETURNPATH_CONFIG                    {0,0}
#define CLIENT_ENABLE_WIFI_DEVICE_ON_BOOT_UP        (TRUE)
#define CLIENT_DVB_WIFI_COUNTRY_CODE_MAPPER         {"MY", "MY \0"}
#define CLIENT_DEFAULT_COUNTRY_CODE_FOR_WIFI        "MY"
#define CLIENT_NW_DEV_PRIORITY_LIST                 {ETHERNET_DEV, 0}, {WIFI_DEV, 1}

/* Need to enable after reading the LED mappings of the platform*/
#define CLIENT_LED_CONTROL_CONFIG \
                       {{FEATURE_ID_WI_FI, TRUE, INDICATOR_USER_2, WIFI_STATE_CONNECTED}, \
                       {FEATURE_ID_WI_FI, FALSE, INDICATOR_USER_2, WIFI_STATE_CONNECTION_DROP}}

#endif
#define CLIENT_NIT_NOTIFICATION_TIME_OUT            (15)

/*
 * User Selected Parental Restriction Value range can be from 0 to 21
 * Card Parental Restriction Value range is 0 to 15 (this is the card restriction)
 * Cloud UPM Parental Restriction Value range is 0 to 21
 * (For VOD playback CTAP checks with UPM Parental Restriction value against VOD Metadata parental rating to decide whether to show parental lock before playback or not)
 *
 * Because of the above requirement we are adding the below mapping table to handle which maps the user selected parental rating to card parental rating. (VWS uses this mapping table to set and get parental rating restrictions)
 */
#define CLIENT_MAX_PARENTAL_RATING_VALUE            (17)

#define CLIENT_IVP_PARENTAL_MAPPING_TABLE_SIZE      (7)
/* Application PR values are defined 1 greater than card value to align block behaviour between DTH linear and VOD content.
 * This was due to different block logic implementation in Cloud and Card.
 * In Cloud, events with greater than or equal to are blocked (event_pr >= app_value).
 * In Card, events with greater than are blocked (event_pr > card_value).
 */
#define CLIENT_IVP_PARENTAL_MAPPING_TABLE_VALUE                             \
{                                                                           \
 /* Application Parental Values */              /* Card Parental Values */  \
  {   PARENTAL_VALUE_0,                             PARENTAL_VALUE_0    },  \
  {   PARENTAL_VALUE_10,                            PARENTAL_VALUE_9    },  \
  {   PARENTAL_VALUE_11,                            PARENTAL_VALUE_10   },  \
  {   PARENTAL_VALUE_15,                            PARENTAL_VALUE_14   },  \
  {   PARENTAL_VALUE_16,                            PARENTAL_VALUE_15   },  \
  {   PARENTAL_VALUE_18,                            PARENTAL_VALUE_17   },  \
 /* Below mapping needed for STBs with card value as 13 when migrating to new Parental rating system */ \
  {   PARENTAL_VALUE_15,                            PARENTAL_VALUE_13   }   \
}

/* Check digit also added for the project configuration */
#define CLIENT_CHIPID_CHECKDIGIT_ENABLED (FALSE)

/* Moved Whitelisted hard disk list to client.cfg */

/* Client configuration value is required to decide whether to update the delivery type to FDCA on Frontend change or not on changing the mode*/
#define CLIENT_UPDATE_DELIVERY_TYPE_IN_FDCA TRUE

#ifdef FEATURE_DCSS_REPROGRAMMING

/* Waiting time is 600 seconds for DCSS feature  */
#define CLIENT_FEATURE_DCSS_TIME    (10 * 60)

/* Zinwell Size */
#define ZINWELL_SIZE                 488
/* INVERTO Size*/
#define INVERTO_SIZE                 182
/* GI Size */
#define GI_SIZE                      488
/* zinwell reprogramming data*/
static UBYTE zinwell_data[ZINWELL_SIZE] = {
    0x00, 0x0A, 0x00, 0x00, 0x01, 0x00, 0x05, 0x00, 0x01, 0x00, 0x04, 0x00,
    0x01, 0xD8, 0x0A, 0x01, 0x5A, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1D, 0xD6, 0x03, 0x00, 0x00, 0xFE, 0x03, 0x00, 0x00, 0x26, 0x04,
    0x00, 0x00, 0x4E, 0x04, 0x00, 0x00, 0x76, 0x04, 0x00, 0x00, 0x9E, 0x04,
    0x00, 0x00, 0xD0, 0x04, 0x00, 0x00, 0xF8, 0x04, 0x00, 0x00, 0x20, 0x05,
    0x00, 0x00, 0x48, 0x05, 0x00, 0x00, 0x70, 0x05, 0x00, 0x00, 0x98, 0x05,
    0x00, 0x00, 0xC0, 0x05, 0x00, 0x00, 0xE8, 0x05, 0x00, 0x00, 0x10, 0x06,
    0x00, 0x00, 0x38, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x88, 0x06,
    0x00, 0x00, 0xC4, 0x06, 0x00, 0x00, 0xEC, 0x06, 0x00, 0x00, 0x14, 0x07,
    0x00, 0x00, 0x3C, 0x07, 0x00, 0x00, 0x64, 0x07, 0x00, 0x00, 0x8C, 0x07,
    0x00, 0x00, 0xB4, 0x07, 0x00, 0x00, 0xDC, 0x07, 0x00, 0x00, 0x04, 0x08,
    0x00, 0x00, 0x2C, 0x08, 0x00, 0x00, 0x54, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4C, 0x01, 0x00, 0x00, 0x74, 0x01,
    0x00, 0x00, 0x9C, 0x01, 0x00, 0x00, 0xC4, 0x01, 0x00, 0x00, 0xEC, 0x01,
    0x00, 0x00, 0x14, 0x02, 0x00, 0x00, 0x46, 0x02, 0x00, 0x00, 0x6E, 0x02,
    0x00, 0x00, 0x96, 0x02, 0x00, 0x00, 0xBE, 0x02, 0x00, 0x00, 0xE6, 0x02,
    0x00, 0x00, 0x0E, 0x03, 0x00, 0x00, 0x54, 0x07, 0x00, 0x00, 0x7C, 0x07,
    0x00, 0x00, 0xA4, 0x07, 0x00, 0x00, 0x38, 0x05, 0x00, 0x00, 0xF4, 0x07,
    0x00, 0x00, 0x1C, 0x08, 0x00, 0x00, 0x3A, 0x04, 0x00, 0x00, 0x62, 0x04,
    0x00, 0x00, 0x8A, 0x04, 0x00, 0x00, 0xB2, 0x04, 0x00, 0x00, 0xDA, 0x04,
    0x00, 0x00, 0x02, 0x05, 0x00, 0x00, 0x60, 0x05, 0x00, 0x00, 0x88, 0x05,
    0x00, 0x00, 0xB0, 0x05, 0x00, 0x00, 0xD8, 0x05, 0x00, 0x00, 0x00, 0x06,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x3E, 0xB7
    };

/* GI switch reprogramming data */
static UBYTE GI_data[GI_SIZE] = {
    0x00, 0x15, 0x00, 0x00, 0x01, 0x00, 0x05, 0x00, 0x01, 0x00, 0x04, 0x00,
    0x01, 0xD8, 0x15, 0x01, 0x5A, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1D, 0xD6, 0x03, 0x00, 0x00, 0xFE, 0x03, 0x00, 0x00, 0x26, 0x04,
    0x00, 0x00, 0x4E, 0x04, 0x00, 0x00, 0x76, 0x04, 0x00, 0x00, 0x9E, 0x04,
    0x00, 0x00, 0xD0, 0x04, 0x00, 0x00, 0xF8, 0x04, 0x00, 0x00, 0x20, 0x05,
    0x00, 0x00, 0x48, 0x05, 0x00, 0x00, 0x70, 0x05, 0x00, 0x00, 0x98, 0x05,
    0x00, 0x00, 0xC0, 0x05, 0x00, 0x00, 0xE8, 0x05, 0x00, 0x00, 0x10, 0x06,
    0x00, 0x00, 0x38, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x88, 0x06,
    0x00, 0x00, 0xC4, 0x06, 0x00, 0x00, 0xEC, 0x06, 0x00, 0x00, 0x14, 0x07,
    0x00, 0x00, 0x3C, 0x07, 0x00, 0x00, 0x64, 0x07, 0x00, 0x00, 0x8C, 0x07,
    0x00, 0x00, 0xB4, 0x07, 0x00, 0x00, 0xDC, 0x07, 0x00, 0x00, 0x04, 0x08,
    0x00, 0x00, 0x2C, 0x08, 0x00, 0x00, 0x54, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x24, 0x00,
    0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xD6, 0x03, 0x00, 0x00, 0xFE, 0x03,
    0x00, 0x00, 0x26, 0x04, 0x00, 0x00, 0x4E, 0x04, 0x00, 0x00, 0x76, 0x04,
    0x00, 0x00, 0x9E, 0x04, 0x00, 0x00, 0xD0, 0x04, 0x00, 0x00, 0xF8, 0x04,
    0x00, 0x00, 0x20, 0x05, 0x00, 0x00, 0x48, 0x05, 0x00, 0x00, 0x70, 0x05,
    0x00, 0x00, 0x98, 0x05, 0x00, 0x00, 0x8C, 0x06, 0x00, 0x00, 0xB4, 0x06,
    0x00, 0x00, 0xDC, 0x06, 0x00, 0x00, 0x70, 0x04, 0x00, 0x00, 0x2C, 0x07,
    0x00, 0x00, 0x54, 0x07, 0x00, 0x00, 0xC4, 0x06, 0x00, 0x00, 0xEC, 0x06,
    0x00, 0x00, 0x14, 0x07, 0x00, 0x00, 0x3C, 0x07, 0x00, 0x00, 0x64, 0x07,
    0x00, 0x00, 0x8C, 0x07, 0x00, 0x00, 0x98, 0x04, 0x00, 0x00, 0xC0, 0x04,
    0x00, 0x00, 0xE8, 0x04, 0x00, 0x00, 0x10, 0x05, 0x00, 0x00, 0x38, 0x05,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0xAD, 0x86
        };

/* Inverto reprogramming data */
static UBYTE Inverto_data[INVERTO_SIZE] = {\

   0x02,0xAA,0x03,0xEA,0xAA,0x24,
   0x0A,0xD2,0x03,0xEA,0xD2,0x24,
   0x12,0xFA,0x03,0xEA,0xFA,0x24,
   0x1B,0x22,0x03,0xE3,0x22,0x24,
   0x23,0x4A,0x03,0xE3,0x4A,0x24,
   0x2B,0x72,0x03,0xE3,0x72,0x24,
   0x33,0xA4,0x03,0xE3,0xA4,0x24,
   0x3B,0xCC,0x03,0xE3,0xCC,0x24,
   0x43,0xF4,0x03,0xE3,0xF4,0x24,
   0x4C,0x1C,0x03,0xDC,0x1C,0x24,
   0x54,0x44,0x03,0xDC,0x44,0x24,
   0x5C,0x6C,0x03,0xDC,0x6C,0x24,
   0x65,0x60,0x00,0xDC,0x94,0x24,
   0x6D,0x88,0x00,0xDC,0xBC,0x24,
   0x75,0xB0,0x00,0xDC,0xE4,0x24,
   0x7B,0x44,0x00,0xD5,0x0C,0x24,
   0x86,0x00,0x00,0xD5,0x34,0x24,
   0x8E,0x28,0x00,0xD5,0x5C,0x24,
   0x95,0x98,0x03,0xD5,0x98,0x24,
   0x9D,0xC0,0x03,0xD5,0xC0,0x24,
   0xA5,0xE8,0x03,0xCD,0xE8,0x24,
   0xAE,0x10,0x03,0xCE,0x10,0x24,
   0xB6,0x38,0x03,0xCE,0x38,0x24,
   0xBE,0x60,0x03,0xC6,0x60,0x24,
   0xC3,0x6C,0x00,0xC6,0x88,0x24,
   0xCB,0x94,0x00,0xC6,0xB0,0x24,
   0xD3,0xBC,0x00,0xC6,0xD8,0x24,
   0xDB,0xE4,0x00,0xBF,0x00,0x24,
   0xE4,0x0C,0x00,0xBF,0x28,0x24,
   0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00
     };


/*  CLIENT_GINWELL_DCSS_DATA: ZINWELL data
/*
{config_version,config_data_num_bytes,odu_vendor_type,{reprogramming data}}
*/
#define CLIENT_GINWELL_DCSS_REPROGRAM_DATA   {0x01,488,1,&zinwell_data}

/*  CLIENT_GLOBAL_DCSS_DATA: Global data
/*
{config_version,config_data_num_bytes,odu_vendor_type,{reprogramming data}}
*/
#define CLIENT_GI_DCSS_REPROGRAM_DATA   {0x01,488,2,&GI_data}

/*  CLIENT_INVERTO_DCSS_DATA: Inverto data
/*
{config_version,config_data_num_bytes,odu_vendor_type,{reprogramming data}}
*/
#define CLIENT_INVERTO_DCSS_REPROGRAM_DATA  {0x01,182,0,&Inverto_data}

/*  CLIENT_DCSS_CONFIRMATION_TUNING_DATA:
/*
{frequency,  symbol_rate, orbital_position,	modulation, FEC_inner, west_east_flag, polarisation}
*/
#define CLIENT_DCSS_CONFIRMATION_TUNING_DATA      \
   {0x01073200,    0x300000,       0x50,   0x16,   255,    1,  1}

#endif
#define CLIENT_DCSS_SWITCH_POINT (11900)

/*  Actaul & Alternate Language Codes supported for Project configuration */
#define CLIENT_ACTUAL_LANGUAGE_CODES {'c','c','a'}, {'c','m','a'}, {'f','a','s'}, {'d','u','t'}, {'b','u','r'}, {'i','c','e'}, {'g','e','o'}
#define CLIENT_ALTERNATE_LANGUAGE_CODES {'y','u','e'}, {'c','m','n'}, {'p','e','r'}, {'n','l','d'}, {'m','y','a'}, {'i','s','l'}, {'k','a','t'}

#endif /*_CLIENT_H_*/

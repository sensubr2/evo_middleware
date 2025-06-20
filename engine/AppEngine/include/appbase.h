/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application utility                                 *
*  File Name           :  AppBase.h                                           *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with App utility                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   satisha  $$Date:   Jun 27 2007 19:14:24  $ *
*                                                                             *
******************************************************************************/


#ifndef _APPBASE_H_
#define _APPBASE_H_



#include "locator.h"

#if API==31

    #include "apicagen.h"
    typedef enum
    {
        OPMODE_SWITCHABLE_NONE,
        OPMODE_SWITCHABLE_STEREO_RF,
        OPMODE_SWITCHABLE_STEREO_MONO,
        OPMODE_SWITCHABLE_MONO_RF,
        OPMODE_SWITCHABLE_ALL
    } OPMODE_SUPPORT;



    /* Dolby Digital (AC3) Operational Mode */
    typedef enum
    {
        OPMODE_LINE_MONO = 0,
        OPMODE_LINE_STEREO = 1,
        OPMODE_RF = 2
    } DOLBYDIGITAL_OPMODE1;

#endif


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define FATAL_SEV           0
#define ERROR_SEV           1
#define NOTICE_SEV          4
#define  ENTRY_EXIT_SEV     8

#ifndef INVALID_INDEX
#define INVALID_INDEX       (-1)
#endif

#define INVALID_SLOT_NUMBER         (0xFF)
#define TIME_DIFF_MAX               (0x7FFFFFFF)

#define MAX_SIM_SIZE            (255)
#define MAX_STRING_LEN      (512)

/* Max length of the dvb service triplet eg: dvb://010.023.156.*/
#define MAX_DVB_SERVICE_TRIPLET_LENGTH (25)


/*CQ-664426 Multi key values exposed to define exit MASK in client.h*/
#define FP_POWER                (0x00000001UL)
#define FP_GUIDE                (0x00000002UL)
#define FP_MENU                 (0x00000004UL)
#define FP_LEFT                 (0x00000008UL)
#define FP_RIGHT                (0x00000010UL)
#define FP_UP                   (0x00000020UL)
#define FP_DOWN                 (0x00000040UL)
#define FP_SELECT               (0x00000080UL)
#define FP_ACTIVE               (0x00000100UL)
#define FP_INFO                 (0x00000200UL)
#define FP_CHAN_UP              (0x00000400UL)
#define FP_CHAN_DN              (0x00000800UL)
#define FP_MOSAIC               (0x00001000UL)
#define FP_GO_BACK              (0x00002000UL)
#define FP_RECORD               (0x00004000UL)
#define FP_STOP                 (0x00008000UL)
#define FP_VOL_UP               (0x00010000UL)
#define FP_VOL_DN               (0x00020000UL)
#define FP_TV                   (0x00040000UL)

#define MAX_DSMCC_SCHEME_LEN            (7)         /* dsmcc:/ */
#define MAX_CAROUSEL_ID_LEN             (8)         /*e.g. ABCD1234 */

#ifndef EPGE_MAX_DSMCC_LINE_LENGTH
#define EPGE_MAX_DSMCC_LINE_LENGTH (255)
#endif

#ifndef EPGE_CSV_DELIMITER
#define EPGE_CSV_DELIMITER ','
#endif

#ifndef EPGE_FFS_SCHEMA
#define EPGE_FFS_SCHEMA      "file:/STB_FFS/"
#endif


/* Macro to count the number of bits set in a variable. */
#define COUNT_BITS_SET(bit_mask, nb_masks) \
    for (nb_masks = 0; bit_mask; bit_mask >>= 1){ nb_masks += bit_mask & 1; }

#define DUMMY_URL               ""

/* Macro to indicate the Base value for conversion */
#define DECIMAL_BASE               (10)

/* Macro to indicate the Client Id length */
#define CLIENT_ID_LENGTH           (11)

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
#define APP_SYS_REPORT_MAX_APP_DATA_SIZE      (30)
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */


/**************************************************
* ---EVT_ID_TYPE---
* As event ID of GIRGIT over Fusion application
*   is in the range of ULONG, a typedef needs to
*   be included.  This typdef carries USHORT type
*   for MOR projects and ULONG for
*   GIRGIT over Fusion projects
**************************************************/
typedef USHORT EVT_ID_TYPE;
/**************************************************
* ---SRV_ID_TYPE---
* As service ID of GIRGIT over Fusion application
*   is in the range of ULONG, a typedef needs to
*   be included.  This typdef carries USHORT type
*   for MOR projects and ULONG for
*   GIRGIT over Fusion projects
**************************************************/
typedef USHORT SRV_ID_TYPE;

/**************************************************
* ---PURCHASE_INDEX_TYPE---
*   As purchase option index of GIRGIT over Fusion application
*   is in the range of ULONG, a typedef needs to
*   be included.  This typdef carries USHORT type
*   for MOR projects and ULONG for
*   GIRGIT over Fusion projects
**************************************************/
typedef USHORT PURCHASE_INDEX_TYPE;

typedef enum _FEATURE_MASK
{
    FEATURE_MASK_NONE = 0x00,
    FEATURE_MASK_APPSTORE = 0x00000001,
    FEATURE_MASK_EPG_ADS = 0x00000002,
    FEATURE_MASK_WEBKIT = 0x00000004,
    FEATURE_MASK_PERSIST_OVERRIDE_AUDIO_LANGAUGE = 0x00000008,
    FEATURE_MASK_NETFLIX = 0x000000010,
    FEATURE_MASK_ALL = 0x00000001F //  value = FEATURE_MASK_APPSTORE|FEATURE_MASK_EPG_ADS |FEATURE_MASK_WEBKIT |FEATURE_MASK_PERSIST_OVERRIDE_AUDIO_LANGAUGE | FEATURE_MASK_NETFLIX
}FEATURE_MASK;


/* */
typedef enum
    _PRESENT_NETWORK_DOMAIN
    {
        PRESENT_NETWORK_DOMAIN_NONE     = 0,
        PRESENT_NETWORK_DOMAIN_HOME     = 1,
        PRESENT_NETWORK_DOMAIN_FTA      = 2
    } PRESENT_NETWORK_DOMAIN;

typedef struct _DVB_STRING
{
    UBYTE dvb_string[MAX_STRING_LEN];
    UBYTE dvb_charset;
} DVB_STRING;

typedef enum
{
   /* 0 */ DIGITAL_AUDIO_DEVICE_IEC958,
   /* 1 */ DIGITAL_AUDIO_DEVICE_HDMI
}DIGITAL_AUDIO_DEVICE;

typedef struct _LIST_SORTING_DATA
{
    UBYTE list_group_mask;  /*This mask indicate on which all are list together in sorted data base.*/
    UBYTE sorting_enable_mask;  /*This mask indicate on which all are list sorting is enable*/
}LIST_SORTING_DATA;

typedef enum _LIST_TYPE_MASK
{
    LIST_TYPE_MASK_NONE                 = 0x00,
    LIST_TYPE_MASK_BROADCASTER_SERVICES = 0x01,
    LIST_TYPE_MASK_ONS                  = 0x02,
    LIST_TYPE_MASK_FAV                  = 0x04,
    LIST_TYPE_MASK_ALL                  = LIST_TYPE_MASK_BROADCASTER_SERVICES|LIST_TYPE_MASK_ONS |LIST_TYPE_MASK_FAV
}LIST_TYPE_MASK;

/*LIST_TYPE_MASK_BAT is old value which has been defined in client.h . These macro
need to be retained other wise it will give compilation error for the project who
has defined the this macro CLIENT_SERVICE_LIST_DATABASE_SORTING_DETAILS */
#define LIST_TYPE_MASK_BAT (LIST_TYPE_MASK_BROADCASTER_SERVICES)

/* **** Alarm Timer Defines ****/
#define INVALID_CLIENT_ID       (0xFF)
#define INVALID_CLIENT_HANDLE   (0)

/* CQ00890490 -In convertJavaUnicodeToDVB() we make a call to the corresponding api based on the charset,
* in which the length is not considered for DVB string with DVB prefix byte(1 byte)  & NULL termination(2 byte for unicode and 1 byte for others).
* So the caller should allocate 3 extra bytes.
*/
#define PREFIX_AND_TER_LEN (3)

/**
 * @brief  prototype equivalent to App manager Alarm handler
 *
 */
typedef STATUS (* APPBASE_ALARM_EVENT_HANDLER ) (void);

/**
 * @brief  prototype equivalent to App manager RTC Timer Handler
 *             on timer expiry.
 *
 */
typedef void (*RTCTimerHandler)(_in_ ULONG timer_id);

/**
 * @brief  prototype equivalent to Video Guard SE Handler
 *
 */
 typedef void (*SubscriptionExpirationHandler)(void);

typedef enum
{
    ALARM_TIMER_STATE_RESET     = 0x00,
    ALARM_TIMER_STATE_SET       = 0x01,
    ALARM_TIMER_STATE_EXPIRED   = 0x02
} ALARM_TIMER_STATE;

typedef struct _ALARM_CLIENT_DATA
{
    ULONG duration; /* The left over duration of the alram client for alarm expiry */
    ULONG flags;
    APPBASE_ALARM_EVENT_HANDLER handler;
    UBYTE in_use;
    UBYTE client_id;
} ALARM_CLIENT_DATA;

typedef enum APP_KEY_STATE_
{
    APP_KEY_UP,
    APP_KEY_DOWN
} APP_KEY_STATE;


typedef struct APP_ANIMATED_LOADING_ICON_FILES_
{
    USHORT number_of_files;
    UBYTE **files;
}APP_ANIMATED_LOADING_ICON_FILES;

typedef struct APP_FONTS_
{
    USHORT number_of_fonts;
    UBYTE **font_names;
}APP_FONTS;

typedef struct APP_RTC_TIMER_USERDATA_
{
    BOOLEAN is_itv_exit_required;
} APP_RTC_TIMER_USERDATA;

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
typedef struct APP_SYS_REPORT_PARAMS
{
    ULONG error_id;
    ULONG error_source;
    UBYTE app_data[APP_SYS_REPORT_MAX_APP_DATA_SIZE];
} APP_SYS_REPORT_PARAMS;
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

/*Macro to free the memory and mark as NULL*/
#define MEM_FREE(mem)\
    do \
    { \
        if (*mem != NULL) \
        { \
            APIFree(*mem);\
            *mem = NULL;\
        } \
    }while(0)

#define NO_BITS_IN_BYTE (0x08)
/*********************External Functions exposed*****************************/

STATUS
    ENGAPIAppBaseEqualLocator(_in_ LOCATOR *loc_1, _in_ LOCATOR *loc_2, BOOLEAN *is_equal);

STATUS
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time);

STATUS
    ENGAPIAppBaseGetCurrentLocalTimeAsLong(_out_ ULONG *ansi_time);

STATUS
    ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong(_in_ ULONG utc_ansi_time,
                                                  _out_ ULONG *local_ansi_time);
STATUS
    ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong(_in_ ULONG local_ansi_time,
                                                  _out_ ULONG *utc_ansi_time);
STATUS
    ENGAPIAppBaseConvertAnsiTimeToAnsiTM(_in_ ULONG ansi_time, _out_ ANSI_TIME   *ansi_tm);

UBYTE
    ENGAPI_GetEngineXDebugComponentId(void);

ULONG
    ENGAPIAppBaseConvertMJDToUTC(_in_ USHORT mjd);


/*********************************************************************/
/* Function     : ENGAPIAppBaseIsLocalTimeValid                      */
/*                                                                   */
/* Description  : Checks if the local time is valid or not           */
/*                                                                   */
/* Returns      : TRUE if success else FALSE                         */
/*                                                                   */
/* Parameters:  _in_ ULONG local_ansi_time                           */
/*********************************************************************/
BOOLEAN
    ENGAPIAppBaseIsLocalTimeValid(_in_ ULONG local_ansi_time);


/*********************************************************************/
/* Function     : ENGAPIAppBaseConvertMJDToYYMMDDString                                */
/*                                                                   */
/* Description  : Convert date in MJD format to YYMMDD format  */
/* Returns      :                                                    */
/*      STATUS_OK if success else ERROR                              */
/*                                                                   */
/* Parameters:  _out_ const UBYTE *string_date: o/p date will be in format yyyy-mm-dd  */
/*                           The buffer passed by caller should be atleast 11 byte and should be */
/*                           initialsed to zero's                                            */
/*              _in_ ULONG *date                                */
/*********************************************************************/
STATUS
    ENGAPIAppBaseConvertMJDToYYMMDDString(_in_ ULONG date, _out_ UBYTE *string_date);

/*********************************************************************/
/* Function     : ENGAPIAppBaseStrLen                                */
/*                                                                   */
/* Description  : Function to get string length.                     */
/*                It does not include the NULL terminator in length  */
/* Returns      :                                                    */
/*      STATUS_OK if success else ERROR                              */
/*                                                                   */
/* Parameters:  _in_ const UBYTE *string                             */
/*              _out_ USHORT *length                                 */
/*********************************************************************/
STATUS
    ENGAPIAppBaseStrLen(_in_ const UBYTE *string, _out_ USHORT *length);

/*********************************************************************/
/* Function: ENGAPIAppBaseGetLongString                                  */
/*                                                                   */
/* Description: Get the long service name from the actual service    */
/*                                                                   */
/* Returns: STATUS                                                   */
/*                                                                   */
/* Parameters:  _in_ UBYTE *src_buffer - actual service name         */
/*              _in_ USHORT src_buffer_len - Length of actual string */
/*              _out_ UBYTE *dest_buffer - long service name         */
/*              _in_out_ USHORT *dest_buffer_len - service name size */
/*********************************************************************/
#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
STATUS ENGAPIAppBaseGetLongString(_in_ UBYTE *src_buffer,
        _in_ USHORT src_buffer_len, _out_ UBYTE *dest_buffer, _out_ USHORT *dest_buffer_len);
#endif

/*********************************************************************/
/* Function     : ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio    */
/*                                                                   */
/* Description  : Function to convert the core Aspect Ratio value    */
/*                into core exposed API Ascpect Ratio                */
/*                (TV_ASPECT_RATIOS) value                           */
/* Returns      : STATUS_OK if success else ERROR                    */
/*                                                                   */
/* Parameters:  _in_ ASPECT_RATIOS core_aspect_ratio                 */
/*              TV_ASPECT_RATIOS *api_aspect_ratio                   */
/*********************************************************************/
STATUS ENGAPIAppBaseConvertAspectRatioToAPIAspectRatio(_in_ ASPECT_RATIOS core_aspect_ratio,
                                                       _out_ TV_ASPECT_RATIOS *api_aspect_ratio);

/*********************************************************************/
/* Function     : ENGAPIAppBaseGetDvbQuadrupletFromString            */
/*                                                                   */
/* Description  : Function to extract DVB Event quadruplet from the  */
/*                passed string.                                     */
/* Returns      : STATUS_OK if success else ERROR                    */
/*                                                                   */
/* Parameters:  _in_ UBYTE *prop_str - DVB encoded string            */
/*              _in_out_ USHORT *onid - ONID                         */
/*              _in_out_ USHORT *tsid - TSID                         */
/*              _in_out_ USHORT *svcid - SVCID                       */
/*              _in_out_ USHORT *evtid - EVTID                       */
/*********************************************************************/
STATUS ENGAPIAppBaseGetDvbQuadrupletFromString(_in_ UBYTE *prop_str, _in_out_ USHORT *onid,
    _in_out_ USHORT *tsid, _in_out_ USHORT *svcid, _in_out_ USHORT *evtid);

/**************************************************************************/
/* Function     : ENGAPIAppbaseAtoi                                       */
/*                                                                        */
/* Description  : This function is used to convert given string to number */
/*                                                                        */
/* Returns      : STATUS_OK if success else ERROR                         */
/*                                                                        */
/* Parameters:  _in_  UBYTE* string                                       */
/*              _out_ ULONG* number                                       */
/**************************************************************************/
STATUS ENGAPIAppbaseAtoi(_in_ UBYTE* string, _out_ ULONG* number);

/********************************************************************************************/
/* Function     : ENGAPIAppbaseGetCountryName                                               */
/*                                                                                          */
/* Description  : This function is used to get the country name with country code as input  */
/*                                                                                          */
/* Returns      : STATUS_OK if success else ERROR                                           */
/*                                                                                          */
/* Parameters:  _in_  COUNTRY_CODE * dvb_country_code                                       */
/*              _out_ UBYTE * country_name                                                  */
/********************************************************************************************/
STATUS ENGAPIAppbaseGetCountryName(_in_ COUNTRY_CODE * dvb_country_code, _out_ UBYTE * country_name);

/********************************************************************************************/
/* Function     : ENGAPIAppbaseGetLocatorFromServiceReference                               */
/*                                                                                          */
/* Description  : This function is used to get locator from srv_ref                         */
/*                                                                                          */
/* Returns      : STATUS_OK if success else ERROR                                           */
/*                                                                                          */
/* Parameters:  _in_  SERVICE_REF *serv_ref                                                 */
/*              _out_ LOCATOR *locator                                                      */
/********************************************************************************************/
STATUS ENGAPIAppbaseGetLocatorFromServiceReference(
    _in_ SERVICE_REF *serv_ref, _out_ LOCATOR *locator);

#ifdef FEATURE_QR_ENCODING
/********************************************************************************************/
/* Function     : ENGAPIAppbaseGetShuffleIds                               					*/
/*                                                                                          */
/* Description  : This function is used to get shuffle Id's			                        */
/*                                                                                          */
/* Returns      : STATUS_OK if success else ERROR                                           */
/*                                                                                          */
/* Parameters:  _in_  ULONG shuffle_id & ULONG string_len                                   */
/*              _out_ ULONG *string_index_array                                             */
/********************************************************************************************/
STATUS ENGAPIAppbaseGetShuffleIds(ULONG shuffle_id, ULONG string_len, ULONG* string_index_array);
#endif

/****************Functions Internal To AppEngine ******************************/

STATUS
    APPBASE_Itoa(_in_ ULONG number, _out_ UBYTE *buf, _in_ UBYTE base);

STATUS
    APPBASE_Atoi(_in_ UBYTE* string, _out_ ULONG* number);

LONG
    APPBASE_TimeDiff(_in_ NDS_TIME time1, _in_ NDS_TIME time2);

NDS_TIME
     APPBASE_AddTime(NDS_TIME date_time, LONG secs);

STATUS
    APPBASE_ConvertAnsiTimeToLocalAnsiTM(_in_ ULONG ansi_time, _out_ ANSI_TIME  *ansi_tm);

void
    APPENGINE_DebugMessageString(_in_ const char *msg);

void
    APPENGINE_DebugMessage(_in_ const char *msg, ...);

void
    APPENGINE_FeatureDebugHeader (ULONG  severityFlags, const UBYTE compId, const char* fileName, const char* funcName, ULONG nLine);

void
    APPENGINE_FeatureDebugMessage(const char *msg, ...);

void
     APPBASE_ChangeEndianLong(ULONG * data , UBYTE num_bytes );

void
     APPBASE_ChangeEndianShort(USHORT * data);

void
    APPBASE_YMDToModJulienDate ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day );

/* Event Compare between two DVB_EVENT_REF */
BOOLEAN
    APPBASE_CompareDVBEventRef(_in_ DVB_EVENT_REF *first_ev_ref, _in_  DVB_EVENT_REF *second_ev_ref);

/* Compare event information */
BOOLEAN APPBASE_CompareDVBEventInfo(_in_ void *first_evt_info, _in_ void *second_evt_info);

/* Service compare between two SERVICE_REF */
BOOLEAN
    APPBASE_CompareDVBServiceRef(_in_ SERVICE_REF *first_srv_ref, _in_ SERVICE_REF *second_srv_ref);

/* Determine whether time information is available from Core or not */
BOOLEAN
    APPBASE_IsSystemTimeAvailable(void);

ULONG APPBASE_ConvertBCDtoDecimal(ULONG BCD_value);

/* Convert BCD Date (YYYYMMDD) format to MJD Format */
STATUS APPBASE_ConvertBCDDatetoMJDFormat(_in_out_ ULONG *date);

/*********************************************************************/
/* Function     : APPBASE_ConvertDecimalToBCD                        */
/*                                                                   */
/* Description  : Convert decimal value to BCD                       */
/*                                                                   */
/* Returns      :                                                    */
/*      returns the converted value.                                 */
/*                                                                   */
/*********************************************************************/
ULONG
    APPBASE_ConvertDecimalToBCD(ULONG value);

/*********************************************************************/
/* Function     : APPBASE_ConvertBinaryToBCD                         */
/*                                                                   */
/* Description  : Convert Binary value to BCD                        */
/*                                                                   */
/* Returns      :                                                    */
/*      returns the converted value.                                 */
/*                                                                   */
/*********************************************************************/
ULONG
    APPBASE_ConvertBinaryToBCD( ULONG value );

/***********************************************************************/
/* Function: APPBASE_RetrieveShortFromBytes                            */
/*                                                                     */
/* Description:  Retrieves the short from byte array.                  */
/*                                                                     */
/* Returns:                                                            */
/*      USHORT: The short value                                        */
/* Parameter:                                                          */
/*      UBYTE*: In put byte array                                      */
/*      USHORT: How many bits processed                                */
/*                                                                     */
/***********************************************************************/
USHORT
    APPBASE_RetrieveShortFromBytes(_in_ UBYTE *buffer, _in_out_ USHORT *bits_processed);


/***********************************************************************/
/* Function: APPBASE_IsEventExpired                                                                     */
/*                                                                                                                         */
/* Description:  Check whether the event with given Start Time & duration is expired. */
/*                                                                                                                         */
/* Returns:                                                                                                            */
/*      BOOLEAN: TRUE - If the given event is expired                                                */
/*                      FALSE - Otherwise.                                                                        */
/*                                                                                                                          */
/************************************************************************/
BOOLEAN
    APPBASE_IsEventExpired(_in_ NDS_TIME *event_start_time, _in_ ULONG event_duration);

/***********************************************************************/
/* Function: APPBASE_GetServiceReferenceFromLocator                                                                     */
/*                                                                                                                         */
/* Description: Returns the service reference from the locator.         */
/*                                                                                                                         */
/* Returns:                                                                                                            */
/*      STATUS: OK - On success                   */
/*              ERROR - Otherwise.                                                                        */
/*                                                                                                                          */
/************************************************************************/
STATUS
    APPBASE_GetServiceReferenceFromLocator(_in_ LOCATOR *locator, _out_ SERVICE_REF *serv_ref);

/***********************************************************************/
/* Function: APPBASE_GetSourceLocatorFromServiceRef                                                                     */
/*                                                                                                                         */
/* Description: Returns the source locator from the service reference.          */
/*                                                                                                                         */
/* Returns:                                                                                                            */
/*      STATUS: OK - On success                   */
/*              ERROR - Otherwise.                                                                        */
/*                                                                                                                          */
/************************************************************************/
 STATUS
    APPBASE_GetSourceLocatorFromServiceRef(_in_ SERVICE_REF* service, _out_  XLOCATOR* pSource_locator,
                                    _in_ BOOLEAN valid_eventid);

/***********************************************************************/
/* Function: APPBASE_GetLocatorFromServiceReference                                                                     */
/*                                                                                                                         */
/* Description: Returns the locator from the service reference.         */
/*                                                                                                                         */
/* Returns:                                                                                                            */
/*      STATUS: OK - On success                   */
/*              ERROR - Otherwise.                                                                        */
/*                                                                                                                          */
/************************************************************************/
 STATUS
    APPBASE_GetLocatorFromServiceReference(_in_ SERVICE_REF *serv_ref, _out_ LOCATOR *locator);

/*****************************************************************************
*
* Function Name :   APPBASE_GetNextString
* Description   :   Gets the Next string in a line until it enocunters the delimiter.
*
* Parameters    :   UBYTE *src - Input String.
*                   UBYTE *dest - Output String(String till the delimiter)
*                   UBYTE delim - Delimiter
*                   ULONG *offset - Offset after it enocuntered the delimiter.
*
* Returns       :   STATUS - OK: if destination is filled with valid string/strlen.
*                            ERROR: iF string length of dest is 0
*
*****************************************************************************/
STATUS APPBASE_GetNextString(_in_ UBYTE *src, _out_ UBYTE *dest, _in_ UBYTE delim, _out_ ULONG *offset);

/*****************************************************************************
*
* Function Name :   APPBASE_ReadLineFromRawData
* Description   :   Reads data until it enounters new line character
*
* Parameters    :   UBYTE *raw_data - Input String.
*                   UBYTE read_length
*                   UBYTE *line_data - Output String(String till the new line)
*                   ULONG data_size
*                   ULONG *offset - Offset after it enocuntered the new line.
*
*****************************************************************************/
void APPBASE_ReadLineFromRawData(_in_ UBYTE *raw_data,_in_ UBYTE read_length,
    _in_ ULONG data_size,_in_out_ ULONG *offset,_out_ UBYTE *line_data);

/*****************************************************************************
*
* Function Name :   APPBASE_RemoveCharFromString
* Description   :   Removes the mentioned cahracter from the input string
*
* Parameters    :   UBYTE *string - Input String. and out string
*                   UBYTE rmv_char
*
*****************************************************************************/
void APPBASE_RemoveCharFromString(_in_out_ UBYTE* string, _in_ UBYTE rmv_char);

/*****************************************************************************
*
* Function Name :   APPBASE_ParseHex
* Description   :   Converst Hex Value to Integer Value
*
* Parameters    :   UBYTE pURL - Input String.
* Returns       :         USHORT Integer value
*
*****************************************************************************/
USHORT APPBASE_ParseHex(UBYTE *pURL);

/****************************************************************************
 Timer functions from SUE1 Code in order to keep as much SDM code as possible
 ****************************************************************************/

struct _TIMEUTIL_TIMER;

typedef STATUS (*TIMEUTIL_TIMER_PROC)(struct _TIMEUTIL_TIMER *timer);

typedef STATUS (*TIMER_CALLBACK)(TAG user_data);

typedef struct _TIMEUTIL_TIMER
{
   ULONG delay;
   TIMEUTIL_TIMER_PROC timer_proc;
   void *userdata;
}TIMEUTIL_TIMER;


typedef struct _TIMER_NODE
{
    ULONG timer_id;
    TIMER_CALLBACK timer_proc;
    TAG   user_data;
    struct _TIMER_NODE *next;
}TIMER_NODE;


typedef struct _TIMER_ITVEXIT_DATA
{
    ULONG timer_id;
}TIMER_ITVEXIT_DATA;


typedef struct _AP_EV_TIMER_PAYLOAD
{
    ULONG timer_id;
    TAG   user_data;
}AP_EV_TIMER_PAYLOAD;


/***********************************************************************/
/* Function   : ENGAPIAppbaseSetRtcTimerExpiryHandler                                       */
/*                                                                      */
/* Description: Api to set the Timer callback to Engine by EPG               */
/*                                                                      */
/* Parameters    :   RTCTimerHandler RtcTimerExpiryCallbackHandler
                             - Input to register callback from EPG    */
/*                                                                      */
/*                                                                      */
/************************************************************************/
void
    ENGAPIAppbaseSetRtcTimerExpiryHandler(_in_ RTCTimerHandler RtcTimerExpiryCallbackHandler);


/***********************************************************************/
/* Function   : ENGAPIAppbaseStartRtcTimer                                       */
/*                                                                      */
/* Description: API exposed to EPG to start the core timer */
/*              Delay in millisec and user data can be set if required                                   */
/*                                                                      */
/* Parameters    :   ULONG *timer_id  timer id will be returned if timer started properly
                              else invalid timer id will be returned
                             - ULONG delay  Input for how long timer to be executed in millisec
                              TAG user_data  payload from EPG
                              USHORT user_data_length  length of payload          */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS
    ENGAPIAppbaseStartRtcTimer(_out_ ULONG *timer_id, _in_ ULONG delay,_in_ TAG user_data, USHORT user_data_length);


/***********************************************************************/
/* Function   : ENGAPIAppbaseStopRtcTimer                                       */
/*                                                                      */
/* Description: API to stop the core timer                                   */
/*                                                                      */
/* Parameters    :   ULONG timer_id  Input to stop the particular timer id    */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS
    ENGAPIAppbaseStopRtcTimer(_in_ ULONG timer_id);


/***********************************************************************/
/* Function   : ENGAPIAppbaseGetItvExitTimerInfo                                       */
/*                                                                      */
/* Description: API to get the last ITV exit timer info in case itv */
/*                   is exited due to expiry of timer set by EPG        */
/*                                                                      */
/* Parameters    :   TIMER_ITVEXIT_DATA *itv_exit_timer_info
                              Output to retrieve the EPG stored payload     */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS
	ENGAPIAppbaseGetItvExitTimerInfo(_out_ TIMER_ITVEXIT_DATA *itv_exit_timer_info);


/***********************************************************************/
/* Function   : TIMERUTIL_GetUserData                                       */
/*                                                                      */
/* Description: To get the user data set by EPG for particular timer */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS
    TIMERUTIL_GetUserData(_in_ ULONG timer_id,_out_ TAG *user_data);



/***********************************************************************/
/* Function   : TIMEUTIL_SetTimer                                       */
/*                                                                      */
/* Description: Api to set the Timer as Delay in seconds                */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS TIMEUTIL_SetTimer(TIMEUTIL_TIMER *timer);

/***********************************************************************/
/* Function   : TIMEUTIL_ClearTimer                                     */
/*                                                                      */
/* Description: Api to remove the Timer (seconds based)                 */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS TIMEUTIL_ClearTimer(TIMEUTIL_TIMER *timer);

/***********************************************************************/
/* Function   : TIMEUTIL_IsTimerRunning                                */
/*                                                                     */
/* Description: Api to check timer is running or not (seconds based)   */
/*                                                                     */
/* Returns:                                                            */
/*      STATUS: TRUE - if running                                      */
/*              FALSE - if not                                         */
/*                                                                     */
/************************************************************************/
BOOLEAN TIMEUTIL_IsTimerRunning(TIMEUTIL_TIMER *timer);

/***********************************************************************/
/* Function   : TIMEUTIL_SecondHandler                                  */
/*                                                                      */
/* Description: Event handler of EV_TICK_SECOND (RUN on EV_TICK_SECOND) */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS TIMEUTIL_SecondHandler(ULONG event, void *payload);

/***********************************************************************/
/* Function   : TIMERUTIL_Handler                                       */
/*                                                                      */
/* Description: Event handler of EV_TIMER_EXPIRED (Runs when Application*/
/*              milisec timer expired                                   */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS TIMERUTIL_Handler(ULONG event, void * payload);

/***********************************************************************/
/* Function   : TIMERUTIL_StartTimer                                    */
/*                                                                      */
/* Description: Api to set the Timer as Delay in millisecs .its uses    */
/*              core timer Internally                                   */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/
STATUS TIMERUTIL_StartTimer(_out_ ULONG *timer_id, _in_ ULONG delay, _in_ TIMER_CALLBACK timer_callback,_in_ TAG user_data);

/***********************************************************************/
/* Function   : TIMERUTIL_StopTimer                                     */
/*                                                                      */
/* Description: Api to stop the Milisec Timer                           */
/*                                                                      */
/* Returns:                                                             */
/*      STATUS: OK - On success                                         */
/*              ERROR - Otherwise.                                      */
/*                                                                      */
/************************************************************************/

STATUS TIMERUTIL_StopTimer(ULONG timer_id);

/*
STATUS APIGetCountryAndRegion( COUNTRY_CODE *country_code,
                               UBYTE        *region,
                               UBYTE        *status   );
STATUS APISetTimer(ULONG delay, ULONG event, TIMER_HANDLE *handle,
    void* payload, UBYTE payload_size);
STATUS APIClearTimer(TIMER_HANDLE handle);
*/
void TIMEUTIL_GetUtcNdsCurrentTime(NDS_TIME *nds_time);

/** @brief This function sets the alarm for multiple clients.
 *
 *  @param[in] client_handle  The Client identification handle
 *  @param[in] duration  The Alarm duration to set
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */

STATUS APPBASE_SetAlarmCall(ULONG client_handle, ULONG duration);

/** @brief This function will triggred for event EV_ALARM_CALL.
 *
 *  @param[in] event
 *  @param[out] payload
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPBASE_AlarmCallHandler(ULONG event, void *payload);


/** @brief This function Registers  the Alarm client.
 *
 *  @param[in] client_id  The Client Id - the client indentification
 *  @param[in] event_handler  The handler to be registered
*  @param[out] client_handle  The Client identification handle
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPBASE_RegisterAlarmClient(UBYTE client_id, APPBASE_ALARM_EVENT_HANDLER event_handler,ULONG *client_handle);

/** @brief This function Unregisters the Alarm client.
 *
 *  @param[in] client_handle  The Client identification handle.
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPBASE_UnRegisterAlarmClient(ULONG client_handle);

/** @brief This function gets absolute differnce between two values.
 *
 *  @param[in] _in_ USHORT value1, _in_ USHORT value1
 *
 *  @return absolute difference
 */
USHORT APPBASE_GetAbsoluteDifference(_in_ USHORT value1, _in_ USHORT value2);

/** @brief This function gets servicelocator from eventlocator.
 *
 *@param[in] _in_ LOCATOR *loc
 *@param[out] _out_ LOCATOR *srv_loc
 *
 *@return void
 */
void APPBASE_GetServiceLocatorFromEventLocator(_in_ LOCATOR *loc, _out_ LOCATOR *srv_loc);


/** @brief This function is used to convert the given hours value to seconds.
 *
 *  @param[in] USHORT hours
 *
 *  @return the converted seconds value
 */
ULONG APPBASE_ConvertHoursToSeconds(USHORT hours);

/** @brief This function is used to check the given time is valid or not.
 *
 *  @param[in] USHORT hours
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
BOOLEAN APPBASE_IsValidTime(USHORT hours);

/** @brief This function converts the given date and time to seconds value.
 *
 *  @param[in] year
 *  @param[in] month (Range from 1 to 12)
 *  @param[in] day (Range from 1 to 31)
 *  @param[in] hours (Range from 0 to 23)
 *  @param[in] min (Range from 0 to 59)
 *  @param[in] secs (Range from 0 to 59)
 *  @param[out] seconds (Range from 0 to 59)
 *
 *  @return None.
 */
void APPBASE_ConvertJupiterDateToSeconds(
        _in_ USHORT year, _in_ UBYTE month, _in_ UBYTE day,
        _in_ UBYTE hours, _in_ UBYTE min, _in_ USHORT secs, _out_ ULONG *seconds);

/** @brief This function checks the given time is lesser
 * than current time (UTC time).
 *
 *  @param[in] ansi_time (in milliseconds)
 *
 *  @return #BOOLEAN TRUE/FALSE.
 */
BOOLEAN APPBASE_IsTimeExpired(_in_ ULONG ansi_time);

/* Returns count of secs passed from the Engine boots up.*/
ULONG APPBASE_GetTimeFromBootup(void);

/*************************************************************************/
/* Function: ENGAPIAppBaseGetDvbServiceTripletFromServiceURI             */
/*                                                                       */
/* Description: Extracts the dvb service triplet from the dvb service url*/
/*              Format of DVB service url: dvb://onid.tsid.sid.          */
/* Returns: OK - if success                                              */
/*                                                                       */
/* Parameters: UBYTE *service_ref: pointer to dvb service url string     */
/*             SERVICE_REF *service_ref: Service ref structure           */
/*************************************************************************/
STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(_in_ UBYTE *service_uri,
         _in_out_ SERVICE_REF *service_ref);

/*************************************************************************/
/* Function: ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet             */
/*                                                                       */
/* Description: Create the dvb service url from the dvb service triplet  */
/*                                                                       */
/* Returns: OK - if success                                              */
/*                                                                       */
/* Parameters:     SERVICE_REF *service_ref: Service ref structure       */
/*                 UBYTE *service_uri: pointer to dvb service url string */
/*************************************************************************/
STATUS ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(
    _in_ SERVICE_REF *service_ref, _out_ UBYTE *service_uri);

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
/*****************************************************************************
*
* Function Name :   APPBASE_GetContentIdentifierFromLocator
* Description   :   Get the content identifier from given locator
*
* Parameters    :   LOCATOR *loc - locator of content
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Returns       :   STATUS - OK if content identifier is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetContentIdentifierFromLocator(_in_ LOCATOR* loc, _out_ UBYTE* content_identifier);

/*****************************************************************************
*
* Function Name :   APPBASE_GetContentIdentifierFromProgramId
* Description   :   Get the content identifier for given xtv program id
*
* Parameters    :   ULONG xtv_program_id
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Returns       :   STATUS - OK if content identifier is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetContentIdentifierFromProgramId(_in_ ULONG xtv_program_id, _out_ UBYTE *content_identifier);

/*****************************************************************************
*
* Function Name :   APPBASE_UpdateContentIdentifier
* Description   :   Update content identifier with in the locator
*
* Parameters    :   LOCATOR *loc - locator of content
*
* Returns       :   STATUS - OK if content identifier is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_UpdateContentIdentifier(_in_out_ LOCATOR* loc);

/*****************************************************************************
*
* Function Name :   APPBASE_GetContentIDFromCU
* Description   :   get the content ID
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   UBYTE *content_id - buffer for content id
*
* Parameters    :   UBYTE buffer_length - length of buffer
*
* Returns       :   STATUS - OK if content is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetContentIDFromCU(_in_ UBYTE* content_identifier, _out_ UBYTE *content_id, _in_ UBYTE buffer_length);

/*****************************************************************************
*
* Function Name :   APPBASE_GetContentInstanceIDFromCU
* Description   :   get the content instance ID
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   UBYTE *content_inst_id - buffer for content instance id
*
* Parameters    :   UBYTE buffer_length - length of buffer
*
* Returns       :   STATUS - OK if content is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetContentInstanceIDFromCU(_in_ UBYTE* content_identifier, _in_out_ UBYTE *content_inst_id, _in_ UBYTE buffer_length);

/*****************************************************************************
*
* Function Name :   APPBASE_GetLocatorFromCU
* Description   :   get the origin type
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   LOCATOR *loc - locator of content
*
* Returns       :   STATUS - OK if locator is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetLocatorFromCU(_in_ UBYTE* content_identifier, _out_ LOCATOR* loc);

/*****************************************************************************
*
* Function Name :   APPBASE_GetOriginTypeFromCU
* Description   :   get the origin type
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   CONTENT_ORIGIN_TYPE *origin_type - origin type of content
*
* Returns       :   STATUS - OK if origin type is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetOriginTypeFromCU(_in_ UBYTE* content_identifier,
    _out_ CONTENT_ORIGIN_TYPE *origin_type);

/*****************************************************************************
*
* Function Name :   APPBASE_GetLocatorTypeFromCU
* Description   :   get the locator type
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   LOCATOR_TYPE *loc_type - locator type of content
*
* Returns       :   STATUS - OK if locator type is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetLocatorTypeFromCU(UBYTE* content_identifier, LOCATOR_TYPE *loc_type);

/*****************************************************************************
*
* Function Name :   APPBASE_GetUdnFromCU
* Description   :   get the UDN value
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
*Parameters     :   UBYTE buffer_length - udn length
*
* Parameters    :   UBYTE *udn - udn value
*
* Returns       :   STATUS - OK if udn is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetUdnFromCU(_in_ UBYTE *content_identifier, _in_ UBYTE buffer_length, _out_ UBYTE *udn);

/*****************************************************************************
*
* Function Name :   APPBASE_GetUPIDFromCU
* Description   :   get the UPID value
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Parameters    :   ULONG *upid - upid value
*
* Returns       :   STATUS - OK if upid is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS APPBASE_GetUPIDFromCU(_in_ UBYTE* content_identifier, _out_ ULONG* upid);

/*****************************************************************************
*
* Function Name :   ENGAPIAppBaseGetContentIdentifierFromLocatorParam
* Description   :   Get the content identifier from given locatorCreationParam
*
* Parameters    :   LOCATOR_CREATION_PARAM *loc_creation_param - struct containg params for loc creation
*
* Parameters    :   UBYTE* content_identifier - content identifier
*
* Returns       :   STATUS - OK if content identifier is retrieved successfully.
*                               Any other STATUS on any error.
*
*****************************************************************************/
STATUS ENGAPIAppBaseGetContentIdentifierFromLocatorParam(_in_ LOCATOR_CREATION_PARAM * loc_creation_param, _out_ UBYTE* content_identifier);

#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

#ifdef FEATURE_ACCOUNT_BALANCE
/*****************************************************************************
*
* Function Name :   APPBASE_IsValidSystemTimeAvailable
* Description   :   To check whether valid system time is available.
*
* Parameters    :   void
*
* Returns       :   BOOLEAN - TRUE if valid system time available.
*                             FALSE otherwise.
*
*****************************************************************************/
BOOLEAN APPBASE_IsValidSystemTimeAvailable(void);
#endif /* FEATURE_ACCOUNT_BALANCE */

#if defined (FEATURE_AUTO_STANDBY) || defined(FEATURE_AUTO_STANDBY_REBOOT)  || defined (FEATURE_PERIODIC_REBOOT)
/*****************************************************************************
* Function Name :   APPBASE_IsBoxWithinOperatingPeriod
* Description   :   Method to find whether box is which in the operating period
                    by passing start time and end time
* Parameters    :   ULONG start_time : start time of the event
                    ULONG end_time :End time of event
* Returns       :   BOOLEAN - TRUE, if current time is comes under operating period
*                             FALSE, if current time is not with operating period
*
*****************************************************************************/
BOOLEAN APPBASE_IsBoxWithinOperatingPeriod(_in_ ULONG start_time, _in_ ULONG end_time);
#endif /*defined FEATURE_AUTO_STANDBY*/

#ifdef FEATURE_DRM_ABR_VOD
int hfecm_base64_decode(UBYTE *out, const UBYTE *in, int out_size);
#endif


/*****************************************************************************
Function:      APPBASE_ExtractBitsFromUByte
Description:
               Extract value corresponding to the byte mask shifted to the
               LS position.
               eg a mask of 0x80 is the top bit of the byte, the value 0 or 1
               is returned.

Parameters:
               gif_data - The beginning of the GIF data stream.
               data_offset - offset into the GIF data stream to extract info
                             from.
               mask   - mask of bits to calculate value.
               increment - if TRUE increment the data_offset
Returns:       Value of bits in mask
*****************************************************************************/

UBYTE APPBASE_ExtractBitsFromUByte(_in_ UBYTE mask, _in_ UBYTE data);


/*********************************************************************/
/* Function: APPBASE_HandlePassiveStandby                            */
/*                                                                   */
/* Description: Function to clear all second and milisecond timers   */
/*                                                                   */
/* Returns: returns OK if success, else ERROR on failure             */
/*                      :                                            */
/* Parameters:  _in_ OPERATING_MODES stb operating mode              */
/*********************************************************************/
XSTATUS APPBASE_HandlePassiveStandby(_in_ OPERATING_MODES mode);

/***************************************************************************/
/* Function: APPBASE_GetClientId                                           */
/*                                                                         */
/* Description: Function to get the client ID based on the smart card Id   */
/*                                                                         */
/* Returns: returns OK if success, else ERROR on failure                   */
/*                      :                                                  */
/* Parameters:  _out_ client_id_str call by reference the max length       */
/*                            should be CLIENT_ID_LENGTH                   */
/***************************************************************************/
STATUS APPBASE_GetClientId(_out_ UBYTE *client_id_str);

/***************************************************************************/
/* Function: APPBASE_CheckUTF8StringPresent                                */
/*                                                                         */
/* Description:    Checking for the UTF-8 contain in the string            */
/*                                                                         */
/* Returns: returns TRUE if success, else FALSE on failure                 */
/*                      :                                                  */
/* Parameters:  _in_ string to be checked                                  */
/***************************************************************************/
BOOLEAN APPBASE_CheckUTF8StringPresent(_in_ UBYTE *string);

/***************************************************************************/
/* Function: APPBASE_FindUTF8StringPresent                                */
/*                                                                         */
/* Description:    Find utf8 encoding in given string            */
/*                                                                         */
/* Returns: returns TRUE if success, else FALSE on failure                 */
/*                      :                                                  */
/* Parameters:  _in_ string to be checked                                  */
/*              _out_ valid_str_len                                        */
/***************************************************************************/
BOOLEAN APPBASE_FindUTF8StringPresent(_in_ UBYTE *string, _out_ USHORT *valid_str_len);

/***************************************************************************/
/* Function: APPBASE_CheckandGetUTF8CharFromString                         */
/*                                                                         */
/* Description: Get the first available UTF-8 character from the string    */
/*                                                                         */
/* Returns: None                                                           */
/*                      :                                                  */
/* Parameters:  _in_ utf8_string to be checked                             */
/*              _in_ utf8_string_len length of the string                  */
/*              _out_ utf8_char_len UTF8 character length if found         */
/*                      > 1 if found;                                      */
/*                      1 when ASCII character found;                      */
/*                      0 when otherthan UTF8 character found;             */
/***************************************************************************/
void APPBASE_CheckandGetUTF8CharFromString(_in_ UBYTE   *utf8_string,
                                           _in_ USHORT  utf8_string_len,
                                           _out_ USHORT *utf8_char_len);

/***************************************************************************/
/* Function: APPBASE_CreateXTVEventLocatorForHomeNetwork                   */
/*                                                                         */
/* Description: Util to create XTV event locator for home network event    */
/*                                                                         */
/* Returns: None                                                           */
/*                      :                                                  */
/* Parameters:  _in_ xtv_prog_id                                           */
/*              _in_ udn                                                   */
/*              _out_ xtv_loc                                              */
/***************************************************************************/
STATUS APPBASE_CreateXTVEventLocatorForHomeNetwork(_in_ ULONG       xtv_prog_id,
                                                   _in_ UBYTE       *udn,
                                                   _out_ LOCATOR    *xtv_loc);

/***************************************************************************/
/* Function: APPBASE_Base64Decode                                          */
/*                                                                         */
/* Description: Decode an array of BYTEs which contain base64 data and     */
/*              return the original data as a BYTE[] array.                */
/*                                                                         */
/* Returns: None                                                           */
/*                      :                                                  */
/*  Parameters    : input        Source BYTE array.                        */
/*                : length       Number of BYTEs in the source to process. */
/*                : output       A new BYTE array containing the original  */
/*                               un-encoded data or 'null'.                */
/*                               if the output buffer couldn't be created. */
/*                : decoded_size Number of valid bytes present in the      */
/*                               output ouffer.                            */
/***************************************************************************/
void APPBASE_Base64Decode(_in_ UBYTE    *input,
                          _in_ USHORT   length,
                          _out_ BYTE    *output,
                          _out_ USHORT  *decoded_size);

/***************************************************************************/
/* Function: APPBASE_TextToBase64Encode                                    */
/*                                                                         */
/* Description: Encode an array of BYTEs to base64 data                    */
/*                                                                         */
/* Returns: None                                                           */
/*                      :                                                  */
/*  Parameters    : src          Source Original BYTE array                */
/*                : src_length   Number of BYTEs in the source to process. */
/*                : dest         A new base64 BYTE array containing the    */
/*                               encoded data                              */
/*                : dest_length  Number of valid bytes present in the      */
/*                               output buffer or ZERO                     */
/*                               if the output buffer couldn't be created. */
/***************************************************************************/
void APPBASE_TextToBase64Encode(_in_ const UBYTE *src,
                        _in_ USHORT src_length,
                        _out_ BYTE *dest,
                        _out_ USHORT *dest_length);

/***************************************************************************/
/* Function: APPBASE_HexaToBase64Encode                                    */
/*                                                                         */
/* Description: Encode an array of HexaDigits to base64 data               */
/*                                                                         */
/* Returns: None                                                           */
/*                      :                                                  */
/*  Parameters    : src        Source Original HexaDigits array            */
/*                : dest       A new base64 BYTE array containing the      */
/*                               encoded data                              */
/*                : dest_length  Number of valid bytes present in the      */
/*                               output buffer or ZERO                     */
/*                               if the output buffer couldn't be created. */
/***************************************************************************/
void APPBASE_HexaToBase64Encode(_in_ const UBYTE *src,
                            _out_ UBYTE *dest,
                            _out_ USHORT *dest_length);

/*********************************************************************/
/* Function: APPBASE_OFSOpenSync                                          */
/*                                                                   */
/* Description:open a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*             OUT - Object Tag                                      */
/*             IN,OUT - File Size                                    */
/*             IN - TRUE:Read Mode FALSE: Write Mode                 */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS APPBASE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ ULONG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, _in_out_ UBYTE **data);
/*********************************************************************/
/* Function: APPBASE_OFSOpen                                          */
/*                                                                   */
/* Description:open a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*             OUT - Object Tag                                      */
/*             IN,OUT - File Size                                    */
/*             IN - TRUE:Read Mode FALSE: Write Mode                 */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS APPBASE_OFSOpen(_in_ const UBYTE *file_path, _out_ ULONG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode);

/*********************************************************************/
/* Function: APPBASE_OFSRead                                          */
/*                                                                   */
/* Description:Read a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*             OUT - Pointer to file data                            */
/*             IN,OUT - File Size                                    */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS APPBASE_OFSRead(_in_ ULONG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size);

/*********************************************************************/
/* Function: APPBASE_OFSClose                                         */
/*                                                                   */
/* Description:Close the opened file from OFS                        */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS APPBASE_OFSClose(_in_ ULONG objtag);


/*********************************************************************/
/* Function: APPBASE_OFSWrite                                         */
/*                                                                   */
/* Description:Write a file into OFS                                 */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*             IN - File Data                                        */
/*             IN - File Size                                        */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/

STATUS APPBASE_OFSWrite(_in_ ULONG objtag, _in_ const UBYTE *file_data, _in_ ULONG file_size);

/*********************************************************************/
/* Function: APPBASE_OFSDelete                                        */
/*                                                                   */
/* Description:Deletes a file from OFS                               */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS APPBASE_OFSDelete(_in_ const UBYTE *file_name);

/*********************************************************************/
/* Function: APPBASE_Malloc                                           */
/*                                                                   */
/* Description:Function to allocate memory                           */
/*                                                                   */
/* Parameters: IN - Size of the memory to be allocated               */
/*             OUT - Double Pointer to allocated memory              */
/*                                                                   */
/* Returns: OK - Sucess                                              */
/*          ERROR - Failure                                          */
/*********************************************************************/
STATUS APPBASE_Malloc(_in_ ULONG size,_in_out_ void **ptr);


/*********************************************************************/
/* Function: APPBASE_Free                                             */
/*                                                                   */
/* Description:Function to allocate memory                           */
/*                                                                   */
/* Parameters: IN - Double Pointer to memory                         */
/*                                                                   */
 /*                                                                 */
/* Returns: OK - Sucess                                             */
/*          ERROR - Failure                                         */
/*********************************************************************/
STATUS APPBASE_Free(_in_ void **ptr);


/*********************************************************************/
/* Function: APPBASE_MemSet                                           */
/*                                                                   */
/* Description:Function to Memset                                    */
/*                                                                   */
/* Parameters: IN OUT - void pointer which need to be memset         */
/*             IN - ULONG Value                                      */
/*             IN - ULONG Size                                       */
/*                                                                   */
/*                                                                   */
/* Returns: OK - Sucess                                             */
/*          ERROR - Failure                                          */
/*********************************************************************/
STATUS APPBASE_MemSet(_in_out_ void *ptr,_in_  ULONG value,_in_ ULONG size);


/*********************************************************************/
/* Function: APPBASE_MemCpy                                           */
/*                                                                   */
/* Description:Function to Mem copy                                  */
/*                                                                   */
/* Parameters: IN - void *dest                                       */
/*             IN - void *src                                        */
/*             IN - ULONG Length                                     */
/*                                                                   */
  /*                                                                */
/* Returns: OK - Sucess                                             */
/*          ERROR - Failure                                          */
/*********************************************************************/
STATUS APPBASE_MemCpy(_in_out_ void *dest,_in_ const void *src,_in_ ULONG length);


/*********************************************************************/
/* Function: APPBASE_GetShortFromByteArray                            */
/*                                                                   */
/* Description:Get Short value from Byte array                       */
/*                                                                   */
/* Parameters: IN - Pointer byte array                               */
/*             OUT - USHORT Value                                    */
/*                                                                   */
/* Returns: Void                                                     */
/*********************************************************************/
void APPBASE_GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value);


/*********************************************************************/
/* Function: APPBASE_GetLongFromByteArray                            */
/*                                                                   */
/* Description:Get long value from Byte array                       */
/*                                                                   */
/* Parameters: IN - Pointer byte array                               */
/*             OUT - ULONG Value                                    */
/*                                                                   */
/* Returns: Void                                                     */
/*********************************************************************/
void APPBASE_GetLongFromByteArray(UBYTE *data, ULONG *value);


/********************************************************************/
/* Function: APPBASE_ConvertStringToInt                             */
/*                                                                  */
/* Description:Convert string to integer                            */
/*                                                                  */
/* Parameters: IN - Pointer byte array                              */
/*                  IN - UBYTE position                             */
/*                  IN - UBYTE number of byte                       */
/*                                                                  */
/* Returns: ULONG                                                   */
/********************************************************************/
ULONG APPBASE_ConvertStringToInt(UBYTE *temp,UBYTE pos,UBYTE n, UBYTE base);


#endif /* _APPBASE_H_ */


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

    /* Macro to count the number of bits set in a variable. */
#define COUNT_BITS_SET(bit_mask, nb_masks) \
    for (nb_masks = 0; bit_mask; bit_mask >>= 1){ nb_masks += bit_mask & 1; }

#define DUMMY_URL               ""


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
    struct _TIMER_NODE *next;
}TIMER_NODE;


typedef struct _AP_EV_TIMER_PAYLOAD
{
    ULONG timer_id;
    TAG   user_data;
}AP_EV_TIMER_PAYLOAD;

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

#if ((defined FEATURE_TIME_BASED_BLOCK) || (defined FEATURE_AUTO_STANDBY))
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
#endif /*defined FEATURE_TIME_BASED_BLOCK) || (defined FEATURE_AUTO_STANDBY)*/

#ifdef FEATURE_DRM_ABR_VOD
int hfecm_base64_decode(UBYTE *out, const UBYTE *in, int out_size);
#endif


#endif /* _APPBASE_H_ */


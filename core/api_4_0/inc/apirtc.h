/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV - API 4
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              : Adam Franks
*  Originated          :
*
*  Description         : Header file for timers miscellaneous section API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:25:48  $
*
******************************************************************************/

#ifndef _APIRTC_H
#define _APIRTC_H

#ifdef STBS
#include "extime.h"
#endif

/*! \file apirtc.h
 *  \brief API for Real Time Clock(RTC) module
 *
 *  The RTC module provides numerous functions for obtaining the time in different formats
 *  (Including NDS_TIME, Ansi, UTC) and various functions for converting between these times.
 *  It also provides APIs to get and set timezone settings.
 *
 */

/*! \ingroup apirtc_sntp_defines
 * @{
 */

#define SNTPC_DEFAULT_CLIENT_PORT    (123)                  /*!< Default client Port for SNTPC  */
#define SNTPC_DEFAULT_SERVER_PORT    (123)                  /*!< Default server Port for SNTPC */
#define SNTPC_DEFAULT_VERSION        (SNTP_V_4)             /*!< Default version for SNTPC */
#define SNTPC_DEFAULT_RETRIES        (3)                    /*!< Default Number of retries for SNTPC */
#define SNTPC_DEFAULT_TIMEOUT        (10)                   /*!< Default timeout for SNTPC */
#define SNTPC_DEFAULT_MULTICAST_IP_ADDRESS  ("224.0.1.1")   /*!< Default Multicast IP address for SNTPC */
#define SNTP_MAX_SERVER_ADDRESS_LEN         (255)/*Len of the server name Eg. sntp.viasat.nds.com */
                                                            /*!< Maximum server address length for SNTPC */
#define MAX_NUM_UNICAST_SNTP_SERVERS (4)                    /*!< A Maximum of 4 Unicast SNTP servers are supported*/

#define API_TIMER_ID_INVALID (0xFFFFFFFF)

#define API_TIMER_NOT_SET (2)

/* Time related defines */
#define MILLISECS_PER_SEC               (1000L)
#define SECONDS_PER_MINUTE              (60L)
#define MINUTES_PER_HOUR                (60L)
#define HOURS_PER_DAY                   (24)
#define SECONDS_PER_HOUR                (MINUTES_PER_HOUR * SECONDS_PER_MINUTE)
#define SECONDS_PER_DAY                 (SECONDS_PER_HOUR * HOURS_PER_DAY )


/*! @}  */

/*! \ingroup apirtc_sntp_enums
 * @{
 */

/*! \brief Version of SNTP */
typedef enum _sntp_version
{
    SNTP_V_3 = 0,
    SNTP_V_4                /*!< Default version for SNTPC */
}SNTPC_VERSION;

/*! \brief Operational mode of SNTP server */
typedef enum _sntp_server_op_mode
{
    SNTP_SERVER_MODE_UNICAST = 0,
    SNTP_SERVER_MODE_ANYCAST,
    SNTP_SERVER_MODE_MULTICAST
}SNTP_SERVER_OP_MODE;

/*! \brief Poll Interval of SNTP server */
typedef enum _sntp_server_poll_interval
{
    _8_SECONDS,             /*!< Default Poll Interval */
    _16_SECONDS,
    _32_SECONDS,
    _64_SECONDS,
    _128_SECONDS,
    _10_MINUTES
}SNTP_SERVER_POLL_INTERVAL;

/*! \brief Algorithm for selecting SNTP server */
typedef enum _sntp_server_selection_alg
{
    SNTP_SSA_MINIMUM_LOAD = 0,
    SNTP_SSA_MINIMUM_ROUND_TRIP_DELAY,
    SNTP_SSA_UNSPECIFIED = 0xFFFFFF
}SNTP_SERVER_SELECTION_ALGORITHM;
/*! @}  */

/*! \brief source for RTC time */
typedef enum rtc_time_source
{
    RTC_SOURCE_TDT = 0,
    RTC_SOURCE_SNTPC,
    RTC_SOURCE_MGW,
    RTC_SOURCE_VGDRM
}RTC_TIME_SOURCE;
/*! @}  */

/*! \ingroup apirtc_sntp_typedefs
 * @{
 */

/*! \brief Specifies optional parameters of SNTP server */
typedef struct _sntp_server_optional_params
{
    SNTPC_VERSION sntp_version;
    USHORT sntp_server_port;
    USHORT sntp_client_port;
    USHORT timeout;
    USHORT retries;
}SNTP_SERVER_OPTIONAL_PARAMS;

/*! \brief Specifies details of generic SNTP server  */
typedef struct _generic_sntp_server_details
{
    BYTE server_address[SNTP_MAX_SERVER_ADDRESS_LEN];
    BOOLEAN use_default_params;
    SNTP_SERVER_OPTIONAL_PARAMS server_params;
}GENERIC_SNTP_SERVER_DETAILS;

/*! \brief Specifies configuration of Unicast SNTP server */
typedef struct _unicast_server_config
{
    SNTP_SERVER_SELECTION_ALGORITHM server_selection_alg;
    UBYTE num_servers;
    GENERIC_SNTP_SERVER_DETAILS details[MAX_NUM_UNICAST_SNTP_SERVERS];
    SNTP_SERVER_POLL_INTERVAL poll_interval;
}UNICAST_SERVER_CONFIG;

/*! \brief Specifies configuration of Multicast SNTP server */
typedef struct _multicast_server_config
{
    GENERIC_SNTP_SERVER_DETAILS server_details;
    SNTP_SERVER_POLL_INTERVAL poll_interval;

    /* If authentication is supported in future, add info here */
}MULTICAST_SERVER_CONFIG;

/*! \brief Specifies configuration of Anycast SNTP server */
typedef MULTICAST_SERVER_CONFIG ANYCAST_SERVER_CONFIG;

/*! \brief Specifies Overall configuration of SNTP server */
typedef struct _sntpc_config
{
    SNTP_SERVER_OP_MODE op_mode;

    union
    {
        UNICAST_SERVER_CONFIG unicast;
        MULTICAST_SERVER_CONFIG multicast;
        ANYCAST_SERVER_CONFIG anycast;
    }config;
}SNTPC_CONFIG;

/*! \brief Callback to be used for registerting a timer using APISetTimerCallback */
typedef void (*API_TIMER_CALLBACK)(ULONG timer_id, TAG user_data);

/*! @}  */
/************************************************************************
* FUNCTION PROTOTYPES
************************************************************************/

/* Real Time Clock */
/*! \ingroup apirtc_timezone_functions
 * @{
 */

/*******************************************************************************
 *  Function Name : APIGetUtcNdsCurrentTime
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current UTC time and date in
 *                          anNDS time structure.
 *
 *  \param[out]             *nds_time           Pointer to where to store the
 *                                              current UTC time and date.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time);

/*******************************************************************************
 *  Function Name : APIGetUtcNdsCurrentTimeInMs
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current UTC date and time in milliseconds.
 *
 *  \param[out]             *date       - Pointer to Modified Julien Date.
 *                          *time_in_ms - Pointer to UTC in milliseconds.
 *
 *  \return                 STATUS      - OK or ERROR or ILLEGAL_PARAMETER
 *
 ********************************************************************************/
STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms);

/*******************************************************************************
 *  Function Name : APIGetLocalNdsCurrentTime
 *******************************************************************************/
 /*!
 *  \brief                 This function gets the current local time and date in
 *                         an NDS time structure.
 *
 *  \param[out]            *nds_time            Pointer to where to store the
 *                                              current UTC time and date.
 *
 *  \return                STATUS               OK or ERROR
 *
 ********************************************************************************/
STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time);

/*******************************************************************************
 *  Function Name : APIGetLocalNdsCurrentTimeInMs
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current local date and time in milliseconds.
 *
 *  \param[out]             *date       - Pointer to Modified Julien Date.
 *                          *time_in_ms - Pointer to UTC in milliseconds.
 *
 *  \return                 STATUS      - OK or ERROR or ILLEGAL_PARAMETER
 *
 ********************************************************************************/
STATUS APIGetLocalNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms);

 /*******************************************************************************
 *  Function Name : APIAddSecondsToNdsTime
 ********************************************************************************/
 /*!
 *  \brief                  This function increments a time and date specified in
 *                          an NDS time structure by a specified number of seconds.
 *
 *  \param[in,out]          *nds_time           On input to the function, point
 *                                              to the time/date to be incremented.
 *                                              On output from the function, points
 *                                              to the incremented time/date.
 *  \param[in]              seconds             The number of seconds by which the
 *                                              time/date is to be incremented.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds);
 /*******************************************************************************
 *  Function Name : APISetLocalTimeOffsetSeconds
 ********************************************************************************/
 /*!
 *  \brief                  This function specifies the local time offset from
 *                          Coordinated Universal Time (UTC) as a number of seconds.
 *
 *  \param[in]              seconds             Local time offset in seconds.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APISetLocalTimeOffsetSeconds(LONG seconds);
  /*******************************************************************************
 *  Function Name : APIGetLocalTimeOffsetSeconds
 ********************************************************************************/
 /*!
 *  \brief                  This API is used to get the local time offset from
 *                          Coordinated Universal Time (UTC) as number of seconds
 *                          based on the current time.
 *
 *  \param[out]             *seconds            Pointer to where to store the local
 *                                              time offset
 *
 *  \return                 STATUS              OK     - Success
 *                                              ERROR  - Failure
 *
 ********************************************************************************/
STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds);
/*! @}  */

/*! \ingroup apirtc_timer_functions
 * @{
 */

 /*******************************************************************************
 *  Function Name : APIGetOSTime
 ********************************************************************************/
 /*!
 *  \brief                  This function reads the number of clock ticks since
 *                          the STB was powered up.
 *
 *  \param[out]             *ticks              Pointer to the number of clock
 *                                              ticks since the STB was powered up.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIGetOSTime          (ULONG *ticks);
 /*******************************************************************************
 *  Function Name : APIRequestSecondTick
 ********************************************************************************/
 /*!
 *  \brief                  This function enables or disables the one second
 *                          interval events sent to the Application by the Core.
 *
 *   \param[in]             enable              Specifies whether or not to generate
 *                                              the one Second interval events.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIRequestSecondTick  (BOOLEAN enable);
 /*******************************************************************************
 *  Function Name : APIRequestMinuteTick
 ********************************************************************************/
 /*!
 *  \brief                  This function enables or disables the one minute
 *                          interval events sent to the Application by the Core.
 *
 *  \param[in]              enable              Specifies whether or not to generate
 *                                              the one minute interval events.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIRequestMinuteTick  (BOOLEAN enable);
 /*******************************************************************************
 *  Function Name : APISetAlarmCall
 ********************************************************************************/
 /*!
 *  \brief                  This function sets up the Core to send an event to the
 *                          Application after a specified number of clock ticks.
 *
 *  \param[in]              ticks               Number of clock ticks after which
 *                                              to generate the event.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APISetAlarmCall       (ULONG ticks);

/* Set and Enable Time Offset Table */
 /*******************************************************************************
 *  Function Name : APISetCountryAndRegion
 ********************************************************************************/
 /*!
 *  \brief                  This function specifies the country and region in which
 *                          the STB is located so that the Core can extract the
 *                          appropriate local time offset information from the
 *                          Time Offset Table (TOT).
 *
 *  \param[in]              country             The country in which the STB is
 *                                              located.
 *  \param[in]              region              The region in the country in which
 *                                              the STB is located.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APISetCountryAndRegion(COUNTRY_CODE country, UBYTE region);
 /****************************************************************************
  *  Function Name       : APISetTimerCallback
  ****************************************************************************/
  /*!
  *  \brief                 This API is used to set a timer in milliseconds.
  *                         A callback must be registered to get the
  *                         notification when timer is elapsed using
  *                         API_TIMER_CALLBACK.
  *                         The user_data will be returned when timer elapses
  *                         User data is not examined.
  *                         A unique timer_id will be synchronously returned
  *                         to the caller which should be used to clear the
  *                         timer using APIClearTimerCallback.
  *
  *                         NOTE: APISetTimer is deprecated and this is
  *                               implemented as an enhancement for more
  *                               flexibility
  *
  *  \param[In]             delay     - Delay set in milli sec
  *                                    [the least resolution is 20ms & also the
  *                                     delay must be in multiple of 20ms]
  *  \param[In]             user_data - User data to be returned in the
  *                                     registered callback by client.
  *  \param[In]             callback  - Callback to be registered by client
  *                                     which will be fired when timer elapses
  *  \param[Out]            timer_id  - Timer id value returned during Set &
  *                                     same will be returned to client in
  *                                     callback when timer elapses
  *
  *  \return                 STATUS
  *                          OK - success,
  *                          API_TIMER_NOT_SET - max timers are used,
  *                          NOT_OK - unknown error,
  *                          ILLEGAL_PARAMETER - Invalid Parameter
  *                                     (If timer id or Callback is a NULL pointer)
  *
  ********************************************************************************/
STATUS APISetTimerCallback(ULONG delay,
                            TAG user_data,
                            API_TIMER_CALLBACK timer_callback,
                            ULONG *timer_id);
 /*******************************************************************************
 *  Function Name : APIClearTimerCallback
 ********************************************************************************/
 /*!
 *  \brief                  This API is used to clear a previously set timer using
 *                          APISetTimerCallback.
 *
 *  \param[in]              timer_id            The ID of the timer to be cleared
 *
 *  \return                 STATUS              OK, NOT_OK, TIMER_NOT_SET
 *
 ********************************************************************************/
STATUS APIClearTimerCallback(ULONG timer_id);
 /*******************************************************************************
 *  Function Name : APIGetTicksSinceLastKeyPress
 ********************************************************************************/
 /*!
 *  \brief                  This API is used for EPG to query for the time elapsed
 *                          since last key press.
 *
 *  \param[out]             *num_ticks          Pointer to store time in ticks since
 *                                              last key press.(STB generates one
 *                                              clock tick every 10 milliseconds)
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIGetTicksSinceLastKeyPress(ULONG *num_ticks);

/*! @}  */

/* undocumented APIs - for future use FRANKSA 27.2.96 */

/* 1970 time conversion routines */

/*! \ingroup apirtc_time_conversion_functions
 * @{
 */

 /*******************************************************************************
 *  Function Name : APIConvertUtcTimeToLocalTime
 ********************************************************************************/
 /*!
 *  \brief                  This function gets the current local time and date in
 *                          an NDS time structure.
 *
 *  \param[in,out]          *nds_time           On input to the function, points
 *                                              to the UTC time and date to be
 *                                              converted.On output from the
 *                                              function, points to the converted
 *                                              local time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time);
 /*******************************************************************************
 *  Function Name : APIConvertLocalTimeToUtcTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts the local time and date
 *                          specified in an NDS time structure to UTC time and
 *                          date in an NDS time structure.
 *
 *  \param[in,out]          *nds_time           On input to the function, points
 *                                              to the local time and date to be
 *                                              converted.On output from the function,
 *                                              points to the converted UTC time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time);
 /*******************************************************************************
 *  Function Name : APIGetLocalTimeOffsetAtUTCTime
 ********************************************************************************/
 /*!
 *  \brief                  This function returns the local time offset at the UTC 
 *                          time provided by the application.
 *
 *  \param[in]              *nds_time           Points to the UTC time and date of 
 *                                              which offset needs to be returned.
 *  \param[out]             *offset_seconds     Points where to store the local offset
 *                                              in seconds.
 *
 *  \return                 STATUS              OK or ERROR or ILLEGAL_PARAMETER
 *
 ********************************************************************************/
STATUS APIGetLocalTimeOffsetAtUTCTime(NDS_TIME *nds_time, LONG *offset_seconds);

 /*******************************************************************************
 *  Function Name : APIConvertNdsTimeToAnsiTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified in
 *                          an NDS time structure to an ANSI C time structure.
 *
 *  \param[in]              *nds_time           Pointer to the time and date
 *                                              to be converted.
 *  \param[out]             *ansi_time          Pointer to the converted
 *                                              ANSI C time structure.
 *
 *  \return                 STATUS              OK
 *
 ********************************************************************************/
STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time);
 /*******************************************************************************
 *  Function Name : APIConvertAnsiTimeToNdsTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified in
 *                          an ANSI C time structure to NDS time structure.
 *
 *  \param[in]              *ansi_time          Pointer to the time and date
 *                                              to be converted.
 *  \param[out]             *nds_time           Pointer to the converted
 *                                              NDS time structure.
 *
 *  \return                 STATUS              OK or ILLEGAL_PARAMETER
 *
 ********************************************************************************/
STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time, NDS_TIME *nds_time);
 /*******************************************************************************
 *  Function Name : APINdsTimeToAnsiTimeType
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified in an
 *                          NDS time structure to ANSI time(number of seconds
 *                          since 00:00:00 GMT January 1, 1970).
 *
 *  \param[in]              *nds_time           Pointer to the time and date to
 *                                              be converted.
 *  \param[out]             *ansi_time_t        Pointer to the converted ANSI time.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t);
 /*******************************************************************************
 *  Function Name : APIAnsiTimeTypeToNdsTime
 ********************************************************************************/
 /*!
 *  \brief                  This function converts a time and date specified as
 *                          ANSI time (number of seconds since 00:00:00 GMT
 *                          January 1, 1970) to an NDS time structure.
 *
 *  \param[in]              *ansi_time_t        Pointer to the time and date
 *                                              to be converted.
 *  \param[out]             *nds_time           Pointer to the converted time
 *                                              and date.
 *
 *  \return                 STATUS              OK or ERROR
 *
 ********************************************************************************/
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time);

 /*******************************************************************************
  *  Function Name : APIGetTimeInMS
  ********************************************************************************/
  /*!
  *  \brief               This function returns the time in ms.
  *                         Since this interface will not give the accurate time (in terms of ms) on HDI platform,
  *                         because the timer itself is running on 10 ms resolution, this new interface is
  *                         restricted in such a way that , It should be used only for PROFILING purpose.
  *                         It should not be used by any other component / purpose
  *
  *  \param[out]     ms -returns time in terms of ms
  *
  *  \return                 STATUS             OK / NOT_OK / FEATURE_NOT_SUPPORTED
  *
  ********************************************************************************/

 STATUS APIGetTimeInMS (ULONG *ms);

 /*! @}  */

/*! \ingroup apirtc_sntp_functions
 * @{
 */

/*******************************************************************************
 *  Function Name : APISetSntpConfig
 ********************************************************************************/
 /*!
 *  \brief                  This function will set the SNTP Server details
 *
 *  \param[in]              *server_details    Pointer to the server details
 *                                             to be set
 *
 *  \return                 STATUS             OK or NOT_OK
 *
 ********************************************************************************/
STATUS APISetSntpConfig(SNTPC_CONFIG *server_details);

/*! @}  */

/*******************************************************************************
 *  Function Name : APISetNewRTCTime
 ********************************************************************************/
 /*!
 *  \brief               This function sets the current UTC time and date
 *
 *  \param[in]           mjd             Modified Julien Date
 *                                mutc          Modified UTC
 *                                source        Time source
 *
 *  \return                 STATUS             OK / NOT_OK
 *
 ********************************************************************************/

STATUS APISetNewRTCTime ( USHORT new_mjd, ULONG new_mutc, RTC_TIME_SOURCE source );

#endif /* #ifndef _APIRTC_H */


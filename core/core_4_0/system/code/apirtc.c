/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              : Adam Franks
*  Originated          :
*
*  Description         : Miscellaneous Timers section API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:56:54  $
*
******************************************************************************/
/* ANSI includes */
#include <time.h>
#include <string.h>

/* Gerneral includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apievent.h"
#include "apiusrio.h"

/* Intramodule includes */
#include "xt_t048.h"
#include "coretask.h"
#include "keyhandling.h"

/* Intermodule includes */
#include "rtc.h"
#include "sntpc.h"

#define ONE_SECOND_IN_MILLI_SECONDS   (1000)
#define ONE_SECOND_IN_MICRO_SECONDS   (1000000)

/* The following prototypes now declared here rather than in apirtc.h */
STATUS APIGetRTCTimeDate     (struct tm *td); /* tm is ANSI standard time */
STATUS APISetLocalTimeOffset (BYTE hours, BYTE mins);
STATUS APICorrectToLocalTime (struct tm *dt);

#ifdef SNTPC_USED
SNTPC_CONFIG g_sntpc_config;
BOOLEAN api_sntpc_configured = FALSE;
#endif /* SNTPC_USED */

/*******************************************************************************
 *
 *  Function Name : APIRequestSecondTick
 *  Description   :
 *
 *  Parameters    : BOOLEAN enable
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIRequestSecondTick(BOOLEAN enable)
{
  RTCSetAppSecondTickEvent(enable);
  return (OK);
}

/*******************************************************************************
 *
 *  Function Name : APIRequestMinuteTick
 *  Description   :
 *
 *  Parameters    : BOOLEAN enable
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIRequestMinuteTick(BOOLEAN enable)
{
  RTCSetAppMinuteTickEvent(enable);
  return (OK);
}

/*******************************************************************************
 *
 *  Function Name : APISetAlarmCall
 *  Description   :
 *
 *  Parameters    : ULONG ticks
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APISetAlarmCall(ULONG ticks)
{
  RTCSetAppAlarmCall(ticks);
  return (OK);
}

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
 *                          TIMER_NOT_SET - max timers are used,
 *                          NOT_OK - unknown error,
 *                          ILLEGAL_PARAMETER - Invalid Parameter
 *                                     (If timer id or Callback is a NULL pointer)
 *
 ********************************************************************************/
STATUS APISetTimerCallback(ULONG delay,
                           TAG user_data,
                           API_TIMER_CALLBACK timer_callback,
                           ULONG *timer_id)
{
    return (SetTimerCallbackWithUserData(delay,
                                         user_data,
                                         timer_callback,
                                         timer_id));
}

/****************************************************************************
 *  Function Name       : APIClearTimerCallback
 ****************************************************************************/
 /*!
 *  \brief                 This API is used to cancel a timer that was already
 *                         set using APISetTimerCallback.
 *
 *  \param[In]             timer_id  - timer id to eb cancelled
 *
 *  \return                 STATUS
 *                          OK - success,
 *                          TIMER_NOT_SET - timer is not set,
 *                          NOT_OK - unknown error,
 *
 ********************************************************************************/
STATUS APIClearTimerCallback(ULONG timer_id)
{
    return (CancelAlarmWithUserData(timer_id));
}

/*******************************************************************************
 *
 *  Function Name : APIGetOSTime
 *  Description   : gets number of ticks since power-up
 *
 *  Parameters    : time - number of ticks
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIGetOSTime(ULONG *ticks)
{
  RTCGetOSTicks(ticks);

  return (OK);
}

/*******************************************************************************
 *
 *  Function Name : APIGetUtcNdsCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetUtcNdsCurrentTime(nds_time));
}

/*******************************************************************************
 *
 *  Function Name : APIGetUtcNdsCurrentTimeInMs
 *  Description   : Gets UTC current time in milliseconds with a 
 *                  RESOLUTION of 20ms
 *  Parameters    : date        - Modified Julien Date
 *                  time_in_ms  - UTC in milliseconds
 *  Changes       :
 *  Returns       : OK or ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    STATUS status = ILLEGAL_PARAMETER;

    if( (NULL != date) && (NULL != time_in_ms) )
    {
        status = GetUtcNdsCurrentTimeInMs(date, time_in_ms);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetLocalNdsCurrentTime
 *  Description   : Gets local current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    return (GetLocalNdsCurrentTime(nds_time));
}

/*******************************************************************************
 *
 *  Function Name : APIGetLocalNdsCurrentTimeInMs
 *  Description   : Gets local current time in milliseconds with a 
 *                  RESOLUTION of 20ms
 *  Parameters    : date        - Modified Julien Date
 *                  time_in_ms  - Local time in milliseconds
 *  Changes       :
 *  Returns       : OK or ERROR  or ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetLocalNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    STATUS status = ILLEGAL_PARAMETER;

    if( (NULL != date) && (NULL != time_in_ms) )
    {
        status = GetLocalNdsCurrentTimeInMs(date, time_in_ms);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIConvertUtcTimeToLocalTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/


STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    return (ConvertUtcTimeToLocalTime(nds_time));
}

 /*******************************************************************************
 *
 *  Function Name : APIConvertLocalTimeToUtcTime
  *  Description   : Convert local time to utc time
  *  Parameters    : IN/OUT - nds_time
  *                         NDS_TIME structure has two members(mjd and mutc)
  *                         mjd - Modified Julien Date
  *                         mutc - Modified UTC - based on the MJD principal for seconds
  *                         ie. a single ULONG is used to represent any hours, mins
  *                         and seconds in a day.
  *                         After conversion the converted time is written to same
  *                         parameter.
  *  Changes       :
  *  Returns       : OK or ERROR or LOCAL_TIME_NON_EXISTENT
 *
 ******************************************************************************/


STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
     STATUS status = LOCAL_TIME_NON_EXISTENT;
     NDS_TIME check_nds_time;

     /*ULive00887745*/
     if(nds_time != NULL)
     {
         memcpy(&check_nds_time, nds_time, sizeof(NDS_TIME));
         if(CheckTimeValidity(&check_nds_time) == TRUE)
         {
             status = ConvertLocalTimeToUtcTime(nds_time);
         }
     }
     return status;
}

/* ULive01478476: Wrong display of event start time for TBR "Once" Booking when Future DST is Available*/
/*******************************************************************************
*
*  Function Name   : APIGetLocalTimeOffsetAtUTCTime
*  Description     : This function returns the local time offset in seconds for 
*                    the given UTC time
*  Parameters      : [IN] nds_time -  UTC time
*                    [OUT] seconds - Time offset
*
*  Returns         : STATUS - OK / ERROR/ ILLEGAL_PARAMETER
*
******************************************************************************/


STATUS APIGetLocalTimeOffsetAtUTCTime(NDS_TIME *nds_time, LONG *offset_seconds)
{
    STATUS status = ILLEGAL_PARAMETER;

    if((nds_time != NULL) && (offset_seconds != NULL))
    {
        status = GetOffset(nds_time, offset_seconds);
    }
    return (status);
}

 /*******************************************************************************
 *
 *  Function Name : APIConvertNdsTimeToAnsiTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                  ansi_time
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    return(ConvertNdsTimeToAnsiTime(nds_time,ansi_time));
}

 /*******************************************************************************
 *
 *  Function Name : APIConvertAnsiTimeToNdsTime
 *  Description   : Converts the ansi time format to NDS_TIME.
 *  Parameters    : ansi_time - pointer to ansi time structure.
 *                  mjd - Modified Julien Date (NDS_TIME).
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day(NDS_TIME).
 *
 *  Changes       :
 *  Returns       : OK or ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time,NDS_TIME *nds_time)
{
    STATUS ret=ILLEGAL_PARAMETER;

    if((ansi_time != NULL) && (nds_time != NULL))
    {
        ret = ConvertAnsiTimeToNdsTime(ansi_time,nds_time);
    }
    return ret;

}

 /*******************************************************************************
 *
 *  Function Name : APIAddSecondsToNdsTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                  seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/


STATUS APIAddSecondsToNdsTime(NDS_TIME *nds_time, LONG seconds)
{
    return (AddSecondsToNdsTime(nds_time, seconds));
}

/*******************************************************************************
 *
 *  Function Name : AddSecondsToNdsTime
 *  Description   : Adds seconds to the time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *					seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/


STATUS APISetLocalTimeOffsetSeconds(LONG seconds)
{
    SetLocalTimeOffsetSeconds(seconds);
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : AddSecondsToNdsTime
 *  Description   : Adds seconds to the time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *					seconds
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

/*
STATUS APISetCountryAndRegion( COUNTRY_CODE country, UBYTE region)
{
	SetCountryAndRegion( country, region);
    return(OK);
}
*/

/*******************************************************************************
 *
 *  Function Name :	APIGetRTCTimeDate
 *  Description   :	Returns UTC time/date
 *
 *  Parameters    : tm *td - ansi c time structure
 *  Changes       :
 *  Returns       :	OK
 *
 ******************************************************************************/

STATUS APIGetRTCTimeDate (struct tm *tm)
{
    STATUS status = ERROR;
    NDS_TIME nds_time;

    if(GetUtcNdsCurrentTime(&nds_time) == OK)
    {
        status = ConvertNdsTimeToAnsiTime(&nds_time, tm);
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name :	APICorrectToLocalTime
 *  Description   :	Corrects UTC time to local time
 *
 *  Parameters    : tm *td - ansi c time structure
 *  Changes       :
 *  Returns       :	OK
 *
 ******************************************************************************/

STATUS APICorrectToLocalTime (struct tm *td)
{
    STATUS status = ERROR;
    NDS_TIME temp;
    UBYTE L;

    temp.mutc = (ULONG)(td->tm_hour) * 3600;
    temp.mutc += (ULONG)(td->tm_min) * 60;
    temp.mutc += (ULONG)(td->tm_sec);

    if( td->tm_mon == 0 || td->tm_mon == 1 )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }

    temp.mjd = (USHORT) (14956 + td->tm_mday);
    temp.mjd +=(USHORT) ( ((td->tm_year - L) * 36525 ) / 100 );
    temp.mjd +=(USHORT) ( ((td->tm_mon + 2 + (L * 12)) * 306001 ) / 10000 ) ;

    if(ConvertUtcTimeToLocalTime(&temp)==OK)
    {
        status = ConvertNdsTimeToAnsiTime(&temp, td);
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name :	APISetLocalTimeOffset
 *  Description   :
 *
 *  Parameters    :	hours
					mins
 *  Changes       :
 *  Returns       :	OK
 *
 ******************************************************************************/

STATUS APISetLocalTimeOffset(BYTE hours, BYTE mins)
{
    STATUS status;
    LONG seconds;

    seconds = (LONG)(hours) * 3600;
    seconds += (LONG)(mins) * 60;
    status = APISetLocalTimeOffsetSeconds(seconds);
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APINdsTimeToAnsiTimeType
 *  Description   : This function will convert an NDS_TIME to an ANSI time
 *                : (seconds since 1/1/1970)
 *
 *  Parameters    : const NDS_TIME *nds_time
 *                : ULONG *ansi_time_t
 *
 *  Changes       : ansi_time_t
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
        return(OK);
    }
    return(ERROR);
}

/*******************************************************************************
 *
 *  Function Name : APIAnsiTimeTypeToNdsTime
 *  Description   : This function will convert an ANSI time
 *                : (seconds since 1/1/1970) to an NDS time (mjd and utc)
 *
 *  Parameters    : const ULONG *ansi_time_t
 *                : NDS_TIME *nds_time
 *
 *  Changes       : nds_time
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        ConvertTimeStampToNdsTime(*ansi_time_t, nds_time);
        return(OK);
    }
    return(ERROR);
}

/*******************************************************************************
 *
 *  Function Name : APISetSntpConfig
 *  Description   : This function will set the SNTP Server details
 *
 *  Parameters    : SNTPC_CONFIG *server_details
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetSntpConfig(SNTPC_CONFIG *server_details)
{
#ifdef SNTPC_USED
    STATUS status = NOT_OK;

    if(server_details != NULL)
    {
        g_sntpc_config = *server_details;

        api_sntpc_configured = TRUE;

		/*ULive01260964-Time updation is not happening when open network cable is connected.*/ 
		/*SNTP is scheduled by default. When SetNewRTCTime() is called with source
		parameter as TDT , SNTP is stopped and priority is given to time acquired via TDT table*/
		CheckAndStartTimeClient();

        status = OK;
    }

    return status;
#else
    return ILLEGAL_FEATURE;
#endif

}

/*******************************************************************************
 *
 *  Function Name : APIGetTicksSinceLastKeyPress
 *  Description   : gets time in ticks since last key press.
 *                :
 *  Parameters    : ULONG *ticks
 *                :
 *  Changes       :
 *  Returns       : STATUS OK/ERROR
 *
 ******************************************************************************/
STATUS APIGetTicksSinceLastKeyPress(ULONG *num_ticks)
{
    STATUS status = ERROR;

    if (num_ticks != NULL)
    {
        GetTicksSinceLastKeyPress(num_ticks);
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetLocalTimeOffsetSeconds
 *  Description   	: This function returns the local time offset based on the current time
 *
 *  Parameters    	: seconds - local time offset (output parameter)
 *
 *  Returns       	: STATUS
 *
 ******************************************************************************/
STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds)
{
    NDS_TIME current_time;
    STATUS status = ERROR;

    if(seconds != NULL)
    {
        status = GetUtcNdsCurrentTime(&current_time);
        if(status == OK)
        {
            status = GetOffset(&current_time, seconds);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetTimeInMS
 *  Description     : This function returns the time in ms.
 *                         Since this interface will not give the accurate time (in terms of ms) on HDI platform, 
 *                         because the timer itself is running on 10 ms resolution, this new interface is
 *                         restricted in such a way that , It should be used only for PROFILING purpose. 
 *                         It should not be used by any other component / purpose
 *
 *  Parameters      : ms [output] -returns time in terms of ms
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/

STATUS APIGetTimeInMS (ULONG *ms)
{
    STATUS status = OK;
    
#ifdef ENABLE_PROFILING
    #ifdef CDI
        int cdi_status = -1;
        ULONG time_in_seconds=0;
        ULONG time_in_nanoseconds=0;

        cdi_status = OS_GetClockTime(&time_in_seconds, &time_in_nanoseconds);         
        
        if(cdi_status==0)
        {
            *ms = ((time_in_seconds * ONE_SECOND_IN_MILLI_SECONDS) + (time_in_nanoseconds / ONE_SECOND_IN_MICRO_SECONDS));
        }
        else
        {
            *ms = 0;
            status = NOT_OK;
        }
    
    #else
        /* In HDI getting time in terms of ms is not possible, so returning approximate time in ms
                  by multiplying 10 * no of ticks */
        *ms = (10 * OSTimeGet());
    #endif    
    
#else

    /* Since this interface will not give the accurate time (in terms of ms) on HDI platform, 
           because the timer itself is running on 10 ms resolution, this new interface is
           restricted in such a way that , It should be used only for PROFILING purpose. 
           It should not be used by any other component / purpose */

    status = ILLEGAL_FEATURE;

#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISetNewRTCTime
 *  Description   : Interface to set RTC time.
 *  Parameters    :  new_mjd - Modified Julien Date
 *                             new_mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *                             source - RTC source
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS APISetNewRTCTime( USHORT new_mjd, ULONG new_mutc, RTC_TIME_SOURCE source )
{
        if (source <= RTC_SOURCE_MGW)
        {
            SetNewRTCTime(new_mjd, new_mutc, source);
            return(OK);
        }
        else
        {
            return(ERROR);
        }
}



/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "systemconfig.h"
#include "atm_debug.h"
#include "systemalarm.h"

/* project include files */
#include "atmlib_mpl_cat.h"
#include "campman_common.h"
#include "campman_manager.h"
#include "campman_daily_cap_monitor.h"
#include "atmlib_mpl_disk_man.h"
#include "atmlib_mpl_profile_storage.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFAULT_DAILY_CAP_RESET_HOUR	0U

#define LAST_DAILY_CAP_TIMEOUT_TIME		"last_daily_cap_timeout_time"
/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool is_daily_cap_initialized=false;
static bool is_daily_caps_reset_required=false;
static SYSTEMALARM_ALARM_HANDLE daily_cap_alarm_handle;
static SYSTEMTIME_TIMEDATE	last_alarm_reset_system_time = SYSTEMTIME_TIMEDATE_INVALID;
static uint32_t DailyCapResetHour;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void DailyCapAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle);
static SYSTEM_STATUS SetDailyCapResetAlarm(const SYSTEMTIME_TIMEDATE	*system_time);
static void ReadDailyCapConfigFileValues(void);
static SYSTEM_STATUS convertTimeToDailyCapResetHour(SYSTEMTIME_TIMEDATE	*system_time);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/* called from campman_manager context */
SYSTEM_STATUS CAMPMAN_DAILY_CAP_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_Init)

	SYSTEMTIME_TIMEDATE				system_time = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMTIME_TIMEDATE				system_time_last_reset_saved_in_flash = SYSTEMTIME_TIMEDATE_INVALID;
	SYSTEM_STATUS			status = CAMPMAN_STATUS_OK;


	ATM_LOG_LOW_REPORT_0("Start.");

	ATM_XERR_CHECK_RAISE((is_daily_cap_initialized==false), status, CAMPMAN_STATUS_ERROR);

	is_daily_caps_reset_required=false;
    last_alarm_reset_system_time = SYSTEMTIME_TIMEDATE_INVALID;

	status=SYSTEMALARM_Init();
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	/* read hour of daily cap reset from cfg file*/
	ReadDailyCapConfigFileValues();

    /* set recurrent alarm to reset daily cap */
	/*tbd - what to do if systemtime is not available?*/
	status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

    /* convert systemtime to daily cap reset hour for the same day */
    status = convertTimeToDailyCapResetHour(&system_time);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    last_alarm_reset_system_time = system_time;

    /* get last reset time saved in flash */
    status = ATMLIB_MPL_PS_GetUint32 (LAST_DAILY_CAP_TIMEOUT_TIME,&system_time_last_reset_saved_in_flash);

    ATM_XERR_CHECK_RAISE((SYSTEM_STATUS_IS_OK(status) || (status == ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND)), status, CAMPMAN_STATUS_ERROR);

    /* if last reset time is saved in flash and is not eqaul to current date reset hour then reset daily cap is needed */
    if ((status != ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND)
        && (system_time_last_reset_saved_in_flash != SYSTEMTIME_TIMEDATE_INVALID)
        && (system_time_last_reset_saved_in_flash != system_time))
    {
        ATM_LOG_LOW_REPORT_0("Reseting DailyCap.");
        status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_RESET_DAILY_CAP);
	    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    }
    else
    {
        /* set alarm for reset time */
        status=SetDailyCapResetAlarm(&system_time);
	    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
    }

	is_daily_cap_initialized=true;

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	ATM_LOG_LOW_REPORT_1("End. status=0x%x",status);

	return status;

}

/* called from campman_manager context */
SYSTEM_STATUS CAMPMAN_DAILY_CAP_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_Term)

	SYSTEM_STATUS					  status;

	ATM_LOG_LOW_REPORT_0("Start.");

	ATM_XERR_CHECK_RAISE((is_daily_cap_initialized==true), status, CAMPMAN_STATUS_ERROR);

	/* cancel the daily cap reset alarm */
	(void)SYSTEMALARM_Cancel(daily_cap_alarm_handle);

	status=SYSTEMALARM_Term();
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	is_daily_cap_initialized=false;

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	ATM_LOG_LOW_REPORT_1("End. status=0x%x",status);

	return status;

}

/* called from campman_manager context */
SYSTEM_STATUS CAMPMAN_DAILY_CAP_ResetAlarm(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_Term)

	SYSTEM_STATUS					  status=CAMPMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start.");

	ATM_XERR_GO(is_daily_cap_initialized==true);

	/* reset alarm */
	status=SetDailyCapResetAlarm(&last_alarm_reset_system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	ATM_EXIT_POINT

	return status;

}

SYSTEM_STATUS CAMPMAN_DAILY_CAP_DiskStateChange(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_DiskStateChange)
	SYSTEM_STATUS					status = CAMPMAN_STATUS_ERROR;
    SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;

	ATM_LOG_LOW_REPORT_1("Start. disk_state %d", disk_state);
	if (is_daily_cap_initialized != true)
	{
		ATM_LOG_WARNING_0("Disk State Changed before init");
	}
	else
	{
		if ((disk_state == E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE) && (is_daily_caps_reset_required))
		{

            status = SYSTEMTIME_GetTime(&system_time);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

			last_alarm_reset_system_time = system_time;
            status = convertTimeToDailyCapResetHour(&last_alarm_reset_system_time);
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

			status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_RESET_DAILY_CAP);
			ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

			is_daily_caps_reset_required = false;
		}
		status = CAMPMAN_STATUS_OK;
	}

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return status;
}

SYSTEM_STATUS CAMPMAN_DAILY_CAP_HandleDailyCapTimeout(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_HandleDailyCapTimeout)
	SYSTEM_STATUS					status = CAMPMAN_STATUS_ERROR;
	bool is_disk_active=false;

	ATM_LOG_LOW_REPORT_0("Start. ");


	/* get disk state */
	status = ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(&is_disk_active);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_1("is_disk_active=%d",is_disk_active);

	/* if disk is active reset daily caps */
	if (is_disk_active)
	{
		status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_RESET_DAILY_CAP);
		ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
		is_daily_caps_reset_required = false;
	}
	else
	{
		is_daily_caps_reset_required=true;
	}


	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return status;
}

void CAMPMAN_DAILY_CAP_GetDailyCapResetHour(uint32_t *daily_cap_reset_hour)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DAILY_CAP_GetDailyCapResetHour)

    ATM_LOG_LOW_REPORT_0("Start. ");

    *daily_cap_reset_hour = DailyCapResetHour;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/



static void DailyCapAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DailyCapAlarmCallback)

	SYSTEM_STATUS					  status;

	ATM_LOG_LOW_REPORT_1("Start. user_data_handle=%lu",user_data_handle);

	last_alarm_reset_system_time = user_data_handle;

	status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_DAILY_CAP_TIMEOUT);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

	return;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS convertTimeToDailyCapResetHour(SYSTEMTIME_TIMEDATE	*system_time)
{
	ATM_DEBUG_DEFINE_FUNC(convertTimeToDailyCapResetHour)


	SYSTEMTIME_CLOCK_CALENDAR		clockcalendar;
	SYSTEM_STATUS			status= CAMPMAN_STATUS_OK;
    int32_t alarm_seconds = 0U;
	SYSTEMTIME_TIMEDATE new_alarm_time = *system_time;

	ATM_LOG_LOW_REPORT_0("Start.");


	/* set hour according to config file value DailyCapResetHour */
	status = SYSTEMTIME_ConvertTimeDateToClockCalendar(new_alarm_time, &clockcalendar);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

    /* if the hour is less then the reset hour then the actual reset hour for this time is in the previous day */
    if ( clockcalendar.hour < DailyCapResetHour ){
            /* move the time to 2 hours before midnight so we would definetly be in the previous day */
            alarm_seconds = (clockcalendar.hour+2U)*SYSTEMTIME_SECS_IN_HOUR;
        	status=SYSTEMTIME_AddSeconds(&new_alarm_time, (-alarm_seconds));
	        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
            status = SYSTEMTIME_ConvertTimeDateToClockCalendar(new_alarm_time, &clockcalendar);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
    }

	clockcalendar.hour=(uint8_t)DailyCapResetHour;
	clockcalendar.minute=0u;
	clockcalendar.second=0u;
	status=SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar,&new_alarm_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);


	ATM_LOG_LOW_REPORT_2(" time = %d converted to reset hour = %d",*system_time,new_alarm_time);
    *system_time = new_alarm_time;

	ATM_EXIT_POINT

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	return status;

}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS SetDailyCapResetAlarm(const SYSTEMTIME_TIMEDATE	*system_time)
{
	ATM_DEBUG_DEFINE_FUNC(SetDailyCapResetAlarm)

	SYSTEMALARM_ALARM_INFO    alarm_info;
	SYSTEM_STATUS			status=CAMPMAN_STATUS_OK;
	SYSTEMTIME_TIMEDATE new_alarm_time = *system_time;

	ATM_LOG_LOW_REPORT_0("Start.");

    /* save last reset time in flash */
    status = ATMLIB_MPL_PS_StoreUint32(LAST_DAILY_CAP_TIMEOUT_TIME, last_alarm_reset_system_time);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);


	/* calculate tomorrow's time and set absolute alarm */

	/* add 24h to get next day */
	status=SYSTEMTIME_AddSeconds(&new_alarm_time, (24u*SYSTEMTIME_SECS_IN_HOUR));
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	/* set hour according to config file value DailyCapResetHour */
	status = convertTimeToDailyCapResetHour(&new_alarm_time);
    ATM_XERR_GO(status == CAMPMAN_STATUS_OK);

	/* take care of daylight transitions when the timer expires at 23:00 and
	shouldn't be set to 24:00 of the same day */
	if (*system_time==new_alarm_time)
	{
		ATM_LOG_LOW_REPORT_1("Daylight change! old_alarm_time=%d",new_alarm_time);
		status=SYSTEMTIME_AddSeconds(&new_alarm_time, (24u*SYSTEMTIME_SECS_IN_HOUR));
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
	}

	ATM_LOG_LOW_REPORT_1("Setting alarm to new_alarm_time=%d",new_alarm_time);

	alarm_info.alarm_data.abs_info.callback = DailyCapAlarmCallback;
	alarm_info.alarm_data.abs_info.timeout = new_alarm_time;
	alarm_info.alarm_data.abs_info.user_data = new_alarm_time;
	alarm_info.is_absolute = true;
	status = SYSTEMALARM_Set(&alarm_info, &daily_cap_alarm_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	ATM_EXIT_POINT

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	return status;

}
/*---------------------------------------------------------------------------*/
static void ReadDailyCapConfigFileValues(void)
{
	ATM_DEBUG_DEFINE_FUNC(ReadDailyCapConfigFileValues)
	SYSTEM_STATUS		  status = ATM_STATUS_OK;
	SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start open file");

	/* read values from config */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          CAMPMAN_CONFIG_FILE_SECTION_NAME,
										  "DAILY_CAP_RESET_HOUR",
										  &DailyCapResetHour);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read DAILY_CAP_RESET_HOUR from config, using default ");
		DailyCapResetHour = DEFAULT_DAILY_CAP_RESET_HOUR;
	}

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
        (void)SYSTEMCONFIG_CloseFile(file_handle);
	}
	return;
}




#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <semaphore.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "apitype.h"

#include "ucos.h"

#include "apirtc.h"
#include "rtc.h"
#include "api_cmm.h"

//#include "apihdtv.h"
//#include "apidlddg.h"

typedef int GCA_STATUS;
#define END_OF_DAY              (86400)

STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    return OK;
}

 /*******************************************************************************
 * ConvertTimeStampToNdsTime
 *
 * This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        time_stamp     a 32-bit TIME_STAMP
 *                p_ndsTime      points to an NDS_TIME structure in which
 *                               the converted time is returned
 * Returns:       none
 * Side effects:  none
 ******************************************************************************/
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        ConvertTimeStampToNdsTime(*ansi_time_t, nds_time);
        return(OK);
    }
    return(ERROR);
}

STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    strcpy(dest, src);
    return OK;
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    strncpy(dest, src, count);
    return OK;
}

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    nds_time->mjd = 40587;
    nds_time->mutc = 0;
    return OK;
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
    GetUtcNdsCurrentTime(nds_time);

    return OK;
}

 /*******************************************************************************
 * ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit TIME_STAMP
 * Side effects:  none
 ******************************************************************************/
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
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

STATUS AddSecondsToNdsTime(NDS_TIME * nds_time, LONG seconds)
{
    nds_time->mjd += (USHORT) ((seconds / END_OF_DAY) - 1);
    nds_time->mutc =
        (ULONG) ((LONG) nds_time->mutc + (END_OF_DAY + (seconds % END_OF_DAY)));
    nds_time->mjd += (USHORT) (nds_time->mutc / END_OF_DAY);
    nds_time->mutc %= END_OF_DAY;
    return (OK);
}

STATUS APISetTimerCallback(ULONG delay,
                           TAG user_data,
                           API_TIMER_CALLBACK timer_callback,
                           ULONG *timer_id)
{
    return (OK);
}

STATUS APIClearTimerCallback(ULONG timer_id)
{
    return (OK);
}

STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
{
    struct timespec tsp;
    NDS_TIME temp_nds_time;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&temp_nds_time, tsp.tv_sec);

    *date = temp_nds_time.mjd;
    *time_in_ms = (temp_nds_time.mutc * 1000) + (tsp.tv_nsec/1000000);

    return (OK);
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;
    NDS_TIME check_nds_time;

    /* ULive00887745*/
    if(nds_time != NULL)
        status = OK;
    return status;
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}


#if 0
STATUS APIDisableAllEitServices(TABLE_TYPE table)
{
    return OK;
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return OK;
}

STATUS APIRegisterSupplementarySection(UBYTE *section)
{
    return ERROR;
}
#endif

STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time,NDS_TIME *nds_time)
{
    return OK;
}

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
#if 0
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler *gs_handler)
{
    return GS_STATUS_OK;
}


STATUS APISetAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    STATUS status = OK;

    return status;
}

STATUS APISetSubtitleUserPref( SUBTITLE_USER_PREF sub_user_pref,
                                  XCONNECTION xconnection
                                )
{
    STATUS status = OK;

    return status;
}

GCA_STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value)
{
	return OK;
}

GCA_STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value)
{
	return OK;
}

GCA_STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
    return OK;
}

STATUS APISetSubtitlePreferenceLanguageEx( LANG_PREF preference,
                                                  ISO639 * lang,
                                                  XCONNECTION xconnection,
                                                  SUBTITLE_INFO * subtitle_info
                                                )

{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    STATUS status = OK;

    return status;
}

STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    STATUS status = OK;

    return status;
}

STATUS APISetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE mode)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE *mode)
{
    STATUS status = OK;

    return status;
}

STATUS APISetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
              DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
            DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio,
            DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    STATUS status = OK;

    return status;
}


STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    STATUS status = OK;

    return status;
}

STATUS APIEnquireSTBIdentityEx (STB_IDENTITY_EX *identity_ex)
{
    STATUS status = OK;

    return status;
}

GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    GCA_STATUS status = OK;

    return status;
}

STATUS APIGetDownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic)
{
    STATUS status = OK;

    return status;
}

#endif /* 0 */


#ifdef MEMORY_LEAK_ANALYSIS
STATUS CMIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no)
{
    return OK;
}
#else
STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
    return OK;
}
#endif

#ifdef CMI_SAFE_MEM_CHECK
    STATUS CMIMemoryRelease_Debug(MEMORY_TAG *tag_in, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryLock_Debug(MEMORY_TAG tag, void **ptr, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock_Debug(MEMORY_TAG tag, char* file_name, ULONG line_no)
    {
        return OK;
    }

#else

    STATUS CMIMemoryRelease(MEMORY_TAG *tag)
    {
        return OK;
    }

    STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock(MEMORY_TAG tag)
    {
        return OK;
    }

#endif


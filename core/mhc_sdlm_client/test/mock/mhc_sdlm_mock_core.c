/*
 * =====================================================================================
 *
 *       Filename:  mhc_sdlm_mock_core.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  10/10/2016 03:41:19 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

#include "type.h"
#include "device.h"

/* API headers */
#include "apitype.h"
#include "apirtc.h"
#include "hditype.h"
#include "mhc_sdlm_test_util.h"
#include "mhc_sdlm_test_internal.h"

typedef ULONG TIME_STAMP;


#define CORE_LOG_BUFFER_LENGTH              (456)
#define CORE_LOG_HEADER_LENGTH              (200)
#define CORE_XDBG_MAX_LEVELS                (16)
#define CORE_XDBG_MAX_LOG_COUNT             (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT      (10000)
#define PROFILE_NAME        "Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"

static ISO639   ISO639Language = {{'e','n','g'}};
static OPERATING_MODES stb_operating_mode = NORMAL_MODE;

static STATUS f_APIGetUtcNdsCurrentTime_status = OK;
static STATUS f_APINdsTimeToAnsiTimeType_status = OK;


static STATUS PrintDebug(UBYTE comp_id, char *file_name, char *func_name,
                         LONG line, ULONG flags, const char *format, ...)
{
    STATUS status = OK;
    BOOLEAN IEX_flag = TRUE;

    if (IEX_flag == TRUE)
    {
        char core_log_buffer[CORE_LOG_BUFFER_LENGTH] = { 0 };
        USHORT header_length = 0;
        UBYTE index_loc;
        UBYTE err;
        BOOLEAN comp_found = FALSE;
        char *comp_name = NULL;

/*
        for(index_loc = 0; index_loc < xdbg_total_comps; index_loc++)
        {
            if(register_comp[index_loc].comp_id == comp_id)
            {
                comp_name = (char *)register_comp[index_loc].comp_name;
                comp_found = TRUE;
            }
        }
        if(comp_found)
        {
            if(!(flags & CORE_RAW_MSG_FLAG) && (comp_id != INVALID_COMP_ID))
*/
        {
            ULONG severity = (flags & 0x0000FFFF);
            static USHORT msg_no;

            header_length =
                snprintf(core_log_buffer, CORE_LOG_BUFFER_LENGTH,
                         "%04u NDS:^%ld !%s -%s <M: %s F: %s L: %ld T: %d>",
                         msg_no, 0, "DBG", comp_name, file_name, func_name,
                         line, OSGetTaskID());
            msg_no += 1;
            if (msg_no == CORE_XDBG_MAX_LOG_COUNT)
            {
                msg_no = 0;
            }

            /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
            if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
            {
                header_length = CORE_LOG_HEADER_LENGTH - 1;
            }
            core_log_buffer[header_length] = ' ';
            header_length += 1;
        }

        (void) snprintf(core_log_buffer + header_length,
                        (CORE_LOG_BUFFER_LENGTH - header_length), "%s", format);

        printf("%s\n", core_log_buffer);
    }
    return status;
}

void CoreDebugLog(ULONG severity, const char *szFilename, long nLine,
                  const char *fun_name, const char *msg, ...)
{
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = { 0 };
    char *filename = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
    va_list argptr;

    filename = (char *) szFilename;
    for (length = strlen(szFilename); length >= 0; length--)
    {
        if (szFilename[length] == '\\' || szFilename[length] == '/')
        {
            slash_found = TRUE;
            break;
        }
    }

    if (TRUE == slash_found)
    {
        filename = (char *) (szFilename + length + 1);
    }

    va_start(argptr, msg);

    (void) vsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    (void) PrintDebug(1, filename, (char *) fun_name, nLine,
                      severity, log_buffer);
}

void *APIMalloc(size_t size)
{
    return malloc(size);
}

void APIFree(void *p)
{
    free(p);
}

typedef struct tm tm;

static const USHORT rtc_mthday[] =
    { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

#define FIRSTJAN1900 (15020)    /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static void MjdToYMDWDYD(USHORT mjd, USHORT * year, UBYTE * month, UBYTE * day,
                         UBYTE * weekday, USHORT * yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd = mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;         /* adjust to make things easier */

    temp = (USHORT) (tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT) (temp * FOURYEARS);

    if ((*year = tmpmjd / 365) > 3)
    {
        *year = 3;
    }

    tmpmjd = (USHORT) (tmpmjd - (*year * 365));

    *year += (USHORT) (temp * 4);

    for (temp = 0; temp < 12; temp++)
    {
        if (tmpmjd < rtc_mthday[temp])
        {
            break;
        }
        else
        {
            tmpmjd -= rtc_mthday[temp];
        }
    }

    *day = (UBYTE) (tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE) temp - 1);

    *weekday = ((mjd + 2) % 7) + 1;     /* calculate wday */
    /* this is calculated using the DVB */
    /* spec Annex C formulae */
    /* NB: the DVB spec states wday */
    /* to be between 1 and 7, and ANSI spec */
    /* between 0 and 6 */
    if (*weekday == 7)
    {
        *weekday = 0;           /* ANSI states Sunday as 0, not seven as in DVB spec */
    }

    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */

    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT) (((*year - 1) * 36525) / 100);
    temp2 = (USHORT) (((1 + 1 + (1 * 12)) * 306001) / 10000);
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT) (mjd - temp);
}


STATUS APIConvertNdsTimeToAnsiTime(NDS_TIME * nds_time, struct tm *ansi_time)
{
    USHORT year;
    UBYTE month;
    UBYTE day;
    UBYTE wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);  /*changes time */
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc % 3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD(nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1;   /* -1 indicates information not available */

    return (OK);
}

#define    END_OF_DAY    86400

STATUS AddSecondsToNdsTime(NDS_TIME * nds_time, LONG seconds)
{
    nds_time->mjd += (USHORT) ((seconds / END_OF_DAY) - 1);
    nds_time->mutc =
        (ULONG) ((LONG) nds_time->mutc + (END_OF_DAY + (seconds % END_OF_DAY)));
    nds_time->mjd += (USHORT) (nds_time->mutc / END_OF_DAY);
    nds_time->mutc %= END_OF_DAY;
    return (OK);
}

STATUS APIAddSecondsToNdsTime(NDS_TIME * nds_time, LONG seconds)
{
    return (AddSecondsToNdsTime(nds_time, seconds));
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

void Mock_Set_CORE_Return_Value(MHC_SDLM_MOCK_CORE_API_VALUE api, void* value)
{
    if(value)
    {
        switch(api)
        {
            case MHC_SDLM_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS:
                f_APIGetUtcNdsCurrentTime_status = *((STATUS*)value);
                break;
            case MHC_SDLM_MOCK_CORE_APINDSTIMETOANSITIMETYPE_STATUS:
                f_APINdsTimeToAnsiTimeType_status = *((STATUS*)value);
                break;
        }
    }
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


STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    STATUS status = ERROR;
    NDS_TIME check_nds_time;

    /* ULive00887745*/
    if(nds_time != NULL)
        status = OK;
    return status;
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

typedef void (*ALARM_CALLBACK_FN)(void *);

TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
{
    TAG ret_tag = (TAG)!NULL;
    struct timespec tsp;
    int status;
    status = clock_gettime(CLOCK_REALTIME, &tsp);
    return(ret_tag);
}

void CORE_CancelAlarm(TAG handle)
{
    return;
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

    return f_APIGetUtcNdsCurrentTime_status;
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
        return(f_APINdsTimeToAnsiTimeType_status);
    }
    return(ERROR);
}

STATUS APIStrLen(const UBYTE * string,USHORT *length)
{
    *length = strlen(string);
    return OK;
}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
	return 0;
}
FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
	return 0;
}
FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    FILE *fp;
    char file_str[256]={0};
    SDLM_DECLARE_FUNCTION("APIFFS_Open");

    sprintf(file_str,"%s%s",FLASH_PATH,filename);

    fp = fopen( file_str , "w+" );
    SDLM_LOG_INFO(("APIFFS_Open file[%s] with fp[%x]",file_str, fp));

    *file_id = fp;
	return FFS_ERR_OK;
}
FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,const UBYTE *data, const ULONG length,const ULONG write_flag)
{
    FILE *fp = (FILE*)file_id;
    SDLM_DECLARE_FUNCTION("APIFFS_Write");
    SDLM_LOG_INFO(("APIFFS_Write with length[%d] with fp[%x]",length, fp));
    fwrite(data, 1 , sizeof(data), ((FILE*)file_id));
    return FFS_ERR_OK;
}
FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    FILE *fp = (FILE*)file_id;
    SDLM_DECLARE_FUNCTION("APIFFS_Close");

    if(fp != NULL)
    {
        SDLM_LOG_INFO(("APIFFS_Close with fp[%x]",fp));
        fclose(fp);
    }
	return 0;
}


FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id, ULONG *file_size)
{

    char file_str[256]={0};
    FILE *fp;
    SDLM_DECLARE_FUNCTION("APIFFS_GetFileInfo");
    sprintf(file_str,"%s%s",FLASH_PATH,filename);
    SDLM_LOG_INFO(("APIFFS_GetFileInfo of file_str[%s]",file_str));

    fp = fopen (file_str, "r+");
    if(fp != NULL)
    {
        fseek(fp, 0L, SEEK_END);

        *file_size = ftell(fp);
        SDLM_LOG_INFO(("APIFFS_GetFileInfo of size [%d]",*file_size));

        fseek(fp, 0L, SEEK_SET);
        *file_id = fp;
        SDLM_LOG_INFO(("APIFFS_GetFileInfo fp[%x] file_id[%x] ",fp, *file_id));
    }
    else
    {
        SDLM_LOG_ERROR(("APIFFS_GetFileInfo fopen failed"));
    }

	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,UBYTE *data,  ULONG * length)
{
    size_t rd_bytes;
    SDLM_DECLARE_FUNCTION("APIFFS_Read");
    SDLM_LOG_INFO(("APIFFS_Read file_id[%x] length[%d]",file_id, *length));

    fseek(((FILE*)file_id), 0L, SEEK_SET);
    rd_bytes = fread(data, (*length), 1, ((FILE*)file_id));

    SDLM_LOG_INFO(("APIFFS_Read rd_bytes[%d]",rd_bytes));
   return FFS_ERR_OK;
}

char* GetMHCoreRcsId(void)
{
    return (char*)"@@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@";
}
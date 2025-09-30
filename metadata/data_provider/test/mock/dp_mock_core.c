/*
 * =====================================================================================
 *
 *       Filename:  ppm_mock_core.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  10/21/2013 03:41:19 PM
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
#include "xtv1_037.h"

/* API headers */
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */
#include "system_common.h"
#include "ucos.h"

/* API includes */
#include "apisienq.h"

/* EMD Includes */
#if 0
#include "pkn_log.h"
#include "pkn_internal.h"
#include "pkn_query.h"
#endif
#include "apidbm.h"
#include "apicdb.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "dp_api.h"
#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
#include "db_client_api.h"
#endif


#define CORE_LOG_BUFFER_LENGTH              (456)
#define CORE_LOG_HEADER_LENGTH              (200)
#define CORE_XDBG_MAX_LEVELS                (16)
#define CORE_XDBG_MAX_LOG_COUNT             (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT      (10000)

CDB_CONFIG   f_cdb_pg_config;
OS_EVENT *DBM_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE;
OS_EVENT *CDB_EV_QUEUE;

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

STATUS APIStrLen(const UBYTE * string,USHORT *length)
{
    *length = strlen(string);
    return OK;
}

USHORT CDB_PG_GetDBDay(UBYTE event_day, USHORT subtable_start_date, CDB_EVENT_TABLE_DATA *data,
                           USHORT* db_id)
{
    return 1;
}

UBYTE* DVBStringCompress(UBYTE *source, UBYTE *compressedstring ,  USHORT *length)
{
    return "MyString";
}

OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return 0;
}

STATUS PostScheduleMessage(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return 0;
}

void *PseudoMalloc (int size)
{
    return(malloc(size));
}

STATUS CDBTaskSemPost(void)
{
    return 0;
}

void PseudoFree(void *ptr)
{
    free(ptr);
}

STATUS APIServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    return 0;
}

STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input,
                                                                                         UBYTE* info_buffer,USHORT *info_buffer_length)
{
    return 0;
}

STATUS APIServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    return 0;
}

STATUS APIGetGenreInfo (SERVICE_REF service_ref, DESC_GENRE_INFO *desc_data, UBYTE tag)
{
    return 0;
}

STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag)
{
    return 0;
}

UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag)
{
    return 1;
}

STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    return 0;
}

STATUS APINumBouquetServices(UBYTE service_type, USHORT bouquet_id, USHORT *service_count)
{
    return 0;
}

STATUS APICommenceScheduleOrder(void)
{
    return 0;
}

STATUS APIFinishScheduleOrder(void)
{
    return 0;
}

STATUS APICommenceBouquetEnquiry(void)
{
    return 0;
}

STATUS APICommenceNetworkEnquiry(void)
{
    return 0;
}

STATUS APICommenceServiceEnquiry(void)
{
    return 0;
}

STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref)
{
    return 0;
}

STATUS APIBouquetServiceType(USHORT bouquet_id, const SERVICE_REF *service_ref, UBYTE *service_type)
{
    return 0;
}

STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service_ref,
                               USHORT *ch_no,
                               TABLE_TYPE table)
{
    return 0;
}

STATUS APIPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    return 0;
}

STATUS APINextPseudoChNum(USHORT this_ch, USHORT *next_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    return 0;
}

STATUS APIPseudoChToServiceRef(USHORT ch_no,
                               SERVICE_REF *service_ref,
                               TABLE_TYPE table)
{
    return 0;
}

STATUS APIFinishBouquetEnquiry(void)
{
    return 0;
}

STATUS APIFinishNetworkEnquiry(void)
{
    return 0;
}

STATUS APIFinishServiceEnquiry(void)
{
    return 0;
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return 0;
}

STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds)
{
    return 0;
}

void ENC_GetStoragePathOfChannelLogoDB(char* file_path)
{

}

STATUS APIOfsObjectRemove (const UBYTE *object_name)
{
    return 0;
}

STATUS APIOfsDirectoryAction(uint32_t action, uint32_t dir_params)
{
    return 0;
}
STATUS ConvertHexToDecArray(UBYTE *hex_string,USHORT hex_string_len,UBYTE *dec_array,USHORT dec_array_len)
{
    return 0;
}
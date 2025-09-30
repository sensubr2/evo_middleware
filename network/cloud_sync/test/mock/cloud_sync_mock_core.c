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
#include "apicagen.h"
#include "apicaprv.h"
#include "apidev.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "nvcfg_project.h"
#include "psclite_nvram.h"
#include "memcfg.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "netutils.h"

#define CORE_LOG_BUFFER_LENGTH              (456)
#define CORE_LOG_HEADER_LENGTH              (200)
#define CORE_XDBG_MAX_LEVELS                (16)
#define CORE_XDBG_MAX_LOG_COUNT             (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT      (10000)
#define PROFILE_NAME        "Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"

static ISO639   ISO639Language = {{'e','n','g'}};
static OPERATING_MODES stb_operating_mode = NORMAL_MODE;

/* STB volume*/
static BYTE f_left_level = 50;
static BYTE f_right_level = 50;
static BOOLEAN f_mute_state = FALSE;
static BYTE f_min_level = 0;
static BYTE f_max_level = 100;
static BOOLEAN f_balance = TRUE;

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

void MjdToYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day)
{
    UBYTE weekday;
    USHORT yearday;

    MjdToYMDWDYD(mjd, year, month, day, &weekday, &yearday);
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

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    struct timespec tsp;

    clock_gettime(CLOCK_REALTIME, &tsp);
    AddSecondsToNdsTime(&nds_time, tsp.tv_sec);

    return (OK);
}

STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    STATUS status = OK;
    if((PROPERTY_STB_ID == PROPERTY_STB_ID) && data != NULL)
        strcpy(data,"CA913F73");
    return status;
}

STATUS ConvertHexToDecArray(UBYTE *hex_string,USHORT hex_string_len,UBYTE *dec_array,USHORT dec_array_len)
{
    STATUS status = ERROR;
    /* Initializing base value to 1, i.e 16^0 */
    ULONG base = 1;
    SHORT i=0;
    ULONG dec_val = 0;
    /* input string length max can be of 8 digits,output buffer length has to be 2 digits over input string
    and 1 for NULL character so a difference of 3 has to be there between input and putput buffer length */
    if((hex_string == NULL)||(dec_array == NULL)||(hex_string_len > 8)||(dec_array_len < (hex_string_len + 3)))
    {
        return status;
    }

    for (i=hex_string_len-1; i>=0; i--)
    {
        if (hex_string[i]>='0' && hex_string[i]<='9')
        {
            dec_val += (hex_string[i] - 48)*base;
            base = base * 16;
        }
        else if (hex_string[i]>='A' && hex_string[i]<='F')
        {
            dec_val += (hex_string[i] - 55)*base;
            base = base*16;
        }
        else if (hex_string[i]>='a' && hex_string[i]<='f')
        {
            dec_val += (hex_string[i] - 87)*base;
            base = base*16;
        }
    }
    snprintf(dec_array,dec_array_len,"%lu",dec_val);

    status = OK;
    return status;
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


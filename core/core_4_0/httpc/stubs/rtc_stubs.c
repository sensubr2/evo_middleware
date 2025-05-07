#include "type.h"
#include <time.h>
//#include "apitype.h"

/*todo move this to rtc_stub.h*/
// Hate this these are part of apitype.h, but if i include it is creating 
//dependency hell..

typedef ULONG TIME_STAMP;
typedef USHORT STATUS;
#define ERROR 0xFFFF

#define SECONDS_PER_DAY         (60 * 60 * 24)
#define SECONDS_PER_HOUR        (60 * 60)
#define SECONDS_PER_MINUTE      (60)
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */
#define MILLISECS_PER_SEC       (1000)
#define TIMER_TICKS_PER_SEC     (50)
#define HANDLE_OFFSET           (0x100)
#define FIRSTJAN1900 (15020) /* MJD for 1 Jan 1900 */
#define FIRSTMAR (31 + 28)
#define FOURYEARS ((365*4)+1)

static const USHORT rtc_mthday[] =
  { 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 29 };
/*  Mar Apr May Jun Jul Aug Sep Oct Nov Dec Jan Feb */

void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime);
STATUS ConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time);
void YMDToMjd ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day )
{
    UBYTE L;

    if( month == 0 || month == 1 )
    {
        L = 1;
    }
    else
    {
        L = 0;
    }

    *local_mjd =  14956 + day;
    *local_mjd +=(USHORT) ( ((year - L) * 36525 ) / 100 );
    *local_mjd +=(USHORT) ( ((month + 2 + (L * 12)) * 306001 ) / 10000 ) ;

}

static void MjdToYMDWDYD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day, UBYTE *weekday, USHORT *yearday)
{
    USHORT temp, temp2;
    USHORT tmpmjd=mjd;

    tmpmjd -= FIRSTJAN1900;

    tmpmjd -= FIRSTMAR;        /* adjust to make things easier */

    temp = (USHORT)(tmpmjd / FOURYEARS);
    tmpmjd -= (USHORT)(temp * FOURYEARS);

    if ((*year = tmpmjd/365) > 3)
    {
      *year = 3;
    }

    tmpmjd = (USHORT)(tmpmjd - (*year * 365));

    *year += (USHORT)(temp * 4);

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

    *day = (UBYTE)(tmpmjd + 1);
    if ((temp += 3) > 12)
    {
        temp -= 12;
        (*year)++;
    }

    /* months from 0  for compatibility with struct tm */
    *month = ((UBYTE)temp - 1);

    *weekday  = ((mjd + 2) %7) + 1; /* calculate wday */
                                      /* this is calculated using the DVB */
                                      /* spec Annex C formulae */
                                      /* NB: the DVB spec states wday */
                                      /* to be between 1 and 7, and ANSI spec */
                                      /* between 0 and 6 */
    if( *weekday == 7 )
    {
        *weekday = 0; /* ANSI states Sunday as 0, not seven as in DVB spec */
    }

    /* equation for calculating mjd from year Y, month M, date D is: */
    /* if M = 1 or M = 2 then L = 1; else L = 0 */
    /* MJD=14956 + D + int[(Y-L) * 365.25] + int[(M + 1 + (L*12)) * 30.6001] */

    /* to calc the day of year, calc the MJD for the 1st Jan XXXX */
    /* and subtract this from the current MJD for year XXXX */
    temp = (USHORT)( ((*year - 1) * 36525) / 100 );
    temp2 = (USHORT)( ((1 + 1 + (1 * 12)) * 306001) / 10000 );
    temp = temp + 14956 + 1 + temp2;

    *yearday = (USHORT)(mjd - temp);
}
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

STATUS ConvertNdsTimeToAnsiTime(NDS_TIME *nds_time, struct tm *ansi_time)
{
    USHORT year;
    UBYTE  month;
    UBYTE  day;
    UBYTE  wday;
    USHORT yday;

    ansi_time->tm_sec = (UBYTE) (nds_time->mutc % 60);                /*changes time*/
    ansi_time->tm_min = (UBYTE) ((nds_time->mutc %3600) / 60);
    ansi_time->tm_hour = (UBYTE) (nds_time->mutc / 3600);

    /* calculate year/month/day/weekday/yearday from mjd */
    MjdToYMDWDYD (nds_time->mjd, &year, &month, &day, &wday, &yday);
    ansi_time->tm_mday = day;
    ansi_time->tm_mon  = month;
    ansi_time->tm_year = year;
    ansi_time->tm_wday = wday;
    ansi_time->tm_yday = yday;
    ansi_time->tm_isdst = -1; /* -1 indicates information not available */

    return (OK);
}


TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}


STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
        return(OK);
    }
    return(ERROR);
}

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
	static int mutc = 2345;
	nds_time->mjd = 1234;
	nds_time->mutc = mutc;
	mutc+=10;
    return OK;
}


STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
    return OK;
}
#if 0
STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
     
     return OK;
}
#endif
STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)
{
    
     return OK;
}


STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    
    return(OK);
}


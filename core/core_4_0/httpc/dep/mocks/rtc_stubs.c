#include "type.h"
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


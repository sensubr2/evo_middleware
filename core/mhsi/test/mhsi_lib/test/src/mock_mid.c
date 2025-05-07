
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include "stdbool.h"
#include "type.h"

/* system includes */
/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"

STATUS APIRegisterCompXDebug(const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
	return (  OK );
}

STATUS APISetTimerCallback(ULONG delay,
                            TAG user_data,
                            API_TIMER_CALLBACK timer_callback,
                            ULONG *timer_id)
{
	return (  1 );
}
                         
STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
	return (  1 );
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
	return (  1 );
}

STATUS APIGetUtcNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)	
{
	return (  1 );
}

STATUS APIConvertLocalTimeToUtcTime(NDS_TIME *nds_time)	
{
	return (  1 );
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)	
{
	return (  1 );
}

STATUS APIConvertUtcTimeToLocalTime(NDS_TIME *nds_time)
{
	return (  1 );
}

STATUS APIClearTimerCallback(ULONG timer_id)
{
	return (1);
}

STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
{
	return (1);
}

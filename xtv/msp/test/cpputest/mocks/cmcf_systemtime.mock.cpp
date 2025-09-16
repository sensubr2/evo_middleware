#include "CppUTestExt/MockSupport.h"

extern "C"
{
    #include "systemtime.h"
}

SYSTEM_STATUS SYSTEMTIME_ConvertClockCalendarToTimeDate(const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar,
                                                            SYSTEMTIME_TIMEDATE *systemtime)
{

    *systemtime = 100;

    return (SYSTEMTIME_STATUS_OK);
}

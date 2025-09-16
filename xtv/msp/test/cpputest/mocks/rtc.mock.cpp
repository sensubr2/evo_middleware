#include "CppUTestExt/MockSupport.h"
extern "C"
{
    #include "type.h"
    #include "ucos.h"
    #include "apitype.h"
    #include "apirtc.h"
    #include "rtc.h"

    STATUS APIGetLocalNdsCurrentTime(NDS_TIME *nds_time)
    {

        nds_time->mutc = 100;
        nds_time->mjd = 100;
        return (0);
    }
    STATUS APIGetLocalNdsCurrentTimeInMs(USHORT *date, ULONG *time_in_ms)
    {
        *date = 100;
        *time_in_ms = 100;
        return (0);
    }

    STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
    {
        *ansi_time_t = 100;
	return 0;
    }

    TAG CORE_SetAlarm(ULONG delay, ALARM_CALLBACK_FN AlarmCallback)
    {
        TAG return_handle = (void*)0xdeadbeef;

        return(return_handle);
    }

    void CORE_CancelAlarm(TAG handle)
    {
        mock().actualCall("CORE_CancelAlarm")
            .withParameter("handle", handle);
    }
}

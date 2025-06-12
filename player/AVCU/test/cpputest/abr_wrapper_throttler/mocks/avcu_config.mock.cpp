#include "CppUTestExt/MockSupport.h"


extern "C" {
	#include "stdint.h"
	#include "system_common.h"
    #include "avcu_config.h"
}

bool AVCU_CONFIG_UseThrottler()
{
    return mock().actualCall("AVCU_CONFIG_UseThrottler").returnBoolValueOrDefault(false);
}

uint32_t AVCU_CONFIG_ThrottlerGetLimit(AVCU_CONFIG_THROTTLER_STREAM_TYPE type)
{
    return mock().actualCall("AVCU_CONFIG_ThrottlerGetLimit").returnUnsignedIntValueOrDefault(0);
}

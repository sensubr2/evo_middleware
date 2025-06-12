#include "fff.h"

EXTERN_C
#include "avcu_api.h"
END_EXTERN_C

FAKE_VALUE_FUNCTION4(SYSTEM_STATUS, AVCU_API_SessionSendSamples, uint32_t , uint32_t , uint32_t , AVCU_API_STREAM_STATUS );

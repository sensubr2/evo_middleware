#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_api.h"
}

SYSTEM_STATUS AVCU_API_GetSessionType(uint32_t sessionHandle, AVCU_API_SESSION_TYPE *session_type)
{
    return mock().actualCall("AVCU_API_GetSessionType")
                 .withParameter("sessionHandle", sessionHandle)
                 .withOutputParameter("session_type", session_type)
                 .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}


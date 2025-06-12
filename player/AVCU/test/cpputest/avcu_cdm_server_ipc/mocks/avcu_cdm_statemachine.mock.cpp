#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_cdm_common.h"
}
#include "avcu_cdm_statemachine.hpp"

namespace CDMCPP {

SYSTEM_STATUS AVCU_CDM_StateMachine_SendStatusToClient(const uint8_t *pEventData, uint32_t eventDataLen, SYSTEM_STATUS err_status)
{
    mock().actualCall("AVCU_CDM_StateMachine_SendStatusToClient").withParameter("err_status", err_status);

    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_CDM_StateMachine_MediaKeyRemove(const uint8_t *pEventData, uint32_t eventDataLen)
{
	return mock().actualCall("AVCU_CDM_StateMachine_MediaKeyRemove")
	      .returnIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}

}

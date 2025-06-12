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

void CdmDecrypterStatePending::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    mock().actualCall("handleStateEvent-Pending");
}

void CdmDecrypterStateStart::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    mock().actualCall("handleStateEvent-Start");
}

void CdmDecrypterStateError::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    mock().actualCall("handleStateEvent-Error");
}

void CdmDecrypterStateClose::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    mock().actualCall("handleStateEvent-Close");
}

void CdmDecrypterStateReady::handleStateEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
{
    mock().actualCall("handleStateEvent-Ready");
}

}

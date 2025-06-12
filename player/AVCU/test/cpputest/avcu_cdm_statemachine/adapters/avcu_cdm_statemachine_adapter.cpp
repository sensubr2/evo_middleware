#include "avcu_cdm_statemachine.cpp"

SYSTEM_STATUS CallPrivate_AVCU_CDM_StateMachine_GenerateKey(const uint8_t *pEventData, uint32_t eventDataLen, AVCU_CDM_API_EventType *pEventType)
{
    return AVCU_CDM_StateMachine_GenerateKey(pEventData, eventDataLen, pEventType);
}


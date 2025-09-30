#include "panmw.h"
#include "rnc_msg.h"



PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	PANMW_STAT stat;
	int32_t numInstancesTmp;

	*pFirstIndex=1U;
	stat = PANMW_P2M_GetNumInstances(param, dimension, &numInstancesTmp);
	*pNumInstances = (numInstancesTmp<0)?0:(uint32_t) numInstancesTmp;
	return stat;
}


PANMW_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h){ return PANMW_STAT_NOT_SUPPORTED; }

PANMW_STAT RNC_MSG_Init (void){ return PANMW_STAT_NOT_SUPPORTED; }
PANMW_STAT RNC_MSG_Term (void){ return PANMW_STAT_NOT_SUPPORTED; }

PANMW_STAT RNC_MSG_UnregisterEventListener (uint32_t listener_h){ return PANMW_STAT_NOT_SUPPORTED; }

PANMW_STAT RNC_MSG_RegisterEventListener (uint16_t function_id,
                                            RNC_MSG_EVENT_LISTENER_CB cb,
                                            uint32_t prv_data,
                                            uint32_t *listener_h){ return PANMW_STAT_NOT_SUPPORTED; }


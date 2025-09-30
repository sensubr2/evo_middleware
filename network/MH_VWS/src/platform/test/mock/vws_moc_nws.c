#include "vws_mock_internal.h"

#include "apihdtv.h"
#include "apidlddg.h"

#include "ucos.h"
#include "vws_test_util.h"
#include "vws_common.h"

static BOOLEAN f_VWS_NWM_IsConnected_returnVal = FALSE;

void Mock_Set_VWS_Core_nwmApi_Return_Value(VWS_MOCK_VWSCORE_NWM_API_VALUE api, void* value)
{
	switch(api)
	{
		case VWS_MOCK_VWSCORE_VWSNWMISCONNECTED_BOOLEAN:
			if(value)
			{
				f_VWS_NWM_IsConnected_returnVal = *((BOOLEAN *)value);
			}
			else
			{
				f_VWS_NWM_IsConnected_returnVal = FALSE;
			}
	}
}

BOOLEAN VWS_NWM_IsConnected(BOOLEAN allowRequestsDuringSync)
{
	return f_VWS_NWM_IsConnected_returnVal;
}

SYSTEM_STATUS VWS_NWM_SetConnectionMode(BOOLEAN connected, BOOLEAN persist)
{
    f_VWS_NWM_IsConnected_returnVal = connected;
}

SYSTEM_STATUS VWS_NWM_Init(void)
{
    return VWS_STATUS_OK;
}

uint32_t VWS_NWM_CheckCTAPAboutStatus(void)
{
    uint32_t ret_val = 0U;
    return ret_val;
}

SYSTEM_STATUS PostEventToVWSNWMThread(uintptr_t event, void * payload, size_t payload_size)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_NWM_SetAppMode(VWS_NWM_CONN_STATUS state)
{
    return VWS_STATUS_OK;
}

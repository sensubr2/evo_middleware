
extern "C"
{
	#include "x37_client.h"

	XSTATUS XCLIENT_GetPropNumber(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG *pVal)
	{
		return X_OK;
	}

	XSTATUS XCLIENT_Add(XUCHAR * client_name, XCLIENT_ID *pClient_id)
	{
		return X_OK;
	}

	XSTATUS XCLIENT_Open(XCLIENT_ID client_id, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func)
	{
		return X_OK;
	}


	XSTATUS XCLIENT_SetPropNumber(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG val)
	{
		return X_OK;
	}


	//EXPLODING_FAKE_FOR(XDEVICEMAN_GetClientPowerNeed)
	//EXPLODING_FAKE_FOR(XDEVICEMAN_SetClientPowerNeed)

}

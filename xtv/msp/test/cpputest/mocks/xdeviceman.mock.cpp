extern "C"
{
	#include "x37_common.h"
	#include "mor/x37_ctlg_proj.h"
	#include "uplayer.h"

	#include "cmediasessionmgr.hpp"

	#include "x37_deviceman.h"

	XSTATUS XDEVICEMAN_RegisterClient(XCHAR * clientName, XCLIENT_ID clientID, XULONG notifyDevices, DEVICEMAN_CLIENT_HANDLE * phClient)
	{
		return X_OK;
	}

	XSTATUS XDEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL * pIsPowerNeeded)
	{
		return X_OK;
	}

	XSTATUS XDEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL isPowerNeeded)
	{
		return X_OK;
	}

}
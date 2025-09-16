extern "C"
{
	#include "x37_common.h"
	#include "mor/x37_ctlg_proj.h"
	#include "uplayer.h"

	#include "cmediasessionmgr.hpp"

	#include "db_client_api.h"

	SYSTEM_STATUS DBC_RegisterClient(DBC_CLIENT_INFO *client_info, DBC_CLIENT_HANDLE *client_handle)
	{
		return DP_API_STATUS_OK;
	}
}
extern "C"
{
	#include "x37_common.h"
	#include "mor/x37_ctlg_proj.h"
	#include "uplayer.h"

	#include "cmediasessionmgr.hpp"
	#include "apiofs.h"

	STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
	                             UBYTE if_device_no,
	                             COMM_LINK_STATE * comm_link_state)
	{
		return OK;
	}

	STATUS APIOfsRegisterNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
	{
		return OK;
	}
}

extern "C"
{
	#include "x37_common.h"
	#include "mor/x37_ctlg_proj.h"
	#include "uplayer.h"

	#include "cmediasessionmgr.hpp"

	#include "ca_core.h"

	void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent)
	{

	}

	USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn)
	{
		return 0;
	}

}
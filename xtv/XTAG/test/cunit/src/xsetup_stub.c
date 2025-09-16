
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "xsetup.h"


PUBFUNC XSTATUS XSETUP_GetConflictResolutionTime (_out_ XDURATION *pDuration)
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetTimeBeforeRecord (_out_ XDURATION *pDuration)
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetStartAutoRecordGuardTime (_out_ XBOOL *pStart_auto_guard_time )
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetEndAutoRecordGuardTime (_out_ XBOOL *pEnd_auto_guard_time )
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (_out_ XDURATION *pEnd_guard_time)
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pStart_guard_time )
{
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_IsXTVVersionChanged(_out_ XUCHAR *pCurrentVersion,
										   _out_ XUCHAR *pPrevVersion,
										   _out_ XBOOL *pIs_changed )
{
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION *pDuration                  /* \XRPC OUT */ ){
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetGracePeriod (
				_out_ XDURATION *pDuration)
{
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_GetDefaultMaxBitrate (_out_ XULONG *pBitrate)
{
	return X_OK;
}

PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate(_out_ XULONG * pBitrate) {
	return X_OK;
}











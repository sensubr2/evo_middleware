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
//#include "stubs_def.h"
//#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "xca.h"
#include "pscca.h"

PUBFUNC XSTATUS XCA_CheckPlayabilityCode(_in_ unsigned char* PlayabilityCodeInput,
											 _out_ unsigned char* PlayabilityCodeOutput,
             								               _out_ XUSHORT *PlayabilityCodeLength)


{
	return X_OK;
}

PUBFUNC XSTATUS XCA_GetPlayabilityCode(_out_ unsigned char* PlayabilityCode,
											_out_ XUSHORT *PlayabilityCodeLength)

{  
	return X_OK;
}



PUBFUNC XSTATUS CACONVERT_StopConversion(XPROGRAM_ID prog_id)
{
	return X_OK;
}

PUBFUNC XSTATUS CACONVERT_IsScheduled(XPROGRAM_ID prog_id, XBOOL* pIsScheduled)
{
	return X_OK;
}

PKGFUNC XSTATUS XCA_Init(void) {
	return X_OK;
}
PKGFUNC XSTATUS XCA_Shut(void)
{
	return X_OK;
}
PKGFUNC XSTATUS XCA_MonitorService (_in_ XCONNECTION play_xcon, _in_ XBOOL isStart, _in_ XBOOL isManualRecord, _in_ XBOOL is_recording, _in_ XCA_HANDLE_TYPE xcaHandle)
{
	return X_OK;
}
PKGFUNC XSTATUS XCA_CancelProgram(_in_ XCA_HANDLE_TYPE xcaHandle)
{
	return X_OK;
}
PKGFUNC XSTATUS XCA_IsXTVEntitled(_out_ XBOOL *is_xtv_entitled) {
	return X_OK;
}
PKGFUNC XSTATUS XCA_IsPaired(_out_ XBOOL *is_paired) {
	return X_OK;
}
PKGFUNC XSTATUS XCA_TimeArrived(void) {
	return X_OK;
}
PKGFUNC XSTATUS XCA_IsEqualServiceId (_in_ XCA_HANDLE_TYPE xcaHandle, _in_ XUCHAR *caServiceId, _out_ XBOOL *isEqualId)
{
	return X_OK;
}
PKGFUNC XSTATUS XCA_GetEventInfo (_in_ XCA_HANDLE_TYPE xcaHandle, _out_ XCA_INFO *xcaInfo)
{
	return X_OK;
}
	
	










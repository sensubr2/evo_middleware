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
#include "pvr.h"

PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
										   _out_ int * pNum_dest,
										   _out_ XLOCATOR * pDest)

{
	return X_OK;
}
PUBFUNC XSTATUS XPVR_ResolveSameContent(_in_ XPROGRAM_ID	ProgId,
										_out_ int			*pNumProg,
										_out_ XPROGRAM_ID	*pProgDeleteList)
{
	return X_OK;
}

PUBFUNC XSTATUS PVR_GetFileDuration(_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle, _out_ XDURATION *pFile_duration )
{
	return X_OK;
}

PUBFUNC XSTATUS PVR_IsFileExist(_in_ XCATHANDLE cat_handle,
                                _in_ XPROGHANDLE prog_handle,
								_in_ XDURATION file_duration,
								_out_ XBOOL *pIs_exist )
{
	return X_OK;
}
PUBFUNC XSTATUS PVR_isFileUsedByXcon(   _in_ XCONNECTION        xconn,
									 _in_ XUCHAR				*file_name,
									 _out_ XBOOL				*is_used,
									 _out_ XCONNECTION        *usedXconn){
	return X_OK;
}


PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest,
                                           _out_ int * pNum_xclients,
                                           _out_ XCLIENT_ID * pXclient_id)
{

	return X_OK;
}





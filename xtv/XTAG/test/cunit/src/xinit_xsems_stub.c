
#include "xtvtypes.h"
#include "pscser_common.h"
#include "x37_common.h"
#include "xinit_int.h"


PUBFUNC XSTATUS XTV_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData)
{
	return X_OK;
}

PKGFUNC XSTATUS XSEMS_Delete (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle ){
	return X_OK;
}

PUBFUNC XSTATUS XSEMS_Add (_in_ XCATHANDLE     cat_handle ,
						   _in_ XPROGHANDLE prog_handle )
{
	return X_OK;
}

PUBFUNC XSTATUS XSEMS_DeleteDissappearIfCatalogFull (void)
{
	return X_OK;
}

PUBFUNC XSTATUS XINIT_GetClient(XCLIENT_ID *client_id)
{
	*client_id = 1;
	return X_OK;
}
XSTATUS XINIT_GetTimeout(_out_	XDURATION *pTimeout	 )
{
	*pTimeout = XINIT_UNLIMITED_TIMEOUT;
	return 0;
}

XSTATUS XINIT_SetTimeElapsed(	XDURATION elapsed_duration	 )
{
	return 0;
}
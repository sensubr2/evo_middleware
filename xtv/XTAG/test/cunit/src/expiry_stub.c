#include "xdebug_ng.h"
#include "pscser_common.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "event.h"
#include "xca.h"
#include "ppvman.h"
#include "xca_purchase.h"
#include "caconvert.h"
#include "xutils.h"
#include "expiry.h"
#include "xinit_int.h"

PUBFUNC XSTATUS RENTAL_EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData)
{
	return X_OK;
}

PUBFUNC XSTATUS EXPIRY_Update(void)
{
	return X_OK;
}

PUBFUNC XSTATUS RENTAL_EXPIRY_Update(void)
{
	return X_OK;
}

PUBFUNC XSTATUS EXPIRY_DeleteExpired(XCATHANDLE cat_handle,
                                     XPROGHANDLE prog_handle,
                                     XBOOL *was_deleted)
{

	return X_OK;
}


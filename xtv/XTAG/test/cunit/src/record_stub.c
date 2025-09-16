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
#include "pscser_common.h"
#include "record.h"



PUBFUNC XSTATUS Record_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ RECORD_HANDLE * pRec_handle)
{
	return X_OK;
}


PUBFUNC XSTATUS Record_Stop(_in_  RECORD_HANDLE rec_handle,
							_in_  XBOOL is_cancel)
{
	return X_OK;
}

PUBFUNC XSTATUS Record_GetState(_in_  RECORD_HANDLE rec_handle,
								_out_ RECORD_STATE *pRecord_state)
{
	return X_OK;
}



PUBFUNC XSTATUS Record_GetXcon(_in_  RECORD_HANDLE rec_handle,
							   _out_ XCONNECTION *pXcon)
{
	return X_OK;
}
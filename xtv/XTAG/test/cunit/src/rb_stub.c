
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
#include "rb.h"

PUBFUNC XSTATUS RB_GetPropHandleID(	_in_ XCATHANDLE			cat_handle,
									_in_ XPROGHANDLE		prog_handle,
									_out_ XUCHAR			*rbId)

{
	return X_OK;
}
PUBFUNC XSTATUS RB_FindByRecordXcon(    _in_ XCONNECTION        xconn,
										_out_ RB_HANDLE			*rbHandle)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_GetProgram(  _in_ RB_HANDLE          rbHandle,
								_out_ XPROGRAM_ID		*progId)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_GetDestination(  _in_ RB_HANDLE          rbHandle,
									_out_ XLOCATOR			*pDestLocator)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_SetPropHandleID (_in_ XCATHANDLE     cat_handle,
									_in_ XPROGHANDLE	prog_handle,
									_in_ XPVR_RB_HANDLE	pvrRbHandle)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_GetPvrRbHandleByRbId(_in_ XUCHAR				rbId,
										_out_ XPVR_RB_HANDLE	*pvrRbHandle)
{
	return X_OK;
}
PKGFUNC XSTATUS RB_CleanReviewBufferFilesAndItems(  _in_ XCATHANDLE         cat_handle)
{
	return X_OK;
}
PKGFUNC XSTATUS RbGetLastCutPosition(  _in_ RB_HANDLE          rbHandle,
										_out_ XDURATION			*last_cut_position){
	return X_OK;
}
PKGFUNC XSTATUS RbGetLastSplitCutPosition( _in_ RB_HANDLE          rbHandle,
											_out_ XDURATION			*last_split_cut_position){
	return X_OK;
}
PKGFUNC XSTATUS RbGetIsInSplit(		_in_ RB_HANDLE          rbHandle,
									_out_ XBOOL				*bVal){

	return X_OK;
}
PUBFUNC XSTATUS RbGetPlayFileName( _in_ RB_HANDLE          rbHandle,
									_out_ XUCHAR			*fileName){
	return X_OK;
}
PUBFUNC XSTATUS RB_GetPvrRbHandle(	_in_ RB_HANDLE			rbHandle,
									_out_ XPVR_RB_HANDLE	*rbPvrHandle)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_FindByXconn( _in_ XCONNECTION        xconn,
								_out_ RB_HANDLE			*rbHandle)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_isEventInReviewBuffer (	_in_ XCATHANDLE			cat_handle,
											_in_ XPROGHANDLE		prog_handle,
											_out_	XBOOL			*isExist)
{
	return X_OK;
}
PUBFUNC XSTATUS RB_IsSaveItem(  _in_ XCATHANDLE         hCatalog,
								_in_ XPROGHANDLE		hProgram,
								_out_ XBOOL				*pbRecordRequested)
{
	return X_OK;
}



PUBFUNC XSTATUS RB_ClearSaveItem (  _in_ XCATHANDLE         cat_handle,
									_in_ XPROGHANDLE		prog_handle)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_FindByDestination(	_in_ XLOCATOR			*pDestLocator,
										_out_ RB_HANDLE			*rbHandle)
{
	return X_OK;
	
}

PUBFUNC XSTATUS RB_FindBySrc(   _in_ XLOCATOR           *pSrc,
								_out_ RB_HANDLE			*rbHandle)
{

	return X_OK;
	
}

PUBFUNC XBOOL RB_IsStopping(_in_ RB_HANDLE		rbHandle,
							_out_ XCONNID		*xconnId)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_GetRBCatalog (	_in_ RB_HANDLE		rbHandle,
									_out_ XCATHANDLE	*cat_handle)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_GetHandleByPvrRbHandle(	_in_ XPVR_RB_HANDLE	rbPvrHandle,
											_out_ RB_HANDLE		*rbHandle)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_GetEventApproxFileSize(_in_ XCATHANDLE		cat_handle,
										  _in_ XPROGHANDLE		prog_handle,
										  _out_ XULONG			*size)
{
	return X_OK;
}


PUBFUNC XSTATUS RB_SetSaveItemFromRBInternal (  _in_ XCATHANDLE         cat_handle,
												_in_ XPROGHANDLE		prog_handle,
												_in_ XBOOL				bRecordSaveRequested)
{
	return X_OK;
}

PUBFUNC XSTATUS RB_WaitStop(_in_ RB_HANDLE		rbHandle)
{
	return X_OK;
}

PKGFUNC XSTATUS RbRecordFindByXcon(	_in_  RB_HANDLE		rbHandle,
									_in_  XCONNECTION	xcon,
 									_in_  RECORD_HANDLE prev_rec_handle,
									_out_ RECORD_HANDLE * pRec_handle){
	return X_OK;
}

PUBFUNC XSTATUS RB_UseRbEventStatus(_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE prog_handle,
									_out_ XBOOL *useRbEventStatus)
{
	return X_OK;
}













	

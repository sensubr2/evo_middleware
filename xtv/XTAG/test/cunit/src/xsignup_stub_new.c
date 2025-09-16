/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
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
#include "cridres.h"
#include "xutils_staticlist.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

void* task_sync_sem;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_Initlized (_out_ XULONG *client_data_handle)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Term (void)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Add (_in_ XPUSH_CRID crid, _in_ XCRID_HANDLE handle)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Delete (_in_ XCRID_HANDLE handle)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_Query (_in_ XULONG client_data_handle,_in_ XPUSH_CRID *crid, _out_  XCRID_HANDLE *handle, _out_ XBOOL *is_stored)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_ResultAvailable (_in_ XULONG client_data_handle,_in_ XCRIDRES_HANDLE handle)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_GetInfo (_in_ XCRIDRES_HANDLE handle, _out_ XRESOLVE_INFO *info)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE h)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_LocatorCancelled ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,
						                   _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime )
{
	return X_OK;

}

/*===========================================================================*/


void STATICLIST_Init(STATICLIST * const list, unsigned long bufSize) {
	return;
}

/*===========================================================================*/
XBOOL STATICLIST_IsFull(STATICLIST * const list) {
	return XTRUE;
}

/*===========================================================================*/

PUBFUNC void *STATICLIST_AddLast(STATICLIST * const list, void * const element){
	return element;
}

/*===========================================================================*/                                                         

void *STATICLIST_GetFirst(STATICLIST * const list) {	
	return list;
}
/*===========================================================================*/                                                                            

void STATICLIST_Remove(STATICLIST * const list, void * const element) {
	return ;
}

/*===========================================================================*/                                                                            





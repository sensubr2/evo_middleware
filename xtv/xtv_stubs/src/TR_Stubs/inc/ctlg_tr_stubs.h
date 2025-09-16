/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _CTLG_TR_STUBS_H_
#define _CTLG_TR_STUBS_H_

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
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_Open ( _in_out_ XCATHANDLE *pCat_handle,
										_in_ const XUCHAR *cat_name);

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_GetHandle (XCATHANDLE *cat_handle);

/*===========================================================================*/
PUBFUNC  XBOOL CATALOG_TR_STUB_IsReviewBuffer (XCATHANDLE cat_handle _in_,
	XPROGHANDLE prog_handle _in_);

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_TR_STUB_IsDeletedItem (XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XBOOL *pIsDeleted);

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_TR_STUB_IsReviewBufferItem (XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XBOOL *b_ReviewBuffer);

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_GetProgramSizeInKB (XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XULONG *size);

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_ComputeBitrates (XCATHANDLE cat_handle,
	XPROGHANDLE prog_handle, XULONG *max_bitrate, XULONG *ave_bitrate);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_Lock ( _in_ XCATHANDLE cat_handle);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_Unlock (_in_ XCATHANDLE cat_handle);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetNumItems( _in_  XCATHANDLE cat_handle,
	_out_ XULONG *pNumEntries);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetItem( _in_  XCATHANDLE cat_handle,
	_out_ XPROGHANDLE *pProg_handle, _in_  XULONG item_index);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_AddItem (_in_  XCATHANDLE cat_handle,
	_out_ XPROGHANDLE *pProg_handle, _in_  XLOCATOR_EVENT *pEvent_ref,
	_in_  XTIME *pTime, _in_  XDURATION duration, _in_  XBOOKING_STRATEGY strategy);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_FindById ( _in_  XCATHANDLE cat_handle,
	_out_ XPROGHANDLE *pProg_handle, _in_  XPROGRAM_ID id);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropString(_in_ XCATHANDLE     cat_handle,
	_in_ XPROGHANDLE prog_handle, _in_ XCATALOG_PROP  prop_num, _in_ XUCHAR *str);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropData(_in_ XCATHANDLE     cat_handle,
	_in_ XPROGHANDLE prog_handle, _in_ XCATALOG_PROP prop_num, _in_out_ XCDATA *pData);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropString(_in_ XCATHANDLE     cat_handle,
	_in_ XPROGHANDLE prog_handle, _in_ XCATALOG_PROP prop_num, _out_ XUCHAR *str);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropNumber(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											   _in_ XCATALOG_PROP prop_num, _in_ XULONG val);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropShort(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											  _in_ XCATALOG_PROP prop_num, _in_ XUSHORT val);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropLong(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											 _in_ XCATALOG_PROP prop_num, _in_ XULONG val);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropBool (_in_  XCATHANDLE     cat_handle,
	_in_  XPROGHANDLE prog_handle, _in_  XCATALOG_PROP prop_num, _in_  XBOOL val);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropData(_in_  XCATHANDLE     cat_handle,
	_in_  XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_out_ XDATA *pData);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropNumber(_in_  XCATHANDLE     cat_handle,
	_in_  XPROGHANDLE prog_handle, _in_  XCATALOG_PROP prop_num, _out_ XULONG *pVal);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropShort(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											  _in_ XCATALOG_PROP prop_num, _in_ XUSHORT *pVal);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropLong(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											 _in_ XCATALOG_PROP prop_num, _in_ XULONG *pVal);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropBool (_in_  XCATHANDLE     cat_handle,
	_in_  XPROGHANDLE prog_handle, _in_  XCATALOG_PROP prop_num, _out_ XBOOL *pVal);

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,
	_in_ XPROGHANDLE prog_handle);

#endif /* _CTLG_TR_STUBS_H_ */




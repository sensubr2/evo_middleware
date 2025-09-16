/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_pullvod.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _PLUGIN_PULLVOD_H_
#define _PLUGIN_PULLVOD_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "catalog_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init the pull vod module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the pull vod module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of pull vod program properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to "pull vod programs" properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
														    _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Debug for "PULLVOD programs" 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_PrintDebug(_in_ XCATHANDLE cat_handle, 
														_in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsIpVodMember(_in_ XCATHANDLE cat_handle, 
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL* is_member);
/** @brief  check if ipvod asset type equals E_XIPVOD_ASSET_TYPE_COLLECTION_MEMBER
    @param[in] cat_handle:		catalog handle
    @param[in] prog_handle:	program handle
    @param[out] is_member:		is it's a E_XIPVOD_ASSET_TYPE_COLLECTION_MEMBER
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/    
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPullVodStrategy(XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XBOOL val _in_,
										   XBOOL do_commit _in_);
/** @brief  Set PullVOD strategy property.
@param[in] cat_handle:		catalog handle
@param[in] prog_handle:	program handle
@param[in] val:			The new value for that property.
@param[in] do_commit:		If to commit the change.
@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
/*===========================================================================*/

#ifdef PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteAllPullVODItems(void);
/** @brief delete all PullVOD Items from Catalog. 
@param[in]
@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
/*===========================================================================*/
#endif /* PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */

#endif /* _PLUGIN_PULLVOD_H_ */


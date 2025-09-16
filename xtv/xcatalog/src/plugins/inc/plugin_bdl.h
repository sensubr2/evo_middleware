/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: catalog_plugins.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _PLUGIN_BDL_H_
#define _PLUGIN_BDL_H_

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
/** @brief Init the BDL module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the BDL module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of BDL properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to "BDL" properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
														    _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Set the BDL cached MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated 
    @param[in]	pData		The new mw cached data for that program.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetBdlCachedData(_in_ XCATHANDLE					cat_handle,
												 _in_ XPROGHANDLE					prog_handle,
												 _in_ const MW_CACHED_PRIVATE_DATA	*pData);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieve the BDL cached MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the program  
    @param[out]	pData		The mw cached data for that program.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_GetBdlCachedData(_in_  XCATHANDLE				cat_handle,
												 _in_  XPROGHANDLE				prog_handle,
												 _out_ MW_CACHED_PRIVATE_DATA	*pData);
/*==========================================================================*/

#endif /* _PLUGIN_BDL_H_ */


/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_dsu.h $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _CTLG_PLUGIN_DSU_H_
#define _CTLG_PLUGIN_DSU_H_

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
/** @brief Init the dynamic_subscription module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the dynamic_subscription module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of dynamic_subscription properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to "dynamic_subscription" properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
												 _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Set extended data DSU properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @param[in] pData extended data struct
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetExtendedData(_in_ XCATHANDLE cat_handle, 
											    _in_ XPROGHANDLE prog_handle,
											    _in_ const MW_EXTENDED_PRIVATE_DATA *pData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Get extended data DSU properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @param[out] pData extended data struct
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_GetExtendedData(_in_  XCATHANDLE cat_handle, 
											    _in_  XPROGHANDLE prog_handle,
											    _out_ MW_EXTENDED_PRIVATE_DATA *pData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Debug for Dynamic subscription update properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_PrintDebug(_in_ XCATHANDLE cat_handle, 
										   _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

#endif /* _PLUGIN_XSB_H_ */


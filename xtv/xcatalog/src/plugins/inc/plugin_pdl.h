/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_pdl.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _PLUGIN_PDL_H_
#define _PLUGIN_PDL_H_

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
/** @brief Init the pdl module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the pdl module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of pdl program properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to pdl properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
														    _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Debug for "PDL programs" 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_PrintDebug(_in_ XCATHANDLE cat_handle, 
													  _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPdlBookingParams(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle);
/**@brief  Set PDL default values
	@param[in] cat_handle:		The handle for the catalog
	@param[in] prog_handle:	Point to the handle of the item to set values for
	@param[Out]	stat:	status of the calling function
	@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetCIMPStrategy(_in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle,
										   _in_ XBOOL val,
										   _in_ XBOOL do_commit );
/**@brief  Set Content Import strategy property.
	@param[in] cat_handle:		catalog handle
	@param[in] prog_handle:	program handle
	@param[in] val:			The new value for that property.
	@param[in] do_commit:		If to commit the change.
	@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/	
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCIMPProgramSize (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XULONG *size);
/**@brief  Retrieves the amount of disk space used by the given CIMP program.
	@param[in] cat_handle:		catalog handle
	@param[in] prog_handle:	program handle
	@param[out] size:			program size
	@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/	
/*===========================================================================*/

#endif /* _PLUGIN_PDL_H_ */


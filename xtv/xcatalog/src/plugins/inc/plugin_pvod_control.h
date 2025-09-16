/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_pvod_control.h $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _PLUGIN_PVOD_CONTROL_H_
#define _PLUGIN_PVOD_CONTROL_H_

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
/** @brief Init the PVOD control module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the PVOD control module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of PVOD control properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to "PVOD control" properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetDefaultValues(_in_ XCATHANDLE  cat_handle, 
														  _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Whether an event should be removed from Anytime TV or not 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XTRUE if to be removed, XFALSE if not to be removed
*/
PUBFUNC XBOOL CTLG_PLUGIN_PVOD_CONTROL_IsRemovedFromAnytime(_in_ XCATHANDLE cat_handle,
														    _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the PVOD control properites in extended MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated 
    @param[in]	pData		The mw extended data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.		       
    @return Other #XSTATUS value otherwise. 
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetExtendedData(_in_ XCATHANDLE cat_handle,
														 _in_ XPROGHANDLE prog_handle,
														 _in_ const MW_EXTENDED_PRIVATE_DATA *pData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Get extended data PVOD control properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @param[out] pData extended data struct
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.		       
    @return Other #XSTATUS value otherwise.
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_GetExtendedData(_in_  XCATHANDLE cat_handle,
														 _in_  XPROGHANDLE prog_handle,
														 _out_ MW_EXTENDED_PRIVATE_DATA *pData);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Debug for "PVOD control" 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_PrintDebug(_in_ XCATHANDLE cat_handle, 
													_in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Calculates expiration time by PVOD headend property for PVOD control feature
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
	@param[out] expiration_time The expiration_time of an event
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_CalculateExpirationDateByPVODHeadend(_in_  XCATHANDLE cat_handle, 
																			  _in_  XPROGHANDLE prog_handle,
																		      _out_ XTIME* expiration_time );
/*===========================================================================*/
#endif /* _PLUGIN_PVOD_CONTROL_H_ */


/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_ipvod.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _PLUGIN_IPVOD_H_
#define _PLUGIN_IPVOD_H_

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
/** @brief Init the IPvod module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the IPvod module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of IP program properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to "IP_PROGRAMS" properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
														    _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Calculate IP program virtual property value. 
    @param[in] cat_handle	The handle for the catalog
	@param[in] prog_handle	The handle of the program
	@param[in] prop_num		The property number
	@param[in] prop_type	The property type (bool/number/data/string)
	@param[out] is_set		Set to XTRUE if val changed otherwise set to XFALSE
	@param[out] val			The return value
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_CalcVirtualProp(_in_  XCATHANDLE				cat_handle,	
														   _in_  XPROGHANDLE			prog_handle,
														   _in_  XCATALOG_PROP			prop_num,
														   _in_  PROPUTILS_PROP_TYPE	prop_type,
														   _out_ XBOOL					*is_set,
														   _out_ void					*val);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Debug for "IPVOD programs" 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_PrintDebug(_in_ XCATHANDLE cat_handle, 
														_in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Catalog_FinishProcessIpVod (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit);
/** @brief Finishes processing IPVOD changes that have been made to a program since XCATALOG_StartProcess() has been called.	
 			This function should be called from XCATALOG_FinishProcess.
 @param[in] The handle for the catalog.
 @param[in] The handle for the item that was added or changed.
 @param[in] Whether changes should be committed (for add - event added) or undone (for add - event removed).
@return XSTATUS_OK             Upon successful completion.    - Other #XSTATUS value if an error occurred.
  		XCATALOG_FinishProcess(),XCATALOG_StartProcess(), XCATALOG_FinishProcessAll()
*/
/*=========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CalcIpVodLoc (	_in_	XCATHANDLE		cat_handle,
										_in_	XPROGHANDLE		prog_handle,
										_out_	XDATA*			data);

/** @brief Calculate IPVOD locator
	@param[in] cat_handle:		catalog handle
	@param[in] prog_handle:	program handle
	@param[out] data:		pointer to XDATA sturcture of locator
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
    */
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_actualAddIpProgramItem (_in_ XCATHANDLE cat_handle,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params);


PUBFUNC XSTATUS CATALOG_isIpVodLocMatchLocator(
	_in_  XCATHANDLE		cat_handle,
	_in_  XPROGHANDLE		prog_handle,
	_in_  XLOCATOR_IP_PROGRAM	*locatorToFind,
	_out_ XBOOL				*isMatch);


#endif /* _PLUGIN_IPVOD_H_ */


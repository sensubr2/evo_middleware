/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: plugin_collapse.h $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _CTLG_PLUGIN_COLLAPSE_H_
#define _CTLG_PLUGIN_COLLAPSE_H_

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
/** @brief Init the collapse module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the collapse module 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set flags for collapse properties
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to collapse properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
												 _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Calculate Collapse virtual property value. 
    @param[in] cat_handle	The handle for the catalog
	@param[in] prog_handle	The handle of the program
	@param[in] prop_num		The property number
	@param[in] prop_type	The property type (bool/number/data/string)
	@param[out] is_set		Set to XTRUE if val changed otherwise set to XFALSE
	@param[out] val			The return value
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_CalcVirtualProp(_in_  XCATHANDLE				cat_handle,	
														   _in_  XPROGHANDLE			prog_handle,
														   _in_  XCATALOG_PROP			prop_num,
														   _in_  PROPUTILS_PROP_TYPE	prop_type,
														   _out_ XBOOL					*is_set,
														   _out_ void					*val);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Update Collapse information for the given view. 
				The function find the relevant filter & property to update. 
    @param[in] cat_handle The handle for the catalog
	@return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_UpdateCollapseByView(_in_ XCATHANDLE cat_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Set default value to "isMemberRecording" properties. 
    @param[in] cat_handle  The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetIsMemberRecordingDefaultValues(_in_ XCATHANDLE cat_handle, 
                                                                   _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Calculates whether a member of a collapsed list is RECORDING by view.
    @param[in] cat_handle  The handle for the catalog
	@param[in] prog_handle The handle of the program
    @param[out] val The "is member recording" property for this view
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_CalcIsMemberRecording(_in_ XCATHANDLE cat_handle,	
													   _in_ XPROGHANDLE prog_handle,
													   _out_ XBOOL *val);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Returns whether a program is a collapse member.
    @param[in] cat_handle  The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XTRUE if if program is a member, XFALSE if program is not a member
*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsCollapseMember(XCATHANDLE cat_handle,     
                                                XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Returns a program is a future program (by status, not by time).
    @param[in] cat_handle  The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XTRUE if if program is a member, XFALSE if program is not a member
*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsFutureByStatus(_in_ XCATHANDLE cat_handle,
										        _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/
#endif /* _CTLG_PLUGIN_COLLAPSE_H_ */

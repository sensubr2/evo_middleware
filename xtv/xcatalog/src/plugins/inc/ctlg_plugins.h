/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: ctlg_plugins.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _CTLG_PLUGINS_H_
#define _CTLG_PLUGINS_H_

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
/** @brief Init all plugins
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term all plugins
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_SetPropFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to plugin properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_SetDefaultValues(_in_ XCATHANDLE	cat_handle, 
											  _in_ XPROGHANDLE	prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Calculate a virtual property value. 
    @param[in] cat_handle	The handle for the catalog
	@param[in] prog_handle	The handle of the program
	@param[in] prop_num		The property number
	@param[in] prop_type	The property type (bool/number/data/string)
	@param[out] val			The return value
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
											 _in_  XPROGHANDLE			prog_handle,
											 _in_  XCATALOG_PROP		prop_num,
											 _in_  PROPUTILS_PROP_TYPE	prop_type,
											 _out_ void					*val);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Print ALL the plugins debug. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGINS_PrintDebug(_in_ XCATHANDLE	 cat_handle, 
										_in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

#endif /* _CTL_PLUGINS_H_ */


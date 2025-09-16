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


#ifndef _PLUGIN_GENERAL_H_
#define _PLUGIN_GENERAL_H_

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
/** @brief Init the General module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the General module. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief set flags of General properties. 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_SetFlags(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  set default value to General properties. 
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													 _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/


#endif /* _PLUGIN_GENERAL_H_ */


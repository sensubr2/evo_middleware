/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef XARCHIVEMAN_COMMON_H
#define XARCHIVEMAN_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */
#include "xtvser_common.h"
#include "x37_ctlg.h"			/* catalog 37 API definitions */
#include "x37_ctlg_proj.h"		/* catalog proj 37 API definitions */
#include "xinfo.h"
#include "ctlg.h"				/* catalog API definitions (for xtv components) */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define E_XARCMAN_MSG_TYPE_FSM_NOTIFY				(1)
#define E_XARCMAN_MSG_TYPE_FSM_RUN_TEST				(2)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief sends a message to the archive manager module (run on the BGTASK task)
    @param[in] type - the message type 
    @param[in] notify - the message notification 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_SendMessage(_in_ XUSHORT type, 
									_in_ XUSHORT notify);
/*===========================================================================*/

/*===========================================================================*/
/** @brief return the active catalog handle for the archive manager
    @return the catalog handle or XCATHANDLE_ILLEGAL if there is no active catalog handle
*/
PUBFUNC XCATHANDLE XARCMAN_GetCatalogHandle(void);
/*===========================================================================*/

#endif /* XARCHIVEMAN_COMMON_H */


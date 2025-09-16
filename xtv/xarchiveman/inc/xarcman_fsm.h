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

#ifndef XARCMAN_FSM_H
#define XARCMAN_FSM_H

/* Definitions for the new xdebug - necessary to support XERR_GO */
#define	_GROUP_ID_		XDEBUG_G_ARCMAN
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "x37_arcman.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define E_XARCMAN_NOTIFY_FIRST						(0)
#define E_XARCMAN_NOTIFY_NEW_REQUEST				(1)
#define E_XARCMAN_NOTIFY_NO_MORE_REQUESTS			(2)
#define E_XARCMAN_NOTIFY_START_TRANSFERRING_EVENT	(3)
#define E_XARCMAN_NOTIFY_TRANSFERRING				(4)
#define E_XARCMAN_NOTIFY_COMPLETE_TRANSFER			(5)
#define E_XARCMAN_NOTIFY_DONE						(6)
#define E_XARCMAN_NOTIFY_LAST						(7)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init the Archive Manager FSM
    @return none  
*/
PUBFUNC void XARCMAN_FSM_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Term the Archive Manager FSM 
    @return none
*/
PUBFUNC void XARCMAN_FSM_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Print the debug information to the standard debug output. 
    @return none 
*/
PUBFUNC void XARCMAN_FSM_PrintDebug(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Receive a notification for the archive manager fsm 
    @param[in] pMsg - A pointer to the message 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_FSM_HandleNotify(_in_ XMSG *pMsg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get information on Current transferring program
    @param[in] prog_handle	program handle
    @param[out] info  
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_FSM_GetTransferringInfo(_in_  XPROGHANDLE 				prog_handle,
												_out_ XARCMAN_ARCHIVING_INFO 	*info);
/*===========================================================================*/

#endif /* XARCMAN_FSM_H */


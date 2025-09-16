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

#ifndef XARCHIVEMAN_H
#define XARCHIVEMAN_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtvser_common.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the Archive Manager module.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Run the Archive Manager module.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_Run(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Run the Archive Manager module (call from the bgtask).
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_Start(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Terminate the Archive Manager module.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Receive Messages for the archive manager module
    @param[in] pMsg - A pointer to the message 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_ReceiveMessage(_in_ XMSG *pMsg);
/*===========================================================================*/



#endif /* XARCHIVEMAN_H */


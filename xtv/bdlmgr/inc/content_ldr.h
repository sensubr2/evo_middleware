/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _CONTENT_LDR_H_
#define _CONTENT_LDR_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "bdlmgr_common.h"
#include "bdlm_task.h"
#include "x37_ctlg.h"
#include "xpvr_bdlmgr_bdl.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef void (*NotifyCb)(void);

/*BDLM states*/
typedef enum _CONTENT_LDR_STATE
{
    E_CONTENT_LDR_STATE_UNDEF,

    E_CONTENT_LDR_STATE_IDLE,      /*CE is created but not running*/
    E_CONTENT_LDR_STATE_PENDING,   /*waiting for some objects to be loaded*/
    E_CONTENT_LDR_STATE_COMPLETED, /*everything is completed*/

    E_CONTENT_LDR_STATE_LAST
}CONTENT_LDR_STATE;


typedef struct _CONTENT_LDR
{
    CONTENT_LDR_STATE state;
}CONTENT_LDR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC XSTATUS CONTENT_LDR_Construct(CONTENT_LDR *this);
PKGFUNC XSTATUS CONTENT_LDR_Destruct(CONTENT_LDR *this);
PKGFUNC XSTATUS CONTENT_LDR_Start(CONTENT_LDR *this, CE_INFO *ce_info);
PKGFUNC XSTATUS CONTENT_LDR_GetState(CONTENT_LDR *this,CONTENT_LDR_STATE *state);

#endif /* _CONTENT_LDR_H_ */

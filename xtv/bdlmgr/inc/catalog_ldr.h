/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _CATALOG_LDR_H_
#define _CATALOG_LDR_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "x37_ctlg.h"
#include "bdlm_task.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*BDLM states*/
typedef enum _CATALOG_LDR_STATE
{
    E_CATALOG_LDR_STATE_UNDEF,

    E_CATALOG_LDR_STATE_IDLE,      /*CE is created but not running*/
    E_CATALOG_LDR_STATE_PENDING,   /*waiting for some objects to be loaded*/
    E_CATALOG_LDR_STATE_COMPLETED, /*everything is completed*/

    E_CATALOG_LDR_STATE_LAST
}CATALOG_LDR_STATE;


typedef struct _CATALOG_LDR
{
    CATALOG_LDR_STATE state;
    BDLMTASK *bdlmtask;
    BDLMTASK_CLIENT_HANDLE task_handle;
}CATALOG_LDR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XSTATUS CATALOG_LDR_Construct(CATALOG_LDR *this);
                            
PKGFUNC XSTATUS CATALOG_LDR_Destruct(CATALOG_LDR *this);

#endif /* _CATALOG_LDR_H_ */

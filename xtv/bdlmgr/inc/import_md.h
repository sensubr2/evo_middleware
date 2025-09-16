/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _IMPORT_MD_H_
#define _IMPORT_MD_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "bdlmgr_common.h"
#include "bdlm_task.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef void (*IMPORT_MD_CLIENT_CB)(LDR_STATUS event,void* tag);

typedef struct _IMPORT_MD
{
    BDLMTASK *bdlmtask;
    BDLMTASK_CLIENT_HANDLE task_handle;
    CE_INFO *ce_info;
    IMPORT_MD_CLIENT_CB client_cb;
    void *prv_data;
}IMPORT_MD;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC XSTATUS IMPORT_MD_Construct(_in_out_ IMPORT_MD *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ IMPORT_MD_CLIENT_CB client_cb,
                            _in_ void *prv_data);
                            
PKGFUNC XSTATUS IMPORT_MD_Destruct(_in_out_ IMPORT_MD *this);

PKGFUNC XSTATUS IMPORT_MD_Import(_in_out_ IMPORT_MD *this,
                                _in_ CE_INFO *ce_info,
                                _in_ XUCHAR *object,
                                _in_ XULONG length);


#endif /* _IMPORT_MD_H_ */

/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : XDIAG
*  File Name           : xdiag.h
*  Author              : PrabhuS
*  Creation Date       :
*
*  Description         : Internal Interface exposed by XDIAG
*
******************************************************************************/

#include "corediag_params_api.h" 
#include "corediag_client.h"


#ifndef __XDIAG_H__
#define __XDIAG_H__

XSTATUS  XDIAG_Init(void);
XSTATUS  XDIAG_Term(void);

PUBFUNC XSTATUS XDIAG_INTL_InitDiagHandler(COREDIAG_HANDLER_LIST* pdiag_handler);
#ifdef XDIAG_EARLY_INIT
PUBFUNC XSTATUS XDIAG_Early_INTL_InitDiagHandler(COREDIAG_HANDLER_LIST*   pdiag_handler);
#endif

#endif /*__XTV_DIAG_H__*/

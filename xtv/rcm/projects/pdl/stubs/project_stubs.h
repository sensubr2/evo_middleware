/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

 

\*****************************************************************************/

#ifndef _PROJECT_STUBS_
#define _PROJECT_STUBS_

/* project include files */
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xt_t048.h"
#include "tdate.h"
#include "xtv1_037.h"
#include "alarm.h"
#include "xinfo.h"
#include "ctlg.h"


XSTATUS XMW_LOCATOR_IsSameTransportStream(const XLOCATOR_EVENT *locator1, 
										  const XLOCATOR_EVENT *locator2, 
										  XBOOL *pIsSame);


#endif /* _PROJECT_STUBS_ */

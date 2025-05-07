/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API

  ===========================================================================

\*****************************************************************************/

#ifndef _DBE_XDEBUG_H_
#define _DBE_XDEBUG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "dbengine_common.h"
#include "diag_log.h"
#include "diag_common.h"
#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

extern DIAG_LOG_uiSegmentId_t DBENGINE_diag_segment_id ;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void
DBENGINE_XDEBUG_Init(const char *segmentName);


void
DBENGINE_XDEBUG_Shut(void);



#ifdef __cplusplus
}
#endif

#endif /*_XDEBUG_H_*/

/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================*/


#ifndef _CTLG_SEARCH_H_
#define _CTLG_SEARCH_H_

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
/** @brief  Prepares search module to work 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS XCATALOG_SEARCH_Run(void);
/*===========================================================================*/

#endif /* _CTLG_SEARCH_H_ */


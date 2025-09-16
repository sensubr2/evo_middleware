/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XCLIENT common definitions

  ===========================================================================
  VSS file:    $Workfile: PSC_common.h $    $Revision: 64 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 1:42p $    $Modtime: 9/26/04 1:41p $

\*****************************************************************************/


#ifndef _XCLIENT_COMMON_H_
#define _XCLIENT_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h>

/* project include files */
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xdb.h"

#include "xclient.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum XCLIENT_FILE_ID_ {

	E_XDEBUG_XCLIENT_FILE_ID = 1

} XCLIENT_FILE_ID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /* _XCLIENT_COMMON_H_ */


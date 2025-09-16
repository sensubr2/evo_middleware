/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV services common types - for 3rd parties

  ===========================================================================
  VSS file:    $Workfile: XtvTypes.h $    $Revision: 20 $
  VSS last change:    $Author: Snovogro $    $Date: 1/07/04 15:09 $    $Modtime: 1/07/04 15:07 $

\*****************************************************************************/

#ifndef _XI64_CONVERSION
#define _XI64_CONVERSION

#include <stdint.h>
#include "xtvtypes.h"
#include "nds/xstd.h"


/* define a buffer in order to print a xint64_t value. */
#define XINT64_T_STR_LENGTH 50
typedef char				XINT64_T_STR[XINT64_T_STR_LENGTH];

int XI64_to_xint64_t(const XI64 *p_xi64, xint64_t *p_xint64_t);
int xint64_t_to_XI64(const xint64_t *p_xint64_t, XI64 *p_xi64);
char*	xint64_tToChar(const xint64_t *p_xint64_t, XINT64_T_STR xint64_t_str);

#endif /* _XI64_CONVERSION */


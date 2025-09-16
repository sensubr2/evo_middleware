/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Parameter Bag Component include file: Management Functions

  ===========================================================================
  \File       : pbag.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PBAG_H_
#define _PBAG_H_

#include "xtvtypes.h"

typedef XULONG PBAG_HANDLE;

#define PBAG_HANDLE_ILLEGAL ((PBAG_HANDLE) 0)

PUBFUNC XSTATUS Pbag_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: X_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS Pbag_Term(void);
/*!<
  \Description: Terminate module
  \Parameters:
      \- void :
  \Returns: X_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#endif



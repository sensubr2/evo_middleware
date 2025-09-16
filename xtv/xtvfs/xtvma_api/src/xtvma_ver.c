/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: XTV Media Access Version

  ===========================================================================
  VSS file:    $Workfile: XTVMA_Ver.c $    $Revision: 19 $
  VSS last change:    $Author: Obeneliy $    $Date: 22/09/04 5:21p $    $Modtime: 22/09/04 5:21p $

\*****************************************************************************/
#include "xtvmaapi.h"

#define VER_VERSION_STR "1.7"

const char *xtvmaVersion_str = 
    "@(#)XTVMA: MediaAccess API version : "XTVMA_API_VERSION" . "VER_VERSION_STR" "__DATE__" " __TIME__;

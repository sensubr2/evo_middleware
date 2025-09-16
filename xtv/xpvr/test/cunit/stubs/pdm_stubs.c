/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "pdm_version.h"
#include "pdmapi.h"
#include "pdm.h"

#ifdef XTVSER_CONFIG_PDM_ON
	const char *PDM_VersionString  = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
	const char *PDM_VersionString  = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */

/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file contains the version string of XOSGLUE
  component.


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include    "xtvser_common.h"
#include    "xosglue_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XOSGLUE_COMPONENT_STR	"XOSGLUE"

/* version string for what.com utility and XDEBUG*/
const char *XOSGLUE_VersionString = XTVSER_VERSION_STRING(XOSGLUE_COMPONENT_STR, XOSGLUE_VERSION_STR);

/* Version string for dmvident utility */
const char Xosglue_RcsId[] = \
  "@@"XOSGLUE_COMPONENT_STR"@ObjectVer@"XOSGLUE_VERSION_STR"@"XTVSER_CONFIG_CPU_NAME"@"XTVSER_BUILD_TYPE"@"XTVSER_BUILD_DATE"@";
/*********************************************************************/

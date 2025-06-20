/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  version.c
*  Author              :  mrochkin
*  Originated          :  2005/07/25  5:05:29 GMT
*
******************************************************************************/

#include "epgs_ver.h"
#include "version.h"

/* Macro to build RCSID */
#define PSCLite_BUILD_RCSID(version, target, buildtype) \
	"@@PSCLite@ObjectVer@"version"@"target"@"buildtype"@"PSCLITE_VER_DATE" "PSCLITE_VER_TIME"@"

#ifndef PSCLITE_BUILD_TARGET
	#define PSCLITE_BUILD_TARGET	""
#endif

#ifndef PSCLITE_BUILD_TYPE
	#define PSCLITE_BUILD_TYPE	""
#endif

static const char PSCLite_RcsId[] = 
	PSCLite_BUILD_RCSID(PSCLITE_VER, PSCLITE_BUILD_TARGET, PSCLITE_BUILD_TYPE);
	

const char *GetPSCLiteRcsId()
{
  return((char *)PSCLite_RcsId);
}

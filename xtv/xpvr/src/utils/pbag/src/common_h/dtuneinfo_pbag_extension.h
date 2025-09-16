/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Info Parameter Bag Library Extension include file
			This file for library use only. See dtuneinfo_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : dtuneinfo_pbag_extension.h
  \Created    : July 22, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _DTUNEINFO_PBAG_EXTENSION_H
#define _DTUNEINFO_PBAG_EXTENSION_H

#include "pbag_extension.h"

#define DTUNEINFO_PBAG_MAX 2

/* Live Parameters */
typedef enum {
	DTUNEINFO_PBAG_FIELD_DTUNE_STATUS,
	DTUNEINFO_PBAG_FIELD_COUNT			/* This ENUM must be the last one. */
} DTUNEINFO_PBAG_FIELD;

typedef struct _DTUNEINFO_PBAG {
	PBAG_HEADER header;
	struct {
		XPVR_DTUNE_STATUS	dtune_status;

		XBOOL				isSet[DTUNEINFO_PBAG_FIELD_COUNT];
	} fields;

} DTUNEINFO_PBAG;

extern DTUNEINFO_PBAG DtuneInfo_Pbag_Data[];

XBOOL DtuneInfo_Pbag_Constructor	 (void *pPbag);
#endif

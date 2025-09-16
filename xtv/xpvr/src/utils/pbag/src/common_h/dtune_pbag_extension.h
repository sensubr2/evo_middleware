/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Dtune Parameter Bag Library Extension include file
			This file for library use only. See dtune_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : dtune_pbag_extension.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _DTUNE_PBAG_EXTENSION_H
#define _DTUNE_PBAG_EXTENSION_H

#include "pbag_extension.h"
#include "rcm.h"

#define DTUNE_PBAG_MAX 10

/* Dtune Parameters */
typedef enum {
	DTUNE_PBAG_FIELD_PRIORITY,
	DTUNE_PBAG_FIELD_COUNT			/* This ENUM must be the last one. */
} DTUNE_PBAG_FIELD;

typedef struct _DTUNE_PBAG {
	PBAG_HEADER header;
	struct {
		E_JOB_PRIORITY priority;

		XBOOL	  isSet[DTUNE_PBAG_FIELD_COUNT];
	} fields;

} DTUNE_PBAG;

extern DTUNE_PBAG Dtune_Pbag_Data[];

XBOOL Dtune_Pbag_Constructor	  (void *pPbag);
XBOOL Dtune_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag);
void  Dtune_Pbag_Destructor	      (void);
#endif

/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Rb Parameter Bag Library Extension include file
			This file for library use only. See rb_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : rb_pbag_extension.h
  \Created    : 
  \Author     : 
  ===========================================================================
  \*****************************************************************************/
#ifndef _RB_PBAG_EXTENSION_H
#define _RB_PBAG_EXTENSION_H

#include "pbag_extension.h"

#define RB_PBAG_MAX 10

/* Rb Parameters */
typedef enum {
	RB_PBAG_FIELD_SPLIT_DURATION,
	RB_PBAG_FIELD_BUFFER_SIZE,
	RB_PBAG_FIELD_TIMER_CUT_DURATION,
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	RB_PBAG_FIELD_CLIENT_PROFILE,
    RB_PBAG_FIELD_CLIENT_ACCESS_MODE,
#endif
	RB_PBAG_FIELD_COUNT			/* This ENUM must be the last one. */
} RB_PBAG_FIELD;

typedef struct _RB_PBAG {
	PBAG_HEADER header;
	struct {
		XDURATION		split_duration;
		XDURATION	buffer_size;
		XDURATION		timer_cut_duration;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
		XPVR_RB_CLIENT_PROFILE client_profile;
        XPVR_RB_ACCESS_MODE rb_access_mode;
#endif
		XBOOL		isSet[RB_PBAG_FIELD_COUNT];
	} fields;

} RB_PBAG;

extern RB_PBAG Rb_Pbag_Data[];

XBOOL Rb_Pbag_Constructor	     (void *pPbag);
XBOOL Rb_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag);
void  Rb_Pbag_Destructor	     (void);
#endif

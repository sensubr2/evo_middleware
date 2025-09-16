/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Parameter Bag Library Extension include file
			This file for library use only. See live_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : live_pbag_extension.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _LIVE_PBAG_EXTENSION_H
#define _LIVE_PBAG_EXTENSION_H

#include "pbag_extension.h"

#define LIVE_PBAG_MAX 10

/* Live Parameters */
typedef enum {
	LIVE_PBAG_FIELD_ACTION,
	LIVE_PBAG_FIELD_STRATEGY,
	LIVE_PBAG_FIELD_PRIORITY,
	LIVE_PBAG_FIELD_RUNNING_PRIORITY,
	LIVE_PBAG_FIELD_SPECIFIC_PHYSICAL_TUNER,
	LIVE_PBAG_FIELD_STOP_MODE,
	LIVE_PBAG_FIELD_SPEED,
	LIVE_PBAG_FIELD_ORIGIN,
	LIVE_PBAG_FIELD_POSITION,
	LIVE_PBAG_FIELD_LIVE_TYPE,
	LIVE_PBAG_FIELD_DECODER_TYPE, 
	LIVE_PBAG_FIELD_COUNT			/* This ENUM must be the last one. */
} LIVE_PBAG_FIELD;

typedef struct _LIVE_PBAG {
	PBAG_HEADER header;
	struct {
		XULONG		action;
		XULONG		strategy;
		E_JOB_PRIORITY	priority;
		E_JOB_PRIORITY	running_priority;
		int			specific_physical_tuner;
		XSTOP_MODE  stop_mode;
		XLONG			 speed;
		XPOSITION_OFFSET origin;
  		XLONG            position_in_ms;
        XULONG      live_type; /* The type of live : Normal,dummy(for RB)*/
		XDECODER_TYPE live_decoder_type;
		XBOOL		isSet[LIVE_PBAG_FIELD_COUNT];
	} fields;

} LIVE_PBAG;

extern LIVE_PBAG Live_Pbag_Data[];

XBOOL Live_Pbag_Constructor	     (void *pPbag);
XBOOL Live_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag);
void  Live_Pbag_Destructor	     (void);
#endif

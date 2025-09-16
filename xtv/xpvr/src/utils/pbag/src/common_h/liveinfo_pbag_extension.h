/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Live Info Parameter Bag Library Extension include file
			This file for library use only. See liveinfo_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : liveinfo_pbag_extension.h
  \Created    : July 22, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _LIVEINFO_PBAG_EXTENSION_H
#define _LIVEINFO_PBAG_EXTENSION_H

#include "pbag_extension.h"

#define LIVEINFO_PBAG_MAX 10

/* Live Parameters */
typedef enum {
	LIVEINFO_PBAG_FIELD_SRC,
	LIVEINFO_PBAG_FIELD_DEST,
	LIVEINFO_PBAG_FIELD_XCONN,
	LIVEINFO_PBAG_FIELD_ACTION,
	LIVEINFO_PBAG_FIELD_STRATEGY,
	LIVEINFO_PBAG_FIELD_LIVE_STATUS,
	LIVEINFO_PBAG_FIELD_SPEED,
	LIVEINFO_PBAG_FIELD_POSITION,
	LIVEINFO_PBAG_FIELD_COUNT			/* This ENUM must be the last one. */
} LIVEINFO_PBAG_FIELD;

typedef struct _LIVEINFO_PBAG {
	PBAG_HEADER header;
	struct {
		XLOCATOR			src;
		XLOCATOR			dest;
		XCONNECTION			xconn;
		XULONG				action;
		XULONG				strategy;
		XPVR_LIVE_STATUS	live_status;
		XLONG			 	speed;
  		XLONG            	position_in_ms;

		XBOOL				isSet[LIVEINFO_PBAG_FIELD_COUNT];
	} fields;

} LIVEINFO_PBAG;

extern LIVEINFO_PBAG LiveInfo_Pbag_Data[];

XBOOL LiveInfo_Pbag_Constructor	 (void *pPbag);
#endif

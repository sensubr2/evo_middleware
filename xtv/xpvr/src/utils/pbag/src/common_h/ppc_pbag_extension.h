/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PPC Parameter Bag Library Extension include file
			This file for library use only. See ppc_params_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : ppc_pbag_extension.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PPC_PBAG_EXTENSION_H_
#define _PPC_PBAG_EXTENSION_H_

#include "pbag_extension.h"

/*-----------------------------------------------------------------------*/
/*							PPC Playback Possible PBAG					 */
/*-----------------------------------------------------------------------*/
#define PPC_PLAYBACK_POSSIBLE_PBAG_MAX 10

/* PPC Playback Possible Parameters */
typedef enum PPC_PLAYBACK_POSSIBLE_FIELD_ {
	PPC_PLAYBACK_POSSIBLE_FIELD_MODE,
	PPC_PLAYBACK_POSSIBLE_FIELD_ORIGIN,
	PPC_PLAYBACK_POSSIBLE_FIELD_POSITION,
	PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_DURATION,
	PPC_PLAYBACK_POSSIBLE_FIELD_MIN_PLAYBACK_FUTURE_DURATION,
	PPC_PLAYBACK_POSSIBLE_FIELD_MIN_DOWNLOAD_DURATION,
	PPC_PLAYBACK_POSSIBLE_FIELD_COUNT 			/* This ENUM must be the last one. */
}  PPC_PLAYBACK_POSSIBLE_FIELD;

typedef struct _PPC_PLAYBACK_POSSIBLE_PBAG {
	PBAG_HEADER header;

	struct {
		XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE	mode;

		/* Desired play position origin */
		/* Currently only XPOSITION_OFFSET_START is supported. */
		XPOSITION_OFFSET						origin;

		/* Desired play position, relative to the origin. */
		XLONG									position_in_ms;

		/* Lower bound of resident (on-disk) content for "ENOUGH_CONTENT" */
		XDURATION								minPlaybackDuration;

		/* Lower bound of total future content for "ENOUGH_CONTENT" */
		XDURATION								minPlaybackFutureDuration;

		/* Lower bound of time the download has been active to "ENOUGH_CONTENT" */
		XDURATION								minDownloadDuration;

		XBOOL isSet[PPC_PLAYBACK_POSSIBLE_FIELD_COUNT];
	} fields;

} PPC_PLAYBACK_POSSIBLE_PBAG;

extern PPC_PLAYBACK_POSSIBLE_PBAG PPC_PlaybackPossible_Pbag_Data[];

PKGFUNC XBOOL PPC_PlaybackPossible_Pbag_Constructor(void *pPbag);

PKGFUNC XBOOL PPC_PlaybackPossible_Pbag_Copy_Constructor(
					void *pNewPbag,
					void *pSourcePbag);

PKGFUNC void  PPC_PlaybackPossible_Pbag_Destructor(void);
/*----------------------------------------------------------------------*/
/*						END: PPC Playback Possible PBAG					*/
/*----------------------------------------------------------------------*/

#endif



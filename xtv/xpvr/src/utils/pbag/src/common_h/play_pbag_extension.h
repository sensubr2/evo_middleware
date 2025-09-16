/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play Parameter Bag Library Extension include file
			This file for library use only. See play_pbag.c and pbag_registry.h

  ===========================================================================
  \File       : play_pbag_extension.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/
#ifndef _PLAY_PBAG_EXTENSION_H
#define _PLAY_PBAG_EXTENSION_H

#include "pbag_extension.h"

#define PLAY_PBAG_MAX 10


typedef struct _PLAY_PBAG_HFECM_TYPE
{
	XUCHAR  data[MAX_CONTENT_ID_LEN];
	XUSHORT length;
}PLAY_PBAG_HFECM_TYPE;


#ifdef XTVSER_FEATURE_DRM_ABR_VOD

#if 0

	typedef struct _PLAY_PBAG_KEY_FILE_URI
	{
			XUCHAR  uri[MAX_CONTENT_ID_LEN];
			XUSHORT length;
	}PLAY_PBAG_KEY_FILE_URI;

#endif

typedef struct _PLAY_PBAG_PHYSICAL_CONTENT_ID
{
	XUCHAR  physical_content_identifier[512];
	XUSHORT length;

}PLAY_PBAG_PHYSICAL_CONTENT_ID;

#endif


/* Play Parameters */
typedef enum _PLAY_PBAG_FIELD {
	PLAY_PBAG_FIELD_SPEED,
	PLAY_PBAG_FIELD_ORIGIN,
	PLAY_PBAG_FIELD_POSITION,
	PLAY_PBAG_FIELD_LAST_VIEWED_POSITION,
	PLAY_PBAG_FIELD_IS_PREVIEW_MODE,
	PLAY_PBAG_FIELD_LED_MODE,
	PLAY_PBAG_FIELD_STOP_MODE,
	PLAY_PBAG_FIELD_PROG_TYPE,
	PLAY_PBAG_FIELD_PROG_ID,
	PLAY_PBAG_FIELD_OFFER_ID,
	PLAY_PBAG_FIELD_CONTENT_ID,
	PLAY_PBAG_FIELD_DRM_FLAGS,
	PLAY_PBAG_FIELD_HFCEM,
	PLAY_PBAG_FIELD_DECODER_TYPE,
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
	//PLAY_PBAG_FIELD_KEYFILEURI,         /*commented this enum, may be future use*/
	PLAY_PBAG_FIELD_PHYSICAL_CONTENT_ID,
	PLAY_PBAG_FIELD_DELIVERY_TYPE,
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    PLAY_PBAG_FIELD_END_POSITION,
    PLAY_PBAG_FIELD_RB_HANDLE,
    PLAY_PBAG_FIELD_IS_PLAYBACK_OF_CONTENT_FROM_RB,
#endif
    PLAY_PBAG_FIELD_LOGGING_CONTENT,
    PLAY_PBAG_FIELD_COUNT           /* This ENUM must be the last one. */
} PLAY_PBAG_FIELD;

typedef struct _PLAY_PBAG {
	PBAG_HEADER header;

	struct {
		XLONG			 		speed;

		XPOSITION_OFFSET 		origin;
  		XLONG            		position_in_ms;
  		XLONG            		user_last_viewed_position_in_ms;

		XBOOL			 		isPreviewMode;
		XLED_MODE		 		led_mode;
		XSTOP_MODE		 		stop_mode;
		XPVR_PLAY_PROGRAM_TYPE	prog_type;
		XPROGRAM_ID 			prog_id;
		XULONG                                   offer_id;
		XUCHAR 			                 content_id[MAX_CONTENT_ID_LEN];
		XUCHAR 			                 content_id_len;
		XUSHORT                                  drm_flags;
		PLAY_PBAG_HFECM_TYPE                     hfcem;
		XBOOL			 		isSet[PLAY_PBAG_FIELD_COUNT];
		XDECODER_TYPE           decoder_type;
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
		//PLAY_PBAG_KEY_FILE_URI key_file_uri;        /*may be used in future.*/
		PLAY_PBAG_PHYSICAL_CONTENT_ID physical_content_id;
		XULONG					delivery_type;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        XLONG                   end_position;
        XULONG                  rbHandle;
        XBOOL                   is_playback_of_content_from_rb;
#endif
        XUCHAR                 ex_content_logging_details[XPVR_MAX_REMOTE_LOGGING_CONTENT];
    } fields;

} PLAY_PBAG;

extern PLAY_PBAG Play_Pbag_Data[];

XBOOL Play_Pbag_Constructor	     (void *pPbag);
XBOOL Play_Pbag_Copy_Constructor (void *pNewPbag, void *pSourcePbag);
void  Play_Pbag_Destructor	     (void);
#endif

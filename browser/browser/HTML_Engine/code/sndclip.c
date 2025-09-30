/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine
*  Task/Module Name    :  JavaScript Audio Support
*  File Name           :  soundclip.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  Implementation of methods for class
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   hallc  $$Date:   Nov 26 2004 10:08:10  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apisvm.h"

#ifdef JS_SOUNDCLIP_SUPPORTED
#include "api_ieng.h"
#endif

#include "jsapi.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "sndclip.h"
#include "image.h"

#ifdef JS_SOUNDCLIP_SUPPORTED

#define LOADSTATUS_EMPTY	0
#define LOADSTATUS_PENDING	1
#define LOADSTATUS_FAILED	2
#define LOADSTATUS_OKAY		3

typedef struct tagSOUND_OBJECT
{
    void            *m_prev;
    void            *m_next;
    FRAME           *frame;
    JSObject        *jsobj;
    CONTENT_OBJ     *content_obj;
    int             play_post_load;
    int             loop;
    int             load_status;
    AUDIO_DATA_FORMAT type; /* type of this audio clip, or AUDIO_CLIP_TYPE_INVALID to autodetect */
	int				playHandle; /* handle for this play operation taken from middleware.*/
	BYTE            is_sound_clip_playing;
} SOUND_OBJECT;

static SOUND_OBJECT *f_sound_object_list = NULL;

static void sol_AddObject( SOUND_OBJECT *obj )
{
	if ( obj )
	{
		obj->m_next = f_sound_object_list ;
		obj->m_prev = NULL;
		if ( f_sound_object_list )
		{
			f_sound_object_list->m_prev = obj;
		}
		f_sound_object_list = obj;
	}
}

static void sol_UnlinkObject( SOUND_OBJECT *obj )
{
	SOUND_OBJECT *next = NULL;
	SOUND_OBJECT *prev = NULL;

	if ( obj )
	{

		next = (SOUND_OBJECT *)obj->m_next;
		prev = (SOUND_OBJECT *)obj->m_prev;

		if ( obj == f_sound_object_list )
		{
			if ( next )
			{
				f_sound_object_list = next;
				f_sound_object_list->m_prev = NULL;
			} else {
				f_sound_object_list = NULL;
			}
		} else {
			if ( prev )
			{
				prev->m_next = next;
				next->m_prev = prev;
			}
		}
		obj->m_prev = NULL;
		obj->m_next = NULL;
	}
}

static SOUND_OBJECT *FindObject( FRAME *frame, JSObject *obj )
{
	SOUND_OBJECT *so = f_sound_object_list;
	while ( so )
	{
		if ( (so->frame == frame) && (so->jsobj == obj) ) return so;
		so = (SOUND_OBJECT *)so->m_next;
	}
	return NULL;
}

static SOUND_OBJECT *FindObjectByContentObj( CONTENT_OBJ *obj )
{
	SOUND_OBJECT *so = f_sound_object_list;
	while ( so )
	{
		if (so->content_obj == obj) return so;
		so = (SOUND_OBJECT *)so->m_next;
	}
	return NULL;
}

STATUS SoundClip_Create( FRAME *frame, JSObject *obj)
{
	SOUND_OBJECT *sound_obj = NULL;
	STATUS rc = ERROR;

	sound_obj = BROWSER_malloc( sizeof(SOUND_OBJECT) );
	if ( sound_obj )
	{
		sound_obj->frame = frame;
		sound_obj->jsobj = obj;
		sound_obj->content_obj = NULL;
		sound_obj->play_post_load = 0;
		sound_obj->loop = 0;
		sound_obj->load_status = LOADSTATUS_EMPTY;
		sound_obj->is_sound_clip_playing = FALSE;
		sol_AddObject( sound_obj );
		rc = OK;
	}
#ifdef REPORT_WARNINGS
	else 
	{
		Browser_ReportWarning("Failed to malloc space for soundclip class");
	}
#endif
	return rc;
}

STATUS SoundClip_Play( FRAME *frame, JSObject *obj)
{
	SOUND_OBJECT *sound_object = FindObject( frame, obj );
	ULONG play_handle = 0;

	if ( sound_object )
	{
		sound_object->loop = 0;
		if ( sound_object->content_obj )
		{
			/* If data is ready then play it, otherwise set flag asking for play when load is complete */
			if ( sound_object->content_obj->data_available )
			{
				if(sound_object->type == AUDIO_CLIP_TYPE_INVALID)
				{
					/*  CQ262038 - This switch IENGINE_AUDIO_APIS is not enabled by default. For odd requirements, to integrate new engine with
					old core, if this play APIs are not supported in old core, this switch will be enabled to make use of IEngine's redundant play 
					and stop sound APIs.
					*/
#if !defined(IENGINE_AUDIO_APIS)
					APIPlayAudioClip(sound_object->content_obj->data,
						sound_object->content_obj->size,
						1, (ULONG*)&play_handle);
					sound_object->playHandle = (int)play_handle;
#else
					APIPlayAudioClip( sound_object->content_obj->data,
						sound_object->content_obj->size,
						1, (ULONG *)obj);
					sound_object->playHandle = (int)obj;
#endif
				}else{
#if !defined(IENGINE_AUDIO_APIS)
				APIPlayAudioData((AUDIO_DATA_FORMAT)sound_object->type, 
					sound_object->content_obj->data,
					sound_object->content_obj->size,
					1, (ULONG*)&play_handle);
				sound_object->playHandle = (int)play_handle;
#else
				APIPlayAudioClipEx((AUDIO_DATA_FORMAT)sound_object->type, 
					sound_object->content_obj->data,
					sound_object->content_obj->size,
					1, (ULONG)obj);
				sound_object->playHandle = (int)obj;
#endif
				}
                sound_object->is_sound_clip_playing = TRUE;
			} else {
				sound_object->play_post_load = 1;
			}
		}
	}

	return(OK);
}

STATUS SoundClip_Play_Looped( FRAME *frame, JSObject *obj)
{
	SOUND_OBJECT *sound_object = FindObject( frame, obj );
	ULONG play_handle = 0;

	if ( sound_object )
	{
		sound_object->loop = 1;
		if ( sound_object->content_obj )
		{
			/* If data is ready then play it, otherwise set flag asking for play when load is complete */
			if ( sound_object->content_obj->data_available )
			{
				if(sound_object->type == AUDIO_CLIP_TYPE_INVALID)
				{
					/*  CQ262038 - This switch IENGINE_AUDIO_APIS is not enabled by default. For odd requirements, to integrate new engine with
					old core, if this play APIs are not supported in old core, this switch will be enabled to make use of IEngine's redundant play 
					and stop sound APIs.
					*/
#if !defined(IENGINE_AUDIO_APIS)
					APIPlayAudioClip(sound_object->content_obj->data,
						sound_object->content_obj->size,
						AUDIO_DATA_LOOP_INFINITE, (ULONG*)&play_handle);
					sound_object->playHandle = (int)play_handle;
#else
					APIPlayAudioClip( sound_object->content_obj->data,
						sound_object->content_obj->size,
						AUDIO_DATA_LOOP_INFINITE, (ULONG *)obj);
					sound_object->playHandle = (int)obj;
#endif
				}else{
#if !defined(IENGINE_AUDIO_APIS)
				APIPlayAudioData(sound_object->type,
					sound_object->content_obj->data,
					sound_object->content_obj->size,
					AUDIO_DATA_LOOP_INFINITE, (ULONG*)&play_handle);
				sound_object->playHandle = (int)play_handle;
#else
				APIPlayAudioClipEx((AUDIO_DATA_FORMAT)sound_object->type, 
					sound_object->content_obj->data,
					sound_object->content_obj->size,
					AUDIO_DATA_LOOP_INFINITE, (ULONG)obj);
				sound_object->playHandle = (int)obj;
#endif
				}
                sound_object->is_sound_clip_playing = TRUE;
			} else {
				sound_object->play_post_load = 1;
			}
		}
	}

	return(OK);
}

/*****************************************************************************
*
* Description   : Change the source file for a sound clip.
*                 
* Parameters    : frame  HTML frame containing this object
*                 obj    javascript object
*                 name   filename containing sound clip
*                 type   format of clip, or AUDIO_CLIP_TYPE_INVALID to
*                        autodetect MP1/MP2
*                 
* Returns       : OK
*
*****************************************************************************/

STATUS SoundClip_ChangeSrc( FRAME *frame, JSObject *obj, UBYTE *name, AUDIO_DATA_FORMAT type )
{
	SOUND_OBJECT *sound_object = FindObject( frame, obj );

    if ( sound_object )
    {
#if defined(IENGINE_AUDIO_APIS)
        APIStopAudioClip(0);   
#else
        APIStopAudioData((ULONG)(sound_object->playHandle));
#endif
        sound_object->is_sound_clip_playing = FALSE;
        if ( sound_object->content_obj )
		{
			FreeContentObject( sound_object->content_obj );
		}

		sound_object->load_status = LOADSTATUS_PENDING;
        sound_object->type        = type;
		sound_object->content_obj = RequestContentObject(name, CT_MPEG_AUDIO_CLIP );

		if ( sound_object->content_obj ) sound_object->content_obj->frame = frame;
	}

	return(OK);
}

void SoundClip_ClearFrame( FRAME *frame )
{
	SOUND_OBJECT *sound_object = f_sound_object_list;
	SOUND_OBJECT *next = NULL;
    BOOLEAN bAudioStopped = FALSE;

	while ( sound_object )
	{
		if ( sound_object->frame == frame )
		{
            if (!bAudioStopped)
            {
#if defined(IENGINE_AUDIO_APIS)
                APIStopAudioClip(0);   
#else
                APIStopAudioData((ULONG)sound_object->playHandle);
#endif
                sound_object->is_sound_clip_playing = FALSE;
                bAudioStopped = TRUE;
            }

			next = (SOUND_OBJECT *)sound_object->m_next;
			if ( sound_object->content_obj ) FreeContentObject( sound_object->content_obj );
			sol_UnlinkObject( sound_object );
			BROWSER_free( sound_object );
		}
		sound_object = next;
	}
}

void SoundClip_ClearAll( void )
{
	SOUND_OBJECT *sound_object = f_sound_object_list;
    SOUND_OBJECT *next = NULL;   
 
    while ( sound_object )
	{
	    if (sound_object->is_sound_clip_playing)
	    {
#if defined(IENGINE_AUDIO_APIS)
            APIStopAudioClip(0);   
#else
            APIStopAudioData((ULONG)(sound_object->playHandle));
#endif
            sound_object->is_sound_clip_playing = FALSE;
	    }
		next = (SOUND_OBJECT *)sound_object->m_next;
		if ( sound_object->content_obj ) FreeContentObject( sound_object->content_obj );
		sol_UnlinkObject( sound_object );
		BROWSER_free( sound_object );
		sound_object = next;
	}
}

STATUS SoundClip_Trigger( CONTENT_OBJ *obj )
{
	SOUND_OBJECT *sound_object = NULL;
	if ( obj->frame )
	{
		if ( obj->data )
		{
			sound_object = FindObjectByContentObj( obj );
			if ( sound_object )
			{
				sound_object->load_status = LOADSTATUS_OKAY;

				if ( sound_object->play_post_load )
				{
					sound_object->play_post_load = 0;
					if ( sound_object->loop )
						SoundClip_Play_Looped( sound_object->frame, sound_object->jsobj );
					else
						SoundClip_Play( sound_object->frame, sound_object->jsobj );
				}
			} else {
				FreeContentObject( obj );
			}
		}
	} else {
		FreeContentObject( obj );
	}

	return(OK);
}

void SoundClip_ObjectNotAcquired( CONTENT_OBJ *content_obj )
{
	SOUND_OBJECT *sound_object = FindObjectByContentObj( content_obj );
	if ( sound_object )
	{
		sound_object->load_status = LOADSTATUS_FAILED;
		sound_object->content_obj = NULL;		
	}
}

STATUS SoundClip_Stop( FRAME *frame, JSObject *obj )
{
	SOUND_OBJECT *sound_object = FindObject( frame, obj );

    if(sound_object)
    {
#if defined(IENGINE_AUDIO_APIS)
        APIStopAudioClip(0);   
#else
        APIStopAudioData((ULONG)(sound_object->playHandle));
#endif
        sound_object->is_sound_clip_playing = FALSE;
    }
	return (OK);
}

JSBool soundclip_GetLoadStat(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_FALSE;
    FRAME *frame = JS_GetPrivate(cx, obj);
	SOUND_OBJECT *sound_object = FindObject( frame, obj );
	if ( sound_object )
	{
	    *vp = INT_TO_JSVAL(sound_object->load_status);
		jsbRetVal = JS_TRUE;
	}

    return(jsbRetVal);
}

JSBool soundclip_GetPlayHandle(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_FALSE;
    FRAME *frame = JS_GetPrivate(cx, obj);
	SOUND_OBJECT *sound_object = FindObject( frame, obj );
	if ( sound_object )
	{
	    *vp = INT_TO_JSVAL(sound_object->playHandle);
		jsbRetVal = JS_TRUE;
	}

    return(jsbRetVal);
}

#endif


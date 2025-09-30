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
*  File Name           :  sndclip.h
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   hallc  $$Date:   Nov 26 2004 10:08:10  $
*
******************************************************************************/

#ifndef _SOUNDCLIP_H_
#define _SOUNDCLIP_H_

extern STATUS SoundClip_Create( FRAME *frame, JSObject *obj);
extern STATUS SoundClip_Play( FRAME *frame, JSObject *obj);
extern STATUS SoundClip_Play_Looped( FRAME *frame, JSObject *obj);
extern STATUS SoundClip_Stop( FRAME *frame, JSObject *obj);
extern STATUS SoundClip_ChangeSrc( FRAME *frame, JSObject *obj, UBYTE *name, AUDIO_DATA_FORMAT type );
extern void SoundClip_ClearFrame( FRAME *frame );
extern void SoundClip_ClearAll( void );
extern STATUS SoundClip_Trigger( CONTENT_OBJ *obj );
extern void SoundClip_ObjectNotAcquired( CONTENT_OBJ *content_obj );
extern JSBool soundclip_GetLoadStat(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
extern JSBool soundclip_GetPlayHandle(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

#endif

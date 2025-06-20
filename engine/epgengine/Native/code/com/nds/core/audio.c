/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  audio.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.CoreAudio native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   amitavam  $$Date:   May 31 2006 20:39:20  $
*
******************************************************************************/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "api_cmm.h"

#include "api_ieng.h"
#include "natdata.h" /*JNI stand*/
#include "nds_comm.h"
#include "nat.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_AUDIO_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#define AUDIO_FILESTATUS_LISTENER_METHOD        "audioFileStatusChanged"
#define AUDIO_FILESTATUS_LISTENER_METHOD_SIG    "(Lcom/nds/core/CoreAudio;I)V"

typedef struct
{
    jobject  jListener;
	NAT_METHOD methp;
	NatEnv *env;
}AUDIO_FILE_LISTENER;

typedef struct
{
    jobject coreFile;
    jint padding;
    jint dataHandle;
    jint dataLength;
    jint audioPlayId;
    jint playCount;
    BOOLEAN playOnLoad;
    BOOLEAN failedToLoad;
}JNI_CORE_AUDIO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_CORE_AUDIO * JNI_CORE_AUDIO_OBJREF;
#else
	typedef jobject JNI_CORE_AUDIO_OBJREF;
#endif
typedef struct
{
    BYTE is_sound_clip_playing;
    ULONG clip_play_id;
}SOUND_CLIP_INFO;

/* These enums are directly refered in AudioFileStatusListener.java */
typedef enum _JNI_AUDIO_FILE_PLAY_STATUS
{
    JNI_AUDIO_FILE_PLAY_COMPLETED   = 2,
    JNI_AUDIO_FILE_PLAY_STOPPED     = 3
} JNI_AUDIO_FILE_PLAY_STATUS;

static AUDIO_FILE_LISTENER fAudioFileListener={0, NULL};
/*for legacy applications - donot change - donot delete*/
static ULONG f_qualifier = 101;

static SOUND_CLIP_INFO f_sound_clip_info = {0};

static STATUS setSoundClipPlayingStatus(ULONG clip_play_id, BYTE is_playing);

static STATUS checkAndStopSoundClip(void);

static STATUS MapAudioFilePlayStatus(_in_ AUDIO_FILE_PLAY_STATUS play_status,
        _out_ ULONG *jni_audio_file_play_status);

/*****************************************************************************
*
* Description   : This function adds the audio clip listener which is
*                 used for calling back the end of audio clip handler function.
*
* Parameters    : env          pointer to the java environment.
*                 listener     the java object who will receive the event.
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natInstallAudioFileStatusListener(NatEnv *env , jclass thisClass, jobject listener)
{
	int meth_index = 0;
	NAT_METHOD  method;/*JNI stand*/
	NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env,listener);
	if(clsp != NULL)
	{
	    EPGE_ENTRY_DBG(("CoreAudio_natInstallAudioFileStatusListener "));
#ifndef FEATURE_STANDARD_JNI
		meth_index = clsp->first_method_index;
#endif
		method =  NAT_GET_METHOD(env, clsp, meth_index, AUDIO_FILESTATUS_LISTENER_METHOD, AUDIO_FILESTATUS_LISTENER_METHOD_SIG);

		fAudioFileListener.methp = method; /*Will have to create one global reference since in standard JNI will delete all the local reference when the function returns*/
	    fAudioFileListener.jListener = listener;
		fAudioFileListener.env = env;
	}
	else
	{
		EPGE_DBG(("Java_com_nds_core_CoreAudio_natInstallAudioFileStatusListener: Call-back will fail as the Class pointer is NULL"));
	}
    EPGE_EXIT_DBG(("CoreAudio_natInstallAudioFileStatusListener "));
}
/*****************************************************************************
*
* Description   : This function removes the audio clip listener which is
*                 used for calling back the end of audio clip handler function.
*
* Parameters    : env          pointer to the java environment.
*
* Additional comments: We are not using this at this moment.
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natUninstallAudioFileStatusListener(NatEnv *env, jclass thisClass)
{
    EPGE_ENTRY_DBG(("CoreAudio_natUninstallAudioFileStatusListener "));

    fAudioFileListener.methp = NULLVAL;

    EPGE_EXIT_DBG(("CoreAudio_natUninstallAudioFileStatusListener "));
}
/*****************************************************************************
*
* Description   : When we play an audio clip it generates an event when playing
*                 of the audio clip is over. The same event reaches here.
*
* Parameters    : event        an event code()
*                 payload      event payload as received from the HDI layer
*
*****************************************************************************/
STATUS AudioFileStatusHandler(ULONG event, void *payload)
{
    STATUS ret_status = OK;
    PL_AUDIO_FILE_PLAY_STATUS *pl = (PL_AUDIO_FILE_PLAY_STATUS *)payload;
    ULONG file_status = 0;

    EPGE_ENTRY_DBG(("AudioFileStatusHandler "));

    /* check if there is any listener registered */
    if ((NULLVAL != fAudioFileListener.methp) && (NULL != pl))
    {
        ret_status = MapAudioFilePlayStatus(pl->file_play_status, &file_status);
        EPGE_DBG(("AudioFileStatusHandler: MapAudioFilePlayStatus: status[%d]"
            "event_qualifier[%d], file_play_status[%d] jni_file_status[%d]",
            ret_status, pl->event_qualifier, pl->file_play_status, file_status));

        /* Notify only Play completed and Play stopped to Application */
        if (OK == ret_status)
        {
            EPGE_DBG(("AudioFileStatusHandler: Notifying to Application"));
            CALL_VOID_METHOD_NPARAMS(fAudioFileListener.env, /*JNI Env*/
                                    fAudioFileListener.methp,/*method id*/
                                    fAudioFileListener.jListener,/*object*/
                                    1, /*ref mask*/
                                    2, /* num params */
                                    (jobject)(pl->event_qualifier),/*param1*/
                                    (jint)file_status /*param2*/);
         }
         else
         {
             /* Making the return status to OK because the event is consumed */
             ret_status = OK;
         }
    }

    EPGE_EXIT_DBG(("AudioFileStatusHandler "));
    return ret_status;
}

/**
 * Outstanding audio objects (awaiting eventual
 * finalization) are kept in this linked list:
 */
typedef struct AUDIO_LIST
{
    struct AUDIO_LIST *next;
    jobject obj;
    UBYTE *data;
} AUDIO_LIST;
static AUDIO_LIST *audioList = NULL;

/*****************************************************************************
*
* Description   : Remove an item from the linked list, and return the data pointer
*                 stored for it
*
* Parameters    : obj          object to remove from the list
*
* Returns       : pointer to the stored audio data, or NULL if not found
*
*****************************************************************************/
static UBYTE *audioListRemove(jobject obj)
{
    AUDIO_LIST *prev = NULL;
    AUDIO_LIST *al;
    UBYTE *data = NULL;

    EPGE_ENTRY_DBG(("audioListRemove "));
    for(al=audioList; al!=NULL; al=al->next)
    {
        if(obj == al->obj)
        {
            *(prev!=NULL ? &prev->next : &audioList) = al->next;
            data = al->data;
            PDfree(al);
            break;
        }
        prev=al;
    }
    EPGE_EXIT_DBG(("audioListRemove "));
    return data;
}

/*****************************************************************************
*
* Description   : Add data to the linked list
*
* Parameters    : obj          object to add to the list
*                 data         audio data for this object
*
* Returns       : pointer to new AUDIO_LIST object, or NULL if memory could not
*                 be allocated
*
*****************************************************************************/
static AUDIO_LIST *audioListAdd(jobject obj, UBYTE *data)
{
    AUDIO_LIST *al = (AUDIO_LIST*)PDalloc(sizeof(AUDIO_LIST));

    EPGE_ENTRY_DBG(("audioListAdd "));
    if(al != NULL)
    {
        al->next  = audioList;
        al->obj   = obj;
        al->data  = data;

        audioList = al;
    }
    EPGE_EXIT_DBG(("audioListAdd "));
    return al;
}

/*****************************************************************************
*
* Description   : Play back the specified audio data.  The data pointer is passed as
*                 a parameter for efficiency, to save having to look this CoreAudio
*                 object up in the linked list every time.
*
* Parameters    : env          java environment
*                 dataHandle   pointer to audio data (cast to a jint)
*                 jdataLen     length of audio data
*                 audioType    format of this audio data
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natPlayAudio(NatEnv *env, jclass thisClass, jbyteArray jdata, jint jdataLen )
{
    UBYTE *data 	= 	(UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);
	ULONG	len		=	(ULONG)jdataLen;

	EPGE_ENTRY_DBG(("CoreAudio_natPlayAudio "));

	if(data != NULL)
	{
		APIPlayAudioClip( data, len, 1, &f_qualifier );
		NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, data);
	}
	else
	{
		EPGE_DBG(("audio data is null"));
	}
        setSoundClipPlayingStatus(f_qualifier, TRUE);


    EPGE_EXIT_DBG(("CoreAudio_natPlayAudio "));
}

/*****************************************************************************
*
* Description   : Play back the specified audio data.  The data pointer is passed as
*                 a parameter for efficiency, to save having to look this CoreAudio
*                 object up in the linked list every time.
*
* Parameters    : env          java environment
*                 dataHandle   pointer to audio data (cast to a jint)
*                 jdataLen     length of audio data
*                 audioType    format of this audio data
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natStopAudio(NatEnv *env, jclass thisClass )
{
    EPGE_ENTRY_DBG(("CoreAudio_natStopAudio "));

#if !defined(IENGINE_AUDIO_APIS)
    APIStopAudioData( f_qualifier );
#else
    APIStopAudioClip(0);
#endif

    setSoundClipPlayingStatus(f_qualifier, FALSE);

    EPGE_EXIT_DBG(("CoreAudio_natStopAudio "));
}

/*****************************************************************************
*
* Description   : Play back the specified audio data.  The data pointer is passed as
*                 a parameter for efficiency, to save having to look this CoreAudio
*                 object up in the linked list every time.
*
* Parameters    : env          java environment
*                 dataHandle   pointer to audio data (cast to a jint)
*                 jdataLen     length of audio data
*                 audioType    format of this audio data
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natPlayAudio_1Ex(NatEnv *env , jobject coreAudio, jint audioType )
{
	JNI_CORE_AUDIO core_audio;
	if(coreAudio != (jobject)0)
	{
		JNI_CORE_AUDIO_OBJREF jni_core_audio = (JNI_CORE_AUDIO_OBJREF)NAT_GET_OBJREF(env, coreAudio);
		EPGE_ENTRY_DBG(("CoreAudio_natPlayAudio_1Ex "));

		if(jni_core_audio != NULLVAL)
		{

		core_audio.coreFile = NAT_GET_OBJECT(env,jni_core_audio, coreFile, "Lcom/nds/core/CoreFile;");
		core_audio.dataHandle = NAT_GET_INT(env,jni_core_audio, dataHandle);
		core_audio.dataLength = NAT_GET_INT(env,jni_core_audio, dataLength);
		core_audio.audioPlayId = NAT_GET_INT(env,jni_core_audio, audioPlayId);
		core_audio.playOnLoad = NAT_GET_BOOLEAN(env,jni_core_audio, playOnLoad);
		core_audio.failedToLoad = NAT_GET_BOOLEAN(env,jni_core_audio,failedToLoad);
		core_audio.playCount = NAT_GET_INT(env,jni_core_audio, playCount);



        if((AUDIO_DATA_FORMAT)audioType == AUDIO_DATA_FORMAT_INVALID)
        {
        /*  CQ262038 - This switch IENGINE_AUDIO_APIS is not enabled by default. For odd requirements, to integrate new engine with
             old core, if this play APIs are not supported in old core, this switch will be enabled to make use of IEngine's redundant play
            and stop sound APIs.
        */
#if !defined(IENGINE_AUDIO_APIS)
#ifdef ENABLE_LP64_SUPPORT
                APIPlayAudioClip( (UBYTE *)((uintptr_t)core_audio.dataHandle + (uintptr_t)APIGetMallocBufferBase()), (ULONG)core_audio.dataLength, 1, (ULONG *)(&(core_audio.audioPlayId)) );
#else
				APIPlayAudioClip( (UBYTE *)core_audio.dataHandle, (ULONG)core_audio.dataLength, 1, (ULONG *)(&(core_audio.audioPlayId)) );
#endif
				NAT_SET_INT(env,jni_core_audio, audioPlayId, core_audio.audioPlayId);

#else

#ifdef ENABLE_LP64_SUPPORT
                APIPlayAudioClip( (UBYTE *)((uintptr_t)core_audio.dataHandle + (uintptr_t)APIGetMallocBufferBase()), (ULONG)core_audio.dataLength, 1, (ULONG *)coreAudio );
#else
                APIPlayAudioClip( (UBYTE *)core_audio.dataHandle, (ULONG)core_audio.dataLength, 1, (ULONG *)coreAudio );
#endif

				NAT_SET_INT(env,jni_core_audio, audioPlayId, coreAudio);
#endif
    } else {
#if !defined(IENGINE_AUDIO_APIS)

#ifdef ENABLE_LP64_SUPPORT
                APIPlayAudioData( (AUDIO_DATA_FORMAT)audioType, (UBYTE *)((uintptr_t)core_audio.dataHandle + (uintptr_t)APIGetMallocBufferBase()), (ULONG)core_audio.dataLength, (USHORT)core_audio.playCount, (ULONG*)&(core_audio.audioPlayId) );
#else
                APIPlayAudioData( (AUDIO_DATA_FORMAT)audioType, (UBYTE *)core_audio.dataHandle, (ULONG)core_audio.dataLength, (USHORT)core_audio.playCount, (ULONG*)&(core_audio.audioPlayId) );
#endif

				NAT_SET_INT(env,jni_core_audio, audioPlayId, core_audio.audioPlayId);
#else

#ifdef ENABLE_LP64_SUPPORT
                APIPlayAudioClipEx((AUDIO_CLIP_TYPE)audioType, (UBYTE *)((uintptr_t)core_audio.dataHandle + (uintptr_t)APIGetMallocBufferBase()), (ULONG)core_audio.dataLength, 1, (ULONG)coreAudio);

#else
                APIPlayAudioClipEx((AUDIO_CLIP_TYPE)audioType, (UBYTE *)core_audio.dataHandle, (ULONG)core_audio.dataLength, 1, (ULONG)coreAudio);
#endif
				NAT_SET_INT(env,jni_core_audio, audioPlayId, coreAudio);
#endif
         }

			setSoundClipPlayingStatus((ULONG )(core_audio.audioPlayId), TRUE);

			EPGE_DBG(("CoreAudio_natPlayAudio_1Ex ->  audioType = %d, DataHandle = %ld, DataLength = %ld, AudioPlayId = %ld",
			audioType, core_audio.dataHandle, core_audio.dataLength, core_audio.audioPlayId ));

    }
    }

    EPGE_EXIT_DBG(("CoreAudio_natPlayAudio_1Ex "));
}

/*****************************************************************************
*
* Description   : Stop audio playback
*
* Parameters    : env          java environment
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natStopAudio_1Ex(NatEnv *env, jobject coreAudio, jint clipPlayId)
{
    EPGE_ENTRY_DBG(("CoreAudio_natStopAudio_1Ex "));

    EPGE_DBG(("CoreAudio_natStopAudio_1Ex ->  clipPlayId = %ld", clipPlayId ));

#if !defined(IENGINE_AUDIO_APIS)
    APIStopAudioData( (ULONG)clipPlayId );
#else
    APIStopAudioClip(0);
#endif

    setSoundClipPlayingStatus((ULONG)clipPlayId, FALSE);

    EPGE_EXIT_DBG(("CoreAudio_natStopAudio_1Ex "));
}


/*****************************************************************************
*
* Description   : Clean up when CoreAudio object is being destroyed: find the
*                 appropriate entry in the linked list, and remove both it and the
*                 data it points to.
*
* Parameters    : env          java environment
*                 me           this CoreAudio object
*
*****************************************************************************/
static void audioFinalizer(NatEnv *env, jobject me)
{
    UBYTE *data = audioListRemove(me);

    EPGE_ENTRY_DBG(("audioFinalizer "));

    if(data != NULL) PDfree(data);

    EPGE_EXIT_DBG(("audioFinalizer "));
}

/*****************************************************************************
*
* Description   : Clean up when CoreAudio object is being destroyed: find the
*                 appropriate entry in the linked list, and remove both it and the
*                 data it points to.
*
* Parameters    : env          java environment
*                 	     me           this CoreAudio object
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_nataudioFinalizer(NatEnv *env, jobject me)
{
	EPGE_ENTRY_DBG(("nataudioFinalizer"));
	if(me != (jobject)0)
	{
		audioFinalizer(env,me);
	}
	EPGE_EXIT_DBG(("nataudioFinalizer"));
}


/*****************************************************************************
*
* Description   : Retrieve audio data from a CoreFile, and store it for later
*                 playback.  Also set up a finalizer for this object, to clean up.
*
* Parameters    : env          java environment
*                 me           this CoreAudio object
*                 cf           CoreFile containing the data
*                 length       length of data in the CoreFile
*
* Returns       : handle to the audio data (which is actually a pointer cast to a jint),
*                 or 0 if we couldn't get the data (or couldn't allocate memory)
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_CoreAudio_natGetData(NatEnv *env, jobject me, jobject cf, jint length)
{
    UBYTE *data=NULL;

    UBYTE *src;
    ULONG len;

    EPGE_ENTRY_DBG(("CoreAudio_natGetData "));

    coreFileGetData(cf, &src, &len);

    EPGE_DBG(("natGetData -> src = 0x%x, len = %ld, length = %ld", src, len, length));

    if(src != NULL)
    {
        data = PDalloc(length);
        if(data != NULL)
        {
            /* len should be the same as length, but it doesn't hurt to be
             * careful by using the lower value */
            memcpy(data, src, (size_t)(len<(ULONG)length?len:length));

            if(audioListAdd(me, data) != NULL)
            {
#ifndef FEATURE_STANDARD_JNI
                uChaiSetFinalizeCallback(env, me, audioFinalizer);
#endif
            }else{
                /* Failed to allocate memory for linked list, so we'll have to
                   clean up now, and return a failure */
                PDfree(data);
                data = NULL;
            }
        }
    }

    EPGE_EXIT_DBG(("CoreAudio_natGetData "));

#ifdef ENABLE_LP64_SUPPORT
    return (jint)((uintptr_t)data - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint)data;
#endif
}

/*****************************************************************************
*
* Description   : Free any existing audio data stored in this object.  As the data is
*                 only ever loaded in the constructor, this ought never to happen --
*                 but it's probably better to check to be sure, rather than risk a
*                 memory leak in the future if a separate open() method is added.
*
*                 Note that this doesn't remove the finalizer callback for the
*                 object; it's expected that more data is about to be loaded, and
*                 that it'll only get set again anyway.  But if it doesn't, then the
*                 finalizer shouldn't break; it'll just fail to find the object in
*                 the linked list, and so do nothing.
*
* Parameters    : env          java environment
*                 me           this CoreAudio object
*                 dataHandle   pointer to data to be removed
*
*****************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_CoreAudio_natFreeHandle(NatEnv *env, jobject me, jint dataHandle)
{
    UBYTE *data = NULL;

    EPGE_ENTRY_DBG(("CoreAudio_natFreeHandle "));

    data = audioListRemove(me);
    if(data != NULL)
    {
        /* should be the same as dataHandle, but as we've had to walk
           the list anyway, we may as well use the returned value
           instead */
        PDfree(data);
    }
    EPGE_EXIT_DBG(("CoreAudio_natFreeHandle "));
}

/**
 * This clears all the uncleared audio.
 */

void  com_nds_core_coreaudio_shutdown()
{
    AUDIO_LIST *al = NULL;

    EPGE_ENTRY_DBG(("com_nds_core_coreaudio_shutdown "));

    checkAndStopSoundClip();

    al = audioList;
    while(audioList)
    {
        audioList = audioList->next;
        if(al->data)
        {
            PDfree(al->data);
            al->data = NULL;
        }
        PDfree(al);
        al = audioList;
    }
    audioList = NULL;
    EPGE_EXIT_DBG(("com_nds_core_coreaudio_shutdown "));
}

static STATUS setSoundClipPlayingStatus(ULONG clip_play_id, BYTE is_playing)
{
    EPGE_DBG(("setSoundClipPlayingStatus is_playing = %d clip_play_id = %d", is_playing, clip_play_id));

        f_sound_clip_info.clip_play_id = clip_play_id;
        f_sound_clip_info.is_sound_clip_playing = is_playing;

    return OK;
}

static STATUS checkAndStopSoundClip()
{
    EPGE_DBG(("checkAndStopSoundClip is_sound_clip_playing = %d", f_sound_clip_info.is_sound_clip_playing));

    if (f_sound_clip_info.is_sound_clip_playing == TRUE)
    {
        EPGE_DBG(("calling APIStopAudioData"));
#if !defined(IENGINE_AUDIO_APIS)
        APIStopAudioData(f_sound_clip_info.clip_play_id);
#else
        APIStopAudioClip(0);
#endif
         f_sound_clip_info.is_sound_clip_playing = FALSE;
         f_sound_clip_info.clip_play_id = 0;
    }
    return OK;
}

static STATUS MapAudioFilePlayStatus(_in_ AUDIO_FILE_PLAY_STATUS play_status,
        _out_ ULONG *jni_audio_file_play_status)
{
    STATUS status = OK;

    switch (play_status)
    {
        case AUDIO_FILE_PLAY_COMPLETED:
        {
            *jni_audio_file_play_status = JNI_AUDIO_FILE_PLAY_COMPLETED;
        }
            break;

        case AUDIO_FILE_PLAY_STOPPED:
        {
            *jni_audio_file_play_status = JNI_AUDIO_FILE_PLAY_STOPPED;
        }
            break;

        case AUDIO_FILE_PLAY_IN_PROGRESS:
        default:
            EPGE_DBG(("MapAudioFilePlayStatus: No need to notify to Application"));
            status = ERROR;
            break;
    }
    EPGE_DBG(("MapAudioFilePlayStatus: CORE play_status[%d] JNI play_status[%d]",
            play_status, *jni_audio_file_play_status));
    return status;
}


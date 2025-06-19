/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Jni constants Module                 *
*  File Name           :  natStream.c                                         *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.15  $$Author:   satisha  $$Date:   Jun 25 2007 20:10:28  $ *
*                                                                             *
******************************************************************************/


/* System common headers */
#include "type.h"
#include "device.h"

#ifdef FEATURE_IXTV
/* XTV includes */
#include "xtv1_037.h"


/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "purchase.h"
#include "xtvsim.h"
#include "storage.h"
#include "xtveim.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "com_nds.h"
#include "jni.h"
#include "natutil.h"
#include "natdvbstringutil.h"
#include "natlocator.h"
#include "nds_comm.h"
#include "natcorestream.h"

/* Serialise the audiotracklist object */
static XSTATUS
    SerialiseTrackList(_in_ NatEnv *env, _out_ JNI_TRACKLIST* jtrackList);

/*************************** Internal Function defintions ****************************/

/* Serialise the TackList object */
static XSTATUS
    SerialiseTrackList(_in_ NatEnv *env, _out_ JNI_TRACKLIST* jnitrackList)
    {
        XSTATUS                 xStatus         =   XSTATUS_ERROR;
        STREAM_TYPE             streamType                       ;
        XCONNECTION             currXconn       =   XCONNECTION_INVALID;

        if(NULL != jnitrackList)
        {
            /* Get the Xconnection of the currently active stream */
            xStatus = ENGAPIStreamStateGetCurrentDecoderInfo(&currXconn,&streamType) ;

            if(xStatus == XSTATUS_OK)
            {
                	/* Populate the opbject */
			NAT_SET_INT(env, jnitrackList, xConn, currXconn);
			NAT_SET_INT(env, jnitrackList, type, streamType);
             }
        }
        return xStatus;
    }



/* Gets the xconnection of current playing stream */
NATEXPORT jint NATCALL NATCORESTREAM_natGetCurrentStream(NatEnv *env, jclass thisClass , jobject jTrackList)
    {
        jint    jRet   =   JNI_ERROR;

        if(jTrackList)
        {
            if( SerialiseTrackList(env,(JNI_TRACKLIST*) NAT_GET_OBJREF(env, jTrackList)) == XSTATUS_OK)
            {
                jRet    =   JNI_OK;
            }
        }

        return jRet;
    }


/************************Audio Track Implementation**************************/

#define IS_VALID_LANG_CODE(lang)  (lang[0]==0x00 && lang[1]==0x00 && lang[2]==0x00)?FALSE:TRUE

/* Initialise the Audio track */
NATEXPORT jint NATCALL NATCORESTREAM_natInitaliseAudioTrack(NatEnv *env, jclass thisClass,jobject jObjAudioTrack)
    {
        jint            jstatus = JNI_ERROR;
		JNI_TRACK_OBJREF jniTrack;
        USHORT          track_idx;
        ENGINE_AUDIO_DESC audio_desc = {0};
        UBYTE           langName[LANG_CODE_STR_LEN+1];
		jobject			jtempLangName = 0;

        if(jObjAudioTrack)
        {
		jniTrack = (JNI_TRACK_OBJREF)NAT_GET_OBJREF(env, jObjAudioTrack);

            if (jniTrack != NULLVAL)
            {
		     if(ENGAPIStreamGetActiveAudioTrack(&track_idx,(XCONNECTION)NAT_GET_INT(env, jniTrack, xConn)) == OK)
                {
			  if(track_idx==(USHORT)NAT_GET_INT(env, jniTrack, index))
                    {
				NAT_SET_INT(env, jniTrack, isActive, (jint)TRUE);
                    }
                }

		      if(ENGAPIStreamGetAudioTrackDesc((USHORT)NAT_GET_INT(env, jniTrack, index),&audio_desc,(XCONNECTION)NAT_GET_INT(env, jniTrack, xConn))==OK)
                {
			NAT_SET_INT(env, jniTrack, trackType, audio_desc.type);
			NAT_SET_INT(env, jniTrack, componentTag, audio_desc.component_tag);
			NAT_SET_INT(env, jniTrack, trackComponentType, audio_desc.content_type);

                    langName[0] = audio_desc.lang.lang[0];
                    langName[1] = audio_desc.lang.lang[1];
                    langName[2] = audio_desc.lang.lang[2];
                    langName[3] = '\0';

                    if (IS_VALID_LANG_CODE(audio_desc.lang.lang))
                    {
					    jtempLangName =JavaStringFromCByteArray(env, langName);
                    }

					jniTrack = (JNI_TRACK_OBJREF)NAT_GET_OBJREF(env, jObjAudioTrack);
					NAT_SET_OBJECT(env, jniTrack, iso639lang, "Ljava/lang/String;", jtempLangName);

                    jstatus  = JNI_OK;
                }
            }
        }
        return jstatus;
    }


/* Sets the audio track at the given index in the list as active */
NATEXPORT jint NATCALL NATCORESTREAM_natSetAudioTrackActive(NatEnv *env, jclass thisClass, jint idx, jint jXConnection)
    {
        jint jstatus = JNI_ERROR;

        if (ENGAPIStreamSetActiveAudioTrack((USHORT)idx, (XCONNECTION)jXConnection) == OK)
        {
             jstatus = JNI_OK;
        }
        return jstatus;
    }

/* Gets the number of Audio tracks for the current event*/
NATEXPORT jint NATCALL NATCORESTREAM_natGetAudioTrackCount(NatEnv *env, jclass thisClass, jint jXConnection)
    {
        jint        jcount      =   0;
        USHORT      trackCount  =   0;

        if( ENGAPIStreamGetAudioTrackCount(&trackCount, (XCONNECTION)jXConnection) == OK )
        {
              jcount = (jint)trackCount;
        }
        return jcount;
    }

/* Gets the active audio track */
NATEXPORT jint NATCALL NATCORESTREAM_natSeekActiveAudioTrack(NatEnv *env, jclass thisClass, jint jXConnection)
    {
        USHORT      track_idx       =   0;
        jint        jRetIndex   =   JNI_ERROR;

        if( ENGAPIStreamGetActiveAudioTrack(&track_idx,(XCONNECTION)jXConnection) == OK )
        {
            jRetIndex = (jint)track_idx;
        }
        return jRetIndex;
    }
#endif /*#FEATURE_IXTV*/


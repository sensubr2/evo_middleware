/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for voice injection Module
 *  File Name           :  natvoiceinjection.c
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *************************************************************************************/
/* System common headers */

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Middleware specific headers */
#include "apitype.h"
#include "api_voice_recog.h"
#include "api_cmm.h"
#include "apiinit.h"
#ifdef FEATURE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif /* FEATURE_VOICE_COMMAND */

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "systemstring.h"
#include "nat.h"
#include "natdata.h"
#include "natvoicerecognition.h"

/* AppEngine specific headers */
#ifdef FEATURE_VOICE_COMMAND
#include "voicecommand.h"
#endif /* FEATURE_VOICE_COMMAND */
#include "voicerecognition.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICERECOGNITION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_FILE_LENGTH_SUPPORTED 32

#ifdef ENABLE_VOICE_INJECTION
NATEXPORT jint NATCALL Java_com_nds_core_voice_InjectVoiceDataManager_natStart(NatEnv * env, jclass thisClass, jstring fileName)
{
    UBYTE file_path[MAX_FILE_LENGTH_SUPPORTED];
    UBYTE *name = NULL;
    STATUS status = ERROR;

    EPGE_DBG(("InjectVoiceDataController_natStart: START fileName[0x%X]", fileName));

    if(fileName != 0)
    {
        name = &file_path[0];
        JavaStringToCUBYTEArray(env, fileName, file_path, MAX_FILE_LENGTH_SUPPORTED);
    }

    status = ENGAPIVRStartVoiceInjection(name);

    EPGE_DBG(("InjectVoiceDataController_natStart: END name[%s]", (name == NULL) ? "NULL" : name));

    return (jint)status;
}
#endif /* ENABLE_VOICE_INJECTION */



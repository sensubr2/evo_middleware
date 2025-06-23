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
*  Project Name        :  karaoke                                            *
*  Task/Module Name    :  Native part of micdevice Module                        *
*  File Name           :  natmicdevice.c                                         *
*  Author              :  briju mohan                                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functions to Java related with Mic device                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#include "type.h"

#ifdef FEATURE_PLUGGABLE_DEVICE
#if API >= 40
    #include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"

#include "natmicdevice.h"
#include "natdata.h"
#include "nds_comm.h"



/* For application state change callbacks */
static jobject      f_PitchInfoCallbackObj            = 0;
static NAT_METHOD f_PitchInfoCallbackMeth          = NULLVAL;
static NatEnv* gEnv = NULL;

/*******************************************************************************
*
* Function Name : NATMICDEVICE_natSetMicSensitivity
* Description      : native method to set the Mic sensitivity in dB
*
* Parameters      :IN : env       - Run time environment
*                       :IN : thisClass - class
*                       :IN : deviceId  - device id of the PCM player
*                       :IN : micSensitivity  - sensitivity value to be set
*
* Returns           : NAT_TRUE/NAT_FALSEdepending on the status.
*
*******************************************************************************/
NATEXPORT jboolean NATCALL NATMICDEVICE_natSetMicSensitivity(NatEnv* env, jclass thisClass, jint deviceId, jint micSensitivity)
{
    STATUS status = ERROR;

    status = APISetSoundDeviceSilenceThreshold (deviceId, (BYTE)micSensitivity);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;

}




/*******************************************************************************
*
* Function Name : NATMICDEVICE_natSetPitchInfoHandlerCallback
* Description      : native method to register for the asynchronous pitch information
*
* Parameters      :IN : env       - Run time environment
*                       :IN : thisClass - class
*                       :IN : jObjAppCallBack  - callback objects
*
* Returns           : NAT_TRUE/NAT_FALSEdepending on the status.
*
*******************************************************************************/
NATEXPORT void NATCALL NATMICDEVICE_natSetPitchInfoHandlerCallback(NatEnv* env, jclass thisClass, jobject jObjAppCallBack)
{
    NAT_CLASSREF clsp       = NULLVAL;
    i16 firstMethodIndx = 0;

    if ((env == NULL) || (jObjAppCallBack == 0))
    {
        if( f_PitchInfoCallbackObj!= 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_PitchInfoCallbackObj);
        }
        f_PitchInfoCallbackObj              = 0;
        f_PitchInfoCallbackMeth             = NULLVAL;

    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjAppCallBack);
        if(clsp != NULLVAL)
        {
            f_PitchInfoCallbackObj      = jObjAppCallBack;

#ifndef FEATURE_STANDARD_JNI
	    firstMethodIndx = clsp->first_method_index;
#endif

            f_PitchInfoCallbackMeth     = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifypitchInformation", "(I)V");
            NAT_SET_PERSIST_OBJECT(env, f_PitchInfoCallbackObj);

            gEnv = env;
        }
    }
}


/*******************************************************************************
*
* Function Name : MicEventHandler
* Description      : method to notify the pitch information
*
* Parameters      :IN : event       - event recieved from core
*                       :IN : payload    - data specific to an event
*
* Returns           : OK
*
*******************************************************************************/
STATUS MicEventHandler(ULONG event, void *payload)
{
    switch(event)
    {
        case EV_SOUND_PITCH_INFO:
            {
                if(payload != NULL)
                {
                    PL_SOUND_PITCH_INFO* pitch_info = (PL_SOUND_PITCH_INFO*)payload;

                    if (f_PitchInfoCallbackMeth!= NULLVAL)
                    {
                            /* Call the callback method of the object registered earlier */
                            CALL_VOID_METHOD_NPARAMS( gEnv,
                                                                                f_PitchInfoCallbackMeth,
                                                                                f_PitchInfoCallbackObj,
                                                                                0,   /* refs mask */
                                                                                1,   /* num params */
                                                                                pitch_info->pitch);
                    }
                }
            }
            break;

        default:
        break;
    }

    return OK;
}




/* Called by platform code on shutdown */
void com_nds_core_pluggable_micdevice_shutdown( void )
{

   f_PitchInfoCallbackObj      = 0;
   f_PitchInfoCallbackMeth     = NULLVAL;
   gEnv = NULL;
 }

#endif/* FEATURE_PLUGGABLE_DEVICE */

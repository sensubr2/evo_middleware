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
*  Project Name        :  PiP                                                 *
*  Task/Module Name    :  Native part of player context                       *
*  File Name           :  natplayercontext.c                                  *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with context in JNI               *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
/* System common headers */
#include "type.h"

#ifdef FEATURE_CONTEXT_SUPPORT
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "context.h"
#include "switchback.h"
#include "transportstream.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "com_nds.h"
#include "natutil.h"
#include "natlocator.h"
#include "natplayercontext.h"
#include "nds_comm.h"
#include "natvideoguard.h"

static NatEnv *f_env = NULL;

static jobject   f_player_context_callback_obj = 0;
static NAT_METHOD f_player_context_callback_method = NULLVAL;

static jobject   f_context_swap_callback_obj = 0;
static NAT_METHOD f_context_swap_callback_method = NULLVAL;

static STATUS coreComponentStatusToJavaComponentStatus(COMPONENT_STATUS coreComponentStatus, NAT_COMPONENT_STATUS *javaComponentStatus);
static STATUS javaComponentTypeToStreamComponentType(NAT_COMPONENT_TYPE javaComponentType, XULONG *coreComponentType);

static STATUS
    SerialisePlayerContextArrayObject(NatEnv *env, jint contextCount,
            CONTEXT_ID* context_id_list, jobject jplayerContextArrayObj);

static STATUS
    DeSerialiseRectangleObject(NatEnv *env, WINDOW *window, jobject jRectangleObj);

static STATUS
    SerialisePlayerObject(NatEnv *env, jint jContextID, XCONNECTION xconn, jobject jPlayerObj);

static STATUS
    SerialiseStreamStateEventObject(NatEnv *env, STREAM_TYPE stream_type,
                STREAM_STATE stream_state, jobject jStreamStateEventObj);

static STATUS
    SerialiseTuneStatusEventObject(NatEnv *env, TUNE_STATE tunestate,
                            jobject jTuneStatusEventObj);

static STATUS
    SerialiseSignalStatusEventObject(NatEnv *env, TUNING_STATUS tuning_status,
                            jobject jSignalStatusEventObj);

static STATUS
    SerialiseViewingStatusEventObject(NatEnv *env,
                VIDEOGUARD_CA_STATUS *ca_status, jobject jViewingStatusEventObj);

static STATUS
    SerialiseBlockedChannelStatusEventObject(NatEnv *env,
                    ULONG message_number, jobject jBlockedChannelStatusEventObj);

static STATUS
    SerialisePurchaseStatusEventObject(NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status, jobject jStatusEventObj);

static STATUS
    SerialiseVideoGuardMessageObject(NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status,jobject jVideoGuardMessage);

static STATUS
    SerialiseComponentStatusEventObject(NatEnv *env, jint jComponentType,
            XULONG component_status, jobject jComponentStatusEventObj);

static STATUS
    SerialiseUnknowCASStatusEventObject(NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status, jobject jViewingStatusEventObj);

static void
    NotifyJava_PlayerContextEvent(CONTEXT_ID context_id, ULONG event_type);

static void
    NotifyJava_ContextSwapStatusEvent(ULONG status);

static STATUS DeSerialiseTuneParams(_in_ NatEnv *env,_in_ jobject jTuneParams,
    _out_ EPG_TUNE_PARAMS *tune_params);

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
static STATUS DeSerialiseAddOnRequest(_in_ NatEnv *env,_in_ jobject jObjAddOnRequest,
    _out_ ADD_ON_REQUEST *add_on_request);
#endif

/************** Registration of Application for Callbacks **********************/
NATEXPORT void NATCALL
    NATPLAYERCONTEXT_natSetSwapCallBack(NatEnv *env, jobject jObjThis,
                                jobject jSwapHandlerObj)
    {
        NAT_CLASSREF clsp = NULL;
        i16 firstMethodIndx = 0;

        if (0 == jSwapHandlerObj)
        {
            ENGAPIContextRegisterPlayerContextSwapHandler(NULL);
            if (f_context_swap_callback_obj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_context_swap_callback_obj);
                f_context_swap_callback_obj = 0;
            }
            f_context_swap_callback_method = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jSwapHandlerObj);
            if (NULLVAL != clsp)
            {
                f_context_swap_callback_obj = jSwapHandlerObj;
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                f_context_swap_callback_method = NAT_GET_METHOD(env, clsp,
                        firstMethodIndx, "swapEvent", "(I)V");
                f_context_swap_callback_obj = NAT_SET_PERSIST_OBJECT(env, f_context_swap_callback_obj);
                f_env = env;

                ENGAPIContextRegisterPlayerContextSwapHandler(NotifyJava_ContextSwapStatusEvent);
            }
        }
    }
/************** Application direct Call **********************/
NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetNumberOfContexts(NatEnv *env, jobject jObjThis)
    {
        jint ret = 0;
        USHORT no_of_contexts = 0;

        if ((0 != jObjThis))
        {
            if (OK == ENGAPIContextGetNumberOfContexts(&no_of_contexts))
            {
                ret = (jint)(no_of_contexts);
            }
        }
        return ret;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetPlayerContextArray(NatEnv *env, jobject jObjThis,
                jobjectArray jplayerContextArrayObj)
    {
        USHORT no_of_contexts = 0;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        STATUS status = ERROR;

        if (0 != jplayerContextArrayObj)
        {
            status = ENGAPIStreamStateGetAppContextsList(context_id_list, &no_of_contexts);
        }
        if (OK == status)
        {
            status = SerialisePlayerContextArrayObject(env, no_of_contexts,
                                context_id_list, jplayerContextArrayObj);
        }

        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jboolean NATCALL
    NATPLAYERCONTEXT_natIsValidContextID(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        BOOLEAN is_valid = FALSE;
        jint ret = NAT_FALSE;

        if ((OK == ENGAPIContextIsValid((CONTEXT_ID)jContextID, &is_valid)) && (TRUE == is_valid))
        {
            ret = NAT_TRUE;
        }

        return ret;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natSelect(NatEnv *env, jobject jObjThis, jobject jObjLocator,
                jint jContextID, jobject jObjTuneStatus, jobject jObjConflictHandle,
                jobject jTuneParams, jobject jObjAddOnRequest)
    {
        XSTATUS         xstatus             = XSTATUS_ERROR;
        STATUS          status              = ERROR;
        jint            jRet                = JNI_ERROR;
        NAT_INT_OBJREF  jTuneStatus         = NULLVAL;
        NAT_INT_OBJREF  jConflict           = NULLVAL;
        LOCATOR         locator             = {0};
        XULONG          conf_handle         =  0;
        TUNE_STATE      tune_state          = TUNE_STATE_NONE;
        EPG_TUNE_PARAMS tune_param          = {0};
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
        ADD_ON_REQUEST  add_on_request      = {{0}};
#endif
        if ((0 != jObjLocator) && (0 != jObjTuneStatus) && (0 != jObjThis)
             && (jTuneParams != 0) && (jObjAddOnRequest != 0))
        {
            /*  Deserialise the Locator Object to get the native LOCATOR ref    */
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator,
                &locator);
            status |= DeSerialiseTuneParams(env, jTuneParams, &tune_param);
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            status |= DeSerialiseAddOnRequest(env, jObjAddOnRequest, &add_on_request);
#endif
            if (OK == status)
            {
                /* XTV Event locator is not handled as of now*/
                if (LOCATOR_TYPE_XTV_EVENT != locator.loc_type)
                {
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
                      /*If playback is implemented in PIP , Then below api
                        must be called for playback also */
                      ENGAPISwitchBackSetParams((CONTEXT_ID)jContextID, &locator,
                        &add_on_request.switch_back_attrubute);
#endif

                    /*Enabling force tune*/
                    tune_param.force_tune = TRUE;
                    /* If the locator is a DVB service or TS service, call live tune */
                     xstatus = ENGAPIStreamStateLiveTune (&locator, &conf_handle, tune_param.force_tune,
                    &tune_state, TRUE, (CONTEXT_ID)jContextID);


                    if (XSTATUS_NOT_AVAILABLE == xstatus)
                    {
                        /* failed to tune so update the conflict handle */
                        jConflict = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjConflictHandle);
                        if (jConflict != NULLVAL)
                        {
                            NAT_SET_INT(env, jConflict, value, conf_handle);
                        }
                    }
                }
                jRet = (jint)xstatus;
                if (XSTATUS_OK == xstatus)
                {
                    /* Filling the Success state of the tune */
                    jTuneStatus = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjTuneStatus);
                    if (jTuneStatus != NULLVAL)
                    {
                        NAT_SET_INT(env, jTuneStatus, value, tune_state);
                    }
                }
                else if (ILLEGAL_FEATURE == xstatus)
                {
                    jRet = JNI_PARAM_ERROR;
                }
                else if (XSTATUS_ERROR == jRet)
                {
                    jRet = JNI_ERROR;
                }
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetLocator(NatEnv *env, jobject jObjThis,
                jint jContextID, jobject jObjEventLocator)
    {
        jint    jRet    =   JNI_ERROR;
        XSTATUS  xstatus  =   XSTATUS_ERROR;
        STATUS status = OK;
        LOCATOR locator =   {0};

        if (0 != jObjEventLocator)
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderLocatorEx((CONTEXT_ID)jContextID, &locator);
            if ((XSTATUS_OK == xstatus) && (LOCATOR_TYPE_XTV_EVENT != locator.loc_type))
            {
                 status = ENGAPIDvbEimGetCurrentEventInfo(&locator);
            }
            if ((XSTATUS_OK == xstatus) && (OK == status))
            {
                 status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jObjEventLocator, &locator);
                if (status == OK)
                {
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }


NATEXPORT jint NATCALL
Java_com_nds_core_epg_playercontext_PurchaseStatusCurrentEventImpl_natGetLocator(NatEnv *env, jobject jObjThis,
			jint jContextID, jobject jObjEventLocator)
{
	jint	jRet	=	JNI_ERROR;
	XSTATUS  xstatus  =   XSTATUS_ERROR;
	STATUS status = OK;
	LOCATOR locator =	{0};

	if (0 != jObjEventLocator)
	{
		xstatus = ENGAPIStreamStateGetCurrentDecoderLocatorEx((CONTEXT_ID)jContextID, &locator);
		if ((XSTATUS_OK == xstatus) && (LOCATOR_TYPE_XTV_EVENT != locator.loc_type))
		{
			 status = ENGAPIDvbEimGetCurrentEventInfo(&locator);
		}
		if ((XSTATUS_OK == xstatus) && (OK == status))
		{
			 status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jObjEventLocator, &locator);
			if (status == OK)
			{
				jRet = JNI_OK;
			}
		}
	}
	return jRet;
}


NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natStop(NatEnv *env, jobject jObjThis, jint jContextID, jint jXConn)
    {
        jint    jRet    =   JNI_ERROR;

        if (jXConn != XCONNECTION_INVALID)
        {
            if (XSTATUS_OK == ENGAPIStreamStateStopDecoderEx((CONTEXT_ID)jContextID))
            {
                jRet = JNI_OK;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natIsPrimary(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        STATUS status = ERROR;
        BOOLEAN is_primary = FALSE;
        jint ret = NAT_FALSE;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)jContextID, &is_primary);
        if ((OK == status) && (TRUE == is_primary))
        {
            ret = NAT_TRUE;
        }

        return ret;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natSetVideoOutputWindow(NatEnv *env, jobject jObjThis,
            jint jContextID, jobject jRectangleObj)
    {
        STATUS status = ERROR;
        WINDOW window = {0};

        if (0 != jRectangleObj)
        {
            status = DeSerialiseRectangleObject(env, &window, jRectangleObj);
            if (OK == status)
            {
                status = ENGAPIContextSetVideoOutputWindow((CONTEXT_ID)jContextID, &window);
            }
        }
        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }


NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natSetZorderPIPOverOSD(NatEnv *env, jobject jObjThis,
            jint jContextID, jboolean jEnable)
    {
        STATUS status = ERROR;
		status = ENGAPIContextPrioritisePipVideoPlane((CONTEXT_ID)jContextID, (BOOLEAN)jEnable);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }



NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natEnableVideoPlane(NatEnv *env, jobject jObjThis,
            jint jContextID, jboolean jEnable)
    {
        STATUS status = ERROR;

        status = ENGAPIContextEnableVideoPlane((CONTEXT_ID)jContextID, (BOOLEAN)jEnable);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jboolean NATCALL
    NATPLAYERCONTEXT_natIsVideoPlaneEnabled(NatEnv *env, jobject jObjThis,
            jint jContextID)
    {
            STATUS status = ERROR;
            BOOLEAN enabled = FALSE;
            jboolean jEnabled = NAT_FALSE;

            status = ENGAPIContextIsVideoPlaneEnabled((CONTEXT_ID)jContextID, &enabled);
            if ((OK == status) && (TRUE == enabled))
            {
                jEnabled = NAT_TRUE;
            }

            return jEnabled;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetPlayer(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        XCONNECTION xconnection = XCONNECTION_INVALID;
        STATUS status = ERROR;

        if ((0 != jObjThis) &&
            (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)jContextID, &xconnection, NULL)))
        {
            status = SerialisePlayerObject(env, jContextID, xconnection, jObjThis);
        }

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLAYERCONTEXT_natOverrideUserRestrictions(NatEnv *env, jobject jObjThis,
    jint jContextID, jint jUserRestrictions)
{
    STATUS status = ERROR;

    status = ENGAPIContextOverrideViewingRestrictions((CONTEXT_ID)jContextID, (ULONG)jUserRestrictions);

    return ((OK ==status) ? JNI_OK : JNI_ERROR);
}

NATEXPORT void NATCALL
    NATPLAYERCONTEXT_natSetPlayerContextCallback(NatEnv *env, jobject jObjThis,
                    jobject jPlayerContextStatusHandlerObj)
    {
        NAT_CLASSREF clsp = NULL;
        i16 firstMethodIndx = 0;

        if ((NULL == env) || (0 == jPlayerContextStatusHandlerObj))
        {
            ENGAPIContextRegisterPlayerContextHandler(NULL);
            if (f_player_context_callback_obj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_player_context_callback_obj);
                f_player_context_callback_obj = 0;
            }
            f_player_context_callback_method = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jPlayerContextStatusHandlerObj);
            if (NULLVAL != clsp)
            {
                f_player_context_callback_obj = jPlayerContextStatusHandlerObj;
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                f_player_context_callback_method = NAT_GET_METHOD(env, clsp,
                        firstMethodIndx, "event", "(II)V");
                f_player_context_callback_obj = NAT_SET_PERSIST_OBJECT(env, f_player_context_callback_obj);
                f_env = env;

                ENGAPIContextRegisterPlayerContextHandler(NotifyJava_PlayerContextEvent);
            }
        }
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetStreamStateEvent(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        STREAM_EVENT stream_event = {STREAM_TYPE_NONE, STREAM_STATE_NONE, 0};
        STATUS status = ERROR;

        status = ENGAPIStreamStateGetLastStreamStateStatus((CONTEXT_ID)jContextID, &stream_event);
        status |= SerialiseStreamStateEventObject(env, stream_event.streamType, stream_event.newStreamState, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetTuneStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        TUNE_STATE tune_state = TUNE_STATE_NONE;
        STATUS status = ERROR;

        status = ENGAPIStreamStateGetTuneStatus((CONTEXT_ID)jContextID, &tune_state);
        status |= SerialiseTuneStatusEventObject(env, tune_state, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetSignalStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        TUNING_STATUS tuning_status = TUNING_STATUS_NOT_AVAILABLE;
        STATUS status = ERROR;

        status = ENGAPITransportStreamGetContextTuningStatus((CONTEXT_ID)jContextID,&tuning_status);
        status |= SerialiseSignalStatusEventObject(env, tuning_status, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

/*****************************************************************************
*
* Function Name : coreComponentStatusToJavaComponentStatus
* Description   : Converts a Core component status to an equivalent Java value
*                 from the com.nds.epg.playercontext.ComponentStatusEvent class.  The following
*                 Java values are supported:
*
*                 ComponentStatusEvent.RUNNING_STATUS_ERROR      (0)
*                 ComponentStatusEvent.RUNNING_STATUS_WAITING (2)
*                 ComponentStatusEvent.RUNNING_STATUS_TIMEOUT   (3)
*                 ComponentStatusEvent.RUNNING_STATUS_OK   (4)
*
* Parameters    : IN  : coreComponentStatus - Core component status to convert
*                 OUT : javaComponentStatus - equivalent Java value
* Changes       :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS coreComponentStatusToJavaComponentStatus(COMPONENT_STATUS coreComponentStatus,
                                             NAT_COMPONENT_STATUS *javaComponentStatus)
{
    STATUS status = OK;

    switch(coreComponentStatus)
    {
        case CS_RUNNING:
            *javaComponentStatus = RUNNING_STATUS_OK;
            break;

        case CS_AWAITING_CW_VALID:
        case CS_WAITING_RUNNING:
            *javaComponentStatus = RUNNING_STATUS_WAITING;
            break;

        case CS_NOT_RUNNING:
        case CS_DESCRAMBLE_FAIL:
            *javaComponentStatus = RUNNING_STATUS_ERROR;
            break;
        case CS_RUNNING_TIMEOUT:
            *javaComponentStatus = RUNNING_STATUS_TIMEOUT;
            break;
        default:
            status = ERROR;
            break;

    }
    return status;
}

/*****************************************************************************
*
* Function Name : javaComponentTypeToStreamComponentType
* Description   : Converts a Java component type to an equivalent Core value
*                 com.nds.epg.playercontext.ComponentStatusEvent
*
*
* Parameters    : IN  : javaComponentType
*                 OUT : coreComponentType - equivalent Core value.
*
* Changes       :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS javaComponentTypeToStreamComponentType(NAT_COMPONENT_TYPE javaComponentType, XULONG *coreComponentType)
{
    STATUS status = OK;

    switch(javaComponentType)
    {
        case COMPONENT_TYPE_VIDEO:
            *coreComponentType = CA_STREAM_TYPE_VIDEO_MASK;
            break;

        case COMPONENT_TYPE_AUDIO:
            *coreComponentType = CA_STREAM_TYPE_AUDIO_MASK;
            break;

        case COMPONENT_TYPE_DSMCC:
            *coreComponentType = CA_STREAM_TYPE_DSMCC_MASK;
            break;

        case COMPONENT_TYPE_DATA:
            *coreComponentType = CA_STREAM_TYPE_LOWSPEED_MASK;
            break;

        case COMPONENT_TYPE_SUBTITLES:
            *coreComponentType = CA_STREAM_TYPE_SUBTITLES_MASK;
            break;

        case COMPONENT_TYPE_TELETEXT:
            *coreComponentType = CA_STREAM_TYPE_TELETXT_MASK;
            break;

        default:
            status = ERROR;
            break;
    }
    return status;
}

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetComponentStatus(NatEnv *env, jobject jObjThis,
                                    jint jContextID, jint jComponentType)
    {
        XULONG component_status = 0;
        jint j_component_status = 0 ;
        XULONG component_type = 0;
        STATUS status = ERROR;

        status = javaComponentTypeToStreamComponentType((NAT_COMPONENT_TYPE)jComponentType,&component_type) ;
        if (status == OK)
        {
            status = ENGAPIStreamGetCurrentComponentStatus((CONTEXT_ID)jContextID, component_type,
                                &component_status);
            if (OK == coreComponentStatusToJavaComponentStatus((COMPONENT_STATUS)component_status,(NAT_COMPONENT_STATUS*)&j_component_status))
            {
                status |= SerialiseComponentStatusEventObject(env, jComponentType, j_component_status, jObjThis);
            }
        }

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetViewingStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        VIDEOGUARD_CA_STATUS ca_status = {0};
        STATUS status = ERROR;

        status = ENGAPIVideoguardGetCAStatus((CONTEXT_ID)jContextID, &ca_status);
        status |= SerialiseViewingStatusEventObject(env, &ca_status, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetComponentViewingProblem(NatEnv *env,jobject jobjectThis,
                        jint jContextID, jint jcomponentType, jobject jViewingProblem)
    {
        jint        ret                 = JNI_ERROR;
        ULONG       viewing_problem     = 0;
        NAT_INT_OBJREF jViewingProblemRef = NULLVAL;

        if ((0 != jViewingProblem) && (OK == ENGAPIVideoguardGetComponentViewingProblem((CONTEXT_ID)jContextID,
                                (ULONG)jcomponentType, &viewing_problem)))
        {
            jViewingProblemRef = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jViewingProblem);
            if(NULLVAL != jViewingProblemRef)
            {
                NAT_SET_INT(env, jViewingProblemRef, value, viewing_problem);
                ret = JNI_OK;
            }
        }
        return ret;
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetUnknowCASStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        VIDEOGUARD_CA_STATUS ca_status = {0};
        STATUS status = ERROR;

        status = ENGAPIVideoguardGetCAStatus((CONTEXT_ID)jContextID, &ca_status);
        status |= SerialiseUnknowCASStatusEventObject(env, &ca_status, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetBlockedStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        VIDEOGUARD_CA_STATUS ca_status = {0};
        STATUS status = ERROR;

        status = ENGAPIVideoguardGetCAStatus((CONTEXT_ID)jContextID, &ca_status);
        status |= SerialiseBlockedChannelStatusEventObject(env, ca_status.msg_number, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetPurchaseStatus(NatEnv *env, jobject jObjThis, jint jContextID)
    {
        VIDEOGUARD_CA_STATUS ca_status = {0};
        STATUS status = ERROR;

        status = ENGAPIVideoguardGetCAStatus((CONTEXT_ID)jContextID, &ca_status);
        status |= SerialisePurchaseStatusEventObject(env, &ca_status, jObjThis);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natSwapContext(NatEnv *env, jobject jObjThis,
                        jint jContextID1, jint jContextID2)
    {
        jint ret = JNI_ERROR;
        STATUS status = ERROR;

        if (NULL != env)
        {
           status = ENGAPIContextSwapContext((CONTEXT_ID)jContextID1, (CONTEXT_ID)jContextID2);

            if (OK == status)
            {
                ret = JNI_OK;
            }
            else if (STREAM_TRANSITION_IN_PROGRESS == status)
            {
                ret = STREAM_TRANSITION_IN_PROGRESS;
            }
        }
        return ret;
    }

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
NATEXPORT jint NATCALL NATPLAYERCONTEXT_natGetSwitchBackService(NatEnv* env, jclass thisClass,
    jint jContextID, jint servType, jobject jObjServLoc)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};

    if (jObjServLoc)
    {
        status = ENGAPISwitchBackGetService((CONTEXT_ID)jContextID, (ULONG)servType, &locator);
        if (status == OK)
        {
           status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjServLoc, &locator);
        }
    }

    return (status == OK)? JNI_OK: JNI_ERROR;
}

#endif/*FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE*/

NATEXPORT jint NATCALL
    NATPLAYERCONTEXT_natGetHighestPriorityVideoguardMessage(NatEnv *env,jobject jObjThis, jint jContextID , jobject jVideoGuardMessageObj)
    {
        STATUS status = ERROR;
        VIDEOGUARD_CA_STATUS ca_status = {0};

        status = ENGAPIVideoguardGetCAStatus((CONTEXT_ID)jContextID,&ca_status);
        status |= SerialiseVideoGuardMessageObject(env, &ca_status, jVideoGuardMessageObj);

        return ((OK ==status) ? JNI_OK : JNI_ERROR);
    }

void com_nds_core_epg_playercontext_shutdown(void)
{
    f_player_context_callback_obj = 0;
    f_player_context_callback_method = NULLVAL;
    f_context_swap_callback_obj = 0;
    f_context_swap_callback_method = NULLVAL;
    f_env = NULL;
    ENGAPIContextRegisterPlayerContextHandler(NULL);
    ENGAPIContextRegisterPlayerContextSwapHandler(NULL);
}

/********* STATIC METHODS ************/
static STATUS
    SerialisePlayerContextArrayObject(NatEnv *env, jint contextCount,
            CONTEXT_ID* context_id_list, jobject jplayerContextArrayObj)
    {
        JNI_PLAYER_CONTEXT_OBJREF jPlayerContextObjRef = NULLVAL;
        UBYTE array_length = 0;
        UBYTE context_index = 0;
        STATUS status = ERROR;

        if ((NULL != env) && (0 != jplayerContextArrayObj))
        {
            array_length = (UBYTE)NAT_GET_ARRAY_LEN(env, jplayerContextArrayObj);

            for (context_index = 0; ((context_index < array_length) && (context_index < contextCount)); context_index++)
            {
                jPlayerContextObjRef = (JNI_PLAYER_CONTEXT_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jplayerContextArrayObj, context_index));
                if (NULLVAL != jPlayerContextObjRef)
                {
                    NAT_SET_INT(env, jPlayerContextObjRef, contextID, (jint)(context_id_list[context_index]));
                    status = OK;
                }
            }
        }
        return status;
    }

static STATUS
    DeSerialiseRectangleObject(NatEnv *env, WINDOW *window, jobject jRectangleObj)
    {
        STATUS status = ERROR;
        JNI_RECTANGLE_OBJREF jRectangleObjRef = NULLVAL;

        jRectangleObjRef = (JNI_RECTANGLE_OBJREF)NAT_GET_OBJREF(env, jRectangleObj);
        if ((NULLVAL != jRectangleObjRef) && (NULL != window))
        {
            window->left = (USHORT)NAT_GET_INT(env,jRectangleObjRef,x);
            window->top = (USHORT)NAT_GET_INT(env, jRectangleObjRef, y);
            window->width = (USHORT)NAT_GET_INT(env, jRectangleObjRef, width);
            window->height = (USHORT)NAT_GET_INT(env, jRectangleObjRef, height);
            status = OK;
        }
        return status;
    }

static STATUS
    SerialisePlayerObject(NatEnv *env, jint jContextID, XCONNECTION xconn, jobject jPlayerObj)
    {
        STATUS status = ERROR;
        JNI_PLAYER_OBJREF jPlayerObjRef = NULLVAL;

        jPlayerObjRef = (JNI_PLAYER_OBJREF)NAT_GET_OBJREF(env,jPlayerObj);

        if (NULLVAL != jPlayerObjRef)
        {
            NAT_SET_INT(env,jPlayerObjRef,contextID,jContextID);
            NAT_SET_INT(env,jPlayerObjRef,xConnection,(jint)xconn);
            status = OK;
        }
        return status;
}

static STATUS
    SerialiseStreamStateEventObject(NatEnv *env, STREAM_TYPE stream_type,
                STREAM_STATE stream_state, jobject jStreamStateEventObj)
    {
        STATUS status = ERROR;
        JNI_STREAM_STATE_EVENT_OBJREF jStreamStateEventObjRef = NULLVAL;

        jStreamStateEventObjRef = (JNI_STREAM_STATE_EVENT_OBJREF)NAT_GET_OBJREF(env, jStreamStateEventObj);
        if (NULLVAL != jStreamStateEventObjRef)
        {
            NAT_SET_INT(env, jStreamStateEventObjRef, streamType, (jint)stream_type);
            NAT_SET_INT(env, jStreamStateEventObjRef, streamState, (jint)stream_state);
            status = OK;
        }

        return status;
    }

static STATUS
    SerialiseTuneStatusEventObject(NatEnv *env, TUNE_STATE tune_state,
                            jobject jTuneStatusEventObj)
    {
         STATUS status = ERROR;
         JNI_TUNE_STATUS_EVENT_OBJREF jTuneStatusEventObjRef = NULLVAL;

         jTuneStatusEventObjRef = (JNI_TUNE_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jTuneStatusEventObj);
         if (NULLVAL != jTuneStatusEventObjRef)
         {
             NAT_SET_INT(env, jTuneStatusEventObjRef, tuneStatus, (jint)tune_state);
             status = OK;
         }

         return status;
}

static STATUS
    SerialiseSignalStatusEventObject(NatEnv *env, TUNING_STATUS tuning_status,
                            jobject jSignalStatusEventObj)
    {
         STATUS status = ERROR;
         JNI_SIGNAL_STATUS_EVENT_OBJREF jSignalStatusEventObjRef = NULLVAL;

         jSignalStatusEventObjRef = (JNI_SIGNAL_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jSignalStatusEventObj);
         if (NULLVAL != jSignalStatusEventObjRef)
         {
             NAT_SET_INT(env, jSignalStatusEventObjRef, signalStatus, (jint)tuning_status);
             status = OK;
         }

         return status;
    }

static STATUS
    SerialiseComponentStatusEventObject(NatEnv *env, jint jComponentType,
                XULONG component_status, jobject jComponentStatusEventObj)
    {
        STATUS status = ERROR;
        JNI_COMPONENT_STATUS_EVENT_OBJREF jComponentStatusEventObjRef = NULLVAL;

        jComponentStatusEventObjRef = (JNI_COMPONENT_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jComponentStatusEventObj);

        if (NULLVAL != jComponentStatusEventObjRef)
        {
            NAT_SET_INT(env, jComponentStatusEventObjRef, componentType, jComponentType);
            NAT_SET_INT(env, jComponentStatusEventObjRef, componentStatus, (jint)component_status);
            status = OK;
        }

        return status;
    }

static STATUS
    SerialiseViewingStatusEventObject(NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status, jobject jViewingStatusEventObj)
    {
        STATUS status = ERROR;
        JNI_VIEWING_STATUS_EVENT_OBJREF jViewingStatusEventObjRef = NULLVAL;

        jViewingStatusEventObjRef = (JNI_VIEWING_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jViewingStatusEventObj);
        if (NULLVAL != jViewingStatusEventObjRef)
        {
			NAT_SET_INT(env, jViewingStatusEventObjRef, encryptionType, (jint)(ca_status->encryption_type));
            NAT_SET_INT(env, jViewingStatusEventObjRef, viewingProblem, (jint)(ca_status->viewing_problem));
            NAT_SET_INT(env, jViewingStatusEventObjRef, messageNumber, (jint)(ca_status->msg_number));
            NAT_SET_INT(env, jViewingStatusEventObjRef, viewingProbStreamComponentType, (jint)(ca_status->ca_viewing_problem_stream_type));

            if(INVALID_COMPONENT_TYPE != ca_status->ca_component_viewing_status.ca_current_secondary_component)
            {
                NAT_SET_INT(env, jViewingStatusEventObjRef, secondaryViewingProblem,        \
                    (jint)ca_status->ca_component_viewing_status.comp_viewing_problem.ca[0][ca_status->ca_component_viewing_status.ca_current_secondary_component]);
            }

            status = OK;
        }

        return status;
    }

static STATUS
    SerialiseUnknowCASStatusEventObject(NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status, jobject jUnknownCASEventObj)
    {
        STATUS status = ERROR;
        jintArray jtempCAIds = 0;
        JNI_UNKNOWN_CAS_EVENT_OBJREF jUnknownCASEventObjRef = NULLVAL;

        if ((0 != jUnknownCASEventObj) && (ca_status->number_of_unknown_ca_system_id > 0))
        {
            jtempCAIds = JavaIntArrayFromCShortArray(env, ca_status->unknown_ca_system_id,ca_status->number_of_unknown_ca_system_id);
            jUnknownCASEventObjRef = (JNI_UNKNOWN_CAS_EVENT_OBJREF) NAT_GET_OBJREF(env, jUnknownCASEventObj);
            if (NULLVAL != jUnknownCASEventObjRef)
            {
            	NAT_SET_INT(env, jUnknownCASEventObjRef, encryptionType, (jint)ca_status->encryption_type);
                NAT_SET_OBJECT(env, jUnknownCASEventObjRef, unknownCASystemIDs,"[I",jtempCAIds);
                status = OK;
            }
        }
        return status;
    }

static STATUS
    SerialiseBlockedChannelStatusEventObject(NatEnv *env,
                    ULONG message_number, jobject jBlockedChannelStatusEventObj)
    {
        STATUS status = ERROR;
        JNI_BLOCKED_CHANNEL_STATUS_EVENT_OBJREF jBlockedChannelStatusEventObjRef = NULLVAL;

        jBlockedChannelStatusEventObjRef  = (JNI_BLOCKED_CHANNEL_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jBlockedChannelStatusEventObj);

        if (NULLVAL != jBlockedChannelStatusEventObjRef)
        {
            NAT_SET_INT(env, jBlockedChannelStatusEventObjRef, messageNumber, (jint)message_number);
            status = OK;
        }
        return status;
    }

static STATUS
    SerialisePurchaseStatusEventObject( NatEnv *env,
                    VIDEOGUARD_CA_STATUS *ca_status, jobject jStatusEventObj)
    {
        STATUS status = ERROR;
        jobject purchaseStatusObj = 0;
        JNI_PURCHASE_STATUS_REF jPurchaseStatus = NULLVAL ;
        JNI_PURCHASE_STATUS_EVENT_OBJREF jStatusEventObjRef = NULLVAL;

        jStatusEventObjRef  = (JNI_PURCHASE_STATUS_EVENT_OBJREF)NAT_GET_OBJREF(env, jStatusEventObj);

        if (NULLVAL != jStatusEventObjRef)
        {
            purchaseStatusObj = (NAT_GET_OBJECT(env, jStatusEventObjRef, purchaseStatus, "Lcom/nds/epg/videoguard/PurchaseStatus;"));

            jPurchaseStatus = ( JNI_PURCHASE_STATUS_REF ) NAT_GET_OBJREF(env, purchaseStatusObj);
            if ( jPurchaseStatus != 0 )
            {
                NAT_SET_INT(env, jPurchaseStatus, purchaseStatus, (jint)(ca_status->is_purchasable) );
            }
            NAT_SET_INT(env, jStatusEventObjRef, encryptionType, (jint)(ca_status->encryption_type));
            NAT_SET_INT(env, jStatusEventObjRef, messageNumber, (jint)(ca_status->msg_number));
            status = OK;
        }
        return status;
    }

static STATUS SerialiseVideoGuardMessageObject(NatEnv *env, VIDEOGUARD_CA_STATUS *ca_status, jobject jVideoGuardMessageObj)
{
    STATUS status = ERROR;
    JNI_VIDEOGUARD_MESSAGE_OBJREF jVideoguardMessageObjRef = NULLVAL;

    jVideoguardMessageObjRef  = (JNI_VIDEOGUARD_MESSAGE_OBJREF)NAT_GET_OBJREF(env, jVideoGuardMessageObj);

    if (NULLVAL != jVideoguardMessageObjRef)
    {
        NAT_SET_INT(env, jVideoguardMessageObjRef, messageNumber, (jint)ca_status->msg_number);
        status = OK;
    }
    return status;
}


static void
    NotifyJava_PlayerContextEvent(CONTEXT_ID context_id, ULONG event_type)
    {
        if(f_player_context_callback_method != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(f_env, f_player_context_callback_method,
                                                    f_player_context_callback_obj,
                                                    0, /* refs mask */
                                                    2, /* Number of parameters passed */
                                                    (jint)context_id,
                                                    (jint) event_type);
        }
    }

static void
    NotifyJava_ContextSwapStatusEvent(ULONG swap_status)
    {
        if(f_context_swap_callback_method != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(f_env, f_context_swap_callback_method,
                                                            f_context_swap_callback_obj,
                                                            0, /* refs mask */
                                                            1, /* Number of parameters passed */
                                                            (jint) swap_status);
        }
    }

static STATUS DeSerialiseTuneParams(_in_ NatEnv *env,_in_ jobject jTuneParams,
    _out_ EPG_TUNE_PARAMS *tune_params)
{
    STATUS status = ERROR;
    JNI_TUNE_PARAMS_OBJREF jni_tune_params = NULLVAL;

    jni_tune_params = (JNI_TUNE_PARAMS_OBJREF)NAT_GET_OBJREF(env, jTuneParams);
    if (jni_tune_params != NULLVAL)
    {
        tune_params->force_tune = (BOOLEAN)NAT_GET_INT(env, jni_tune_params, forceTune);
        status = OK;
    }
    return status;
}

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
static STATUS DeSerialiseAddOnRequest(_in_ NatEnv *env,_in_ jobject jObjAddOnRequest,
    _out_ ADD_ON_REQUEST *add_on_request)
{
    STATUS status = ERROR;
    jobject jSwicthBackAttribute = 0;
    jobject jObjLocator = 0;
    JNI_ADD_ON_REQUEST_OBJREF jni_add_on_request = NULLVAL;
    JNI_SWITCH_BACK_ATTRIBUTE_OBJREF jni_switch_back_attribute = NULLVAL;

    jni_add_on_request = (JNI_ADD_ON_REQUEST_OBJREF)NAT_GET_OBJREF(env, jObjAddOnRequest);
    if (jni_add_on_request != NULLVAL)
    {
        jSwicthBackAttribute = NAT_GET_OBJECT(env, jni_add_on_request, switchBackAttribute,
            "[Lcom/nds/epg/playercontext/SwitchBackAttribute;");
        if (jSwicthBackAttribute != 0)
        {
            jni_switch_back_attribute = (JNI_SWITCH_BACK_ATTRIBUTE_OBJREF)NAT_GET_OBJREF(env, jSwicthBackAttribute);
            jObjLocator = NAT_GET_OBJECT(env, jni_switch_back_attribute, servLoc, "[Lcom/nds/epg/appbase/Locator;");
            if (jObjLocator != 0)
            {
                status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator,
                    &(add_on_request->switch_back_attrubute.src_loc));
            }
        }
        else
        {
            /* Application has not set the valid parameter*/
            status = OK;
        }
    }
    return status;
}
#endif /*FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE*/
#endif /* FEATURE_CONTEXT_SUPPORT */


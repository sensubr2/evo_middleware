/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  FCZ                                                 *
*  Task/Module Name    :  context                                             *
*  File Name           :   Prediction.c                                       *
*  Author              :  DBS                                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with FCZ feature                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include <stdlib.h>
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "apicontext.h"
#include "locator.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apierror.h"

/* Nvram */
#include "memcfg.h"

/* added for x86 */
#ifdef GCC_X86_BUILD
#include "nvcfg_project.h"
#endif

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"
/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "stream.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"
#include "parental.h"
#include "videoguard.h"

#include "prediction.h"
#include "context.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_PREDICTION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define IN_PROGRESS 2

typedef enum
_CONTEXT_EVENT_TYPE
{
    CONTEXT_STREAM_STATE_EVENT,
    CONTEXT_VG_EVENT
}CONTEXT_EVENT_TYPE;

typedef union
_CONTEXT_EVENTS
{
     STREAM_EVENT streamStateEvent;
}CONTEXT_EVENTS;

typedef struct
_PREDICTION_CONTEXT_EVENTS
{
    CONTEXT_EVENT_TYPE eventType;
    CONTEXT_EVENTS eventPayload;
    struct _PREDICTION_CONTEXT_EVENTS *next;
}PREDICTION_CONTEXT_EVENTS;

typedef struct
_PREDICTION_CONTEXT_INFO
{
    LOCATOR srcLocator;
    CONTEXT_ID contextID;
    USHORT available ;
    PREDICTION_CONTEXT_EVENTS *predictionContextEvents;
} PREDICTION_CONTEXT_INFO;



static PREDICTION_CONTEXT_INFO f_prediction_contexts[MAX_PREDICTION_CONTEXTS_ALLOWED] ;
static PREDICTION_CONTEXT_INFO f_prediction_contexts_pending[MAX_PREDICTION_CONTEXTS_ALLOWED] ;
static PREDICTION_CONTEXT_EVENTS * f_cached_context_eventlist_ptr = NULL;
static CONTEXT_ID f_cached_contextID = CONTEXT_ID_INVALID;
static USHORT is_context_init = FALSE;


static STATUS GetContextIndex(_in_ CONTEXT_ID context_id, _out_ USHORT *context_index);
static void CloseContext(_in_ USHORT context_index);
static STATUS HandleStreamEvent(_in_ CONTEXT_ID context_id,_in_ STREAM_EVENT stream_event);
static void CheckAvailableContextsForTuning(_in_out_  LOCATOR *srcLocatorList , USHORT listSize);
static XSTATUS  TuneToPredictedService(LOCATOR *srcLocator);
static void CacheStreamEvents(_in_ USHORT context_index , _in_ STREAM_EVENT stream_event);
static void NotifyContextEvents(void);
static void AddEventNode(_in_ USHORT context_index , _in_ PREDICTION_CONTEXT_EVENTS *tempContextEventPtr);
static STATUS Handle_TuneStatus(CONTEXT_ID context_id,ULONG event_type,TUNING_STATUS tuning_status);
static STATUS Handle_VGStatus(CONTEXT_ID context_id,ULONG event_type,VIDEOGUARD_CA_STATUS ca_status);
static void HandlePendingRequest(void);
static void UpdatePredictionContext(CONTEXT_ID curr_context_id, CONTEXT_ID new_context_id);
static void HandlePPVOnFCZContext(CONTEXT_ID context_id);


XSTATUS ENGAPIPredictionTune(LOCATOR *srcLocatorList , USHORT listSize)
{
    USHORT  count = 0;
    XSTATUS xstatus = XSTATUS_OK;

    /* ALGORITHM */
    /* check if locator is part of list */
    /* not part of list , init tuning */
    /* part of list , compare and return the state/error code appropriatly */

    if ((srcLocatorList == NULL) || (   listSize == 0))
    {
        EPGE_DBG(( "Wrong inputs Assert !!!!!!!"));
        return XSTATUS_ERROR;
    }
    CheckAvailableContextsForTuning(srcLocatorList , listSize);
    for ( count = 0 ; count < listSize ; count++)
    {
        if (srcLocatorList[count].loc_type == LOCATOR_TYPE_UNKNOWN)
        {
            EPGE_DBG(( "Either input is incorrect or channel is already tuned"));
            continue;
        }
        EPGE_DBG(("ENGAPIPredictionTune: EPG requested for svc [%d, %d, %d]",
        srcLocatorList[count].loc.srv_ref.service_id, srcLocatorList[count].loc.srv_ref.transport_stream_id, 
        srcLocatorList[count].loc.srv_ref.original_network_id));
        xstatus = TuneToPredictedService(&srcLocatorList[count]);
    }
    return xstatus; /* This can be array based , providing the sync result of every service */
}

UBYTE ENGAPIPredictionGetMaxPredictions(UBYTE type)
{
    /* This functionality will be extended to support types of prediction services , need type to identify the service */
    return (UBYTE)MAX_PREDICTION_CONTEXTS_ALLOWED;
}


XSTATUS ENGAPIPredictionShutdown()
{
    USHORT context_index = 0;
    XSTATUS xstatus = XSTATUS_OK;

    for (context_index = 0;context_index < MAX_PREDICTION_CONTEXTS_ALLOWED;context_index++)
    {
        if(f_prediction_contexts[context_index].available == FALSE )
        {
            CloseContext(context_index);
        }
    }
    return xstatus;
}


/* This  function stores the available locator list from the Prediction context DB,
     Closes all Prediction contexts and then starts Prediction Tune again with respect to
     the stored locator list */
STATUS ENGAPIPredictionTuneRestart(void)
{
    XSTATUS xstatus = XSTATUS_OK;
    USHORT  context_index = 0;
    LOCATOR locator_list[MAX_PREDICTION_CONTEXTS_ALLOWED] = {0};
    USHORT  listSize = 0;

    /* Close Prediction */
    for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); context_index++)
    {
        if (f_prediction_contexts[context_index].available == FALSE)
        {
            /* Store the Locator Info before CloseContext() call, which is required for Prediction Tune.Restart */
            locator_list[listSize] = f_prediction_contexts[context_index].srcLocator;
            listSize++;
            CloseContext(context_index);
        }
    }

    if (listSize != 0)
    { 
        /* Call to prediction tuning */
        xstatus = ENGAPIPredictionTune(locator_list, listSize);
    }
    return xstatus;
}


STATUS PREDICTION_InitContexts (CONTEXT_ID *context_id_list ,  USHORT number_of_contexts)
{
    STATUS status = OK;
    USHORT context_index = 0;

    if(context_id_list != NULL && is_context_init == FALSE)
    {
        /* since it is internal call no need to verify input params */
        EPGE_DBG(( "context_id_list = %u  number_of_contexts = %d, MAX_PREDICTION_CONTEXTS_ALLOWED [%d]",
        context_id_list , number_of_contexts, MAX_PREDICTION_CONTEXTS_ALLOWED));

        if (number_of_contexts != MAX_PREDICTION_CONTEXTS_ALLOWED)
        {
            EPGE_DBG(("Configrations not defined properley , Assert!!!!!!!!"));
            status = ERROR;
        }
        memset ( f_prediction_contexts , 0 , (sizeof(PREDICTION_CONTEXT_INFO)*MAX_PREDICTION_CONTEXTS_ALLOWED));
        memset ( f_prediction_contexts_pending, 0 , (sizeof(PREDICTION_CONTEXT_INFO)*MAX_PREDICTION_CONTEXTS_ALLOWED));
        for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); context_index++)
        {
            f_prediction_contexts[context_index].contextID = context_id_list[context_index];
            f_prediction_contexts_pending[context_index].available= TRUE;
        }
        is_context_init = TRUE;
    }
    else
    {
        status =  ERROR;
    }
    return status;
}


/* funtion to be called from streamstate.c , to know if it is already tuned */
STATUS PREDICTION_HandleLiveTune(EPGE_TUNE_PARAM *tune_param)
{
    STATUS status = ERROR;
    USHORT context_index = 0;
    SERVICE_REF *svc_ref = NULL;

    if(tune_param!=NULL)
    {
        svc_ref = &tune_param->locator.loc.srv_ref;
        EPGE_DBG(("PREDICTION_HandleLiveTune:: is requested for Svc [%d, %d, %d]",
        svc_ref->service_id,
        svc_ref->transport_stream_id,
        svc_ref->original_network_id));
        for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); context_index++)
        {
            svc_ref = &f_prediction_contexts[context_index].srcLocator.loc.srv_ref;
            EPGE_DBG(("PREDICTION_HandleLiveTune:: Pred Svc [%d, %d, %d]",
            svc_ref->service_id,
            svc_ref->transport_stream_id,
            svc_ref->original_network_id));
        if ((f_prediction_contexts[context_index].srcLocator.loc.srv_ref.service_id == tune_param->locator.loc.srv_ref.service_id)&&
            (f_prediction_contexts[context_index].srcLocator.loc.srv_ref.transport_stream_id == tune_param->locator.loc.srv_ref.transport_stream_id)&&
            (f_prediction_contexts[context_index].srcLocator.loc.srv_ref.original_network_id == tune_param->locator.loc.srv_ref.original_network_id))  
        {
            EPGE_DBG(("PREDICTION_HandleLiveTune:: Already tuned for Prediction. Swapping contexts [Req %d & Pred %d]", 
            tune_param->context_id, f_prediction_contexts[context_index].contextID));
            /* Init Swap , assumtion it is tuned or in progrerss not in stopped state*/
            status = ENGAPIContextSwapContext(tune_param->context_id, f_prediction_contexts[context_index].contextID);
            EPGE_DBG(("PREDICTION_HandleLiveTune: ENGAPIContextSwapContext() returned status [%d]", status));
            if (status == OK)
            {
                f_prediction_contexts[context_index].available = IN_PROGRESS;
                status = OK;
                break;
            }
        }
        EPGE_DBG(("PREDICTION_HandleLiveTune: exit status [%d]", status));
        }
    }
    else
    {
        status = ERROR;
    }
    return status;
}


void PREDICTION_HandlePostSwap(CONTEXT_ID context_id1, CONTEXT_ID context_id2)
{
    STATUS status = ERROR;
    CONTEXT_ID prev_context_id = CONTEXT_ID_INVALID;
    CONTEXT_ID prediction_context_id = CONTEXT_ID_INVALID;
    BOOLEAN is_primary = FALSE;
    LOCATOR locator = {0};

    if (PREDICTION_IsPredictionContext(context_id1) ==  TRUE)
    {
        prev_context_id = context_id1;
        UpdatePredictionContext(context_id1, context_id2);
        prediction_context_id = context_id2;
    }
    else
    {
        prev_context_id = context_id2;
        UpdatePredictionContext(context_id2, context_id1);
        prediction_context_id = context_id1;
    }

    HandlePPVOnFCZContext(prediction_context_id);
    NotifyContextEvents();

    if ((ENGAPIContextIsPrimaryContext(prev_context_id, &is_primary) == OK) && (is_primary == TRUE)) 
    {
        status = ENGAPIStreamStateGetCurrentDecoderLocatorEx(prev_context_id, &locator);
        if (status == OK)
        {
            /* Channel change request from EPG is handled by Prediction module.
                 Inform channel change event to Videoguard module.*/
            status = VIDEOGUARD_ChannelChangeHandler(prev_context_id, &locator);
        }
    }

    HandlePendingRequest();
}


static void HandlePPVOnFCZContext(CONTEXT_ID context_id)
{
    UBYTE epg_info = 0;
    UBYTE info_bit_mask = 0;
    STATUS status = ERROR;
    USHORT info_buffer_length = 1;
    PRIV_EPG_INFO_BITS_MASK_ID mask_id = ALLOW_NO_BACKGROUND_DECODE_MASK_ID;
    LOCATOR locator = {0};

    status = STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id, &locator);

    EPGE_DBG(("HandlePPVOnFCZContext: context = %x service id = %x",
                context_id,
                locator.loc.srv_ref.service_id));

    status = ENGAPIDvbSimGetPrivateEPGInfoBits(&locator, DT_EPG_INFORMATION_DESC,
                                                &epg_info, &info_buffer_length);
    if(status == OK)
    {
        status = CLIENT_GetPrivateEPGInfoBitMask(mask_id, &info_bit_mask);
        EPGE_DBG(("HandlePPVOnFCZContext: CLIENT_GetPrivateEPGInfoBitMask() mask = %d ", info_bit_mask));
        if(status == OK )
        {
            if((info_bit_mask & epg_info) == info_bit_mask)
            {
                status = ENGAPIStreamStateStopDecoderEx(context_id);
                if (status != XSTATUS_OK)
                {
                    EPGE_DBG(("HandlePPVOnFCZContext: ENGAPIStreamStateStopDecoderEx FAILED!"));
                }
            }
        }
        else
        {
            EPGE_DBG(("HandlePPVOnFCZContext(): CLIENT_GetPrivateEPGInfoBitMask ERROR! "));
        }
    }
    else
    {
        EPGE_DBG(("HandlePPVOnFCZContext(): ENGAPIDvbSimGetPrivateEPGInfoBits FAIL status = %x ", status));
    }
}


static void HandlePendingRequest(void)
{
    USHORT context_index = 0;
    
    for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); context_index++)
    {
         if (f_prediction_contexts_pending[context_index].available == FALSE)
         {
             EPGE_DBG(("PREDICTION_UpdateContext: Pending prediction service is being tuned"));
             /* Predict pending service if any */
             ENGAPIPredictionTune(&f_prediction_contexts_pending[context_index].srcLocator, 1);
             memset(&f_prediction_contexts_pending[context_index] , 0 , sizeof(PREDICTION_CONTEXT_INFO));       
             f_prediction_contexts_pending[context_index].available = TRUE;
         }
    }
}

/* Update the context with the available context , so it can be used for further tuning */
static void UpdatePredictionContext(CONTEXT_ID curr_context_id, CONTEXT_ID new_context_id)
{
    USHORT context_index = 0;

    if ((OK == GetContextIndex(curr_context_id, &context_index)) && (f_prediction_contexts[context_index].available == IN_PROGRESS))
    {
        EPGE_DBG(("UpdatePredictionContext:: curr_context_id = %d new_context_id = %d",curr_context_id , new_context_id));
        f_cached_context_eventlist_ptr = f_prediction_contexts[context_index].predictionContextEvents;
        f_cached_contextID =  f_prediction_contexts[context_index].contextID;
        memset(& f_prediction_contexts[context_index] , 0 , sizeof(PREDICTION_CONTEXT_INFO));
        f_prediction_contexts[context_index].contextID = new_context_id;
        f_prediction_contexts[context_index].available = TRUE;
    }
}

/* since there is no canel , this is like reset of contexts*/
static void CheckAvailableContextsForTuning(_in_out_  LOCATOR *srcLocatorList , _in_ USHORT listSize)
{
    USHORT context_index = 0 , count = 0;
    
    for ( context_index = 0; context_index < MAX_PREDICTION_CONTEXTS_ALLOWED ; context_index++)
    {
        if ( f_prediction_contexts[context_index].available  != IN_PROGRESS)
        {
            f_prediction_contexts[context_index].available = TRUE;
        }
    }
    for ( count = 0 ; count < listSize ; count++)
    {
        for ( context_index = 0; context_index < MAX_PREDICTION_CONTEXTS_ALLOWED ; context_index++)
        {
            if ((f_prediction_contexts[context_index].srcLocator.loc.srv_ref.service_id == srcLocatorList->loc.srv_ref.service_id)&&
            (f_prediction_contexts[context_index].srcLocator.loc.srv_ref.transport_stream_id == srcLocatorList->loc.srv_ref.transport_stream_id)&&
            (f_prediction_contexts[context_index].srcLocator.loc.srv_ref.original_network_id == srcLocatorList->loc.srv_ref.original_network_id))  
            {
                if (f_prediction_contexts[context_index].available  != IN_PROGRESS)
                {
                    f_prediction_contexts[context_index].available = FALSE;
                    srcLocatorList[count].loc_type = LOCATOR_TYPE_UNKNOWN;
                    EPGE_DBG(("Service is already tuned mark it as   LOCATOR_TYPE_UNKNOWN"));
                }
            }
        }
    }
}

static XSTATUS  TuneToPredictedService(LOCATOR *srcLocator)
{
    USHORT context_index = 0;
    EPGE_TUNE_PARAM tune_param = {{0},0};
    XSTATUS xstatus = XSTATUS_ERROR;
    for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED) ; context_index++)
    {
        if ( f_prediction_contexts[context_index].available == TRUE)
        {
            f_prediction_contexts[context_index].available = FALSE;
            break;
        }
    }
    if (context_index <  MAX_PREDICTION_CONTEXTS_ALLOWED)
    {
        memcpy(&(tune_param.locator), srcLocator, sizeof(LOCATOR));
        tune_param.context_id = f_prediction_contexts[context_index].contextID;
        tune_param.force_tune = TRUE;
        tune_param.is_conversion_required = TRUE;
        xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);
        if (XSTATUS_OK == xstatus)
        {
               memcpy(&f_prediction_contexts[context_index].srcLocator, srcLocator, sizeof(LOCATOR));
        }
        else
        { 
            EPGE_DBG(("TuneToPredictedService: Prediction Tuning FAILED."));
        }
        EPGE_DBG(("TuneToPredictedService(): Background tuning is requested. xstatus [%d]", xstatus));
    }
    else /* There could be some swap going on , so init once swap is done */
    {
        for (context_index = 0; (context_index < MAX_PREDICTION_CONTEXTS_ALLOWED) ; context_index++)
        {
            if ( f_prediction_contexts_pending[context_index].available == TRUE)
            {
                f_prediction_contexts_pending[context_index].available = FALSE;
                memcpy(&f_prediction_contexts_pending[context_index].srcLocator, srcLocator, sizeof(LOCATOR));
                break;
            }
        }
        if (context_index == MAX_PREDICTION_CONTEXTS_ALLOWED)
        {
            EPGE_DBG((" Event is not memorised , no free pendig slots available"));
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            EPGE_DBG((" Event is memorised , will init tune after swap"));
            xstatus = OK;
        }
    }
    return xstatus;
}

BOOLEAN PREDICTION_IsPredictionContext(_in_ CONTEXT_ID context_id)
{
    USHORT context_index = 0 ;
    BOOLEAN is_prediction_context = FALSE;

    EPGE_DBG(("PREDICTION_IsPredictionContext Enter"));
    if (OK == GetContextIndex(context_id, &context_index))
    {
        is_prediction_context = TRUE;
    }
    EPGE_DBG(("PREDICTION_IsPredictionContext is_prediction_context =%d",is_prediction_context));
    return is_prediction_context;
}

static STATUS Handle_VGStatus(CONTEXT_ID context_id,ULONG event_type,VIDEOGUARD_CA_STATUS ca_status)
{
    STATUS status = ERROR;
    USHORT context_index = 0;

    EPGE_DBG(("Handle_VGStatus: context_id = %d event=%x ",context_id,event_type));

    switch(event_type)
    {
    case EVENT_TYPE_VIEWING_STATUS:

        EPGE_DBG(("Handle_VGStatus: encryption_type = %x enti_stat = %x view_prob =%x ", \
            ca_status.encryption_type,ca_status.entitlement_status,ca_status.viewing_problem));

        if (CADRM_ENCRYPTION_TYPE_INVALID != ca_status.encryption_type)
        {
            if (!(CA_EVENT_STATUS_AUTHORISED_MASK == (ca_status.entitlement_status  & CA_EVENT_STATUS_AUTHORISED_MASK)))
            {
                if (0 != ca_status.viewing_problem)
                {
                    /* Not authorized. Clear the FCZ context and go ahead with other service prediction */
	                if ((OK == GetContextIndex(context_id, &context_index)) && (f_prediction_contexts[context_index].available == FALSE))
	                {
	                    EPGE_DBG(("Handle_VGStatus: Given Service Not AUTHORIZED - clear FCZ context"));
	                    CloseContext(context_index);
	                }					
                }
                else
                {
                    EPGE_DBG(("Handle_VGStatus: No Viewing problem. Dont act on the FCZ Service on this status"));
                }
            }
            else
            { /* The event status is authorized. Retain the FCZ context */
                EPGE_DBG(("Handle_VGStatus: Service AUTHORIZED - Continue holding FCZ context "));
            }
        }
        else
        {
            EPGE_DBG(("Handle_VGStatus: Service AUTHORIZED(FREE) - continue holding FCZ context "));
        }
        break;

    default:
        /* At peresent FCZ intersted only in viewing status. In future handle the other events if required */
        EPGE_DBG(("Handle_VGStatus: Nothing to be done - just returning"));
        break;
    }
    return status;
}

static STATUS Handle_TuneStatus(CONTEXT_ID context_id,ULONG event_type,TUNING_STATUS tuning_status)
{
    STATUS status = OK;
    USHORT context_index = 0 ;	

    EPGE_DBG(("Handle_TuneStatus: context_id = %d tuning_status=%x ",context_id,tuning_status));

    switch(tuning_status)
    {
    case TUNING_STATUS_NOT_LOCKED:
    case TUNING_STATUS_SERVICE_UNAVAILABLE:
    case TUNING_STATUS_NOT_AVAILABLE:
    case TUNING_STATUS_PMT_PID_UNAVAILABLE:
        /* Some problem with the signal. So, close the prediction context and continue */
        if ((OK == GetContextIndex(context_id, &context_index)) && (f_prediction_contexts[context_index].available == FALSE))
        {
        	EPGE_DBG(("Handle_TuneStatus: SIGNAL NOT LOCKED tuning_status = %x ",tuning_status));
			CloseContext(context_index);
        }
        break;

    default:
        /* At peresent FCZ intersted only in viewing status. In future handle the other events if required */
        EPGE_DBG(("Handle_TuneStatus: SIGNAL LOCKED - returning"));
        break;
    }
    return status;
}


STATUS PREDICTION_HandleContextNotifications(_in_ CONTEXT_ID context_id, _in_ ULONG event_type)
{
    STATUS status = ERROR;

    if (CONTEXT_ID_INVALID == context_id)
    {
        EPGE_DBG(("PREDICTION_HandleContextNotifications: Invalid Context Id [%d]", context_id));
        return status;
    }
    switch (event_type)
    {
        case EVENT_TYPE_CA_UNKNOWN_CAS_STATUS:
        case EVENT_TYPE_VIEWING_STATUS:
        case EVENT_TYPE_PURCHASE_STATUS:
        {
            VIDEOGUARD_CA_STATUS ca_status = {0};
            status = ENGAPIVideoguardGetCAStatus(context_id, &ca_status);
            if(ERROR != status)
            {
                status = Handle_VGStatus(context_id,event_type,ca_status);
            }
            else
            {

                EPGE_ERROR_DBG(("PREDICTION_HandleContextNotifications: ENGAPIVideoguardGetCAStatus - FAILED"));
            }
            /* ca_status->encryption_type and  ca_status->viewing_problem shall be considered.*/
	        break;
        }

        case EVENT_TYPE_SIGNAL_STATUS:
        {
            TUNING_STATUS tuning_status = TUNING_STATUS_NOT_AVAILABLE;
            status = ENGAPITransportStreamGetContextTuningStatus(context_id, &tuning_status);
            if(ERROR != status)
            {
                status = Handle_TuneStatus(context_id,event_type,tuning_status);
            }
            else
            {

                EPGE_ERROR_DBG(("PREDICTION_HandleContextNotifications: ENGAPITransportStreamGetContextTuningStatus - FAILED"));
            }
            break;
        }

        case EVENT_TYPE_TUNE_STATUS:
        {
            TUNE_STATE tune_state = TUNE_STATE_NONE;
            status = ENGAPIStreamStateGetTuneStatus(context_id, &tune_state);
            break;
        }

        case EVENT_TYPE_STREAM_STATE:
        {
            STREAM_EVENT stream_event = {STREAM_TYPE_NONE, STREAM_STATE_NONE, 0};
            if (OK == (status = ENGAPIStreamStateGetLastStreamStateStatus(context_id, &stream_event)))
            {
                if (OK == (status = HandleStreamEvent(context_id, stream_event)))
                {
                    EPGE_DBG((" Prediction HandleStreamEvent excecuted Successfully "));
                } 
            }
            else
            {
                EPGE_DBG(("PREDICTION_HandleContextNotifications: Call ENGAPIStreamStateGetLastStreamStateStatus() failed"));
            }
            break;
        }

        case EVENT_TYPE_REVIEW_BUFFER_STATE:
             status = OK;
            break;


        case EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
        {
            USHORT context_index = 0;
            VIDEOGUARD_CA_STATUS ca_status = {0};

            if ((OK == ENGAPIVideoguardGetCAStatus(context_id, &ca_status)) && (ca_status.msg_number != 0))
            {
                if ((OK == GetContextIndex(context_id, &context_index)) && (f_prediction_contexts[context_index].available == FALSE))
                {
                    EPGE_DBG(("PREDICTION_HandleContextNotifications: Closing Context for EVENT_TYPE_BLOCKED_CHANNEL_STATUS"));
                    CloseContext(context_index);
                    status = OK;
                }
            }
            break;
        }

        case EVENT_TYPE_CA_OSD_STATUS:
             status = OK;
            break;

        case EVENT_TYPE_COMPONENT_STATUS:
        {
            XULONG component_status = 0;
            XULONG component_type = 0;
            status = ENGAPIStreamGetCurrentComponentStatus(context_id, component_type,
                                                           &component_status);
            break;
        }

        case EVENT_TYPE_SWITCH_BACK:
             status = OK;
            break;

        default:
            break;

    }
    return status;
}

void PREDICTION_EndLive(_in_ CONTEXT_ID context_id)
{
    STATUS status = ERROR;
    USHORT context_index = 0;
    if (OK == GetContextIndex(context_id, &context_index))
    {
        CloseContext(context_index);
        EPGE_DBG(("PREDICTION_EndLive: Call to CloseContext() is Success"));
    }
    else
    {
        EPGE_ERROR_DBG(("PREDICTION_EndLive: contextID [%d] is not part of Predection list", context_id));
    }
}

static void CloseContext(_in_ USHORT context_index)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    CONTEXT_ID context_id = 0;
    PREDICTION_CONTEXT_EVENTS *temp_context_event_ptr = NULL;
    PREDICTION_CONTEXT_EVENTS *temp_context_event_list_ptr = NULL;

    context_id = f_prediction_contexts[context_index].contextID;
    xstatus = ENGAPIStreamStateStopDecoderEx(context_id);
    if (XSTATUS_OK != xstatus)
    {
        EPGE_DBG(("CloseContext: Call to ENGAPIStreamStateStopDecoderEx is Failed!"));
        return;
    }

    temp_context_event_list_ptr = f_prediction_contexts[context_index].predictionContextEvents;
    while ( temp_context_event_list_ptr != NULL) 
    {
        temp_context_event_ptr = temp_context_event_list_ptr;
        temp_context_event_list_ptr = temp_context_event_list_ptr->next;
        free(temp_context_event_ptr);
    }        
    f_prediction_contexts[context_index].predictionContextEvents = NULL;
    memset(&(f_prediction_contexts[context_index]), 0, (sizeof(PREDICTION_CONTEXT_INFO)));
    f_prediction_contexts[context_index].contextID = context_id;
    f_prediction_contexts[context_index].available = TRUE;
}

static STATUS HandleStreamEvent(_in_ CONTEXT_ID context_id,_in_ STREAM_EVENT stream_event)
{
    STATUS status = ERROR;
    USHORT context_index = 0;
    if ((OK == GetContextIndex(context_id, &context_index)) && (f_prediction_contexts[context_index].available == FALSE))
    {
        if(STREAM_STATE_STOPPED == stream_event.newStreamState)
        {
            /* @@TODO: Need a specific event from RCM for handling resource snatching from Prediction context. So  CloseContext is commented */
            /* CloseContext(context_index); */
        }
        else
        {
            CacheStreamEvents(context_index, stream_event);
        }
        status = OK;
    }
    if (context_index == MAX_PREDICTION_CONTEXTS_ALLOWED)
    {
        EPGE_DBG(("HandleStreamEvent: contextID [%d] is not part of Predection list", context_id));
    }
    return status;
}

static void CacheStreamEvents(_in_ USHORT context_index , _in_ STREAM_EVENT stream_event)
{
     PREDICTION_CONTEXT_EVENTS *tempContextEventPtr = NULL; 
     
     EPGE_DBG(( " PREDICTION_CacheStreamEvent Enter ")); 
    
     EPGE_DBG(("CacheStreamEvents:: context_index = %d streamType = %d newStreamState = %d reason_code = %d ",context_index , stream_event.streamType , stream_event.newStreamState , stream_event.reason_code ));
     tempContextEventPtr =( PREDICTION_CONTEXT_EVENTS*)malloc(sizeof(PREDICTION_CONTEXT_EVENTS));
     
     tempContextEventPtr->eventType = CONTEXT_STREAM_STATE_EVENT;
     tempContextEventPtr->eventPayload.streamStateEvent = stream_event;
     tempContextEventPtr->next = NULL;
     AddEventNode(context_index, tempContextEventPtr);
}


static void AddEventNode(_in_ USHORT context_index , _in_ PREDICTION_CONTEXT_EVENTS *tempContextEventPtr)
{
    PREDICTION_CONTEXT_EVENTS *tempContextEventListPtr = NULL;
     
    if (f_prediction_contexts[context_index].predictionContextEvents == NULL)       
    {
        f_prediction_contexts[context_index].predictionContextEvents = tempContextEventPtr;
        EPGE_DBG(( " CONTEXT_STREAM_STATE_EVENT is being cashed in the beginning of the list"));
    }  
    else 
    {
        tempContextEventListPtr = f_prediction_contexts[context_index].predictionContextEvents;
        while ( tempContextEventListPtr->next != NULL)
        {
            tempContextEventListPtr = tempContextEventListPtr->next;
        }
        EPGE_DBG(( " CONTEXT_STREAM_STATE_EVENT is being casehd to the list "));
        tempContextEventListPtr->next = tempContextEventPtr;
    }
     
}
static void NotifyContextEvents(void)
{
    PREDICTION_CONTEXT_EVENTS  *tempContextEventPtr  =  NULL ;
    PREDICTION_CONTEXT_EVENTS  *tempContextEventListPtr  = NULL;
    tempContextEventListPtr = f_cached_context_eventlist_ptr;
    
    EPGE_DBG(( " NotifyContextEvents    called to send messages to App  ContextId = %d ",f_cached_contextID));
   
    while ( tempContextEventListPtr != NULL) 
    {
        EPGE_DBG(( " Entered the while loop NotifyContextEvents "));
        switch ( tempContextEventListPtr->eventType)
        {
            case CONTEXT_STREAM_STATE_EVENT:
            {
                STREAMSTATE_NotifyJavaPredictedStreamDeferredEvents(f_cached_contextID , tempContextEventListPtr->eventPayload.streamStateEvent);        
                EPGE_DBG(( " evnt Type CONTEXT_STREAM_STATE_EVENT is sent "));
                break;     
            }
            default:
                EPGE_DBG(( "NotifyContextEvents entered case default "));    
                break;
        }
        tempContextEventPtr = tempContextEventListPtr; 
        tempContextEventListPtr = tempContextEventListPtr->next;
        free(tempContextEventPtr); 
    }
    f_cached_context_eventlist_ptr =NULL;
    f_cached_contextID = CONTEXT_ID_INVALID;
    EPGE_DBG(( "NotifyContextEvents exit "));
}

static STATUS GetContextIndex(_in_ CONTEXT_ID context_id, _out_ USHORT *context_index)
{
    STATUS status = ERROR;

    for (*context_index = 0; (*context_index < MAX_PREDICTION_CONTEXTS_ALLOWED); (*context_index)++)
    {
        if (f_prediction_contexts[*context_index].contextID == context_id)
        {
            status = OK;
            break;
        }
    }
    if (*context_index == MAX_PREDICTION_CONTEXTS_ALLOWED)
    {
        EPGE_DBG(("GetContextIndex: contextID [%d] is not part of Predection list", context_id));
    }
    return status;
}

#ifdef GCC_X86_BUILD
USHORT SetPredictionContextAvailibity(int index, USHORT availability)
{
    XSTATUS result;

    if(index < MAX_PREDICTION_CONTEXTS_ALLOWED )
    {
        result = XSTATUS_OK;
        f_prediction_contexts[index].available = availability;
    }
    else
    {
        result = XSTATUS_ERROR;
    }

    return result;
}


XSTATUS setPredictionContext(USHORT index,USHORT service_id, USHORT original_network_id, USHORT transport_stream_id)
{
    if(index < MAX_PREDICTION_CONTEXTS_ALLOWED)
    {
       f_prediction_contexts[index].srcLocator.loc.srv_ref.service_id = service_id;
       f_prediction_contexts[index].srcLocator.loc.srv_ref.original_network_id = original_network_id;
       f_prediction_contexts[index].srcLocator.loc.srv_ref.transport_stream_id = transport_stream_id;
        return XSTATUS_OK;
    }
    else
        return XSTATUS_ERROR;
}


USHORT getPredictionContext(USHORT index)
{
      return f_prediction_contexts[index].available;
}
#endif


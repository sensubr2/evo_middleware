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
*  Project Name        :  PiP                                                 *
*  Task/Module Name    :  context                                             *
*  File Name           :  context.c                                           *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Context                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"

#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apimodem.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "appmgr.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "parental.h"
#include "apicagen.h"
#include "videoguard.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "onsim.h"
#include "favourites.h"
#include "blocked.h"
#include "cablescan.h"
#include "system.h"
#include "housekeeping.h"
#include "simonitoring.h"
#include "autofav.h"
#include "stream.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "context.h"
#include "clientdef.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "x37_pvr.h"
#include "apierror.h"
#include "apiplay.h"
#include "mediaplayer.h"

/* For Logger */
#include "applog.h"
#include "prediction.h"

#ifndef FCZ_CONTEXT_INDEX
#define FCZ_CONTEXT_INDEX 1
#endif

#ifndef FCZ_CONTEXT_SIZE
#define  FCZ_CONTEXT_SIZE 1
#endif
#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_CONTEXT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static PlayerContextCallBack f_player_context_callback;
static ContextSwapStatusCallBack f_context_swap_status_callback;
static ContextCallBackFunc f_context_client_callback = NULL;

static CONTEXT_ID f_primary_context_id;
static CONTEXT_SWAP_DATA f_context_swap_data;

static STATUS CopyClientContextConfigToCoreContext(_in_ CLIENT_CONTEXT_CONFIGURATION *client_context_config,
                                        _out_ CONTEXT *context);

static STATUS InitialiseContext(CONTEXT_ID *context_id_list, USHORT *number_of_contexts);

static STATUS UpdatePrimaryContextIDPostSwap(void);

static BOOLEAN IsContextSwapAllowed(_in_ CONTEXT_ID context_id_1, _in_ CONTEXT_ID context_id_2);

static STATUS NotifyComponentStatusToMP(_in_ CONTEXT_ID context_id, _in_ ULONG event_type);

static void NotifySwapStatus(_in_ CONTEXT_SWAP_TYPE swap_type, _in_ CONTEXT_SWAP_STATUS swap_status);


#ifdef FEATURE_CONTENT_PREDICTION
static USHORT f_prediction_context_cnt = 0;
#endif

STATUS
    ENGAPIContextGetNumberOfContexts(_out_ USHORT *current_num_of_contexts)
{
    USHORT max_number_of_contexts = 0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIContextGetNumberOfContexts"));

    if (NULL != current_num_of_contexts)
    {
        status = APIGetNoOfContexts (&max_number_of_contexts, current_num_of_contexts);
#ifdef FEATURE_CONTENT_PREDICTION
        *current_num_of_contexts = *current_num_of_contexts - f_prediction_context_cnt;
        EPGE_DBG (( " current no of context ENGAPIContextGetNumberOfContexts = %d ", *current_num_of_contexts));
#endif
    }

    EPGE_DBG(("ENGAPIContextGetNumberOfContexts : status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIContextGetNumberOfContexts"));
    return status;
}

STATUS
    ENGAPIContextIsPrimaryContext(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *is_primary)
    {
        STATUS status = ERROR;

        if ((NULL != is_primary) && (CONTEXT_ID_INVALID != context_id))
        {
            if (context_id == f_primary_context_id)
            {
                *is_primary = TRUE;
            }
            else
            {
                *is_primary = FALSE;
            }
            status = OK;
        }
        return status;
    }

STATUS
    ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id)
    {
        STATUS status = ERROR;

        if (NULL != context_id)
        {
            *context_id = f_primary_context_id;
            status = OK;
        }
        return status;
    }

STATUS
    ENGAPIContextSetVideoOutputWindow(_in_ CONTEXT_ID context_id, _in_ WINDOW *window)
    {
        STATUS status = ERROR;
        CONTEXT context = {0};
        AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups = {0};
        USHORT loop_index = 0;
        WINDOW actual_window = {0};
        VIDEO_OUTPUT_TYPE video_output_type = STANDARD_DEFINITION;
        BOOLEAN input_window_enabled = FALSE;
        BOOLEAN output_window_enabled = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIContextSetVideoOutputWindow"));
        EPGE_DBG(("ENGAPIContextSetVideoOutputWindow: context_id = %d window = %d %d %d %d",
                                                                            context_id,
                                                                            window->top,
                                                                            window->left,
                                                                            window->width,
                                                                            window->height));

        if ((NULL != window) && (CONTEXT_ID_INVALID != context_id))
        {
            /* For primary context using main window API's */
            if (context_id == f_primary_context_id)
            {
                ENGAPISystemGetIOVideoWindowsEnableStatus(&input_window_enabled, &output_window_enabled);
                status = ENGAPISystemSetOutputVideoWindow(window->left, window->top, window->width, window->height);
                if (status == OK)
                {
                    status = ENGAPISystemEnableIOVideoWindows(input_window_enabled,TRUE);
                }
            }
            else
            {
                /* For secondary contexts using context API's */
                status = APIGetContext(context_id, CONTEXT_TYPE_DISPLAY, &context);
                if (OK == status)
                {
                    status = APIGetVideoOutputGroups(&video_output_groups);
                }
                if (OK == status)
                {
                    for (loop_index = 0; loop_index <video_output_groups.num_video_out_groups; loop_index++)
                    {
                        video_output_type = video_output_groups.video_out_group[loop_index].video_out_group_type;
                        status = ENGAPISystemCalculateActualVideoOutputWindow(video_output_type,
                                                                window, &actual_window);
                        if (OK == status)
                        {
                            context.display_context.op_window[video_output_type] = actual_window;
                            context.display_context.userop_window = *window;
                        }
                    }
                    status = APIUpdateContext (context_id, &context, CONTEXT_TYPE_DISPLAY);
                }
            }
        }
        EPGE_DBG(("ENGAPIContextSetVideoOutputWindow: status = %d", status));
        EPGE_EXIT_DBG(("ENGAPIContextSetVideoOutputWindow"));
        return status;
    }

STATUS
    ENGAPIContextEnableVideoPlane(_in_ CONTEXT_ID context_id, _in_ BOOLEAN enable)
    {
        STATUS status = ERROR;
        CONTEXT context = {0};

        EPGE_ENTRY_DBG(("ENGAPIContextEnableVideoPlane"));

        EPGE_DBG(("ENGAPIContextEnableVideoPlane: context_id : %d", context_id));
        if (CONTEXT_ID_INVALID != context_id)
        {
            /* For primary context using main API's */
            if (context_id == f_primary_context_id)
            {
                status = ENGAPISystemEnableVideoPlane(enable);
            }
            else
            {
                /* For secondary contexts using context API's */
                status = APIGetContext(context_id, CONTEXT_TYPE_DISPLAY, &context);
                if (OK == status)
                {
                    context.display_context.b_enable_video = enable;
                    status = APIUpdateContext(context_id, &context, CONTEXT_TYPE_DISPLAY);
                }
            }
        }
        EPGE_DBG(("ENGAPIContextEnableVideoPlane: enable : %d, status = %d", enable, status));
        EPGE_EXIT_DBG(("ENGAPIContextEnableVideoPlane"));
        return status;
    }

STATUS
    ENGAPIContextPrioritisePipVideoPlane(_in_ CONTEXT_ID context_id, _in_ BOOLEAN enable)
    {
        STATUS status = ERROR;
        CONTEXT context = {0};

        EPGE_ENTRY_DBG(("ENGAPIContextPrioritisePipVideoPlane"));

        EPGE_DBG(("ENGAPIContextPrioritisePipVideoPlane: context_id : %d", context_id));
        if (CONTEXT_ID_INVALID != context_id)
        {
            status = APIContextPrioritisePipVideoPlane(context_id,enable);
        }
        EPGE_DBG(("ENGAPIContextPrioritisePipVideoPlane: enable : %d, status = %d", enable, status));
        EPGE_EXIT_DBG(("ENGAPIContextPrioritisePipVideoPlane"));
        return status;
    }

STATUS
    ENGAPIContextIsVideoPlaneEnabled(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *enabled)
    {
        STATUS status = ERROR;
        CONTEXT context = {0};

        EPGE_ENTRY_DBG(("ENGAPIContextIsVideoPlaneEnabled"));

        EPGE_DBG(("ENGAPIContextIsVideoPlaneEnabled: context_id = %d",context_id));
        if ((NULL != enabled) && (CONTEXT_ID_INVALID != context_id))
        {
            status = APIGetContext(context_id, CONTEXT_TYPE_DISPLAY, &context);
            if (OK == status)
            {
                *enabled = context.display_context.b_enable_video;
                EPGE_DBG(("ENGAPIContextIsVideoPlaneEnabled: *enabled = %d", *enabled));
            }
        }
        EPGE_DBG(("ENGAPIContextIsVideoPlaneEnabled: status = %d", status));
        EPGE_EXIT_DBG(("ENGAPIContextSetVideoOutputWindow"));
        return status;
    }

void
    ENGAPIContextRegisterPlayerContextHandler(_in_ PlayerContextCallBack handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIContextRegisterPlayerContextHandler"));
        EPGE_DBG(("ENGAPIContextRegisterPlayerContextHandler: handler = %u", handler));
        f_player_context_callback = handler;
        EPGE_EXIT_DBG(("ENGAPIContextRegisterPlayerContextHandler"));
    }

void
    ENGAPIContextRegisterPlayerContextSwapHandler(_in_ ContextSwapStatusCallBack handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIContextRegisterPlayerContextSwapHandler"));
        EPGE_DBG(("ENGAPIContextRegisterPlayerContextHandler: handler = %u", handler));
        f_context_swap_status_callback = handler;
        EPGE_EXIT_DBG(("ENGAPIContextRegisterPlayerContextSwapHandler"));
    }

STATUS
    ENGAPIContextSwapContext(_in_ CONTEXT_ID context_id_1, _in_ CONTEXT_ID context_id_2)
    {
        STATUS status = ERROR;
        XSTATUS xstatus = XSTATUS_OK;
        ULONG payload = 0;

        EPGE_ENTRY_DBG(("ENGAPIContextSwapContext"));

        EPGE_DBG(("ENGAPIContextSwapContext: context_id_1 = %d, context_id_2 = %d", context_id_1, context_id_2));

        if (TRANSITION_STATE_NONE == STREAMSTATE_GetTransitonState(context_id_1) &&
            TRANSITION_STATE_NONE == STREAMSTATE_GetTransitonState(context_id_2))
        {
            if (IsContextSwapAllowed(context_id_1, context_id_2))
            {
                f_context_swap_data.context_id[0] = context_id_1;
                f_context_swap_data.context_id[1] = context_id_2;

                /* Stop RB and then call Swap context. If RB stop is async, Swap will be called after we get
                    stop RB notification. If its syncronous, post an event to App queue and process swap context
                        later, so as to make both the flow asyncronous This is for phase 1*/
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                xstatus = XTVREVIEWBUFFER_HandleContextSwap();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

                if (XSTATUS_OK == xstatus)
                {
                    status = APISendSelfEvent(AP_EV_MISC_CONTEXT_SWAP_EVENT, &payload, sizeof(payload));
                }
                else if (XSTATUS_ASYNCHRONOUS == xstatus)
                {
                    status = OK;
                }
                if (OK == status)
                {
                    f_context_swap_data.swap_state = SWAP_STATE_PENDING;
                }
            }
        }
        else
        {
            status = STREAM_TRANSITION_IN_PROGRESS;
        }
        EPGE_DBG(("ENGAPIContextSwapContext: status = %d", status));
        EPGE_EXIT_DBG(("ENGAPIContextSwapContext"));
        return status;
    }

STATUS
    ENGAPIContextSwapContextEx(_in_ CONTEXT_ID context_id_1,
                                      _in_ CONTEXT_ID context_id_2,
                                      _in_ CONTEXT_SWAP_TYPE swap_type)
    {
        STATUS status = ERROR;
        CONTEXT_SWAP_TYPE payload = CONTEXT_SWAP_TYPE_NONE;

        EPGE_ENTRY_DBG(("ENGAPIContextSwapContextEx"));

        EPGE_DBG(("ENGAPIContextSwapContextEx: context_id_1: %d context_id_2: %d swap_type: %d",
                  context_id_1, context_id_2, swap_type));

        if (TRANSITION_STATE_NONE == STREAMSTATE_GetTransitonState(context_id_1) &&
            TRANSITION_STATE_NONE == STREAMSTATE_GetTransitonState(context_id_2) &&
            CONTEXT_SWAP_TYPE_NONE != swap_type)
        {
            f_context_swap_data.context_id[0] = context_id_1;
            f_context_swap_data.context_id[1] = context_id_2;

            /* Currently supports only component context swap for audio and subtitles swapping.
               In future other type of swaps like viewport/ existing context swap can be supported */
            switch (swap_type)
            {
                case CONTEXT_SWAP_TYPE_COMPONENT:
                {
                    payload = CONTEXT_SWAP_TYPE_COMPONENT;
                    status = APISendSelfEvent(AP_EV_MISC_CONTEXT_SWAP_EX_EVENT, (void *)&payload, sizeof(CONTEXT_SWAP_TYPE));
                    if (OK == status)
                    {
                        f_context_swap_data.swap_state = SWAP_STATE_PENDING;
                    }
                }
                    break;

                default:
                    break;
            }
        }

        EPGE_DBG(("ENGAPIContextSwapContextEx: status = %d", status));
        EPGE_EXIT_DBG(("ENGAPIContextSwapContextEx"));
        return status;
    }

STATUS
    ENGAPIContextIsValid(_in_ CONTEXT_ID context_id, _out_ BOOLEAN *is_valid)
    {
        STATUS status = ERROR;
        USHORT no_of_contexts = 0;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        UBYTE loop_index = 0;

        EPGE_ENTRY_DBG(("ENGAPIContextIsValid"));

        if (NULL != is_valid)
        {
            status = ENGAPIStreamStateGetContextIDList(context_id_list, &no_of_contexts);
            if (OK == status)
            {
                *is_valid = FALSE;
                for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
                {
                    if (context_id == context_id_list[loop_index])
                    {
                        *is_valid = TRUE;
                        break;
                    }
                }
            }
        }
        EPGE_EXIT_DBG(("ENGAPIContextIsValid"));
        return status;
    }

STATUS ENGAPIContextOverrideViewingRestrictions(_in_ CONTEXT_ID context_id, _in_ ULONG user_restrictions)
{
    PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIContextOverrideViewingRestrictions "));

    EPGE_DBG(("ENGAPIContextOverrideViewingRestrictions() context_id[%d] user_restrictions[%d]", context_id, user_restrictions));

    if (CONTEXT_ID_INVALID != context_id)
    {
        switch (user_restrictions)
        {
        case BLOCKED_SERVICE_MASK:
            blocked_event_payload.before_tune = FALSE;
            blocked_event_payload.private_data = (TAG)(ULONG)context_id;
            status = BLOCKED_Handler(BLOCKED_EVENT_OVERRIDE_BLOCKING, &blocked_event_payload);
            break;

        case PARENTAL_SPENDING_LIMIT_MASK:
            break; /*parentel spending is not handled currently for context*/

        default:
            break;
        }
   }
    EPGE_DBG(("ENGAPIContextOverrideViewingRestrictions() status[%d]", status));
    EPGE_EXIT_DBG((" ENGAPIContextOverrideViewingRestrictions "));
    return status;
}

/* Register the QT context notifications callback */
void
    ENGAPIContextRegisterClient(_in_ ContextCallBackFunc          handler)
{
    EPGE_ENTRY_DBG(("ENGAPIContextRegisterClient"));

    if(handler != NULL)
    {
        EPGE_DBG(("ENGAPIContextRegisterClient: Valid Handler = [%p]", handler));
    }
    else
    {
        EPGE_DBG(("ENGAPIContextRegisterClient: Handler is NULL "));
    }

    f_context_client_callback = handler;

    EPGE_EXIT_DBG(("ENGAPIContextRegisterClient"));

}


STATUS
    CONTEXT_Init(void)
    {
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT number_of_contexts = 0;
        STATUS status =ERROR;

        EPGE_ENTRY_DBG(("CONTEXT_Init"));

        status = InitialiseContext(context_id_list, &number_of_contexts);

        if (OK == status)
        {
            status = STREAMSTATE_UpdateContextID(context_id_list, number_of_contexts);
        }

        EPGE_DBG(("CONTEXT_Init: status = %d", status));
        EPGE_EXIT_DBG(("CONTEXT_Init"));
        return status;
    }

void
    CONTEXT_Handler(_in_ ULONG event, _in_ void* payload)
    {
        EPGE_ENTRY_DBG(("CONTEXT_Handler"));
        EPGE_DBG(("CONTEXT_Handler: event = %lu", event));

        if (SWAP_STATE_PENDING == f_context_swap_data.swap_state)
        {
            switch (event)
            {
                case AP_EV_MISC_CONTEXT_SWAP_EVENT:
                {
                    CONTEXT_SwapContexts();
                }
                    break;

                case AP_EV_MISC_CONTEXT_SWAP_EX_EVENT:
                {
                    CONTEXT_SWAP_TYPE *swap_type = (CONTEXT_SWAP_TYPE *)payload;
                    if ((swap_type != NULL) && ((*swap_type) == CONTEXT_SWAP_TYPE_COMPONENT))
                    {
                        CONTEXT_SwapContextComponents();
                    }
                }
                    break;

                default:
                    break;
            }
        }
        EPGE_EXIT_DBG(("CONTEXT_Handler"));
    }

void
    CONTEXT_SwapContexts()
    {
        STATUS status = ERROR;
        CONTEXT_SWAP_STATUS swap_status = SWAP_FAILED;
        XPVR_LIVE_SWAP_INFO context_first = {0};
        XPVR_LIVE_SWAP_INFO context_second = {0};
        STREAMSTATE_PROPERTY property = PROPERTY_LIVE;
#ifdef FEATURE_UPNP_MEDIARENDERER
        LOCATOR current_live_locator = {0};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#endif
        EPGE_ENTRY_DBG(("CONTEXT_SwapContexts"));

        EPGE_DBG(("CONTEXT_SwapContexts"));

        XMW_LOCATOR_CONTEXT_Make(f_context_swap_data.context_id[0], &context_first.locator_context);
        XMW_LOCATOR_CONTEXT_Make(f_context_swap_data.context_id[1], &context_second.locator_context);

        STREAMSTATE_GetLiveType(f_context_swap_data.context_id[0], &context_first.live_type);
        STREAMSTATE_GetLiveType(f_context_swap_data.context_id[1], &context_second.live_type);
        status = XPVR_SwapLiveContext(&context_first, &context_second);
        if (OK == status)
        {
             status = UpdatePrimaryContextIDPostSwap();
             f_context_swap_data.swap_state = SWAP_STATE_NONE;
             swap_status = SWAP_SUCCESS;
        }
        else
        {
             f_context_swap_data.swap_state = SWAP_STATE_NONE;
             swap_status = SWAP_FAILED;
        }

        EPGE_DBG(("CONTEXT_SwapContexts : swap_status = %d, status = %d", swap_status, status));

        STREAMSTATE_SwapProperty(f_context_swap_data.context_id[0] , f_context_swap_data.context_id[1] , property);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        XTVREVIEWBUFFER_StartReviewBuffer(TRUE);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
#ifdef FEATURE_CONTENT_PREDICTION
        /* Check if any Prediction context is being swapped. */
        if( (PREDICTION_IsPredictionContext(f_context_swap_data.context_id[0]) == TRUE ) ||
             ( PREDICTION_IsPredictionContext(f_context_swap_data.context_id[1]) == TRUE)
          )
        {
              EPGE_DBG((" post swap handling between Primry and FCZ "));
              PREDICTION_HandlePostSwap(f_context_swap_data.context_id[0], f_context_swap_data.context_id[1]);
        }
        else
#endif
        {
             EPGE_DBG(( " swap status notification between primary and PIP "));
             CONTEXT_NotifyApplicationSwapStatus(swap_status);
#ifdef FEATURE_UPNP_MEDIARENDERER
             /*After swap, main window context notification is not reaching to UMR due to failure
             VGSS_ProcessStreamOperationStatus L: 1183 T: 128> Failed to Get service information.
             So posting the notification to UMR is handled here */
             STREAMSTATE_GetCurrentLiveLocator(&current_live_locator);
             ENGAPIContextGetPrimaryContextID(&context_id);
             REMOTEAVTACTION_NotifyCAViewingStatus(context_id, &current_live_locator, STREAM_TYPE_LIVE, 0);
#endif
        }
        EPGE_EXIT_DBG(("CONTEXT_SwapContexts"));
    }

void
    CONTEXT_SwapContextComponents(void)
    {
        STATUS status = ERROR;
        CONTEXT_SWAP_STATUS swap_status = SWAP_FAILED;

        EPGE_ENTRY_DBG(("CONTEXT_SwapContextComponents"));

        status = APISwapContextComponents(f_context_swap_data.context_id[0], f_context_swap_data.context_id[1]);
        if (OK == status)
        {
             swap_status = SWAP_SUCCESS;
        }
        f_context_swap_data.swap_state = SWAP_STATE_NONE;
        EPGE_DBG(("CONTEXT_SwapContextComponents : swap_status = %d, status = %d", swap_status, status));

        /* Notifying swap status to QT */
        NotifySwapStatus(CONTEXT_SWAP_TYPE_COMPONENT, swap_status);

        EPGE_EXIT_DBG(("CONTEXT_SwapContextComponents"));
    }

CONTEXT_SWAP_STATE
    CONTEXT_GetContextSwapState(void)
    {
        return f_context_swap_data.swap_state;
    }

void
    CONTEXT_NotifyApplicationStatusChange(_in_ CONTEXT_ID context_id, _in_ ULONG event_type)
    {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        MEDIAPLAYER_NOTIFY_PAYLOAD mp_payload = {0};
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */

        EPGE_ENTRY_DBG(("CONTEXT_NotifyApplicationStatusChange"));
        EPGE_DBG(("CONTEXT_NotifyApplicationStatusChange: context_id = %d, event_Type : %d", context_id, event_type));
#ifdef FEATURE_CONTENT_PREDICTION
        if (PREDICTION_IsPredictionContext(context_id))
        {
            if (PREDICTION_HandleContextNotifications(context_id,event_type)!= OK)
            {
                EPGE_DBG(("CONTEXT_NotifyApplicationStatusChange: Call PREDICTION_HandleContextNotifications is failed"));
            }
        }
        else
#endif
        if (NULL != f_player_context_callback)
        {
            f_player_context_callback(context_id, event_type);
        }
        else
        {
            if (event_type == EVENT_TYPE_COMPONENT_STATUS)
            {
                /* Notifying Component Status to mediaplayer */
                if (NotifyComponentStatusToMP(context_id, event_type) != OK)
                {
                    EPGE_DBG(("CONTEXT_NotifyApplicationStatusChange NotifyComponentStatusToMP failed"));
                }
            }
            else if (event_type == EVENT_TYPE_CONFIGURED_STATUS)
            {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                mp_payload.session_handle = STREAMSTATE_GetDecoderSessionHandle(context_id);
                if (mp_payload.session_handle != INVALID_PLAYER_SESSION_HANDLE)
                {
                    mp_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CONFIGURED;
                    mp_payload.context_id = context_id;
                    MEDIAPLAYER_Notify(&mp_payload);
                }
                EPGE_DBG(("CONTEXT_NotifyApplicationStatusChange MEDIAPLAYER_NOTIFY_EVENT_STATE_CONFIGURED context_id[%d] session_handle[0x%X]",
                                    context_id, mp_payload.session_handle));
#else
                EPGE_ERROR_DBG(("CONTEXT_NotifyApplicationStatusChange Application has not registered for media player callbacks"));
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */
            }
        }
        EPGE_EXIT_DBG(("CONTEXT_NotifyApplicationStatusChange"));
    }

void
    CONTEXT_NotifyApplicationSwapStatus(ULONG status)
    {
        EPGE_ENTRY_DBG(("CONTEXT_NotifyApplicationSwapStatus"));
        EPGE_DBG(("CONTEXT_NotifyApplicationSwapStatus: status = %d", status));

        if (NULL != f_context_swap_status_callback)
        {
            f_context_swap_status_callback(status);
        }
        else
        {
            EPGE_DBG(("Application has not registered for swap status callback"));
        }
        EPGE_EXIT_DBG(("CONTEXT_NotifyApplicationSwapStatus"));
    }

void CONTEXT_InitGlobals(void)
    {
        USHORT context_index =0 ;

        f_player_context_callback = NULL;
        f_context_swap_status_callback = NULL;
        f_primary_context_id = CONTEXT_ID_INVALID;
        f_context_swap_data.swap_state = SWAP_STATE_NONE;

        for (context_index = 0; context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; context_index++)
        {
            f_context_swap_data.context_id[context_index] = CONTEXT_ID_INVALID;
        }
    }

void
    CONTEXT_HandleComponentStatus(ULONG event, void *payload)
    {
        PL_COMPONENT_STATUS     *pl = NULL;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        if ((EV_COMPONENT_STATUS == event) && (NULL != payload))
        {
            pl     = (PL_COMPONENT_STATUS *)payload;
            /* Only video component is relied upon for PIP use case */
            if((pl->component == CT_VIDEO) &&
                (OK == APIGetContextIDbyXConnection(pl->xconnection, &context_id)))
            {
                CONTEXT_NotifyApplicationStatusChange(context_id,
                    EVENT_TYPE_COMPONENT_STATUS);
            }
        }
    }

/* Static functions */

static STATUS
    InitialiseContext(CONTEXT_ID *context_id_list, USHORT *list_size)
    {
        CLIENT_CONTEXT_CONFIGURATION* context_config_ptr = NULL;
        USHORT number_of_contexts = 0;
        CONTEXT context = {0};
        USHORT list_index = 0;
        STATUS status = ERROR;
        CONTEXT_ID prediction_context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] ={CONTEXT_ID_INVALID};

        status = CLIENT_GetDefaultContextConfiguration((void **)&context_config_ptr, &number_of_contexts);

        if ((OK == status) && (NULL != context_config_ptr))
        {
            *list_size = number_of_contexts;
#ifdef FEATURE_CONTENT_PREDICTION
            f_prediction_context_cnt = 0;
#endif
            for (list_index = 0; (list_index < EPGE_MAX_NUMBER_OF_CONTEXTS) && (list_index < number_of_contexts); list_index++)
            {
                context_id_list[list_index] = CONTEXT_ID_INVALID;
                status = CopyClientContextConfigToCoreContext(context_config_ptr + list_index, &context);
                if (OK == status)
                {
                      status = APIInitialiseContext(&context, &(context_id_list[list_index]));
                      EPGE_DBG(("CONTEXT_Init: APIInitialiseContext returned status = %d", status));
                      if ((OK == status) && (context.b_primary == TRUE))
                      {
                            f_primary_context_id = context_id_list[list_index];
                            EPGE_DBG(("CONTEXT_Init: f_primary_context_id = %d", f_primary_context_id));
                            XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_PRIMARY_CONTEXT_ID, &f_primary_context_id);
                      }
  #ifdef FEATURE_CONTENT_PREDICTION
                      /* check if the context is a FCZ context */
                      if (context_config_ptr[list_index].enable_diplay  == FALSE)
                      {
                            prediction_context_id_list[f_prediction_context_cnt++] = context_id_list[list_index];
                      }
  #endif
                }
            }
#ifdef FEATURE_CONTENT_PREDICTION
	     PREDICTION_InitContexts( prediction_context_id_list, f_prediction_context_cnt);
#endif
        }
        EPGE_DBG(("InitialiseContext : status : %d", status));
        return status;
}


static STATUS
    CopyClientContextConfigToCoreContext(_in_ CLIENT_CONTEXT_CONFIGURATION *client_context_config,
                                        _out_ CONTEXT *context)
    {
        context->b_primary = client_context_config->is_primary;
        memcpy(context->display_context.op_window, client_context_config->output_video_window, MAX_VIDEO_OUTPUT_TYPE * sizeof(WINDOW));
        memcpy(&context->display_context.userop_window, &client_context_config->output_video_window[0], sizeof(WINDOW));
        context->display_context.b_apply_aspect_ratio = client_context_config->is_aspect_ratio_required;
        context->display_context.b_enable_video = client_context_config->enable_video_plane;
        context->display_context.display_order = client_context_config->display_order;
        context->display_context.enable_diplay = client_context_config->enable_diplay;
        context->component_context.b_start_teletext = client_context_config->is_teletext_required;
        context->component_context.b_start_subtitle = client_context_config->is_subtitle_required;
        context->component_context.b_start_dsmcc = client_context_config->is_dsmcc_required;
        context->component_context.b_audio_allowed = client_context_config->is_audio_required;
        context->component_context.comp_enable = client_context_config->comp_enable;
        return OK;
    }

static STATUS
    UpdatePrimaryContextIDPostSwap(void)
    {
        CONTEXT context = {0};
        STATUS status = ERROR;

        status = APIGetContext(f_context_swap_data.context_id[0], CONTEXT_TYPE_NONE, &context);
        if (OK == status)
        {
            if (TRUE == context.b_primary)
            {
                f_primary_context_id = f_context_swap_data.context_id[0];
            }
            else
            {
                f_primary_context_id = f_context_swap_data.context_id[1];
            }
        }
        XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_PRIMARY_CONTEXT_ID, &f_primary_context_id);
        EPGE_DBG(("UpdatePrimaryContextIDPostSwap: f_primary_context_id = %d, status = %d",
                                                        f_primary_context_id, status));
        return status;
    }

static  BOOLEAN IsContextSwapAllowed(_in_ CONTEXT_ID context_id_1, _in_ CONTEXT_ID context_id_2)
{
    BOOLEAN is_allowed = FALSE;

    if (ENGAPIStreamStateIsContextActive(context_id_1) &&  ENGAPIStreamStateIsContextActive(context_id_2))
    {
        is_allowed = TRUE;
    }
#ifdef FEATURE_CONTENT_PREDICTION
    else if ((PREDICTION_IsPredictionContext(context_id_1) == TRUE ) ||( PREDICTION_IsPredictionContext(context_id_2) == TRUE))
    {
        /* Allow context swap even if one of the context is prediction context
            and other context might be inactive
        */
        is_allowed = TRUE;
    }
#endif
    EPGE_DBG(("IsContextSwapAllowed : is_allowed : %d", is_allowed));
    return is_allowed;
}
static STATUS NotifyComponentStatusToMP(_in_ CONTEXT_ID context_id, _in_ ULONG event_type)
{
    STATUS status = ERROR;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_payload = {0};
    XULONG component_status = 0;
    BOOLEAN event_consumed = FALSE;

    if(event_type == EVENT_TYPE_COMPONENT_STATUS)
    {
        if(ENGAPIStreamGetCurrentComponentStatus(context_id, CA_STREAM_TYPE_VIDEO_MASK, &component_status) == OK)
        {
            mp_payload.session_handle = STREAMSTATE_GetDecoderSessionHandle(context_id);
            if (mp_payload.session_handle != INVALID_PLAYER_SESSION_HANDLE)
            {
                mp_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_COMPONENT_STATUS;
                mp_payload.event_payload.comp_status_data.component_status = component_status;
                mp_payload.event_payload.comp_status_data.component_type = CT_VIDEO;
                mp_payload.context_id = context_id;
                event_consumed = MEDIAPLAYER_Notify(&mp_payload);
            }
        }
        if(event_consumed)
        {
            status = OK;
        }
    }
    EPGE_DBG(("NotifyComponentStatusToMP event_consumed: [%d] for contextId: [%d] with status: [%d]", event_consumed, context_id, status));
#else
    EPGE_DBG(("Application has not registered for player context callbacks"));
    status = OK;
#endif /*ENGINE_ENABLE_MEDIAPLAYER_SUPPORT*/
    return status;
}

static void NotifySwapStatus(_in_ CONTEXT_SWAP_TYPE swap_type, _in_ CONTEXT_SWAP_STATUS swap_status)
{
    CONTEXT_NOTIFY_PAYLOAD payload = {0};

    if (f_context_client_callback)
    {
        EPGE_DBG(("NotifySwapStatus for swap_type: [%d] with swap_status: [%d]", swap_type, swap_status));
        payload.event_type = CONTEXT_NOTIFY_EVENT_SWAP;
        payload.event_payload.swap_data.swap_type = swap_type;
        payload.event_payload.swap_data.context_a = f_context_swap_data.context_id[0];
        payload.event_payload.swap_data.context_b = f_context_swap_data.context_id[1];
        payload.event_payload.swap_data.swap_status = swap_status;
        f_context_client_callback(&payload);
    }
}


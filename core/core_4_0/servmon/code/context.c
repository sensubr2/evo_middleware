/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :  PIP & Future enhancement for CORE 4.0
*  Task/Module Name      :  SERVICE MONITOR
*  File Name             :  context.c
*  Author                :  Nitin Srivastava
*  Originated            :  09/03/2012 16:00
*
*  Description           :  File which have all the information related to Default Context
*                        :
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#ifdef CORE_FIX_FOR_AUDIO_DELAY_ON_OTT_SWAP
#include "hdidemux.h"
#endif
#ifdef CDI
#include "hdishim_av.h"
#ifdef CORE_FIX_FOR_AUDIO_DELAY_ON_OTT_SWAP
#include "shimip.h"
#endif
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apihdtv.h"
#include "apicontext.h"

/* Intermodule includes */
#include "tv_core.h"
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "coredbg.h"
#include "ed_edid.h"
#include "hdtv.h"
#include "svmcontext.h"
#include "pes.h"


/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "servctrl.h"
#include "context.h"
#include "svmopctl.h"
#include "svmar.h"

#define CONTENT_STREAMING_CONTEXT_START_INDEX (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT)
#define CONTENT_STREAMING_CONTEXT_END_INDEX (CONTENT_STREAMING_CONTEXT_START_INDEX + MAX_CONTENT_STREAMING_CONTEXT)

#define CONTENT_TRANSCODE_CONTEXT_START_INDEX (CONTENT_STREAMING_CONTEXT_END_INDEX)
#define CONTENT_TRANSCODE_CONTEXT_END_INDEX (CONTENT_TRANSCODE_CONTEXT_START_INDEX + MAX_TRANSCODING_CONTEXT)

#define CONTENT_TRANSFER_CONTEXT_START_INDEX (CONTENT_TRANSCODE_CONTEXT_END_INDEX)
#define CONTENT_TRANSFER_CONTEXT_END_INDEX   (CONTENT_TRANSFER_CONTEXT_START_INDEX + MAX_CONTENT_TRANSFER_CONTEXT)

/***************************************************************
 *        LOCAL VARIABLES
 ***************************************************************/

static CONTEXT f_core_context[MAX_CONTEXT];
#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
static DEVICE_NO f_last_decoder_with_hd_viewport;
#endif
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
static BOOLEAN f_is_swap_pending =  FALSE;
static SVM_PL_SWAP_CONTEXT f_pending_swap_context_pl = {0};
#endif

static STATUS ContextUpdateDisplayContext(CONTEXT *self, CONTEXT *update);
static STATUS ContextSetOutputWindow(DISPLAY_CONTEXT *context, DEVICE_NO cons_device);
static STATUS ApplyNewDisplayContext(CONTEXT *actual_context, CONTEXT *update_context);
static void ApplyNewComponentContext(CONTEXT *actual_context, CONTEXT *update_context);
static STATUS ApplyNewComponentEnableState(CONTEXT *context);

static STATUS ContextSwap(CONTEXT* pcontext_a, CONTEXT* pcontext_b);
static STATUS ContextSwapDisplayContext(CONTEXT* pcontext_a, CONTEXT* pcontext_b);
static void ContextSwapComponentContext(CONTEXT * pcontext_a,CONTEXT * pcontext_b);
static STATUS ContextSwapDecoderContext(CONTEXT * pcontext_a,CONTEXT * pcontext_b);
static void ContextStopNonVideoComponents(CONTEXT* self);
static void ContextStartComponents(CONTEXT* pcontext_b);
static void ContextSetDefaultSettings(CONTEXT *self, CONTEXT_GROUP group_type);
static STATUS ContextUpdatePlayerContext(CONTEXT *self, PLAYER_CONTEXT *update);
static STATUS ContextUpdateTransCoderContext(CONTEXT *self, TRANSCODER_CONTEXT *update);
static STATUS ContextSetDecoderContext(CONTEXT *pcontext);
static STATUS ContextSwapComponents(CONTEXT* pcontext_a, CONTEXT* pcontext_b);


/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/*******************************************************************************
 *
 * Function:    InitialiseContexts
 * Description: Initialise all context ids to default
 * Returns:     None
 *
 * Parameters:  None
 *
 *****************************************************************************/
void InitialiseContexts(void)
{
    USHORT slot = 0;

    for (slot = 0; slot < MAX_CONTEXT; slot++)
    {
        f_core_context[slot].context_id = CONTEXT_ID_INVALID;
        f_core_context[slot].xconn = XCONNECTION_INVALID;
    }
}

/*******************************************************************************
 *
 * Function:    APIInitialiseContext
 * Description: This API is to create a new context
 * Returns:     OK/ NOT_OK/ ILLEGAL_PARAMETER
 *
 * Parameters:  CONTEXT*          IN : context passed by Engine to create new context
 *                CONTEXT_ID*   OUT : context id returned after creating new context
 *****************************************************************************/
STATUS APIInitialiseContext(CONTEXT *context, CONTEXT_ID *context_id)
{
    USHORT slot = 0;
    STATUS status = NOT_OK;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIInitialiseContext", "Called by task=%03lu", CORE_GET_TASK_ID));
    if ((context == NULL) || (context_id == NULL))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* Only PIP/ FCZ related contexts are initialised by application */
        for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
        {
            if (f_core_context[slot].context_id == CONTEXT_ID_INVALID)
            {
                f_core_context[slot] = *context;
                f_core_context[slot].context_id = slot;
                /* Initialise the internal info variables */
                f_core_context[slot].internal_info.window_enable_to_be_applied = FALSE;
                f_core_context[slot].internal_info.window_size_to_be_applied = FALSE;
                *context_id = slot;
                status = OK;
                break;
            }
        }
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIInitialiseContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}


/*******************************************************************************
 *
 * Function:    APISwapContext
 * Description: This API is to swap two contexts
 * Returns:     OK/ NOT_OK/ ILLEGAL_PARAMETER
 *
 * Parameters:  CONTEXT_ID context_a  IN : ID of one of the contexts to be swapped
 *                 CONTEXT_ID  context_b   IN : Context to which the context_a to be swapped
 *****************************************************************************/
STATUS APISwapContext(CONTEXT_ID context_a, CONTEXT_ID context_b)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_SWAP_CONTEXT payload = {0};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISwapContext", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((context_a != CONTEXT_ID_INVALID) && (context_b != CONTEXT_ID_INVALID))
    {
        payload.context_a = context_a;
        payload.context_b = context_b;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SWAP_CONTEXT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_SWAP_CONTEXT, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);


        if (post_status == OK)
        {
            ret_status = returned_payload.status;
        }
        else
        {
            ret_status = NOT_OK;
        }

    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISwapContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return(ret_status);
}


STATUS APISwapContextComponents(CONTEXT_ID context_a, CONTEXT_ID context_b)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_SWAP_CONTEXT payload = {0};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISwapContextComponents", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((context_a != CONTEXT_ID_INVALID) && (context_b != CONTEXT_ID_INVALID))
    {
        payload.context_a = context_a;
        payload.context_b = context_b;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_SWAP_CONTEXT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_SWAP_CONTEXT_COMPONENTS, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);


        if (post_status == OK)
        {
            ret_status = returned_payload.status;
        }
        else
        {
            ret_status = NOT_OK;
        }

    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISwapContextComponents", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return(ret_status);
}

/*******************************************************************************
 *
 * Function:    APIUpdateContext
 * Description: This API is to update component/dislpay contexts for an existing context
 * Returns:     OK/ NOT_OK/ ILLEGAL_PARAMETER
 *
 * Parameters:CONTEXT_ID    IN : ID of the Context
 *              CONTEXT*    IN : Context information to be updated
 *          ULONG       IN : Context mask to indicate the type of contexts to be updated
 *****************************************************************************/
STATUS APIUpdateContext (CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_CONTEXT payload = {0, 0, NULL};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIUpdateContext",
                "Called by task=%03lu, context_type_mask 0x%08X",
                CORE_GET_TASK_ID, context_type_mask));

    if((context_id != CONTEXT_ID_INVALID) && (context != NULL))
    {
        payload.context_id = context_id;
        payload.context_type_mask = (context_type_mask & CONTEXT_APP_MASK);
        payload.context = context;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_CONTEXT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_UPDATE_CONTEXT, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);

        if (post_status == OK)
        {
            ret_status = returned_payload.status;
        }
        else
        {
            ret_status = NOT_OK;
        }

    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIUpdateContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return(ret_status);
}

/*******************************************************************************
 *
 * Function:    APIContextPrioritisePipVideoPlane
 * Description: This API is to set the zorder of PIP plane over the OSD plane
 * Returns:     OK/ NOT_OK/ ILLEGAL_PARAMETER
 *
 * Parameters:CONTEXT_ID    IN : ID of the Context
 *            BOOLEAN  On true sets PIP plane over the OSD. On false default plane
 *              zorder is retained
 *****************************************************************************/
STATUS APIContextPrioritisePipVideoPlane (CONTEXT_ID context_id, BOOLEAN enable)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIContextPrioritisePipVideoPlane", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(context_id != CONTEXT_ID_INVALID )
    {
        ret_status = HDISHIM_BlenderZlistPIPOverOSD(enable);
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIContextPrioritisePipVideoPlane", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));
    return(ret_status);
}

/*******************************************************************************
 *
 * Function:    APIGetContext
 * Description: This API is to get context information for an existing context
 * Returns:     OK/ ILLEGAL_PARAMETER
 *
 * Parameters:  CONTEXT_ID  IN : ID of the Context
 *              ULONG       IN : Mask to indicate the type of contexts required
 *              CONTEXT*    OUT: Context information
 *****************************************************************************/
STATUS APIGetContext(CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context)
{
    STATUS status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_CONTEXT payload = {0, 0, NULL};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetContext", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((context_id != CONTEXT_ID_INVALID) && (context != NULL))
    {
        payload.context_id = context_id;
        /*Application should be passed with only display and component contxet info*/
        payload.context_type_mask = (context_type_mask & CONTEXT_APP_MASK);
        payload.context = context;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_CONTEXT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                SVM_EV_GET_CONTEXT, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if(post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/*******************************************************************************
 *
 * Function:    APIGetContextIDbyXConnection
 * Description: This API is to get context id by its xconnection
 * Returns:     OK/ ILLEGAL_PARAMETER
 *
 * Parameters:  XCONNECTION     IN : xconnection for which the context is required
 *              CONTEXT_ID*     OUT: Context ID associated with the xconnection
 *
 *****************************************************************************/
STATUS APIGetContextIDbyXConnection (XCONNECTION xconn, CONTEXT_ID *context_id)
{
    STATUS status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_GET_CONTEXT_ID payload = {XCONNECTION_INVALID, NULL};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetContextIDbyXConnection", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((xconn != XCONNECTION_INVALID) && (context_id != NULL))
    {

        payload.xconn = xconn;
        payload.context_id = context_id;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_GET_CONTEXT_ID), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_GET_CONTEXT_ID, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);

        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }

    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetContextIDbyXConnection", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return status;
}

/*******************************************************************************
 *
 * Function:    APIGetNoOfContexts
 * Description: This API is to get the number of context been created by the application
 *              and the total number of contexts supported by the middleware
 * Returns:     OK/ ILLEGAL_PARAMETER
 *
 * Parameters:  USHORT *    OUT: Maximum Number of context supported.
 *              USHORT *    OUT: Number of context being used by application.
 *
 *****************************************************************************/
STATUS APIGetNoOfContexts (USHORT *max_no_contexts, USHORT *used_no_contexts)
{
    STATUS status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN returned_payload = {0};
    SVM_PL_USED_CONTEXT payload = {NULL};
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNoOfContexts", "Called by task=%03lu", CORE_GET_TASK_ID));

    if((max_no_contexts != NULL) && (used_no_contexts != NULL))
    {
        *max_no_contexts = (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT);
        payload.used_no_contexts = used_no_contexts;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SVM_PL_USED_CONTEXT), SVM_EV_QUEUE, APP_TASK, SVM_TASK,
                                 SVM_EV_GET_USED_CONTEXTS, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);

        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNoOfContexts", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultContextDecoder
 *  Description   : This function used for updating the default decoder from default context
 *
 *  Parameters    : none
 *
 *  Changes       : none
 *  Returns       : Decoder id
 *
 ******************************************************************************/
DEVICE_NO GetDefaultContextDecoder(void)
{
    DEVICE_NO decoder = INVALID_DEVICE;
    USHORT slot = 0;
    CORE_CONNECTION *pcc = NULL;

    for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
    {
        if (f_core_context[slot].context_id != CONTEXT_ID_INVALID)
        {
            if(f_core_context[slot].b_primary == TRUE)
            {
                XCGetLock();
                if ((XCGetCoreConnection(f_core_context[slot].xconn, &pcc) == OK) && (pcc->pcons != NULL))
                {
                    decoder = pcc->pcons->cons_device.dev_no;
                }
                else
                {
                    decoder = 0;
                    CONTEXT_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                                "GetDefaultContextDecoder",
                                "Not Able to locate Decoder device for xconn %u", f_core_context[slot].xconn));
                }
                XCFreeLock();
                break;
            }
        }
        else
        {
            decoder = 0;
            CONTEXT_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                    "ContextUpdateDisplayContext",
                        "Default Context NOT FOUND"));
        }
    }
    return(decoder);
}

/*******************************************************************************
 *  Function Name : ContextUpdateDisplayContext
 *  Description   : updates the display context
 *  Parameters    :  CONTEXT *self IN:context whose display context needs to be updated
 *              CONTEXT *update IN:has display context data to be updated
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ContextUpdateDisplayContext(CONTEXT *self, CONTEXT *update)
{
    STATUS status = OK;

    /* Apply the display only if the display is enabled on the context */
    if(update->display_context.enable_diplay == TRUE)
    {
        status = ApplyNewDisplayContext(self, update);
        if(status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextUpdateDisplayContext",
                            "ERROR :Apply new display context failed"));
        }
    }

    memcpy((void*)&self->display_context,(void*)&update->display_context, sizeof(DISPLAY_CONTEXT));

    return(status);
}


STATUS CONTEXT_ApplyDisplaySettings(CONTEXT *pcontext)
{
    STATUS status = OK;
    CORE_CONNECTION *pcc = NULL;
    DISPLAY_CONTEXT *disp_context = NULL;

    if(pcontext != NULL)
    {
        CONTEXT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "CONTEXT_ApplyDisplaySettings",
                     "enable_diplay = %d window_size_to_be_applied = %d window_enable_to_be_applied = %d",
                     pcontext->display_context.enable_diplay,
                     pcontext->internal_info.window_size_to_be_applied,
                     pcontext->internal_info.window_enable_to_be_applied));

        /* Apply the display settings only if the display is enabled on the context */
        if(pcontext->display_context.enable_diplay == TRUE)
        {
            disp_context = &(pcontext->display_context);
            if((XCGetCoreConnection(pcontext->xconn, &pcc) == OK)
                    && (pcc->pcons != NULL))
            {
                if(pcontext->internal_info.window_size_to_be_applied == TRUE)
                {
                    status = ContextSetOutputWindow(disp_context, pcc->pcons->cons_device.dev_no);
                    if(status != OK)
                    {
                        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                    "CONTEXT_ApplyDisplaySettings",
                                    "ERROR :Set Output Window failed"));
                    }
                    pcontext->internal_info.window_size_to_be_applied = FALSE;
                }

                if(pcontext->internal_info.window_enable_to_be_applied == TRUE)
                {
                    status = HDIEnableVideoPlaneXt(pcc->pcons->cons_device.dev_no, disp_context->b_enable_video);
                    if(OK != status)
                    {
                        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                    "CONTEXT_ApplyDisplaySettings",
                                    "ERROR : HDI call to enable video plane failed"));
                    }
                    pcontext->internal_info.window_enable_to_be_applied = FALSE;
                }
            }
        }
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "CONTEXT_ApplyDisplaySettings",
                "status %u", status));
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextUpdatePlayerContext
 *  Description   :
 *  Parameters    :
 *
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ContextUpdatePlayerContext(CONTEXT *self, PLAYER_CONTEXT *update)
{
    STATUS status = OK;

    memcpy(&self->player_context.param, &update->param, sizeof (update->param));

    return status;
}

/*******************************************************************************
 *  Function Name : ContextUpdateTransCoderContext
 *  Description   :
 *  Parameters    :
 *
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ContextUpdateTransCoderContext(CONTEXT *self, TRANSCODER_CONTEXT *update)
{
    STATUS status = OK;

    self->transcoder_context.transcoding_profile_id = update->transcoding_profile_id;

    return status;
}

/*******************************************************************************
 *  Function Name : ContextSetOutputWindow
 *  Description   : Move the output window
 *  Parameters    : IN DISPLAY_CONTEXT*
 *                  IN DEVICE_NO
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ContextSetOutputWindow(DISPLAY_CONTEXT *context, DEVICE_NO cons_device)
{
    HDI_STATUS hdi_status = OK;
#ifdef HDTV
    UBYTE PortIndex = 0;
    UBYTE video_out_grp_offset = HD_VIDEO_OUTPUT_GROUP_OFFSET;
    BOOLEAN port_enabled = FALSE;


    /*Apply for HD ports*/
    for (PortIndex = 0; PortIndex <= (UBYTE)SD; PortIndex++)
    {
        if (HDTVQryPortAvailable((AV_PORT)PortIndex))
        {
            if (HDTVGetPortEnabled((AV_PORT)PortIndex, &port_enabled) == OK &&
                port_enabled == TRUE)
            {
                if(((UBYTE)SD == PortIndex) || ((UBYTE)RGBHV == PortIndex ))
                {
                    video_out_grp_offset = SD_VIDEO_OUTPUT_GROUP_OFFSET;
                }
                else
                {
                    video_out_grp_offset = HD_VIDEO_OUTPUT_GROUP_OFFSET;
                }
                hdi_status = HDISetHDInputVideoWindowXt(cons_device,(AV_PORT)PortIndex, X_POSITION_ZERO,
                                                        Y_POSITION_ZERO, FULL_WIDTH, FULL_HEIGHT);

                CONTEXT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "ContextSetOutputWindow",
                             "video_out_grp_offset = %d left = %d top = %d width = %d height = %d",
                             video_out_grp_offset,
                             context->op_window[video_out_grp_offset].left,
                             context->op_window[video_out_grp_offset].top,
                             context->op_window[video_out_grp_offset].width,
                             context->op_window[video_out_grp_offset].height));

                hdi_status = HDISetHDOutputVideoWindowXt(cons_device,
                                                        (AV_PORT)PortIndex,
                                                         context->op_window[video_out_grp_offset].left,
                                                         context->op_window[video_out_grp_offset].top,
                                                         context->op_window[video_out_grp_offset].width,
                                                         context->op_window[video_out_grp_offset].height);
                if((FEATURE_NOT_SUPPORTED == hdi_status) && (((UBYTE)SD == PortIndex) || ((UBYTE)RGBHV == PortIndex )))
                {
                    hdi_status = HDISetOutputVideoWindowXt(cons_device,
                                                         context->op_window[video_out_grp_offset].left,
                                                         context->op_window[video_out_grp_offset].top,
                                                         context->op_window[video_out_grp_offset].width,
                                                         context->op_window[video_out_grp_offset].height);
                }

                hdi_status = HDIEnableHDIOVideoWindowsXt(cons_device,(AV_PORT)PortIndex,TRUE,TRUE);

                if(OK != hdi_status)
                {
                    CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextSetOutputWindow",
                            "ERROR : HDI call to set HD output window failed"));
                }
            }
        }
    }
#else

    hdi_status = HDISetHDInputVideoWindowXt(cons_device, SD, X_POSITION_ZERO, Y_POSITION_ZERO, FULL_WIDTH, FULL_HEIGHT);

    CONTEXT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "ContextSetOutputWindow",
                 "left = %d top = %d width = %d height = %d",
                 context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].left,
                 context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].top,
                 context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].width,
                 context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].height));
    /*Apply for SD port*/
    hdi_status = HDISetHDOutputVideoWindowXt(cons_device,
                                             SD,
                                             context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].left,
                                             context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].top,
                                             context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].width,
                                             context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].height);

    if(FEATURE_NOT_SUPPORTED == hdi_status)
    {
       hdi_status = HDISetOutputVideoWindowXt(cons_device,
                                              context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].left,
                                              context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].top,
                                              context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].width,
                                              context->op_window[SD_VIDEO_OUTPUT_GROUP_OFFSET].height);
    }
    hdi_status = HDIEnableHDIOVideoWindowsXt(cons_device, SD, TRUE, TRUE);

    if(hdi_status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "MoveOutputWindow",
                "ERROR : HDI call to move SD output window failed"));
    }
#endif
    return (hdi_status);
}

/*******************************************************************************
 *  Function Name : ApplyNewDisplayContext
 *  Description   : Applying the new display context
 *  Parameters    : IN actual_context
 *                  IN update_context
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ApplyNewDisplayContext(CONTEXT *actual_context, CONTEXT *update_context)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
    DISPLAY_CONTEXT *actual = NULL;
    DISPLAY_CONTEXT *update = NULL;

    actual = &(actual_context->display_context);
    update = &(update_context->display_context);

    if ((XCGetCoreConnection(actual_context->xconn, &pcc) == OK) && (pcc->pcons != NULL))
    {
        status = ContextSetOutputWindow(update, pcc->pcons->cons_device.dev_no);
        if(status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ApplyNewDisplayContext",
                    "ERROR :Set Output Window failed"));
        }
        actual_context->internal_info.window_size_to_be_applied = FALSE;

        if(((actual->b_enable_video) != (update->b_enable_video)))
        {
            status = HDIEnableVideoPlaneXt(pcc->pcons->cons_device.dev_no, update->b_enable_video);
            if(OK != status)
            {
                CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ApplyNewDisplayContext",
                    "ERROR : HDI call to enable video plane failed"));
            }
            actual_context->internal_info.window_enable_to_be_applied = FALSE;
        }
    }
    else
    {
        /* Handled the use case where application updates display context before any xconn/decoder association with  */
        /* the context is done. Cache the application settings for video window and enable to be applied in future */
        actual_context->internal_info.window_size_to_be_applied = TRUE;
        if(((actual->b_enable_video) != (update->b_enable_video)))
        {
            actual_context->internal_info.window_enable_to_be_applied = TRUE;
        }
        status = OK;
        CONTEXT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ApplyNewDisplayContext",
                    "window_size_to_be_applied = %d window_enable_to_be_applied = %d ",
                    actual_context->internal_info.window_size_to_be_applied,
                    actual_context->internal_info.window_enable_to_be_applied));
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : ApplyNewComponentEnableState
 *  Description   : Applying the new component enable state on the context
 *  Parameters    : IN context
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS ApplyNewComponentEnableState(CONTEXT *context)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
    SVM_PL_STOP_VIDEO_DECODING pl_video = {XCONNECTION_INVALID, FZ_DEFAULT};

    if (XCGetCoreConnection(context->xconn, &pcc) == OK)
    {
        if (context->component_context.comp_enable == COMPONENT_ENABLED)
        {
            if (pcc->state >= XC_ESTABLISHED)
            {
                status = ActionStartVideoDecoding(&(context->xconn));
                if(status != OK)
                {
                    CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "ApplyNewComponentEnableState",
                                "ERROR : Start video decoding failed"));
                }
            }
        }
        else if (context->component_context.comp_enable == COMPONENT_DISABLED)
        {
            if (pcc->state > XC_PENDING)
            {
                pl_video.xconnection = context->xconn;
                pl_video.stop_mode = context->component_context.stop_mode;

                status = ActionStopVideoDecoding(&pl_video);
                if(status != OK)
                {
                    CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "ApplyNewComponentEnableState",
                                "ERROR : Stop video decoding failed"));
                }
            }
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ApplyNewComponentContext
 *  Description   : Applying the new component context
 *  Parameters    : IN actual_context
 *                  IN update_context
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ApplyNewComponentContext(CONTEXT *actual_context, CONTEXT *update_context)
{
#ifdef OSN_VIDEO_LOSS_TEMP_FIX
    STATUS status = NOT_OK;
    COMPONENT_ENABLE_STATE cecache = COMPONENT_NO_CONTROL;
#endif /* OSN_VIDEO_LOSS_TEMP_FIX */
    COMPONENT_CONTEXT *actual = NULL;
    COMPONENT_CONTEXT *update = NULL;

    actual = &actual_context->component_context;
    update = &update_context->component_context;

    CONTEXT_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ApplyNewComponentContext",
                "OLD=> Ttxt %d, Subt %d, Dsmcc %d, audioAllowed %d, compEnable %d, stopMode %d",
                actual->b_start_teletext, actual->b_start_subtitle, actual->b_start_dsmcc,
                actual->b_audio_allowed, actual->comp_enable, actual->stop_mode));

    CONTEXT_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ApplyNewComponentContext",
                "NEW=> Ttxt %d, Subt %d, Dsmcc %d, audioAllowed %d, compEnable %d, stopMode %d",
                update->b_start_teletext, update->b_start_subtitle, update->b_start_dsmcc,
                update->b_audio_allowed, update->comp_enable, update->stop_mode));

    /*Perform action only on primary context*/
    if(actual_context->b_primary == TRUE)
    {
        if(actual->b_audio_allowed != update->b_audio_allowed)
        {
            actual->b_audio_allowed = update->b_audio_allowed;
            if(update->b_audio_allowed == TRUE)
            {
                XCAssignAudioDecoder(actual_context->xconn, actual_context);
                EnableComponent(actual_context, CT_AUDIO);
            }
            else
            {
                DisableComponent(actual_context, CT_AUDIO);
                XCRemoveAudioDecoder(actual_context->xconn, actual_context);
            }
        }
        if(actual->b_start_teletext != update->b_start_teletext)
        {
            actual->b_start_teletext = update->b_start_teletext;
            if(update->b_start_teletext == TRUE)
            {
                EnableComponent(actual_context, CT_TELETEXT);
            }
            else
            {
                DisableComponent(actual_context, CT_TELETEXT);
            }
        }
        if(actual->b_start_dsmcc != update->b_start_dsmcc)
        {
            actual->b_start_dsmcc = update->b_start_dsmcc;
            if(update->b_start_dsmcc == TRUE)
            {
                EnableComponent(actual_context, CT_DSMCC);
            }
            else
            {
                DisableComponent(actual_context, CT_DSMCC);
            }
        }
        if(actual->b_start_subtitle != update->b_start_subtitle)
        {
            actual->b_start_subtitle = update->b_start_subtitle;
            if(update->b_start_subtitle == TRUE)
            {
                EnableComponent(actual_context, CT_SUBTITLES);
            }
            else
            {
                DisableComponent(actual_context, CT_SUBTITLES);
            }
        }
    }
    /* Apply component enable state for all contexts */
    if(actual->comp_enable != update->comp_enable)
    {
#ifdef OSN_VIDEO_LOSS_TEMP_FIX
        cecache = actual->comp_enable;
        actual->comp_enable = update->comp_enable;
        actual->stop_mode = update->stop_mode;
        status = ApplyNewComponentEnableState(actual_context);
        if(OK != status)
        {
            actual->comp_enable = cecache;
        }
#else  /* OSN_VIDEO_LOSS_TEMP_FIX */
        actual->comp_enable = update->comp_enable;
        actual->stop_mode = update->stop_mode;
        ApplyNewComponentEnableState(actual_context);
#endif /* OSN_VIDEO_LOSS_TEMP_FIX */
    }
}

/*******************************************************************************
 *  Function Name : ActionGetContext
 *  Description   : Gives the context information asked based on the mask
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionGetContext(void *payload)
{
    USHORT slot = 0;
    STATUS status = ILLEGAL_PARAMETER;
    SVM_PL_CONTEXT *pload = (SVM_PL_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionGetContext","ENTRY!!!"));

    for (slot = 0; slot < MAX_CONTEXT; slot++)
    {
        if (f_core_context[slot].context_id == pload->context_id)
        {
            pload->context->b_primary = f_core_context[slot].b_primary;
            pload->context->xconn = f_core_context[slot].xconn;
            pload->context->context_id = f_core_context[slot].context_id;

            if(pload->context_type_mask == CONTEXT_TYPE_NONE)
            {
                status = OK;
            }
            else
            {
                if(pload->context_type_mask & CONTEXT_TYPE_DISPLAY)
                {
                    pload->context->display_context = f_core_context[slot].display_context;
                    status = OK;
                }
                if(pload->context_type_mask & CONTEXT_TYPE_COMPONENT)
                {
                    pload->context->component_context = f_core_context[slot].component_context;
                    status = OK;
                }
                if(pload->context_type_mask & CONTEXT_TYPE_DECODER)
                {
                    pload->context->decoder_context = f_core_context[slot].decoder_context;
                    status = OK;
                }
                if(pload->context_type_mask & CONTEXT_TYPE_PLAYER)
                {
                    pload->context->player_context = f_core_context[slot].player_context;
                    status = OK;
                }
                if (pload->context_type_mask & CONTEXT_TYPE_TRANSCODER)
                {
                    pload->context->transcoder_context  = f_core_context[slot].transcoder_context;
                    status = OK;
                }

                if (pload->context_type_mask & CONTEXT_TYPE_RECORDER)
                {
                }

                if (pload->context_type_mask & CONTEXT_TYPE_DEVICE)
                {
                }

            }
            break;
        }
    }
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionGetContext","EXIT!!!"));
    return(status);
}

/*******************************************************************************
 *  Function Name : ActionGetContextID
 *  Description   : Gives the context identifier based on xconnection
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionGetContextID(void *payload)
{
    USHORT slot = 0;
    STATUS status = ILLEGAL_PARAMETER;
    SVM_PL_GET_CONTEXT_ID *pload = (SVM_PL_GET_CONTEXT_ID *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionGetContextID","ENTRY!!!"));

    for (slot = 0; slot < MAX_CONTEXT; slot++)
    {
        if (f_core_context[slot].xconn == pload->xconn)
        {
            *(pload->context_id) = f_core_context[slot].context_id;
            status = OK;
            break;
        }
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionGetContextID","EXIT!!!"));

    return(status);
}

/*******************************************************************************
 *  Function Name : ActionGetUsedContexts
 *  Description   : Gives the maximum number of used contexts
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionGetUsedContexts(void *payload)
{
    USHORT slot = 0;
    USHORT no_used_contexts = 0;
    STATUS status = OK;
    SVM_PL_USED_CONTEXT *pload = (SVM_PL_USED_CONTEXT*)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionGetUsedContexts","ENTRY!!!"));
    for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
    {
        if (f_core_context[slot].context_id != CONTEXT_ID_INVALID)
        {
            no_used_contexts++;
        }
    }
    *(pload->used_no_contexts) = no_used_contexts;
    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionGetUsedContexts","EXIT!!!"));
    return (status);
}

/*******************************************************************************
 *  Function Name : ActionUpdateContext
 *  Description   : Updates the context info based on the mask
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionUpdateContext(void *payload)
{
    USHORT slot = 0;
    STATUS status = ILLEGAL_PARAMETER;
    SVM_PL_CONTEXT *pload = (SVM_PL_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionUpdateContext","ENTRY!!!"));

    for (slot = 0; slot < MAX_CONTEXT; slot++)
    {
        if (f_core_context[slot].context_id == pload->context_id)
        {
            if(pload->context_type_mask == CONTEXT_TYPE_NONE)
            {
                status = OK;
            }
            else
            {
                if(pload->context_type_mask & CONTEXT_TYPE_DISPLAY)
                {
                    status = ContextUpdateDisplayContext(&f_core_context[slot], pload->context);
                }
                if(pload->context_type_mask & CONTEXT_TYPE_COMPONENT)
                {
                   ApplyNewComponentContext(&f_core_context[slot], pload->context);
                   status = OK;
                }

                if(pload->context_type_mask & CONTEXT_TYPE_PLAYER)
                {
                    /*Implementation maybe added in future*/
                    ContextUpdatePlayerContext(&f_core_context[slot], &pload->context->player_context);
                    status = OK;
                }

                if(pload->context_type_mask & CONTEXT_TYPE_TRANSCODER)
                {
                    /*Implementation maybe added in future*/
                    ContextUpdateTransCoderContext(&f_core_context[slot], &pload->context->transcoder_context);
                    status = OK;
                }

                if(pload->context_type_mask & CONTEXT_TYPE_RECORDER)
                {
                    /*Implementation maybe added in future*/
                    status = OK;
                }
                if(pload->context_type_mask & CONTEXT_TYPE_DECODER)
                {
                    /*Implementation maybe added in future*/
                    status = OK;
                }
                if(pload->context_type_mask & CONTEXT_TYPE_DEVICE)
                {
                    /*Implementation maybe added in future*/
                    status = OK;
                }
            }
            break;
        }
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionUpdateContext","EXIT!!!"));

    return(status);
}

/*******************************************************************************
 *  Function Name : ActionSwapContexts
 *  Description   : Swaps the contexts
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSwapContexts(void *payload)
{
    CONTEXT *pcontext_a = NULL;
    CONTEXT *pcontext_b = NULL;
    STATUS status = ILLEGAL_PARAMETER;

    SVM_PL_SWAP_CONTEXT *swap_context = (SVM_PL_SWAP_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwapContexts","ENTRY!!!"));

    if((CONTEXT_GetContextByID(swap_context->context_a, &pcontext_a)== OK) &&
        (CONTEXT_GetContextByID(swap_context->context_b, &pcontext_b)== OK))
    {
        status =  ContextSwap(pcontext_a, pcontext_b);
    }
    else
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSwapContexts","CONTEXT_GetContextByID FAILED!!!"));
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwapContexts","EXIT!!!"));
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextSwapComponents
 *  Description   : Swaps the context components
 *  Parameters    : IN pcontext_a
 *                : IN pcontext_b
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ContextSwapComponents(CONTEXT* pcontext_a, CONTEXT* pcontext_b)
{
    STATUS status = NOT_OK;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ContextSwapComponents","ENTRY!!!"));
#ifdef CDI
    /* Stop all components except video on both contexts */
    ContextStopNonVideoComponents(pcontext_a);
    ContextStopNonVideoComponents(pcontext_b);

    /* Swap the component contexts */
    ContextSwapComponentContext(pcontext_a, pcontext_b);

    /* Swap and set the decoder contexts */
    status = ContextSwapDecoderContext(pcontext_a, pcontext_b);
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ContextSwapComponents",
                "ERROR : Swap of the decoder contexts failed"));
    }

    /*Start all components on both contexts*/
    ContextStartComponents(pcontext_a);
    ContextStartComponents(pcontext_b);
#endif
    return(status);
}

/*******************************************************************************
 *  Function Name : ActionSwapContextComponents
 *  Description   : Swaps the context components
 *  Parameters    : IN payload
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSwapContextComponents(void *payload)
{
    CONTEXT *pcontext_a = NULL;
    CONTEXT *pcontext_b = NULL;
    STATUS status = ILLEGAL_PARAMETER;

    SVM_PL_SWAP_CONTEXT *swap_context = (SVM_PL_SWAP_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwapContextComponents","ENTRY!!!"));

    /* Problem: In multiview case, when alexa uttrence for left/right was made complete audio loss was observed.
       Reason : When Alexa uttered, Alexa calls MW to release the Audio decoder 0, so MW detaches the audio decoder0
       from audio mixer and attaches the audio decoder 1 with audio mixer(audio decoder 1 will be used by alexa),
       now application calls swap context in which audiodecoder0 start is called where audio decoder 0 is not yet
       attached to audio mixer, as audiomixer is still not detached from audiodecoder1 which causes the audio mixer
       to go into an abnormal state and causing audio loss permanently.
       Solution: Keep the swap pending when audio decoder0 is release, and do the swap once audio decoder 0 is reacquired by MW.
    */
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    if(IsAudioResourcesReleased() == FALSE)
    {
#endif
        if((CONTEXT_GetContextByID(swap_context->context_a, &pcontext_a)== OK) &&
           (CONTEXT_GetContextByID(swap_context->context_b, &pcontext_b)== OK))
        {
            status =  ContextSwapComponents(pcontext_a, pcontext_b);
        }
        else
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSwapContextComponents","CONTEXT_GetContextByID FAILED!!!"));
        }
#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
    }
    else
    {
        f_pending_swap_context_pl = *swap_context;
        f_is_swap_pending = TRUE;
        status = OK;
    }
#endif

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwapContextComponents","EXIT!!!"));
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextSwap
 *  Description   : Swaps the contexts
 *  Parameters    : IN pcontext_a
 *                : IN pcontext_b
 *  Returns       : NONE
 *
 ******************************************************************************/
static STATUS ContextSwap(CONTEXT* pcontext_a, CONTEXT* pcontext_b)
{
#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
    DEVICE_NO decoder = INVALID_DEVICE;
#endif

#ifdef CORE_FIX_FOR_AUDIO_DELAY_ON_OTT_SWAP
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc_a = NULL;
    CORE_CONNECTION *pcc_b = NULL;
    BOOLEAN temp = FALSE;
    XCONNECTION xconn = XCONNECTION_INVALID;

#ifdef CDI
    /*Stop all components except video on both contexts*/
    ContextStopNonVideoComponents(pcontext_a);
    ContextStopNonVideoComponents(pcontext_b);

    /*Swap the display and component contexts*/
    status = ContextSwapDisplayContext(pcontext_a, pcontext_b);
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ContextSwap",
                "ERROR : Swap of the display contexts failed"));
    }
    ContextSwapComponentContext(pcontext_a, pcontext_b);

    /*Swap the primary flag between the contexts*/
    temp = pcontext_a->b_primary;
    pcontext_a->b_primary = pcontext_b->b_primary;
    pcontext_b->b_primary = temp;

    /*Swap and set the decoder contexts*/
    status = ContextSwapDecoderContext(pcontext_a, pcontext_b);
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ContextSwap",
                "ERROR : Swap of the decoder contexts failed"));
    }

    if((XCGetCoreConnection(pcontext_a->xconn, &pcc_a) == OK)
        && (XCGetCoreConnection(pcontext_b->xconn, &pcc_b) == OK)
        && (pcc_a->pcons != NULL)
        && (pcc_b->pcons != NULL))
    {
        /*Swap the video of the contexts*/
        status = HDISwapVideo(pcc_a->pcons->cons_device.dev_no, pcc_b->pcons->cons_device.dev_no);
        if(status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwap",
                    "ERROR : HDI call to swap video failed"));
        }
    }
#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
    /* Handling the case in DBS where only 1 HD viewport is supported
    and should be applied only to primary context */
    else if((pcontext_a->b_primary == TRUE) || (pcontext_b->b_primary == TRUE))
    {
        decoder = CONTEXT_GetLastPrimaryDecoder();
        status = HDIEnableVideoPlaneXt(decoder, FALSE);
        if(OK != status)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "ContextSwap",
                        "ERROR : HDI call to disable primary decoder video plane failed"));
        }
        if((pcontext_a->b_primary == TRUE) &&
           (XCGetCoreConnection(pcontext_a->xconn, &pcc_a) == OK))
        {
            status = HDISwapVideo(decoder , pcc_a->pcons->cons_device.dev_no);
            if(status != OK)
            {
                CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextSwap",
                            "ERROR : HDI call to swap video failed"));
            }
        }
        else if((pcontext_b->b_primary == TRUE) &&
           (XCGetCoreConnection(pcontext_b->xconn, &pcc_b) == OK))
        {
            status = HDISwapVideo(decoder , pcc_b->pcons->cons_device.dev_no);
            if(status != OK)
            {
                CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextSwap",
                            "ERROR : HDI call to swap video failed"));
            }
        }
    }
#endif
    /*Start all components on both contexts*/
    ContextStartComponents(pcontext_a);
    ContextStartComponents(pcontext_b);

#ifdef CORE_FIX_FOR_AUDIO_DELAY_ON_OTT_SWAP
    /* CSCvg12854
           Fix for Audio sync issue observed on OTT swap in SBS*/

    status =  COREGetProducerDevInfo(
                        pcontext_b->xconn,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != status )
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "COREGetProducerDevInfo",
                            "COREGetProducerDevInfo failed xconnection %d",pcontext_b->xconn));
    }
    else
    {
        if(prod_sub_type == PRODUCER_DEV_SUB_TYPE_ABR)
        {
        /*  retun status of HDISHIM_SetPositionForAVSync() is not of interest*/
            HDISHIM_SetPositionForAVSync(pcontext_b->xconn);
        }
    }

#endif/*#if defined(CORE_FIX_FOR_AUDIO_DELAY_ON_OTT_SWAP) */

    /* Applying copy protection on MAIN context considering below:*/
    /* 1. PIP will be dismissed when copy protection is enabled */
    /* 2. Currently no handling for swap between FCZ and PIP context */
#ifdef HDTV
    if(pcontext_a->b_primary == TRUE)
    {
        xconn = pcontext_a->xconn;
    }
    else if(pcontext_b->b_primary == TRUE)
    {
        xconn = pcontext_b->xconn;
    }
    status = HDTVApplyCopyProtection(xconn);
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwap",
                    "ERROR : Applying copy protection failed"));
    }
#endif

    /* Apply display settings */
    if ((pcontext_b->display_context.b_apply_aspect_ratio == TRUE)
        && (pcontext_a->display_context.b_apply_aspect_ratio == FALSE))
    {
        ApplyNewDisplaySettings(pcontext_b->xconn);
    }
    else if((pcontext_a->display_context.b_apply_aspect_ratio == TRUE)
        && (pcontext_b->display_context.b_apply_aspect_ratio == FALSE))
    {
        ApplyNewDisplaySettings(pcontext_a->xconn);
    }

#endif
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextSwapDisplayContext
 *  Description   : Swaps the display contexts
 *  Parameters    : IN pcontext_a
 *                : IN pcontext_b
 *  Returns       : NONE
 *
 ******************************************************************************/
static STATUS ContextSwapDisplayContext(CONTEXT* pcontext_a, CONTEXT* pcontext_b)
{
    DISPLAY_CONTEXT swap_variable;
    CORE_CONNECTION *pcc = NULL;
    STATUS status = OK;

    /* For FCZ disable the video on MAIN */
    if((pcontext_a->display_context.enable_diplay == FALSE)&&
            (pcontext_b->display_context.enable_diplay == TRUE))
    {
        if ((XCGetCoreConnection(pcontext_b->xconn, &pcc) == OK) && (pcc->pcons != NULL))
        {
            status = HDIEnableVideoPlaneXt(pcc->pcons->cons_device.dev_no, FALSE);
            if(OK != status)
            {
                CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextSwapDisplayContext",
                            "ERROR : HDI call to disable video plane failed"));
            }
        }
    }
    else if((pcontext_a->display_context.enable_diplay == TRUE)&&
            (pcontext_b->display_context.enable_diplay == FALSE))
    {
        if ((XCGetCoreConnection(pcontext_a->xconn, &pcc) == OK) && (pcc->pcons != NULL))
        {
            status = HDIEnableVideoPlaneXt(pcc->pcons->cons_device.dev_no, FALSE);
            if(OK != status)
            {
                CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "ContextSwapDisplayContext",
                            "ERROR : HDI call to disable video plane failed"));
            }
        }
    }
    memcpy((void*)&swap_variable,(void*)&pcontext_a->display_context,sizeof(DISPLAY_CONTEXT));
    memcpy((void*)&pcontext_a->display_context,(void*)&pcontext_b->display_context,sizeof(DISPLAY_CONTEXT));
    memcpy((void*)&pcontext_b->display_context,(void*)&swap_variable,sizeof(DISPLAY_CONTEXT));
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextSwapComponentContext
 *  Description   : Swaps the component contexts
 *  Parameters    : IN pcontext_a
 *                : IN pcontext_b
 *  Returns       : NONE
 *
 ******************************************************************************/
static void ContextSwapComponentContext(CONTEXT * pcontext_a,CONTEXT * pcontext_b)
{
    COMPONENT_CONTEXT swap_variable;

/* Swap all the members other than component enable and video stop mode */
    memcpy((void*)&swap_variable, (void*)&pcontext_a->component_context, sizeof(COMPONENT_CONTEXT));
    pcontext_a->component_context.b_audio_allowed = pcontext_b->component_context.b_audio_allowed;
    pcontext_a->component_context.b_start_dsmcc = pcontext_b->component_context.b_start_dsmcc;
    pcontext_a->component_context.b_start_subtitle = pcontext_b->component_context.b_start_subtitle;
    pcontext_a->component_context.b_start_teletext = pcontext_b->component_context.b_start_teletext;

    pcontext_b->component_context.b_audio_allowed = swap_variable.b_audio_allowed;
    pcontext_b->component_context.b_start_dsmcc = swap_variable.b_start_dsmcc;
    pcontext_b->component_context.b_start_subtitle = swap_variable.b_start_subtitle;
    pcontext_b->component_context.b_start_teletext = swap_variable.b_start_teletext;
}

/*******************************************************************************
 *  Function Name : ContextSwapDecoderContext
 *  Description   : Swaps the decoder contexts
 *  Parameters    : IN pcontext_a
 *                : IN pcontext_b
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ContextSwapDecoderContext(CONTEXT * pcontext_a, CONTEXT * pcontext_b)
{
    STATUS status = OK;
#ifdef CDI
    CONTEXT *pcontext = NULL;
    CORE_CONNECTION *pcc = NULL;
    CORE_CONNECTION *pcc_a = NULL;
    CORE_CONNECTION *pcc_b = NULL;
    HDI_DECODER_CONTEXT dec_a = {0};
    HDI_DECODER_CONTEXT dec_b = {0};

    if((XCGetCoreConnection(pcontext_a->xconn, &pcc_a) == OK)
        && (XCGetCoreConnection(pcontext_b->xconn, &pcc_b) == OK)
        && (pcc_a->pcons != NULL)
        && (pcc_b->pcons != NULL))
    {
        /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
        /* PURPOSE: Assign current xconn with audio decoder when exit from mosaic iapp */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_FIX)
        dec_a.xconnection = pcontext_a->xconn;
#endif
        /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */

        dec_a.isPrimary = (UBYTE)pcontext_a->b_primary;
        dec_a.no_video_decoders = pcontext_a->decoder_context.no_video_decoders;
        dec_a.VideoDecoderNr[0] = pcontext_a->decoder_context.video_decoder_nr[0];

        /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
        /* PURPOSE: Assign current xconn with audio decoder when exit from mosaic iapp */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_FIX)
        dec_b.xconnection= pcontext_b->xconn;
#endif
        /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */

        dec_b.isPrimary = (UBYTE)pcontext_b->b_primary;
        dec_b.no_video_decoders = pcontext_b->decoder_context.no_video_decoders;
        dec_b.VideoDecoderNr[0] = pcontext_b->decoder_context.video_decoder_nr[0];

        if(pcontext_a->decoder_context.audio_decoder_nr[0] != INVALID_DEVICE )
        {
            pcontext_b->decoder_context.audio_decoder_nr[0] = pcontext_a->decoder_context.audio_decoder_nr[0];
            pcontext_b->decoder_context.no_audio_decoders = pcontext_a->decoder_context.no_audio_decoders;
            pcontext_a->decoder_context.audio_decoder_nr[0] = INVALID_DEVICE;
            pcontext_a->decoder_context.no_audio_decoders = 0;
        }
        else
        {
            pcontext_a->decoder_context.audio_decoder_nr[0] = pcontext_b->decoder_context.audio_decoder_nr[0];
            pcontext_a->decoder_context.no_audio_decoders = pcontext_b->decoder_context.no_audio_decoders;
            pcontext_b->decoder_context.audio_decoder_nr[0] = INVALID_DEVICE;
            pcontext_b->decoder_context.no_audio_decoders = 0;
        }
        dec_a.AudioDecoderNr[0] = pcontext_a->decoder_context.audio_decoder_nr[0];
        dec_a.no_audio_decoders = pcontext_a->decoder_context.no_audio_decoders;
        dec_b.AudioDecoderNr[0] = pcontext_b->decoder_context.audio_decoder_nr[0];
        dec_b.no_audio_decoders = pcontext_b->decoder_context.no_audio_decoders;

        status = HDISetDecoderContext(pcc_a->pcons->cons_device.dev_no, &dec_a);
        if(status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwapDecoderContext",
                    "ERROR : HDI call to set first decoder context failed"));
        }
        status = HDISetDecoderContext(pcc_b->pcons->cons_device.dev_no, &dec_b);
        if(status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwapDecoderContext",
                    "ERROR : HDI call to set second decoder context failed"));
        }
    }
    /* Handling the scenario of swap of contexts with invalid xconnection. Get audio decoder
    from the resource pool and then set the decoder context */
    else
    {
        /* Check for the audio allowed status prior to allocating and setting audio decoder */
        if (pcontext_a->component_context.b_audio_allowed == TRUE)
        {
            status = ContextSetDecoderContext(pcontext_a);
        }
        else if (pcontext_b->component_context.b_audio_allowed == TRUE)
        {
            status = ContextSetDecoderContext(pcontext_b);
        }
    }
#endif
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextSetDecoderContext
 *  Description   : Get the audio decoder and sets the decoder contexts
 *  Parameters    : IN pcontext
 *  Returns       : OK/ NOT_OK
 *
 ******************************************************************************/
static STATUS ContextSetDecoderContext(CONTEXT *pcontext)
{
    STATUS status = NOT_OK;
#ifdef CDI
    CORE_CONNECTION *pcc = NULL;
    HDI_DECODER_CONTEXT dec_context = {0};

    if ((XCGetCoreConnection(pcontext->xconn, &pcc) == OK) &&
       (pcc->pcons != NULL))
    {
        /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
        /* PURPOSE: Assign current xconn with audio decoder when exit from mosaic iapp */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_FIX)
        dec_context.xconnection = pcontext->xconn;
#endif
        /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */

        dec_context.isPrimary = (UBYTE)pcontext->b_primary;
        dec_context.no_video_decoders = pcontext->decoder_context.no_video_decoders;
        dec_context.VideoDecoderNr[0] = pcontext->decoder_context.video_decoder_nr[0];

        status = XCGetAudioDecoder(pcontext->context_id, &(pcontext->decoder_context));
        if (status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwapDecoderContext",
                    "ERROR : HDI call to get audio decoder context failed"));
        }
        dec_context.AudioDecoderNr[0] = pcontext->decoder_context.audio_decoder_nr[0];
        dec_context.no_audio_decoders = pcontext->decoder_context.no_audio_decoders;

        status = HDISetDecoderContext(pcc->pcons->cons_device.dev_no, &dec_context);
        if (status != OK)
        {
            CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ContextSwapDecoderContext",
                    "ERROR : HDI call to set second decoder context failed"));
        }
    }
#endif
    return(status);
}

/*******************************************************************************
 *  Function Name : ContextStopNonVideoComponents
 *  Description   : Stops all the components other than video component
 *  Parameters    : CONTEXT* self IN
 *  Returns       : OK,NOT_OK
 *
 ******************************************************************************/
static void ContextStopNonVideoComponents(CONTEXT* self)
{
    CORE_CONNECTION *pcc = NULL;
    MODULE **cons_modules =NULL;
    MODULE *module = NULL;
    COMPONENT_TYPE mod_num = CT_END;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if ((XCGetCoreConnection(self->xconn, &pcc) == OK)&& (pcc->pcons != NULL))
    {
        dec_cons = XCGetDecoderConsumer(pcc);

        cons_modules = dec_cons->modules;

        SetClearingPidRequiredFlagForDemux(pcc->pdemux->demux_device.dev_no);

        for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
        {
            module = cons_modules[mod_num];
            if(module->type != CT_VIDEO)
            {
                if(ComponentState(module) == CS_RUNNING)
                {
                    /*CQ 1504482 - no subtitles seen  after swap*/
                    if(CT_SUBTITLES == module->type)
                    {
                        SubtFilterEnd();
                    }
                    module->method->Disable(module);
                }
                else
                {
                    /* Stop the DSMCC module even if it is not in running state */
                    /* to handle future start request                          */
                    if(CT_DSMCC == module->type || CT_AUDIO == module->type)
                    {
                        module->method->Disable(module);
                    }
                }
            }
        }
        ResetClearingPidRequiredFlagForDemux(pcc->pdemux->demux_device.dev_no);

        /* notify Verifier of ES through CASM */
        UpdateCaSystem(self->xconn);
    }
}

/*******************************************************************************
 *  Function Name : ContextStartComponents
 *  Description   : Starts all the components required in the context
 *  Parameters    : IN self
 *  Returns       : OK,NOT_OK
 *
 ******************************************************************************/
static void ContextStartComponents(CONTEXT* self)
{
    CORE_CONNECTION *pcc = NULL;
    COMPONENT_TYPE mod_num = CT_END;
    MODULE **cons_modules = NULL;
    MODULE *module = NULL;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if ((XCGetCoreConnection(self->xconn, &pcc) == OK) && (pcc->pcons != NULL))
    {
        /* Update PIDs if the xconnection is running */
        if (pcc->state > XC_ESTABLISHED)
        {
            dec_cons = XCGetDecoderConsumer(pcc);

            /* Update PIDs for all enabled modules */
            cons_modules = dec_cons->modules;

            for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
            {
                module = cons_modules[mod_num];
                if(IsModuleEnabled(module, self) == TRUE)
                {
                    /*CQ 1504482 - no subtitles seen  after swap*/
                    if(CT_SUBTITLES == module->type)
                    {
                        SubtFilterInit(pcc->pdemux->demux_device.dev_no, pcc->pdemux->num_data_filters);
                    }
                    UpdatePid(module, XCGetServiceId(pcc));
                }
            }

            /* notify Verifier of ES through CASM */
            UpdateCaSystem(pcc->xconnection);
        }
    }
}

/*******************************************************************************
 *
 * Function:    ContextSetDefaultSettings
 * Description: Set the default settings for the context based on the feature ID
 * Returns:     None
 *
 * Parameters:  CONTEXT*      IN/OUT : context to which the default settings are set
 *              CONTEXT_GROUP IN : Context group for which the settings to be set
 *****************************************************************************/
static void ContextSetDefaultSettings(CONTEXT *self, CONTEXT_GROUP group_type)
{
    switch (group_type)
    {
        case CONTEXT_GROUP_TRANSCODING:
            self->b_primary = TRUE;
            self->display_context.b_apply_aspect_ratio = FALSE;
            self->component_context.b_audio_allowed = TRUE;
            self->component_context.b_start_dsmcc   = FALSE;
            self->component_context.b_start_subtitle = FALSE;
            self->component_context.b_start_teletext = FALSE;
            self->xconn = XCONNECTION_INVALID;
            break;

        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : CONTEXT_UpdateDecoderContext
 *  Description   : Returns the xconnection corresponding to the context id passed
 *  Parameters    : IN context_id
 *                              DECODER_CONTEXT dec_context
 *  Returns       : None
 *
 ******************************************************************************/
void CONTEXT_UpdateDecoderContext(CONTEXT_ID context_id,DECODER_CONTEXT *dec_context)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CONTEXT_UpdateDecoderContext","context_id:%u",context_id));

    if(dec_context != NULL)
    {
        /*We can directly index f_core_context[] as context_id is same as the corresponding slot in the context array*/
        if((context_id != CONTEXT_ID_INVALID)&&(context_id < MAX_CONTEXT))
        {
            memcpy((void*)&f_core_context[context_id].decoder_context,(void*)dec_context, sizeof(DECODER_CONTEXT));
        }
    }
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetXconnection
 *  Description   : Returns the xconnection corresponding to the context id passed
 *  Parameters    : IN context_id
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
XCONNECTION CONTEXT_GetXconnection(CONTEXT_ID context_id)
{
    XCONNECTION xconn = XCONNECTION_INVALID;

    /*We can directly index f_core_context[] as context_id is same as the corresponding slot in the context array*/
    if((context_id != CONTEXT_ID_INVALID)&&(context_id < MAX_CONTEXT))
    {
        xconn = f_core_context[context_id].xconn;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CONTEXT_GetXconnection","context_id:%u xconn:%u",context_id,xconn));
    return (xconn);
}

/*******************************************************************************
 *  Function Name : CONTEXT_SetXconnection
 *  Description   : Updates the xconnection in context store corresponding to the context id passed
 *  Parameters    : IN context_id
 *                  IN xconnection
 *  Returns       : None
 *
 ******************************************************************************/
void CONTEXT_SetXconnection(CONTEXT_ID context_id,XCONNECTION xconnection)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CONTEXT_SetXconnection","context_id:%u xconn:%u",context_id,xconnection));

    /*We can directly index f_core_context[] as context_id is same as the corresponding slot in the context array*/
    if((context_id != CONTEXT_ID_INVALID)&&(context_id < MAX_CONTEXT))
    {
        f_core_context[context_id].xconn = xconnection;
    }
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetDefaultContext
 *  Description   : Gets the default context from the context store
 *  Parameters    : IN/OUT: CONTEXT *pContext
 *  Returns       : None
 *
 ******************************************************************************/
void CONTEXT_GetDefaultContext(CONTEXT **pContext)
{
    USHORT slot = 0;

    if(pContext != NULL)
    {
        for (slot = 0; slot < (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT); slot++)
        {
            if((f_core_context[slot].context_id != CONTEXT_ID_INVALID) && (f_core_context[slot].b_primary == TRUE))
            {
                *pContext = f_core_context + slot;
                break;
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetAvailability
 *  Description   : Returns the availability corresponding to the context id passed
 *  Parameters    : IN context_id
 *  Returns       : availability
 *
 ******************************************************************************/
BOOLEAN CONTEXT_GetAvailability(CONTEXT_ID context_id)
{
    BOOLEAN availability = FALSE;

    /*We can directly index f_core_context[] as context_id is same as the corresponding slot in the context array*/
    if((context_id != CONTEXT_ID_INVALID) && (context_id < MAX_CONTEXT))
    {
        if(f_core_context[context_id].xconn == XCONNECTION_INVALID)
        {
            availability = TRUE;
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CONTEXT_GetAvailability","context_id:%u availability:%d",context_id,availability));
    return (availability);
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetContextByID
 *  Description   : Gives the Core context based on context ID
 *  Parameters    : IN context_id
 *                  OUT pcontext
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext)
{
    STATUS status = ILLEGAL_PARAMETER;

    if ((context_id != CONTEXT_ID_INVALID)&&(context_id < MAX_CONTEXT))
    {
        *pcontext = f_core_context + context_id;
         status = OK;
    }
    return(status);
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetContextByXconnection
 *  Description   : Gives the Core context based on xconnection
 *  Parameters    : IN xconn
 *                  OUT pcontext
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CONTEXT_GetContextByXconnection(XCONNECTION xconn, CONTEXT **pcontext)
{
    USHORT slot = 0;
    STATUS status = ILLEGAL_PARAMETER;

    if (xconn != XCONNECTION_INVALID)
    {
        for (slot = 0; slot < MAX_CONTEXT; slot++)
        {
            if (f_core_context[slot].xconn == xconn)
            {
                *pcontext = f_core_context + slot;
                 status = OK;
                 break;
            }
        }
    }
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CONTEXT_GetContextByXconnection","ERROR!!! xconn %d Status: %x",xconn, status));
    }
    return (status);
}


/*******************************************************************************
 *  Function Name : CONTEXT_GetContextIDByXconnection
 *  Description   : Gives the Core context ID based on xconnection
 *  Parameters    : IN xconn
 *                  OUT pcontext
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CONTEXT_GetContextIDByXconnection(XCONNECTION xconn, CONTEXT_ID *context_id)
{
    USHORT slot = 0;
    STATUS status = ILLEGAL_PARAMETER;

    if (xconn != XCONNECTION_INVALID)
    {
        for (slot = 0; slot < MAX_CONTEXT; slot++)
        {
            if (f_core_context[slot].xconn == xconn)
            {
                *context_id = f_core_context[slot].context_id;
                 status = OK;
                 break;
            }
        }
    }
    if(status != OK)
    {
        CONTEXT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CONTEXT_GetContextIDByXconnection","ERROR!!! Status: %x",status));
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetCompEnableByType
 *  Description   : Gives the Component Info for the context
 *  Parameters    : IN pContext,comp_type
 *                  OUT b_comp_enable
 *  Returns       : BOOLEAN b_comp_enable
 *
 ******************************************************************************/
BOOLEAN CONTEXT_GetCompEnableByType(CONTEXT *pContext,COMPONENT_TYPE comp_type)
{
    BOOLEAN b_comp_enable = TRUE;

    switch (comp_type)
    {
        case CT_VIDEO:
        case CT_DATA:
        case CT_PRIVATE_TRIGGER:
             break;

        case CT_AUDIO:
             b_comp_enable = pContext->component_context.b_audio_allowed;
             break;

        case CT_SUBTITLES:
             b_comp_enable = pContext->component_context.b_start_subtitle;
             break;

        case CT_TELETEXT:
             b_comp_enable = pContext->component_context.b_start_teletext;
             break;

        case CT_DSMCC:
             b_comp_enable = pContext->component_context.b_start_dsmcc;
             break;

        default:
             break;
    }
    return b_comp_enable;
}

/*******************************************************************************
 *  Function Name : CONTEXT_GetFreeContext
 *  Description   : Gives the free context for a given group type
 *  Parameters    : context_group - group type
 *                  context_id  - free context id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  CONTEXT_GetFreeContext(CONTEXT_GROUP context_group, CONTEXT_ID *context_id)
{
    STATUS  status = NOT_OK;
    int start_indx = 0;
    int end_indx = 0;
    int i = 0;

    switch (context_group)
    {
        case CONTEXT_GROUP_CONTENT_STREAMING:
            start_indx  = CONTENT_STREAMING_CONTEXT_START_INDEX;
            end_indx    = CONTENT_STREAMING_CONTEXT_END_INDEX;
            break;

        case CONTEXT_GROUP_TRANSCODING:
            start_indx  = CONTENT_TRANSCODE_CONTEXT_START_INDEX;
            end_indx    = CONTENT_TRANSCODE_CONTEXT_END_INDEX;
            break;

        case CONTEXT_GROUP_CONTENT_TRANSFER:
            start_indx  = CONTENT_TRANSFER_CONTEXT_START_INDEX;
            end_indx    = CONTENT_TRANSFER_CONTEXT_END_INDEX;
            break;

        default:
            /* On invalid request fail it by Setting start and end to max context */
            start_indx  = MAX_CONTEXT;
            end_indx    = MAX_CONTEXT;
            break;
    }

    for (i=start_indx;i<end_indx;i++)
    {
        if (f_core_context[i].context_id == CONTEXT_ID_INVALID)
        {
            f_core_context[i].context_id = i;

            *context_id = f_core_context[i].context_id;

            status  = OK;

            break;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CONTEXT_FreeContext
 *  Description   : Frees the given context
 *  Parameters    : context_id - context id
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  CONTEXT_FreeContext(CONTEXT_ID context_id)
{
    STATUS  status = NOT_OK;

    /* Multi Screen/FCZ Context are fixed and its in the control of engine. */
    if ((context_id >= (MAX_MULTI_SCREEN_CONTEXT + MAX_FCZ_CONTEXT)) && (context_id < MAX_CONTEXT))
    {
        memset(&f_core_context[context_id], 0, sizeof(CONTEXT));
        f_core_context[context_id].context_id = CONTEXT_ID_INVALID;

        status  = OK;
    }

    return status;
}

#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
/*******************************************************************************
 *  Function Name : CONTEXT_GetLastPrimaryDecoder
 *  Description   : Gives the last primary decoder no
 *  Parameters    : None
 *
 *  Returns       : DEVICE_NO: last primary decoder no
 *
 ******************************************************************************/
DEVICE_NO CONTEXT_GetLastPrimaryDecoder(void)
{
    return (f_last_decoder_with_hd_viewport);
}

/*******************************************************************************
 *  Function Name : CONTEXT_SetLastPrimaryDecoder
 *  Description   : Sets the last primary decoder no
 *  Parameters    : DEVICE_NO: decoder no
 *
 *  Returns       : None
 *
 ******************************************************************************/
void CONTEXT_SetLastPrimaryDecoder(DEVICE_NO dev_no)
{
    f_last_decoder_with_hd_viewport = dev_no;
}
#endif

/*******************************************************************************
 *  Function Name : APICreateContext
 *  Description   : This API is to create a new context for a given feature
 *  Parameters [in] FEATURE_ID feature_id - feature for which the context is created.
 *             [in] ULONG      reserved_1 - reserved for future use.
 *             [out] CONTEXT_ID *context_id   - id for the context.
 *
 *  Returns       : OK - Success
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/

STATUS APICreateContext(FEATURE_ID feature_id, ULONG reserved_1, CONTEXT_ID *context_id)
{
    STATUS status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN      returned_payload = {0};
    SVM_PL_CREATE_CONTEXT   payload;
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICreateContext", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(context_id != NULL)
    {
        payload.context_id  = context_id;
        payload.feature_id  = feature_id;

        post_status = OSQEasyPostSyncTimeout(
                            &payload,
                            sizeof(SVM_PL_CREATE_CONTEXT),
                            SVM_EV_QUEUE,
                            APP_TASK,
                            SVM_TASK,
                            SVM_EV_CREATE_CONTEXT,
                            &ret_ev,
                            &returned_payload,
                            sizeof(returned_payload),
                            OS_NO_TIMEOUT);

        if(post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICreateContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/*******************************************************************************
 *  Function Name : ActionCreateContext
 *  Description   : Handler for SVM_EV_CREATE_CONTEXT event
 *  Parameters     [in] void * payload - Pointer to the payload SVM_PL_CREATE_CONTEXT
 *
 *  Returns       : OK - Success
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/

STATUS ActionCreateContext(void *payload)
{
    STATUS status = OK;
    CONTEXT_ID context_id;
    CONTEXT *pContext = NULL;
    SVM_PL_CREATE_CONTEXT   *pload = (SVM_PL_CREATE_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionCreateContext","ENTRY!!!"));

    switch (pload->feature_id)
    {
        case FEATURE_ID_SYNC_AND_GO:
        {
            status = CONTEXT_GetFreeContext(CONTEXT_GROUP_TRANSCODING, &context_id);
            if (status == OK)
            {
                *(pload->context_id) = context_id;
                if (CONTEXT_GetContextByID(context_id, &pContext) == OK)
                {
                    ContextSetDefaultSettings(pContext, CONTEXT_GROUP_TRANSCODING);
                }
            }
        }
        break;

        case FEATURE_ID_MEDIA_GATEWAY:
        {
            status = CONTEXT_GetFreeContext(CONTEXT_GROUP_CONTENT_STREAMING, &context_id);
            if (status == OK)
            {
                *(pload->context_id) = context_id;
                if (CONTEXT_GetContextByID(context_id, &pContext) == OK)
                {
                    ContextSetDefaultSettings(pContext, CONTEXT_GROUP_CONTENT_STREAMING);
                }
            }
        }
        break;

        default:
            status = ILLEGAL_PARAMETER;
            break;
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionCreateContext","EXIT!!!"));

    return(status);
}

/*******************************************************************************
 *  Function Name : APIDestroyContext
 *  Description   : This API is to destroy a given context
 *  Parameters [in] CONTEXT_ID context_id   - context id to be destroyed.
 *
 *  Returns       : OK - Success
 *                  NOT_OK - Failure.
 ******************************************************************************/

STATUS APIDestroyContext(CONTEXT_ID context_id)
{
    STATUS status = ILLEGAL_PARAMETER;
    STATUS post_status = NOT_OK;
    SVM_PL_SYNC_RETURN      returned_payload = {0};
    SVM_PL_DESTROY_CONTEXT  payload;
    ULONG ret_ev = 0;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDestroyContext", "Called by task=%03lu", CORE_GET_TASK_ID));

    if(context_id != CONTEXT_ID_INVALID)
    {
        payload.context_id  = context_id;

        post_status = OSQEasyPostSyncTimeout(
                            &payload,
                            sizeof(SVM_PL_DESTROY_CONTEXT),
                            SVM_EV_QUEUE,
                            APP_TASK,
                            SVM_TASK,
                            SVM_EV_DESTROY_CONTEXT,
                            &ret_ev,
                            &returned_payload,
                            sizeof(returned_payload),
                            OS_NO_TIMEOUT);

        if(post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }
    }

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDestroyContext", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/*******************************************************************************
 *  Function Name : ActionCreateContext
 *  Description   : Handler for SVM_EV_DESTROY_CONTEXT event
 *  Parameters     [in] void * payload - Pointer to the payload SVM_PL_DESTROY_CONTEXT
 *
 *  Returns       : OK - Success
 *                  ILLEGAL_PARAMETER - Parameter check failure.
 ******************************************************************************/

STATUS ActionDestroyContext(void *payload)
{
    STATUS status = ILLEGAL_PARAMETER;
    SVM_PL_DESTROY_CONTEXT  *pload = (SVM_PL_DESTROY_CONTEXT *)payload;

    CONTEXT_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionDestroyContext","ENTRY!!!"));

    status = CONTEXT_FreeContext(pload->context_id);

    CONTEXT_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionDestroyContext","EXIT!!!"));

    return(status);
}

#ifdef ENABLE_AUDIO_RESOURCES_RELEASE
STATUS CONTEXT_HandlePendingSwap(void)
{
    STATUS status = OK;
    if(f_is_swap_pending == TRUE)
    {
        status = ActionSwapContextComponents(&f_pending_swap_context_pl);
        f_pending_swap_context_pl.context_a = CONTEXT_ID_INVALID;
        f_pending_swap_context_pl.context_b = CONTEXT_ID_INVALID;
        f_is_swap_pending = FALSE;
    }
    return status;
}
#endif


/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : [IRIS-SDK][IRIS-2.0]
*  File Name        : xcon_iris_live.c
*
*  Description      : This file implements extensions to CORE for supporting
*                     IRIS LIVE functionality.
*
*****************************************************************************/


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* Ansi includes */
#include <string.h>     /* for memset */

/* General includes */
#include "ucos.h"       /* for OS_EVENT in svmxconn.h */

/* XTV includes */
#include "xtvtypes.h"   /* for XCONNECTION */
#include "xt_t048.h"    /* for XCONN_CONNECT_RESULT, XCONN_RUN_RESULT etc. */

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "device.h"     /* needed by apisvm.h */
#include "hdidemux.h"   /* for PRODUCER_DEV_TYPE */
#include "hdievent.h"   /* for HDI_PL_VIDEO_PARAMS_UPDATES_XT, HDI_PL_CLOCK_PRIMED_XT */

/* HDISHIM includes */
#include "shim_iris_live_tsp.h" /* for SHIM_SetReservedDemuxForLiveSWTSP */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h" /* for res_mang.h */
#include "apisienq.h"   /* for sienq.h */
#include "apisvm.h"     /* for XCONNTYPE */
#include "apievent.h"   /* for PL_DAI_ADS_SUBST_STATUS */
#include "apicagen.h"   /* for GCA_STATUS, GCA_ACTION_FAILED */
#include "apicaprv.h"   /* for CA_EVENT_INFO_CARD_VIEWING_CONFIG */

/* module interface include */
#include "api_dai_sdk.h"

/* CORE includes */
#include "database.h"   /* for xconn.h */
#include "xconn.h"
#include "coredbg.h"
#include "ca_core.h"    /* for svmxconn.h */
#include "mhcmwif.h"    /* for dbmevent.h */
#include "dbmevent.h"   /* for svmxconn.h */
#include "intevent.h"   /* for svmxconn.h */
#include "coretask.h"   /* for APP_TASK, APP_EV_QUEUE etc. */
#include "dvb.h"        /* for DESCRIPTOR_TAGS */
#include "sienq.h"      /* for ExtractDescriptorHeader, si_nq.h, svmcmpnt.h */
#include "si_nq.h"      /* for PMT_HEADER, ExtractPmtHeader */
#include "enqutils.h"   /* for BITS_IN_BYTE, RetrieveByteFromSection */

/* SERVMON includes */
#include "svmcmpnt.h"   /* for res_mang.h, svmxconn.h */
#include "svmxconn.h"   /* for CORE_CONNECTION, RES_UNALLOCATED, RES_ALLOCATED, res_mang.h */
#include "context.h"    /* for res_mang.h */
#include "res_mang.h"   /* for xc_demuxes, xc_num_demuxes */
#include "xcon_iris_dmx_res.h"
/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/* When LIVE viewing transitions from one service to another, XPVR creates new
 * LIVE session before old LIVE is fully destroyed so we multiply the number of
 * user LIVE sessions with 2. */
#define LIVE_XCON_TRANSITION_MULTIPLIER (2)
#define MAX_LIVE_XCONS                  (1 * LIVE_XCON_TRANSITION_MULTIPLIER)


typedef struct _SVM_XCON_IRIS_INFO {
    XCONNECTION xconnection;
    BOOLEAN     isLiveSubstAvailable;
    BOOLEAN     is_substititution_running;
} SVM_XCON_IRIS_INFO;


/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
typedef struct _SWTSP_CA_CONFIGURE_DATA_
{
    USHORT                  current_aud_ecm_pid;
    USHORT                  current_vid_ecm_pid;
}SWTSP_CA_CONFIGURE_DATA;

SWTSP_CA_CONFIGURE_DATA f_swtsp_ca_config = { 0 };
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
/* callback function pointer registered by DAI SDK Session component to monitor
   Live xconnection status */
static XCONN_DAI_SESSION_CLBK f_dai_session_callback = NULL;
static SVM_XCON_IRIS_INFO f_xcon_iris_info[MAX_LIVE_XCONS];

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void InitXconIrisInfoEntries(void);
static void AllocXconIrisInfoEntry(XCONNECTION xconnection);
static SVM_XCON_IRIS_INFO* GetXconIrisInfoEntry(XCONNECTION xconnection);
static void FreeXconIrisInfoEntry(XCONNECTION xconnection);

static void XCON_IRIS_HandleClockPrimed(CORE_CONNECTION *pcc);
static void XCON_IRIS_HandleVideoParamUpdate(CORE_CONNECTION *pcc,
                            FRAME_RATES frame_rate, ASPECT_RATIOS aspect_ratio,
                            USHORT horz_size, USHORT vert_size);
static void XCON_IRIS_HandleFailure(CORE_CONNECTION *pcc,
                                E_XCONN_DAI_SESSION_FAILURE_TYPE failure_type);

static USHORT GetPcrPid(XCONNECTION xconnection, USHORT service_id);
static uint16_t GetSplicePid(XCONNECTION xconnection);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : XCONN_RegisterDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Called by DAI SDK to add a xconnection monitoring session.
 *
 *  \param[in]  callback - Callback function pointer
 *
 *  \return     OK      - xconnection monitor added successfully.
 *              NOT_OK  - failure.
 *
 *  NOTE:      If callback = NULL will de-register the previous callback.
 *
 *****************************************************************************/
STATUS XCONN_RegisterDAISessionCallback(XCONN_DAI_SESSION_CLBK callback)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                "XCONN_RegisterDAISessionCallback",
                                "callback 0x%X",callback));

    InitXconIrisInfoEntries();

    f_dai_session_callback = callback;

    return OK;
}

/*****************************************************************************
 *  Function Name : XCONN_GetDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Gets the callback function pointer registered by DAI SDK
 *
 *  \param[out] callback - pointer to Callback function
 *
 *  \return     OK      - If successful.
 *              NOT_OK  - failure.
 *
 *
 *****************************************************************************/
STATUS XCONN_GetDAISessionCallback(XCONN_DAI_SESSION_CLBK *callback)
{
    STATUS status = OK;
    if(callback == NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "XCONN_GetDAISessionCallback",
                                "callback parameter is NULL"));
        status = NOT_OK;
    }
    else
    {
        *callback = f_dai_session_callback;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : XCONN_NotifySubstitutionStatus
 ******************************************************************************/
 /*!
 *  \brief          This function is ad substitution status notification from da-sdk
 *                  depending on type of notification suitable handling is done
 *
 *  \param[in]      subst_status - ad substitution status.
 *  \param[out]     None
 *
 *  \return         OK if success
 *                  NOT_OK in case of any failures
 *
 ******************************************************************************/
STATUS XCONN_NotifySubstitutionStatus(XCONN_DAI_SESSION_AD_SUBST_EVENT *subst_payload)
{
    STATUS status = OK;
    PL_DAI_ADS_SUBST_STATUS pl_ads_subst_status = {0};
    SVM_XCON_IRIS_INFO* p_entry = GetXconIrisInfoEntry(subst_payload->xconn);
#ifdef IRIS_LIVE_FIX_DYNAMIC_SUBT_WA
    SERVICE_REF service_ref = {0};
    COMPONENT_STATUS component_status = CS_NOT_RUNNING;
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "XCONN_NotifySubstitutionStatus",
                    "xconn %u, transition_type %d",
                    subst_payload->xconn, subst_payload->transition_type));

    if (NULL == p_entry)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "XCONN_NotifySubstitutionStatus",
                        "XCON %u: GetXconIrisInfoEntry() FAILED",
                        subst_payload->xconn));
    }

    switch(subst_payload->transition_type)
    {
        case E_XCONN_DAI_SESSION_LIVE_TO_SUBST_TRANSITION:
            if (p_entry)
            {
                p_entry->is_substititution_running = TRUE;
            }

            if (OK != APISuspendSubtitles())
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "XCONN_NotifySubstitutionStatus",
                                "XCON %u: APISuspendSubtitles() FAILED !!",
                                subst_payload->xconn));
            }

            pl_ads_subst_status.subst_status = DAI_ADS_LIVE_TO_SUBST_TRANSITION;
            pl_ads_subst_status.xconn = subst_payload->xconn;
            status = OSQEasyPost(&pl_ads_subst_status, sizeof(pl_ads_subst_status), APP_EV_QUEUE,
                             OSGetTaskID(), APP_TASK, EV_DAI_ADS_SUBST_TRANSITION_STATUS);

            break;

        case E_XCONN_DAI_SESSION_SUBST_TO_LIVE_TRANSITION:
            if (p_entry)
            {
                p_entry->is_substititution_running = FALSE;
            }

            if (OK != APIResumeSubtitles())
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "XCONN_NotifySubstitutionStatus",
                                "XCON %u: APIResumeSubtitles() FAILED !!",
                                subst_payload->xconn));
            }

#ifdef IRIS_LIVE_FIX_DYNAMIC_SUBT_WA
            /* During live to ad transition subtitle is suspended and subtitle CA enable status is set as FALSE.
             * During Ad to live transition, resume the subtitle and need to set the subtitle CA enable status
             * as TRUE here, instead of XCDecoderCARun API call
             */
            if (OK == APICurrentComponentStatus(&service_ref, CT_SUBTITLES,
                                    &component_status, subst_payload->xconn))
            {
                if (CS_RUNNING == component_status)
                {
                    HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(TRUE);
                }
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "XCONN_NotifySubstitutionStatus",
                    "XCON %u: APICurrentComponentStatus(CT_SUBTITLES) FAILED !!",
                    subst_payload->xconn));
            }
#endif

            pl_ads_subst_status.subst_status = DAI_ADS_SUBST_TO_LIVE_TRANSITION;
            pl_ads_subst_status.xconn = subst_payload->xconn;
            status = OSQEasyPost(&pl_ads_subst_status, sizeof(pl_ads_subst_status), APP_EV_QUEUE,
                             OSGetTaskID(), APP_TASK, EV_DAI_ADS_SUBST_TRANSITION_STATUS);

            break;

        default:
            XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCONN_NotifySubstitutionStatus",
                "status = XSTATUS_PARAM_ERROR"));
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIDaiSdkSetCAInfo
 *  Description   : Triggers callback to dai-sdk with ca_info_types.
 *
 *  Parameters    :
 *        E_XCONN_DAI_SESSION_CA_INFO_TYPE *: Enum's of different ca_info types.
 *  Changes       :
 *        None.
 *  Returns       :
 *        OK      : For Success
 *        NOT_OK  : For Failure
 *
 ******************************************************************************/
STATUS APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type)
{
    STATUS status = OK;
    XCONNECTION live_xconn;
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "APIDaiSdkSetCAInfo",
                    "ca_info_type is: %d", ca_info_type));

    live_xconn = XCGetLiveXconnectionValue();
    if(XCONNECTION_INVALID != live_xconn)
    {
        (void)XCONN_GetDAISessionCallback(&callback);
        if(callback != NULL)
        {
            data.xconn = live_xconn;
            data.ca_info_type = ca_info_type;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO, data);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                            "APIDaiSdkSetCAInfo",
                            "callback is NULL"));
            status = NOT_OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCIsLiveXConnection
 *  Description   : Checks the given xcon is Liveviewing xcon or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveXConnection(XCONNECTION xconnection)
{
    BOOLEAN isLiveViewing = FALSE;
    XCONNTYPE xcon_type;
    STATUS status = NOT_OK;

    status = XCGetXconnType(xconnection, &xcon_type);

    if((OK == status) && (XCONNTYPE_LIVE_VIEWING == xcon_type))
    {
        isLiveViewing = TRUE;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCIsLiveXConnection",
                    "xconn[%d] IsLiveViewing[%d]",
                    xconnection, isLiveViewing));

    return isLiveViewing;
}

/*******************************************************************************
 *
 *  Function Name : XCSetLiveSubstitutionAvailableStatus
 *  Description   : Update substitution enabled flag for the Live xcon
 *
 *  Parameters    : xconnection, isLiveSubstAvailable
 *  Returns       : OK - Updated the flag
 *                  NOT_OK - Failed to update
 *
 ******************************************************************************/
STATUS XCSetLiveSubstitutionAvailableStatus(XCONNECTION xconnection,
                                            BOOLEAN isLiveSubstAvailable)
{
    STATUS status = NOT_OK;
    SVM_XCON_IRIS_INFO* p_entry = GetXconIrisInfoEntry(xconnection);

    if (p_entry)
    {
        p_entry->isLiveSubstAvailable = isLiveSubstAvailable;
        status = OK;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "XCSetLiveSubstitutionAvailableStatus",
                        "Not Live Viewing/Invalid Xcon"));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "XCSetLiveSubstitutionAvailableStatus",
                    "xconn[%d] isLiveSubstAvailable[%d] status[%d]",
                    xconnection, isLiveSubstAvailable, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCIsLiveSubstitutionAvailable
 *  Description   : Checks the given xcon supports live substitution or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveSubstitutionAvailable(XCONNECTION xconnection)
{
    BOOLEAN isLiveSubstAvailable = XFALSE;
    SVM_XCON_IRIS_INFO* p_entry = GetXconIrisInfoEntry(xconnection);

    if (p_entry)
    {
        isLiveSubstAvailable = p_entry->isLiveSubstAvailable;
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "XCIsLiveSubstitutionAvailable",
                    "xconn[%d] isLiveSubstAvailable[%d]",
                    xconnection, isLiveSubstAvailable));

    return isLiveSubstAvailable;
}

XCONNECTION XCGetSCDSharedLiveXcon (XCONNECTION xconn)
{
    XCONNECTION     scd_shared_live_xcon = INVALID_XCONNECTION;
    CORE_CONNECTION *scd_pcc;

/* BEGIN_IRIS_DATA_VIA_LIVE_SHARING_REMUX */
/* PURPOSE: Need live xcon to check the DAI service and configure the scd device from live remux */
#if defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) && defined (IRIS_DATA_FILTER_ON_SCD_XCONN)
    if (OK == XCGetCoreConnection(xconn, &scd_pcc))
    {
        scd_shared_live_xcon = scd_pcc->existing_xconnection;
    }
#else
    scd_shared_live_xcon = xconn;
#endif /* defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) && defined (IRIS_DATA_FILTER_ON_SCD_XCONN) */
/* END_IRIS_DATA_VIA_LIVE_SHARING_REMUX */

    return scd_shared_live_xcon;
}

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
/*******************************************************************************
 *
 *  Function Name : CORE_CaSwtspConfigureCAPid
 *  Description   : Configure the CA descriptor pid
 *
 *  Parameters    : TAG connection, USHORT ca_pid
 *  Returns       : none
 *
 ******************************************************************************/
void CORE_CaSwtspConfigureCAPid (TAG connection, USHORT ca_pid, USHORT ca_pid_type)
{
    CORE_CONNECTION *pcc = NULL;
    uint32_t        pid_type = 0;

    if (XCGetCoreConnection(connection, &pcc) == OK)
    {
        if (NULL != pcc)
        {
            /* EMM pid update can happen any of time. so need to store it. but set it to remux in case of live viewing. */
            if (SWTSP_CA_PID_TYPE_EMM == ca_pid_type)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CaSwtspConfigureCAPid", "Xcon:%d PID:%d, type %d",
                                                                    connection, ca_pid, CA_PID_TYPE_EMM));
                XCON_IRIS_HandleCompSelect (pcc, CA_PID_TYPE_EMM, ca_pid, 0, 0);
            }
            else if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
            {
                if (SWTSP_CA_PID_TYPE_AUDIO_ECM == ca_pid_type)
                {
                    pid_type = CA_PID_TYPE_AUDIO_ECM;
                    f_swtsp_ca_config.current_aud_ecm_pid = ca_pid;
                }
                else if (SWTSP_CA_PID_TYPE_VIDEO_ECM == ca_pid_type)
                {
                    pid_type = CA_PID_TYPE_VIDEO_ECM;
                    f_swtsp_ca_config.current_vid_ecm_pid = ca_pid;
                }

                if (((ca_pid != f_swtsp_ca_config.current_aud_ecm_pid) &&
                   (ca_pid != f_swtsp_ca_config.current_vid_ecm_pid)) ||
                   (f_swtsp_ca_config.current_vid_ecm_pid != f_swtsp_ca_config.current_aud_ecm_pid))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CaSwtspConfigureCAPid", "Xcon:%d PID:%d, type %d",
                                                                        connection, ca_pid, pid_type));
                    XCON_IRIS_HandleCompSelect (pcc, pid_type, ca_pid, 0, 0);
                }
            }
        }
    }
}
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

/***************************************************************************
 Name:          ActionClockSyncPrimed
 Function:      Acts on the arrival of Clock primed event
 Parameters:    Message payload containing the Xconection data.
 Returns:       None.
 ***************************************************************************/
void ActionClockSyncPrimed(void *payload)
{
    HDI_PL_CLOCK_PRIMED_XT *clockPrimed = (HDI_PL_CLOCK_PRIMED_XT*)payload;
    CORE_CONNECTION *pcc = NULL;

    if (XCGetCoreConnection(clockPrimed->xconnection, &pcc) == OK)
    {
        XCON_IRIS_HandleClockPrimed(pcc);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "ActionClockSyncPrimed",
                        "XCGetCoreConnection(%u) FAILED",
                        clockPrimed->xconnection));
    }
}

/***************************************************************************
 Name:          ActionVideoParamsChanged
 Function:      Acts on the arrival of video params changed event
 Parameters:    Message payload containing the Xconection data.
 Returns:       None.
 ***************************************************************************/
void ActionVideoParamsChanged(void *payload)
{
    HDI_PL_VIDEO_PARAMS_UPDATES_XT *pVideoParams =
                                    (HDI_PL_VIDEO_PARAMS_UPDATES_XT*)payload;
    CORE_CONNECTION *pcc = NULL;

    if (XCGetCoreConnection(pVideoParams->xconnection, &pcc) == OK)
    {
        XCON_IRIS_HandleVideoParamUpdate(pcc,
                                pVideoParams->video_state.frame_rate,
                                pVideoParams->video_state.pel_aspect_ratio,
                                pVideoParams->video_state.horz_size,
                                pVideoParams->video_state.vert_size);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "ActionVideoParamsChanged",
                        "XCGetCoreConnection(%u) FAILED",
                        pVideoParams->xconnection));
    }
}

/*============================================================================*/
void XCON_IRIS_HandleCreate(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    PRODUCER_DEV_TYPE dev_type = PDT_UNSPECIFIED;
    SERVICE_REF serv_ref;

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        AllocXconIrisInfoEntry(pcc->xconnection);

        XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &dev_type);
        XCGetServiceRefFromXLocator(&pcc->src_cfg, &serv_ref);
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        data.service_ref = serv_ref;
        data.is_sat_frontend = (dev_type == PDT_SATFRONTEND);
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleConfigure(CORE_CONNECTION *pcc)
{
    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        /* BEGIN_IRIS_LIVE_SWTSP */
        /* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP)
        /* Allocate SWTSP PLAYBACK DEMUX before DAI-SDK Configured */
        if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
        {
            AllocateDemuxSWTSP(pcc);
        }
#endif
        /* END_IRIS_LIVE_SWTSP */
    }

    /* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
    /* PURPOSE: To allocate suitable DEMUX for SCD via remux
     * when it is running in simple mode without separate sharing xcon
     */
#ifndef IRIS_DATA_FILTER_ON_SCD_XCONN
    if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
    {
#ifdef IRIS_DATA_VIA_REMUX
        /* Allocate SCD via REMUX DEMUX in configure state */
        AllocateDemuxSCDRemux(pcc);
#elif defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
        /* When scd is collected via live remux
         * no need to allocate demux for scd for iris live
         * Need to allocate demux only for non iris live
         */
        if (!XCIsLiveSubstitutionAvailable(pcc->xconnection))
        {
            /* Allocate SCD via REMUX DEMUX in configure state */
            AllocateDemuxSCDRemux(pcc);
        }
#endif
    }
#endif
    /* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

}

/*============================================================================*/
void XCON_IRIS_HandleConfigured(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleRun(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        /* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
#if defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
        f_swtsp_ca_config.current_aud_ecm_pid = 0;
        f_swtsp_ca_config.current_vid_ecm_pid = 0;
#endif /* IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
        /* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

        data.pcr_pid    = GetPcrPid(pcc->xconnection, XCGetServiceId(pcc));
        data.splice_pid = GetSplicePid(pcc->xconnection);

        data.xconn = pcc->xconnection;
        data.xconn_type = pcc->conn_type;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleSignalLoss(CORE_CONNECTION *pcc)
{
    XCON_IRIS_HandleFailure(pcc, E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS);
}

/*============================================================================*/
void XCON_IRIS_HandleDecoderCAStop(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                COMPONENT_STATUS component_status)
{
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
    CA_EVENT_INFO_CARD_VIEWING_CONFIG card_viewing_config = {0};

    /* Here, blocking failure notification callback to dai-sdk when card is removed
     * because we are handling card removal exception case in AppEngine itself.
     */
    gca_status = APIGetCardViewingConfigInfo(&card_viewing_config);
    if (gca_status == OK && card_viewing_config.card_id != 0)
    {
        if ((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
            (component_type == CT_VIDEO) &&
            (component_status >= CS_AWAITING_CW_VALID))
        {
            XCON_IRIS_HandleFailure(pcc,
                            E_XCONN_DAI_SESSION_FAILURE_TYPE_CA_ERROR);
        }
    }
}

/*============================================================================*/
static void XCON_IRIS_HandleFailure(CORE_CONNECTION *pcc,
                                E_XCONN_DAI_SESSION_FAILURE_TYPE failure_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        data.failure_type = failure_type;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_FAILURE, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleCompSelect(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                USHORT es_pid, UBYTE es_type,
                                UBYTE stream_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.encoding_type = es_type;
        data.stream_type = stream_type;
        data.es_pid = es_pid;
        data.comp_type = component_type;
        data.pcr_pid = GetPcrPid(pcc->xconnection, XCGetServiceId(pcc));
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleStartDecoding(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        if ((component_type == CT_VIDEO) || (component_type == CT_AUDIO))
        {
            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.comp_type = component_type;
            data.comp_control = E_XCONN_DAI_SESSION_CONTROL_START;
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
        }
    }
}

/*============================================================================*/
void XCON_IRIS_HandleStopDecoding(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                COMPONENT_STATUS component_status)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    /* Exception case where we need to allow to send STOP notification to dai-sdk:
     *    1.when module starts but 'running_status' doesn't change to CS_RUNNING for any reason
     *      and moved to CS_RUNNING_TIMEOUT state after timer expires.Then we should allow to
     *      send stop notification to dai-sdk for stop module.
     *    2.when module started and 'running_status' is CS_RUNNING and for some reason again we
     *      start module then running_status waits for CS_RUNNING but as its already in running
     *      state it wont get the status.so,after timer expires it changes running_status to
     *      CS_RUNNING_TIMEOUT.In this case also we have to allow stop notofication to dai-sdk for
     *      stop module.
     *    3.when module started and 'running_status' is CS_WAITING_RUNNING then running_status
     *      waits for CS_RUNNING, where decoders are moved to CS_RUNNING only after decoders
     *      are actually started and if for some reason again we start module then in this
     *      case also we have to allow stop notofication to dai-sdk for stop module.
     */

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        if ((component_type == CT_VIDEO) || (component_type == CT_AUDIO))
        {
            if ((component_status == CS_RUNNING) ||
                (component_status == CS_RUNNING_TIMEOUT) ||
                (component_status == CS_WAITING_RUNNING))
            {
                data.xconn = pcc->xconnection;
                data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                data.comp_type = component_type;
                data.comp_control = E_XCONN_DAI_SESSION_CONTROL_STOP;
                f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
            }
        }
    }
}

/*============================================================================*/
void XCON_IRIS_HandleVideoRunning(CORE_CONNECTION *pcc,
                                USHORT video_espid,
                                COMPONENT_STATUS video_component_status)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        if ((video_component_status == CS_WAITING_RUNNING) ||
            (video_component_status == CS_RUNNING_TIMEOUT))
        {
            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;

            data.splice_pid = GetSplicePid(pcc->xconnection);
            data.es_pid = video_espid;

            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED, data);
        }
    }
}

/*============================================================================*/
void XCON_IRIS_HandleReceivedPMT(CORE_CONNECTION *pcc, TAG received_pmt_context)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#ifdef ENABLE_LP64_SUPPORT
    BOOLEAN is_valid_pmt =
                (((uintptr_t)received_pmt_context & SUB_TABLE_AVAILABLE) ==
                                            SUB_TABLE_AVAILABLE);
    BOOLEAN is_pmt_version_update =
                (((uintptr_t)received_pmt_context & SUB_TABLE_NEW_VERSION) ==
                                            SUB_TABLE_NEW_VERSION);
#else
    BOOLEAN is_valid_pmt =
                    (((int)received_pmt_context & SUB_TABLE_AVAILABLE) ==
                                            SUB_TABLE_AVAILABLE);
    BOOLEAN is_pmt_version_update =
                    (((int)received_pmt_context & SUB_TABLE_NEW_VERSION) ==
                                            SUB_TABLE_NEW_VERSION);
#endif

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
        (is_valid_pmt))
    {
        /* For Zapper boxes same xconenction is used for consecutive tune
            * requests and that xconnection is allways in running state, below
            * check will ensure that PMT arrived for zapper box tune request in
            * this state we send Run and running events */
        if ((pcc->state > XC_ESTABLISHED) && (!is_pmt_version_update))
        {
            XCON_IRIS_HandleRun(pcc);
        }
        else if (is_pmt_version_update)
        {
            data.pcr_pid = GetPcrPid(pcc->xconnection, XCGetServiceId(pcc));

            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.splice_pid = GetSplicePid(pcc->xconnection);

            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE, data);
        }
        else
        {
            /* Nothing to do in other cases */
        }
    }
}

/*============================================================================*/
static void XCON_IRIS_HandleClockPrimed(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED, data);
    }
}

/*============================================================================*/
static void XCON_IRIS_HandleVideoParamUpdate(CORE_CONNECTION *pcc,
                            FRAME_RATES frame_rate, ASPECT_RATIOS aspect_ratio,
                            USHORT horz_size, USHORT vert_size)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        data.fr = frame_rate;
        data.vert_size = vert_size;
        data.aspect_ratio = aspect_ratio;
        data.horiz_size = horz_size;

        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleStop(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
        (pcc->state > XC_ESTABLISHED))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);
    }
}

/*============================================================================*/
void XCON_IRIS_HandleFree(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE, data);

        /* BEGIN_IRIS_LIVE_SWTSP */
        /* PURPOSE: To allocate suitable DEMUX for SWTSP PLAY CHAIN */
#if defined(IRIS_LIVE_SWTSP)
        /* Deallocate SWTSP PLAYBACK DEMUX after DAI-SDK Freed */
        if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
        {
            ReleaseDemuxSWTSP(pcc);
        }
#endif
        /* END_IRIS_LIVE_SWTSP */
    }

    /* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
    /* PURPOSE: Free allocated DEMUX for SCD via remux
     * when it is running in simple mode without separate sharing xcon
     */
#if !defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
    {
#if defined(IRIS_DATA_VIA_REMUX)
        /* Release SCD via REMUX DEMUX in Freeing state */
        ReleaseDemuxSCDRemux(pcc);
#elif defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
        /* When scd is collected via live remux
         * no need to release demux for scd for non iris live
         * Need to release demux only for iris live
         */
        if (!XCIsLiveSubstitutionAvailable(pcc->xconnection))
        {
            /* Release SCD via REMUX DEMUX in Freeing state */
            ReleaseDemuxSCDRemux(pcc);
        }
#endif
    }
#endif
    /* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

}

/*============================================================================*/
void XCON_IRIS_HandleDestroyed(CORE_CONNECTION *pcc)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    /* CAUTION: We cannot use XCGetCoreConnection() in this function since
     *          XCDestroyXConnection() would have already set CORE_CONNECTION
     *          state to XC_AVAILABLE. */

    if ((f_dai_session_callback != NULL) &&
        (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = pcc->conn_type;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED, data);

        FreeXconIrisInfoEntry(pcc->xconnection);
    }
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void InitXconIrisInfoEntries(void)
{
    USHORT slot;

    for (slot = 0; slot < MAX_LIVE_XCONS; slot++)
    {
        f_xcon_iris_info[slot].xconnection = XCONNECTION_INVALID;
    }
}

/*---------------------------------------------------------------------------*/
static void AllocXconIrisInfoEntry(XCONNECTION xconnection)
{
    USHORT slot;

    for (slot = 0; slot < MAX_LIVE_XCONS; slot++)
    {
        if (XCONNECTION_INVALID == f_xcon_iris_info[slot].xconnection)
        {
            f_xcon_iris_info[slot].xconnection = xconnection;
            f_xcon_iris_info[slot].isLiveSubstAvailable = FALSE;
            f_xcon_iris_info[slot].is_substititution_running = FALSE;
            break;
        }
    }

    if (slot == MAX_LIVE_XCONS)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "AllocXconIrisInfoEntry",
                        "Failed to allocate IRIS_INFO entry for LIVE XCON %u",
                        xconnection));
    }
}

/*---------------------------------------------------------------------------*/
static SVM_XCON_IRIS_INFO* GetXconIrisInfoEntry(XCONNECTION xconnection)
{
    SVM_XCON_IRIS_INFO* p_entry = NULL;
    USHORT slot;

    for (slot = 0; slot < MAX_LIVE_XCONS; slot++)
    {
        if ((XCONNECTION_INVALID != f_xcon_iris_info[slot].xconnection) &&
            (xconnection == f_xcon_iris_info[slot].xconnection))
        {
            p_entry = &f_xcon_iris_info[slot];
        }
    }

    return p_entry;
}

/*---------------------------------------------------------------------------*/
static void FreeXconIrisInfoEntry(XCONNECTION xconnection)
{
    SVM_XCON_IRIS_INFO* p_entry = GetXconIrisInfoEntry(xconnection);
    if (p_entry)
    {
        p_entry->xconnection = XCONNECTION_INVALID;
    }
}

/*******************************************************************************
 *
 *  Function Name : ProcessEsHeader
 *  Description   : copy of ProcessEsHeader() from pmt_nq.c
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static USHORT ProcessEsHeader(UBYTE *section, USHORT *bits_processed, USHORT*es_info_length)
{
    USHORT pid;

    bits_processed[0] += BITS_RESERVED_3;
    pid = RetrieveShortBitsFromSection(section, bits_processed, BITS_PID);
    bits_processed[0] += BITS_RESERVED_4;
    es_info_length[0] = RetrieveThreeNibblesFromSection(section, bits_processed);
    es_info_length[0] = (USHORT)(bits_processed[0] + (es_info_length[0] * BITS_IN_BYTE));

    return(pid);
}

/*******************************************************************************
 *
 *  Function Name : ExtractCueDescriptorHeader
 *  Description   : Function to parse the section data and get the cue desc
 *                  copy of ExtractCueDescriptorHeader() in apisienq.c
 *
 *  Parameters    : UBYTE *section  - Section Buffer
 *                  USHORT *bits_processed  - Bits processed in the section
 *                  CUE_DESCRIPTOR_HEAD *desc - Cue Desc Header
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void ExtractCueDescriptorHeader(UBYTE *section,
                             USHORT *bits_processed,
                             CUE_DESCRIPTOR_HEAD *cue_desc)
{
    cue_desc->tag = RetrieveByteFromSection(section, bits_processed);
    cue_desc->length = RetrieveByteFromSection(section, bits_processed);
    cue_desc->cue_stream_type = RetrieveByteFromSection(section, bits_processed);
    cue_desc->end_of_descriptor = bits_processed[0] + ((cue_desc->length - 1) * BITS_IN_BYTE);
}

/*******************************************************************************
 *
 *  Function Name : ExtractPrivateStreamComponentInfo
 *  Description   : Extracts stream content for the given stream type and
 *                  sub stream type.
 *                  copy of ExtractPrivateStreamComponentInfo() pmt_nq.c
 *
 *  Parameters    : service id - Service Id
 *                  xconnection - Xconnection
 *                  *stream_type - Pointer to the Stream Type
 *                  *sub_stream_type - Pointer to the sub stream type.
 *                  *stream_content - Pointer to the stream content
 *                  *es_pid - Pid of the elementary stream
 *  Changes       :
 *  Returns       : OK if pid is found. Else NOT_OK.
 *
 ******************************************************************************/
static STATUS ExtractPrivateStreamComponentInfo(
                                USHORT           service_id,
                                XCONNECTION      xconnection,
                                UBYTE            *stream_type,
                                ULONG            *sub_stream_type,
                                DESCRIPTOR_TAGS  *stream_content,
                                USHORT           *es_pid)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = NOT_OK;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE pmt_stream_type;
    USHORT pmt_stream_pid;
    USHORT bits_processed = 0;
    USHORT es_info_length;
    PMT_HEADER pmthead;
    DESCRIPTOR_HEAD desc;
    CUE_DESCRIPTOR_HEAD cue_desc;
    BOOLEAN registration_flag = FALSE;

    status = XCGetPmtContext(xconnection,&pmt_access);

    if (status == OK)
    {
        status = (*(pmt_access.Lock))(xconnection, &section, &access, service_id);

        if (status == OK)
        {
            status = NOT_OK;

            (void) ExtractPmtHeader(section, &bits_processed, &pmthead);
            if((*sub_stream_type == CUE_STREAM_TYPE_SPLICE) || (*sub_stream_type == CUE_STREAM_TYPE_RULES))
            {
                while((bits_processed < pmthead.end_of_program_info))
                {

                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if(desc.tag == (UBYTE)DT_REGISTRATION)
                    {
                        registration_flag = TRUE;
                        break;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            bits_processed = pmthead.end_of_program_info;

            while((bits_processed < pmthead.end_of_section) && (status != OK))
            {
                pmt_stream_type = RetrieveByteFromSection(section, &bits_processed);
                pmt_stream_pid = ProcessEsHeader(section, &bits_processed, &es_info_length);

                if( (*stream_type == STREAM_PRIVATE_DATA) && (*sub_stream_type == SAD_SUB_STREAM_TYPE) )
                {
                    while((bits_processed < es_info_length))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        if ((pmt_stream_type == STREAM_PRIVATE_DATA)
                                   && (desc.tag == (UBYTE)DT_METADATA_TAG))
                        {
                            *stream_type    = pmt_stream_type;
                            *stream_content = (DESCRIPTOR_TAGS)desc.tag;
                            *es_pid         = pmt_stream_pid;
                            status = OK;
                            break;
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                }
                else if((*stream_type == STREAM_SPLICE_INFO) && (registration_flag == TRUE))
                {


                    if(*sub_stream_type == CUE_STREAM_TYPE_RULES)
                    {
                        while((bits_processed < es_info_length))
                        {
                            ExtractCueDescriptorHeader(section, &bits_processed, &cue_desc);

                            if ((pmt_stream_type == (UBYTE)STREAM_SPLICE_INFO)
                                     && (cue_desc.tag == (UBYTE)DT_CUE_IDENTIFIER)
                                     && (cue_desc.cue_stream_type == (UBYTE)CUE_STREAM_TYPE_RULES))
                            {
                                *stream_type    = pmt_stream_type;
                                *stream_content = (DESCRIPTOR_TAGS)cue_desc.tag;
                                *es_pid         = pmt_stream_pid;
                                status = OK;
                                break;
                            }
                            bits_processed = cue_desc.end_of_descriptor;
                        }
                    }
                    else if(*sub_stream_type == CUE_STREAM_TYPE_SPLICE)
                    {
                        while((bits_processed < es_info_length))
                        {
                            ExtractCueDescriptorHeader(section, &bits_processed, &cue_desc);

                            if ((pmt_stream_type == (UBYTE)STREAM_SPLICE_INFO)
                                     && (cue_desc.tag == (UBYTE)DT_CUE_IDENTIFIER)
                                     && (cue_desc.cue_stream_type == (UBYTE)CUE_STREAM_TYPE_SPLICE))
                            {
                                *stream_type    = pmt_stream_type;
                                *stream_content = (DESCRIPTOR_TAGS)cue_desc.tag;
                                *es_pid         = pmt_stream_pid;
                                status = OK;
                                break;
                            }
                            bits_processed = cue_desc.end_of_descriptor;
                        }
                    }
                }
                bits_processed = (USHORT)es_info_length;
            }
            /* Free PMT access */
            (*(pmt_access.Unlock))(xconnection, &access);
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetIrisStreamComponentInfo
 *  Description   : Returns component info for the specified xconnection.
 *                  Similar to XCGetStreamComponentInfo with input arguments
 *                  same as XMW_CONN_GetStreamComponentInfo.
 *
 *  Parameters    : XCONNECTION xconnection IN
 *                  MW_STREAM_COMPONENT_REF *pComponent_ref IN
 *                  XBOOL *pIs_available OUT
 *                  XSTREAM_COMPONENT_INFO *pComponent_info OUT
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetIrisStreamComponentInfo(XCONNECTION xconnection,
                                MW_STREAM_COMPONENT_REF *pComponent_ref,
                                XBOOL                   *pIs_available,
                                XSTREAM_COMPONENT_INFO  *pComponent_info)
{
    STATUS status   = OK;
    CORE_CONNECTION *pcc;
    UBYTE           stream_type = 0;
    ULONG           sub_stream_type;
    USHORT          es_pid = 0;
    DESCRIPTOR_TAGS stream_content = DT_RESERVED_0;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        switch (pComponent_ref->stream_type)
        {
            case MW_XSTREAM_DATA_T:
                if(pComponent_ref->stream_subtype == (XULONG)MW_XSUBSTREAM_SCTE_RULES)
                {
                    stream_type = STREAM_SPLICE_INFO;
                    sub_stream_type = CUE_STREAM_TYPE_RULES;
                }
                else if(pComponent_ref->stream_subtype == (XULONG)MW_XSUBSTREAM_SCTE_SPLICE)
                {
                    stream_type = STREAM_SPLICE_INFO;
                    sub_stream_type = CUE_STREAM_TYPE_SPLICE;
                }
                else
                {
                    status  = NOT_OK;
                }
                break;

            default:
                status  = NOT_OK;
                break;
        }

        if (status == OK)
        {
            status = ExtractPrivateStreamComponentInfo(
                        XCGetServiceId(pcc),
                        xconnection,
                        &stream_type,
                        &sub_stream_type,
                        &stream_content,
                        &es_pid);
        }

        if (OK == status)
        {
            *pIs_available = XTRUE;

            pComponent_info->pid                        = es_pid;
            pComponent_info->component_data.stream_pid  = es_pid;

            pComponent_info->encoding_type      = XSTREAM_ENCODING_TYPE_UNDEF;
            pComponent_info->definition_type    = XSTREAM_DEFINITION_TYPE_UNDEF;
        }
        else
        {
            *pIs_available = XFALSE;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "XCGetStreamComponentInfo",
                        "Failed for XC %u", xconnection));
        *pIs_available  = XFALSE;
        status = NOT_OK;
    }

    return (status);
}

/*---------------------------------------------------------------------------*/
static USHORT GetPcrPid(XCONNECTION xconnection, USHORT service_id)
{
    USHORT pcr_pid = INVALID_PID;

    if (ExtractPcrPid(service_id, &pcr_pid, xconnection) == OK)
    {
        pcr_pid = pcr_pid;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetPcrPid",
                        "XCON %u: ExtractPcrPid() FAILED", xconnection));
    }

    return pcr_pid;
}

/*---------------------------------------------------------------------------*/
static uint16_t GetSplicePid(XCONNECTION xconnection)
{
    XBOOL is_available = XFALSE;
    MW_STREAM_COMPONENT_REF p_comp_ref = {0};
    XSTREAM_COMPONENT_INFO p_comp_info = {0};
    STATUS status = NOT_OK;
    uint16_t splice_pid = INVALID_PID;

    p_comp_ref.stream_type = MW_XSTREAM_DATA_T;
    p_comp_ref.stream_subtype = MW_XSUBSTREAM_SCTE_SPLICE;
    status = GetIrisStreamComponentInfo(xconnection, &p_comp_ref,
                                        &is_available, &p_comp_info);
    if (status == OK)
    {
        if (is_available == XTRUE)
        {
            splice_pid = p_comp_info.pid;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GetSplicePid",
                        "XCON %u: SplicePid not found in PMT", xconnection));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetSplicePid",
                        "XCON %u: GetIrisStreamComponentInfo() FAILED",
                        xconnection));
    }

    return splice_pid;
}


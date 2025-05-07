/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE CONTROL
*  File Name           :  servctrl.c
*  Author              :  John Wood
*  Originated          :  30/01/96 18:59:42
*
*  Description         :  Control of the services used by service monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.72  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:16:28  $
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
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiplay.h"
#include "apiprov.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apievent.h"
#include "apicontext.h"
#ifdef HBBTV_AIT_SUPPORT
#include "api_ait.h"
#include "ait_nq.h"
#endif /* HBBTV_AIT_SUPPORT */
#include "apirtc.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dldevent.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "coresock.h"
#include "svmar.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmdiags.h"
#include "svmvideo.h"
#include "svmmain.h"
#include "dec_cons.h"
#include "compctrl.h"
#include "svmmhc.h"
#if defined (DSMCC_USED) && defined(DSM_USE_I_PACKAGER)
#include "apiofs.h"
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "dsm_ofs.h"
#include "ofsevent.h"
#endif /*defined (DSMCC_USED) && defined(DSM_USE_I_PACKAGER)*/
#include "provmgr.h"
#include "dbm_if.h"
#include "dvb.h"
#include "hdwrctrl.h"
#include "nwplbsi.h"
#include "dbm_svm.h"
#include "context.h"

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#include "svmldai.h"
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
#include "svm_xcon_resmon.h"
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef IP_CMDC_SI_CLIENT
#include "rtc.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#endif
#include "svmdrm.h"
#include "null_cons_desc.h"

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

#define PMT_Table_ID    0x02

#ifdef IP_CMDC_SI_CLIENT
#define PROV_SIZE_NULL_CONSUMER 1
/*Only 1 descriptor is passed when creating a null consumer*/
#endif

#ifdef FEATURE_DAI_SDK_SWESP
#define START_INDEX(islivexconn)       ((islivexconn == FALSE) ? (CT_VIDEO) : (CT_END - 1))
#define END_INDEX(islivexconn, value)  ((islivexconn == FALSE) ? (value < CT_END) : ((value >= CT_VIDEO) && (value < CT_END)))
#define OPERATION(islivexconn, value)  ((islivexconn == FALSE) ? (value++) : (value--))
#endif /*FEATURE_DAI_SDK_SWESP*/

extern ISO639 NO_LANGUAGE;

/* current value of the download service id from DOWNLOAD */
static struct
{
    USHORT service_id;
    HANDLE handle;
} download_service =
{
    INVALID_SERVICE,
    NULL
};

BOOLEAN ca_play_posn_set = FALSE;

extern USHORT null_ts_id;
extern USHORT null_network_id;

/* state transitions */
static void EnterRunningEsPids(CORE_CONNECTION *);
static void EnterWaitingEsPids(CORE_CONNECTION *);
#ifdef CORE_FUTURE_USE
static void EnterNotRunningService(CORE_CONNECTION *);
#endif /* CORE_FUTURE_USE */
static void ProcessServicePMT(HANDLE service_pmt_handle);
static void ProcessDownloadPMT(HANDLE pmt_context);
static STATUS NotifyServiceInfo(XCONNECTION xconnection, SERVICE_CONTROL_STATUS new_state);

STATUS NotifyDeliveryUnavailable(XCONNECTION xconnection); /* CQ687065 */

static void EnterServiceFailure(CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS serv_control_status);

/* ULive01121467, ULive01267003 */
#ifdef PLAYER_USED
BOOLEAN IsVODSession(SERVICE_REF *service_ref, PLAYER_SESSION_CLASS **player_session_object, ULONG *player_flags);
static void EnableVODPlaybackMode(void);
#endif
extern void XCSetContextAVComponentEnable(CONTEXT_ID context_id);

static STATUS AddSIStreamInfoToXconnection(XCONNECTION xconnection);
static STATUS AddCAStreamInfoToXconnection(XCONNECTION xconnection);

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern void GetAuxDataSubtableHandle(COMPONENT_TYPE comp_type, HANDLE *handle);
extern UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

#ifdef ENABLE_CONFIG_DOC_SUPPORT
extern BOOLEAN DBM_CheckSITableFromTid(UBYTE table_id);
#endif /* ENABLE_CONFIG_DOC_SUPPORT */

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
extern void Fusion_Playback_UpdateESInfo(ULONG xconn, USHORT *elementary_pids);
static void HandleFusionPlaybackUpdateESInfo(XCONNECTION xconnection, USHORT *elementary_pids);
#endif

/*******************************************************************************
 *
 *  Function Name : InitialiseServiceControl
 *  Description   : Initialise the ServiceControl elements of a CORE_CONNECTION
 *                  structure.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void InitialiseServiceControl(CORE_CONNECTION *pcc)
{
    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_SERVICE_VALID);
    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED);
    pcc->service_state.control_status = NOT_RUNNING_SERVICE;
}


/*******************************************************************************
 *
 *  Function Name : DisableService
 *  Description   : Disable the current service if one is present
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void DisableService(CORE_CONNECTION *pcc)
{
    XC_DECODER_CONSUMER *dec_cons;

    if (pcc->service_state.control_status > NOT_RUNNING_SERVICE)
    {
        dec_cons    = XCGetDecoderConsumer(pcc);
        /* CQ775766 */ /* Disable all the components */
        if (dec_cons != NULL)
        {
            DisableAllComponents(dec_cons);
        }

        /* Update the Service Control State Machine */
        if (CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED))
        {

#ifdef HBBTV_AIT_SUPPORT
            DisableAit(pcc->xconnection);
#endif /* HBBTV_AIT_SUPPORT */
            if (pcc->service_state.pmt_handle)
            {
                CORE_DisableSISubTable(pcc->service_state.pmt_handle);
            }

            /* Service Control records the fact that service is no longer valid */
            XCGetLock();
            CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_SERVICE_VALID);
            CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED);
            pcc->service_state.pmt_handle = NULL;
            XCFreeLock();

            /* Update the Service Control State Machine */
            UpdateServiceControlState(pcc, NOT_RUNNING_SERVICE);
        }
        MFN_ClearCurrentTSInfo(pcc->xconnection);
    }
}

/*[ULive01477257] CLONE of 1473627: [SK7019] Audio is not consistent with
   highlighted cell on Mosaic service after re-insert signal feed.*/
/*******************************************************************************
 *
 *  Function Name : ResetAllComponents
 *  Description   : Reset all the component specific information while
 *                    switch to new xcoonection other than the RB playback
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ResetAllComponents(CORE_CONNECTION *pcc)
{
    MODULE **cons_modules = NULL;
    COMPONENT_TYPE component_index;

    XC_DECODER_CONSUMER *dec_cons = NULL;

    do
    {
        dec_cons = XCGetDecoderConsumer(pcc);

        if (dec_cons == NULL)
        {
            break;
        }

        cons_modules = dec_cons->modules;

        if(NULL == cons_modules)
        {
            break;
        }

        for(component_index = CT_VIDEO; component_index < CT_END; ++component_index)
        {
            if(NULL != cons_modules[component_index])
            {
                cons_modules[component_index]->component_tag = 0;
                cons_modules[component_index]->method->update->pids.Get = cons_modules[component_index]->method->update->pids.GetDefault;

                if(CT_SUBTITLES == component_index)
                {
                    /* Reset Subtitle Info */
                    cons_modules[CT_SUBTITLES]->extra_module_data.subtitles_data->subtitle_info.standard = STANDARD_NONE;
                    cons_modules[CT_SUBTITLES]->extra_module_data.subtitles_data->subtitle_info.sub_type = SUBTITLE_TYPE_NONE;

                    (void)RequestNewLanguage ( cons_modules[CT_SUBTITLES], NO_LANGUAGE, OVERRIDE_LANG, INVALID_LANGUAGE_INDEX );
                }
                else if(CT_AUDIO == component_index)
                {
                    (void)RequestNewLanguage ( cons_modules[CT_AUDIO], NO_LANGUAGE, OVERRIDE_LANG, INVALID_LANGUAGE_INDEX );
                }
            }
        }

    }while(0);
}

/*******************************************************************************
 *
 *  Function Name : EnableService
 *  Description   : Enable the new service if valid and send request for PMT
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void EnableService(CORE_CONNECTION *pcc)
{
    /* On no account should this function be called if the service is not first
     * disabled! */

    XCGetLock();
    SET_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_SERVICE_VALID);
    XCFreeLock();
    EnterWaitingEsPids(pcc);
}


/*******************************************************************************
 *
 *  Function Name : NewService
 *  Description   : Set the new service reference
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void NewServiceId(CORE_CONNECTION *pcc, USHORT service_id)
{
    XCGetLock();
    XCONN_LEVEL2_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NewServiceId",
                     "xconn %u: pcc->tuned_service_id %u, new service_id %u",
                     pcc->xconnection, pcc->tuned_service_id, service_id));
    pcc->tuned_service_id = service_id;
    XCFreeLock();
}


#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : EnterNotRunningService
 *  Description   : Service Control State Machine Action to move to the
 *                  NOT_RUNNING_SERVICE state
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void EnterNotRunningService(CORE_CONNECTION *pcc)
{
    SVM_PL_DISABLE_PMT_SERVICE pld_disable_pmt;

    /* Post event to itself (SVM) to disable the PMT. We cannot do it
    here because CORE_DisableSISubTable post an asynchrnous event to the DBM
    and the DBM might need to access the xconnection information which is
    locked at this point */
    pld_disable_pmt.xconnection = pcc->xconnection;
    OSQEasyPost (&pld_disable_pmt, sizeof(pld_disable_pmt), SVM_EV_QUEUE,
        SVM_TASK, SVM_TASK, SVM_EV_DISABLE_PMT_SERVICE);


    /* Service Control records the fact that service is no longer valid */
    XCGetLock();
    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_SERVICE_VALID);
    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED);
    XCFreeLock();

    /* Update the Service Control State Machine */
    UpdateServiceControlState(pcc, NOT_RUNNING_SERVICE);
}
#endif /* CORE_FUTURE_USE */



/*******************************************************************************
 *
 *  Function Name : ActionDisablePmtService
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionDisablePmtService(void *payload)
{
    HANDLE pmt_handle = NULL;
    CORE_CONNECTION *pcc;

    if (XCGetCoreConnection(((SVM_PL_DISABLE_PMT_SERVICE *)payload)->xconnection, &pcc) == OK)
    {
        pmt_handle = pcc->service_state.pmt_handle;
    }

    /* Always notify DBM that the service is no longer being used */
    if (pmt_handle)
    {
        CORE_DisableSISubTable(pmt_handle);
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : EnterWaitingEsPids
 *  Description   : Service Control State Machine Action to move to the
 *                  WAITING_ES_PIDS state
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void EnterWaitingEsPids(CORE_CONNECTION *pcc)
{
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
    SVM_PL_ENABLE_PMT_SERVICE pld_enable_pmt;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    /* PMT not requested for the NULL-Consumer */
    if ((pcc->conn_type != XCONNTYPE_NULL_CONSUMER) &&
        (pcc->conn_type != XCONNTYPE_SERVICE_GROUP_DISCOVERY))
    {
        /* Request PMT only if service id is different than 0 since it is not
        a valid service_id for a program.
        It is used in the PAT to give the PID of the NIT */
        if (XCGetServiceId(pcc) != 0)
        {

#ifdef HBBTV_AIT_SUPPORT
            /* Enable AIT */
            EnableAit(XCGetServiceId(pcc), pcc->xconnection);
#endif /* HBBTV_AIT_SUPPORT */

            /* Post event to itself (SVM) to acquire the PMT. We cannot do it
            here because CORE_EnableSISubTable post an asynchrnous event to the DBM
            and the DBM might need to access the xconnection information which is
            locked at this point */
            pld_enable_pmt.xconnection = pcc->xconnection;
            pld_enable_pmt.service_id = XCGetServiceId(pcc);
            ActionEnablePmtService((void *)&pld_enable_pmt);

            XCGetLock();
            SET_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED);
            XCFreeLock();

            /* Update the Service Control State Machine */
            UpdateServiceControlState(pcc, WAITING_ES_PIDS);
        }
        else if (pcc->notify_client)
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                    XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED);
                }
            }
#else
           if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
           {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED);
           }
#endif
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ActionEnablePmtService
 *  Description   :
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionEnablePmtService(void *payload)
{
    SUB_TABLE_ID sub_table_id =  {0};
    SVM_PL_ENABLE_PMT_SERVICE * pld_enable_pmt = (SVM_PL_ENABLE_PMT_SERVICE *)payload;
    HANDLE handle;
    CORE_CONNECTION *pcc;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionEnablePmtService","XCONN_DBG - at[%u] ActionEnablePmtService service id %d", OSTimeGet(), pld_enable_pmt->service_id ));
    sub_table_id.sub_table_id_mask = EXTENSIONS_1;
    sub_table_id.table_id = PMT_Table_ID;
    sub_table_id.table_id_extensions.extension_1 = pld_enable_pmt->service_id;

    handle = CORE_EnableSISubTable((TAG)pld_enable_pmt->xconnection,
        REDUNDANT, &sub_table_id, ProcessServicePMT);

    if (XCGetCoreConnection(pld_enable_pmt->xconnection, &pcc) == OK)
    {
        XCGetLock();
        pcc->service_state.pmt_handle = handle;
        XCFreeLock();
#ifdef ENABLE_DIAG_BDL_PROBE
        if((pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)&&(pcc->dest_cfg.type.file.tag == XLOCATOR_TYPE_FILE_BDL))
        {
            DIAG_LOG_BDL_PROBE_PMT_REQUEST(pld_enable_pmt->xconnection,pld_enable_pmt->service_id);
        }
#endif /*ENABLE_DIAG_BDL_PROBE*/
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : EnterServiceFailure
 *  Description   :
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void EnterServiceFailure(CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS serv_control_status)
{
    /* Service Control State Machine */
    UpdateServiceControlState(pcc, serv_control_status);
}


/*******************************************************************************
 *
 *  Function Name : EnterRunningEsPids
 *  Description   : Service Control State Machine Action to move to the
 *                  RUNNING_ES_PIDS state
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void EnterRunningEsPids(CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;

#ifdef ENABLE_MHC_SUPPORT
    USHORT current_service_id = 0;
#endif /* ENABLE_MHC_SUPPORT */

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnterRunningEsPids","XCONN_DBG - at[%u] EnterRunningEsPids", OSTimeGet() ));

    if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
    {
        (*(cons_class->cons_notify_new_pmt))(pcc->pcons);
    }

#ifdef ENABLE_MHC_SUPPORT
    (void)GetCurrentServiceId(pcc, &current_service_id);
    UpdateMhcWithPmt(pcc, current_service_id);
#endif /* ENABLE_MHC_SUPPORT */


#if defined (DSMCC_USED) && defined(DSM_USE_I_PACKAGER)

    /*Notify OFS of entry to new service*/
    OSQEasyPostDlyLoop(NULL, 0, OFS_EV_QUEUE, SVM_TASK, OFS_TASK,
                       OFS_EV_SERVICE_FOUND, 1, 0);
#endif

}


/*******************************************************************************
 *
 *  Function Name : ActionEnableDldService
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionEnableDldService(void *payload)
{
    SUB_TABLE_ID sub_table_id = {0};

    /*store download service id for reference */
    download_service.service_id = ((SVM_PL_ENABLE_DLD_SERVICE *)payload)->service_id;

    /* only one download at a time */
    if (download_service.handle)
    {
        CORE_DisableSISubTable(download_service.handle);
    }

    /* Inform DBM to locate the PMT for the download service */
    sub_table_id.sub_table_id_mask = EXTENSIONS_1;
    sub_table_id.table_id = PMT_Table_ID;
    sub_table_id.table_id_extensions.extension_1 = download_service.service_id;
    download_service.handle = CORE_EnableSISubTable(NULL, REDUNDANT,
        &sub_table_id, ProcessDownloadPMT);

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ProcessDownloadPMT
 *  Description   : Callback function to be given to the DBM when software
 *                  download was requested.
 *
 *  Parameters    : HANDLE pmt_context
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
 /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
static void ProcessDownloadPMT(HANDLE pmt_context)
{
    DLD_PL_DLD_SERVICE_STATUS service_status;

    if ((download_service.service_id != INVALID_SERVICE) &&
        !HANDLE_CMP(pmt_context, download_service.handle))
    {
        service_status.service_id = download_service.service_id;
#ifdef ENABLE_LP64_SUPPORT
        if (((uintptr_t)pmt_context & SUB_TABLE_ERROR))
#else
        if (((int)pmt_context & SUB_TABLE_ERROR))
#endif /* ENABLE_LP64_SUPPORT */
        {
            service_status.dld_status = DLD_SERVICE_UNAVAILABLE;
        }
        else /* if (((int)pmt_context & SUB_TABLE_AVAILABLE)) */
        {
            service_status.dld_status = DLD_SERVICE_NEW_VERSION;
        }
        OSQEasyPost((void *)&service_status, sizeof(DLD_PL_DLD_SERVICE_STATUS),
            DLD_EV_QUEUE, DBM_TASK, DLD_TASK, DLD_EV_DLD_SERVICE_STATUS);
    }
}


/*******************************************************************************
 *
 *  Function Name : ActionDisableDldService
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionDisableDldService(void *payload)
{
    if (((SVM_PL_DISABLE_DLD_SERVICE *)payload)->service_id == download_service.service_id)
    {
        /* disable download PMT sub-table acquisition */
        CORE_DisableSISubTable(download_service.handle);
        /* mark download_service struct as invalid */
        download_service.service_id = INVALID_SERVICE;
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : GetCurrentServiceId
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

BOOLEAN GetCurrentServiceId(CORE_CONNECTION *pcc, USHORT *service_id)
{
    BOOLEAN is_service_valid = FALSE;

    if ((pcc->conn_type == XCONNTYPE_PLAYBACK)
     || (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
     || (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE))
    {
        *service_id = XCGetServiceId(pcc);
        is_service_valid = TRUE;
    }
    else     /* frontend being used */
    {
        if(CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_SERVICE_VALID))
        {
            *service_id = XCGetServiceId(pcc);
        }
        else
        {
            *service_id = INVALID_SERVICE;
        }

        if(CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED))
        {
            is_service_valid = TRUE;
        }
    }

    return is_service_valid;
}

 /*******************************************************************************
 *
 *  Function Name : ProcessServicePMT
 *  Description   : Callback that will be called by the DBM when there is a
 *                  change in PMT (new version, not available, etc).
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
static void ProcessServicePMT(HANDLE service_pmt_handle)
{
    SVM_PL_SERVICE_PMT_STATUS service_pmt_status;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessServicePMT","XCONN_DBG - at[%u] ProcessServicePMT", OSTimeGet() ));
    service_pmt_status.pmt_context = service_pmt_handle;

    OSQEasyPostDlyLoop(&service_pmt_status, sizeof(SVM_PL_SERVICE_PMT_STATUS), SVM_EV_QUEUE,
        DBM_TASK, SVM_TASK, SVM_EV_SERVICE_PMT_STATUS, 1, 0);
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT

void ProcessServiceAudioAuxData(HANDLE service_adt_handle)
{
    PL_NEW_PDT_SUB_TABLE NewAuxData = {0};
    HANDLE Aux_DATA_Handle = NULL;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"servctrl" , "ProcessServiceAudioAuxData\n"));

    GetAuxDataSubtableHandle(CT_PRIVATE_DATA, &Aux_DATA_Handle);

    if(HANDLE_CMP(Aux_DATA_Handle, service_adt_handle) == 0)
    {
        /* Form the payload of the event */
        NewAuxData.PDT_SubTableTypeTag = PDT_AUX_DATA; /* This gives the Type of PDT data collected */
        NewAuxData.PDT_Data.Aux_SubTableData.Aux_Comp_Type = AUX_CT_AUDIO; /*GetCurrentAuxDataCompType(service_adt_handle); This gives the Component Type of Auxillary data to be collected */
        NewAuxData.table_id = CLIENT_GetStreamAuxPrivateDataTableId();

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessServiceAudioAuxData: ",
        "Handle Matched PDT Tableid = 0X%x ", NewAuxData.table_id));

        if(NewAuxData.table_id != 0xFF)
        {
            /* Whether sub table available or not, send an event to the upper layer indicating the
                    change in the version of the Auxillary Audio data that is, new song is playing */
            if( OSQEasyPostDlyLoop(&NewAuxData,
                sizeof(PL_NEW_PDT_SUB_TABLE),
                APP_EV_QUEUE,
                DBM_TASK,
                APP_TASK,
                EV_NEW_PDT_SUB_TABLE,
                5,
                3) == OS_NO_ERR)
            {
                /* Event is posted successfully */
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"New Aux PDT Event is posted ",
                " successfully\n"));
            }
        }
    }
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

 /*******************************************************************************
 *
 *  Function Name : ActionServicePmtStatus
 *  Description   : Process change to service PMT data (notified by DBM through
 *                  the Callback function ProcessServicePMT).
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionServicePmtStatus(void *payload)
{
    SVM_PL_SERVICE_PMT_STATUS *service_pmt_status = payload;
    CORE_CONNECTION *pcc;
    CONTEXT *pcontext;
    STATUS status = NOT_OK;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    XBOOL isRunning = XFALSE;
    MW_STREAM_COMPONENT_REF pComponent_ref = {0};
    XSTREAM_COMPONENT_INFO pComponent_info = {0};
    STATUS stat = OK;

    (void)XCONN_GetDAISessionCallback(&callback);
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionServicePmtStatus","XCONN_DBG - at[%u] ActionServicePmtStatus", OSTimeGet() ));

    /* Locate the xconnection from where the SVM requested the PMT */
    if (XCGetCoreConnectionByPmtHandle(service_pmt_status->pmt_context, &pcc) == OK)
    {
        /* Got PMT so post back PMT sem to allow APISelectComponent() to run on if needed */
        if ((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
         || (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK)
#ifdef ENABLE_USBCAM_SUPPORT
         || (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
#endif
         || (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
        {
            PostPMTSemaphore();
        }

#ifdef ENABLE_DIAG_BDL_PROBE
        if((pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)&&(pcc->dest_cfg.type.file.tag == XLOCATOR_TYPE_FILE_BDL))
        {
            DIAG_LOG_BDL_PROBE_PMT_RECEIVED(pcc->xconnection);
        }
#endif /*ENABLE_DIAG_BDL_PROBE*/

/*
Earlier we were also checking if pmt was available before.
Now we only check for subtable error. If suppose broadcaster
removes the pmt and uses the audio and video pid for something
else then we would be using wrong data for decoding. The same
is applicable for other data as well.
*/

        /* Below changes are for BLOCKED Channel Feature - CSCvf76610
         * Engine issues APIUpdateContext() with blocked/unblocked state for every channel change & MW acts upon it w.r.t XCONN states,
         * there was a timing issue preventing MW to update module's "api_component_enabled" from context's "context->component_context.comp_enable"
         * Once PMT is acquired, XCSetContextAVComponentEnable() issues invoked to update from context to module DS.
         */
        status = CONTEXT_GetContextByXconnection(pcc->xconnection,&pcontext);
        if(status == OK)
        {
            XCSetContextAVComponentEnable(pcontext->context_id);
        }

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify XCONN events when first or updated PMT received */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleReceivedPMT(pcc, service_pmt_status->pmt_context);
#endif
        /* END_IRIS_LIVE */

        /* CQ 884558 - check the pmt handle to idenitfy whether PMT is timed out
           or PMT PID is not found */
#ifdef ENABLE_LP64_SUPPORT
            if (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_PMT_PID_NOT_FOUND))
            {
                EnterServiceFailure(pcc, SERV_CTRL_PMT_PID_NOT_FOUND);
            }
            else if (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_ERROR))
            {
                EnterServiceFailure(pcc, SERV_CTRL_PMT_TIME_OUT);
            }
            else if (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_AVAILABLE))
            {
#ifdef ENABLE_DAI_SDK_SESSION
                /* For Zapper boxes same xconenction is used for consecutive tune requests
                and that xconnection is allways in running state, below check will ensure that
                PMT arrived for zapper box tune request in this state we send Run and running events*/
                if((callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
                {
                    if ((pcc->state > XC_ESTABLISHED) && (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) != SUB_TABLE_NEW_VERSION))
                    {
                        data.xconn = pcc->xconnection;
                        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                        callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
                    }
                    else if (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION)
                    {
                        data.xconn = pcc->xconnection;
                        data.xconn_type = XCONNTYPE_LIVE_VIEWING;

                        pComponent_ref.stream_type = MW_XSTREAM_DATA_T;
                        pComponent_ref.stream_subtype = MW_XSUBSTREAM_SCTE_SPLICE;
                        stat = XMW_CONN_GetStreamComponentInfo(data.xconn, &pComponent_ref, &isRunning, &pComponent_info);
                        if((stat == OK) && (isRunning == XTRUE))
                        {
                            data.splice_pid = pComponent_info.pid;
                        }
                        else
                        {
                            data.splice_pid = INVALID_PID;
                        }
                        callback(E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE, data);
                    }
                }
#endif
                EnterRunningEsPids(pcc);

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                /* For Zapper boxes same xconenction is used for consecutive tune requests,
                and that xconnection is always in running state, below check will ensure that
                PMT arrived for zapper box new tune request.
                in this state we send running events to restart SCD acquisition on tuned service*/
                if ((pcc->state > XC_ESTABLISHED) && (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) != SUB_TABLE_NEW_VERSION) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
                {
                    SVM_XCON_RESMON_Notify_Running(pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#if defined(FEATURE_DAI_SDK) && defined(FEATURE_DAI_SCD)
                if((pcc->conn_type == XCONNTYPE_LDAI_SCD) && (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION))
                {
                     SVM_LDAI_SCDPMTChanged(pcc->xconnection);
                }
#endif
            }
#else

        if (((int)service_pmt_status->pmt_context & SUB_TABLE_PMT_PID_NOT_FOUND))
        {
            EnterServiceFailure(pcc, SERV_CTRL_PMT_PID_NOT_FOUND);
        }
        else if (((int)service_pmt_status->pmt_context & SUB_TABLE_ERROR))
        {
            EnterServiceFailure(pcc, SERV_CTRL_PMT_TIME_OUT);
        }
        else if (((int)service_pmt_status->pmt_context & SUB_TABLE_AVAILABLE))
        {
#ifdef ENABLE_DAI_SDK_SESSION
            if((callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
            {
                if ((pcc->state > XC_ESTABLISHED) && (((int)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) != SUB_TABLE_NEW_VERSION))
                {
                    data.xconn = pcc->xconnection;
                    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                    callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
                }
                else if (((int)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION)
                {
                    data.xconn = pcc->xconnection;
                    data.xconn_type = XCONNTYPE_LIVE_VIEWING;

                    pComponent_ref.stream_type = MW_XSTREAM_DATA_T;
                    pComponent_ref.stream_subtype = MW_XSUBSTREAM_SCTE_SPLICE;
                    stat = XMW_CONN_GetStreamComponentInfo(data.xconn, &pComponent_ref, &isRunning, &pComponent_info);
                    if((stat == OK) && (isRunning == XTRUE))
                    {
                        data.splice_pid = pComponent_info.pid;
                    }
                    else
                    {
                        data.splice_pid = INVALID_PID;
                    }
                    callback(E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE, data);
                }
            }
#endif
                EnterRunningEsPids(pcc);

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                /* For Zapper boxes same xconenction is used for consecutive tune requests,
                and that xconnection is always in running state, below check will ensure that
                PMT arrived for zapper box new tune request.
                in this state we send running events to restart SCD acquisition on tuned service*/
                if ((pcc->state > XC_ESTABLISHED) && (((int)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) != SUB_TABLE_NEW_VERSION)  && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
                {
                    SVM_XCON_RESMON_Notify_Running(pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#if defined(FEATURE_DAI_SDK) && defined(FEATURE_DAI_SCD)
                if((pcc->conn_type == XCONNTYPE_LDAI_SCD) && (((uintptr_t)service_pmt_status->pmt_context & SUB_TABLE_NEW_VERSION) == SUB_TABLE_NEW_VERSION))
                {
                     SVM_LDAI_SCDPMTChanged(pcc->xconnection);
                }
#endif
        }
#endif /* ENABLE_LP64_SUPPORT */
    } /* else (handle is different) => do nothing */

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : UpdateServiceControlState
 *  Description   : Store the new status, notifies PSC and Application of the
 *                  new status.
 *
 *  Parameters    : CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS new_state
 *  Changes       : pcc->service_state.control_status
 *  Returns       : None
 *
 ******************************************************************************/

void UpdateServiceControlState(CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS new_state)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    /* CQ 884558  - All these service control states are considered it as service unavailable
       service status */
    if ((new_state == SERV_CTRL_INVALID_TS) || (new_state == SERV_CTRL_PAT_TIME_OUT) ||
        (new_state == SERV_CTRL_PMT_TIME_OUT) || (new_state == SERV_CTRL_PMT_PID_NOT_FOUND))
    {
        if (pcc->state > XC_CONFIGURED) /* Xconn running */
        {
            /* The following code is technically correct but leads to problems  */
            /* when used with Sky-LA headend as the PMT is occasionally missing */
            /* for prolonged periods */

        }
        else if (pcc->notify_client)
        {

#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                    XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED);
                }
            }

#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED);
            }
#endif
        }
    }

    /* Make a record of the current Service Control Status */
    XCGetLock();

/* Incase PMT CACHING support RUNNING_ES_PIDS status updated using
 * cached PMT pid as soon as before getting PAT responses to have fast zap.
 * SERV_CTRL_PAT_TIME_OUT in RUNNING_ES_PIDS state can be avoided in case of CACHED PMT
 * So ignoring the SERV_CTRL_PAT_TIME_OUT in running state.
 */
#ifdef ENABLE_PMT_CACHING_SUPPORT
    if(!((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)&&\
         (new_state == SERV_CTRL_PAT_TIME_OUT)&&\
         (ServiceControlState(pcc) == RUNNING_ES_PIDS)))
    {
        pcc->service_state.control_status = new_state;
    }
#else
    pcc->service_state.control_status = new_state;
#endif /* ENABLE_PMT_CACHING_SUPPORT */

    XCFreeLock();

    /* Now inform SVMMAIN of the change (which informs the APPLICATION) */
    UpdateServiceStatus(pcc);
}


/*******************************************************************************
 *
 *  Function Name : ServiceControlState
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

SERVICE_CONTROL_STATUS ServiceControlState(CORE_CONNECTION *pcc)
{
    return pcc->service_state.control_status;
}
/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/*******************************************************************************
 *
 *  Function Name : IsModuleEnabled
 *  Description   : Checks if the module is enabled or not
 *
 *  Parameters    : [IN] MODULE *module
 *                  [IN] CONTEXT *context
 *  Changes       : None
 *  Returns       : TRUE/ FALSE
 *
 ******************************************************************************/
BOOLEAN IsModuleEnabled(MODULE *module, CONTEXT *context)
{
    BOOLEAN comp_enable = TRUE;


    switch (module->type)
    {
        case CT_VIDEO:
        case CT_DATA:
        case CT_PRIVATE_TRIGGER:
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
        case CT_PRIVATE_DATA:
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
             break;

        case CT_AUDIO:
             comp_enable = context->component_context.b_audio_allowed;
             break;

        case CT_SUBTITLES:
               comp_enable = context->component_context.b_start_subtitle;
               break;

        case CT_TELETEXT:
             comp_enable = context->component_context.b_start_teletext;
             break;

        case CT_DSMCC:
             comp_enable = context->component_context.b_start_dsmcc;
             break;

        default:
             break;
    }
    /*CQ1503658 - No audio after swap*/
#ifndef COMP_ENABLE_NEW_HANDLING
    if ((module->pdc->cons.pcc != NULL)
        && (IsAppComponentControlAllowed(module->pdc->cons.pcc->conn_type) == TRUE))
    {
        comp_enable &= module->api_component_enabled;
    }
#endif /* COMP_ENABLE_NEW_HANDLING */
    return(comp_enable);
}
/*******************************************************************************
 *
 *  Function Name : ActionEnableCaService
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionEnableCaService(void *payload)
{
    XCONNECTION xconnection = ((SVM_PL_ENABLE_CA_SERVICE *)payload)->xconnection;
    CORE_CONNECTION *pcc;
    USHORT elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM];
    int (*ca_enable_service)(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref, USHORT elementary_pids[]) = NULL;
    SERVICE_REF service_ref = {0};
    STATUS status = NOT_OK;

/* ULive01121467 */
#ifdef PLAYER_USED
    PLAYER_SESSION_CLASS *player_session_object = NULL;
    ULONG player_flags = 0;
    BOOLEAN is_vod_session = FALSE;
#endif

#if ((defined (ENABLE_IP_ABR_SCRAMBLED))||(defined (ENABLE_ABR_LIVE_STREAMING)))
    IP_DELIVERY_DESC_EX delivery_params;
    CONTEXT *ptr_context = NULL;
    VIDEO_STOP_MODES video_stop_mode = FZ_FRAME;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

#ifdef FEATURE_DAI_SDK_SWESP
    BOOLEAN islivexconn = FALSE;
#endif /*FEATURE_DAI_SDK_SWESP*/

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEnableCaService",
                      "XCONN_DBG - at[%u] ActionEnableCaService for XCON %u",
                      OSTimeGet(), xconnection));

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        ca_enable_service = pcc->pcons->ca_enable_service;

        GetCurrentServiceRef(pcc, &service_ref);

        STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionEnableCaService",
                                        "current serv ref:[%x %x %x]",
                                        service_ref.service_id,service_ref.transport_stream_id, service_ref.original_network_id));

/*ULive01930003*/
#ifdef ENABLE_ABR_LIVE_STREAMING

        if(OK == GetNwfDeliveryParams(&service_ref,&delivery_params))
        {
            if(HTTP_ABR_PLAYBACK == delivery_params.del_type)
            {
                /*Setting the Video Stop Mode as BLACK in PIP context, so whenever there is a signal loss in main for hybrid service and OTT PIP Preview  is going on, Black screen is seen instead of Frozen frame */
                if((CONTEXT_GetContextByXconnection(xconnection, &ptr_context) == OK) && (!(ptr_context->b_primary)))
                {
                    video_stop_mode = FZ_BLACK;
                }

                (void)HDISetDefaultStopModeXt(video_stop_mode);
                SetVideoStopMode(video_stop_mode,xconnection);
            }
        }
#endif /*ENABLE_ABR_LIVE_STREAMING*/
/* ULive01121467 */
#ifdef PLAYER_USED
        /* Check if a PLAYER session is ongoing & using the decoder for VOD playback */
        if(TRUE == (is_vod_session = IsVODSession(&service_ref, &player_session_object, &player_flags)))
        {
            EnableVODPlaybackMode();
        }
#endif
        switch(pcc->conn_type)
        {
            case XCONNTYPE_LIVE_VIEWING:
            case XCONNTYPE_PLAYBACK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            case XCONNTYPE_VOD_PLAYBACK:
#ifdef ENABLE_NWFILE_PLAYBACK
            case XCONNTYPE_NETWORK_FILE_PLAYBACK:
#endif
            case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            {
                MODULE **cons_modules, *module;
                int es_pid_list_top = 0;
                COMPONENT_TYPE mod_num;
                XC_DECODER_CONSUMER*dec_cons;
                CONTEXT *p_context = NULL;

                dec_cons = XCGetDecoderConsumer(pcc);

                cons_modules = dec_cons->modules;
                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                status = CONTEXT_GetContextByXconnection(xconnection, &p_context);
                if(status == OK)
                {
                   /*
                     * Decoder are used as memory input source when SWESP is enabled,
                     * In order to get better channel change performance need to start video decoder
                     * before the audio so that injection of video will start earlier and also audio loss
                     */
#ifndef FEATURE_DAI_SDK_SWESP
                    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
#else
                    islivexconn = XCIsLiveXConnection(xconnection);

                    for (mod_num = START_INDEX(islivexconn);
                         END_INDEX(islivexconn, mod_num);
                         OPERATION(islivexconn, mod_num))
#endif
                    {
                        module = cons_modules[mod_num];

                        if ((module->current_es_pid != NOT_PRESENT) &&
                            (IsModuleEnabled(module, p_context) == TRUE))
                        {
                            elementary_pid_list[es_pid_list_top++] = module->current_es_pid;
                        }

                        if ((module->type == CT_AUDIO) && (module->extra_module_data.audio_data->ac3_pid != NOT_PRESENT)
                               && (IsModuleEnabled(module, p_context) == TRUE))
                        {
                            elementary_pid_list[es_pid_list_top++] = module->extra_module_data.audio_data->ac3_pid;
                        }
                    }
                }
                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT as Termination*/
                elementary_pid_list[es_pid_list_top] = NOT_PRESENT; /* terminate list */
            }
                break;

            case XCONNTYPE_SCHEDULED_RECORD:
                memcpy(elementary_pid_list,
                        ((XC_FILE_CONSUMER *)pcc->pcons)->elementary_pid_list,
                        sizeof(elementary_pid_list));
                break;

#ifdef ENABLE_USBCAM_SUPPORT
            case XCONNTYPE_USBCAM_LIVE_VIEWING:
                memcpy(elementary_pid_list,
                        ((XC_DECODER_CONSUMER *)pcc->pcons)->elementary_pid_list,
                        sizeof(elementary_pid_list));
                break;
#endif

#ifdef ENABLE_MEDIA_GATEWAY

            case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
            case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            case XCONNTYPE_PLAY_DRM_TO_NETWORK:
            case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:

                memcpy(elementary_pid_list,
                        ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list,
                        sizeof(elementary_pid_list));
                break;
#endif

            case XCONNTYPE_NULL_CONSUMER:
            default:
                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  */
                elementary_pid_list[0] = NOT_PRESENT; /* Changed from 0 to NOT_PRESENT*/
                break;
        }
    }

    /* Notify Verifier through CASM */
    if (ca_enable_service)
    {
        if((pcc->conn_type == XCONNTYPE_VOD_PLAYBACK)
#ifdef ENABLE_NWFILE_PLAYBACK
          || (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)
#endif
          )
        {
            ca_enable_service((TAG)xconnection, (TAG)pcc->existing_xconnection, &service_ref, elementary_pid_list);
            if(ca_play_posn_set == FALSE)
            {
                ca_play_posn_set = TRUE;
                CA_SetPlayPosition(pcc->xconnection, 0, 1);
             }
        }
#if ((defined PLAYER_USED) || (defined ENABLE_IP_ABR_SCRAMBLED))
        else if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        {
#ifdef PLAYER_USED
            /* Check if a PLAYER session is ongoing & using the decoder for VOD playback */
            if((NULL != player_session_object) && !(player_flags & CLEAR_VOD_ASSET) && (TRUE == is_vod_session))
            {
               /*
                Update the xconnection in the player session data structure
                as for Cable VOD, xconnection is known only to the application,
                and Core needs it for setting the play position.
                */
                player_session_object->xconn = pcc->xconnection;

                ca_enable_service = CA_EnableServiceVOD;
                ca_enable_service((TAG)xconnection, (TAG)pcc->existing_xconnection, &service_ref, elementary_pid_list);

                CA_SetPlayPosition(pcc->xconnection, player_session_object->position_in_msec, 1);
            }
            else
#endif /*PLAYER_USED*/
            {
#ifdef ENABLE_IP_ABR_SCRAMBLED
                ca_enable_service = CA_EnableLiveService;

                if(OK == GetNwfDeliveryParams(&service_ref,&delivery_params) )
                {
                    if((HTTP_ABR_PLAYBACK == delivery_params.del_type)||
                       (HTTP_ABR_VOD_PLAYBACK == delivery_params.del_type))
                    {/* ULive01170731-OTT VOD development in CORE */
                        ca_enable_service = CA_EnableServiceOTT;
                    }
                }
                pcc->pcons->ca_enable_service = ca_enable_service;
#endif /*ENABLE_IP_ABR_SCRAMBLED*/
#ifdef ENABLE_DRM_ABR
                if (VGSS_IsServiceDrmProtected(pcc) == TRUE)
                {
                    ca_enable_service = DRM_EnableServiceOTT;
                    pcc->pcons->ca_enable_service = ca_enable_service;
                }
#endif /* ENABLE_DRM_ABR */

                ca_enable_service((TAG)xconnection, (TAG)pcc->existing_xconnection, &service_ref, elementary_pid_list);
            }
        }
#endif
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        else if(pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            if(VGSS_IsVGSessionOpened(xconnection))
            {
                ca_enable_service((TAG)xconnection, (TAG)pcc->existing_xconnection, &service_ref, elementary_pid_list);
            }
        }
#endif
        else
        {
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
            if(pcc->conn_type == XCONNTYPE_PLAYBACK)
            {
                HandleFusionPlaybackUpdateESInfo(xconnection,elementary_pid_list);
            }
#endif
            ca_enable_service((TAG)xconnection, (TAG)pcc->existing_xconnection, &service_ref, elementary_pid_list);
        }
    }

    return (status);
}

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HandleFusionPlaybackUpdateESInfo
 *  Description   : In Fusion, CAMETA-APIs(APIs called by verifier) are available in
 *                  ca_range. This ca_range is part of verifier process. So,
 *                  verifier takes care of configuring ca_range.
 *                  But IVP's verifier process does not have ca_range.
 *                  In order to do IVP playback of the content migrated from Fusion,
 *                  we need to simulate this ca_range. So this function passes the
 *                  selected es pids to fusion to ivp wrapper, which in turn will
 *                  be passed to ca_range to configure ca_range.
 *
 *  Parameters    : [in] xconnection
 *                  [in] elementary_pids array
 *  Changes       : -
 *  Returns       : -
 *
 ******************************************************************************/
static void HandleFusionPlaybackUpdateESInfo(XCONNECTION xconnection, USHORT *elementary_pids)
{
    XCONN_EXT_INFO xconn_ext_info;
    UBYTE          vfile_locator[FUSION_VFILE_LOCATOR_LEN] = {'\0'};

    xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_FUSION_VFILE_LOCATOR;
    xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator = vfile_locator;

    if (OK == X48_GetXconnExtendedInfo(
                      xconnection,
                      PROGRAM_EXT_INFO,
                      &xconn_ext_info))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionEnableCaService",
                          " vfile_locator[%s]", vfile_locator));

        if(vfile_locator[0] != '\0')
        {
            Fusion_Playback_UpdateESInfo(xconnection,elementary_pids);
        }
    }
}
#endif


/*******************************************************************************
 *
 *  Function Name : ActionDisableCaService
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionDisableCaService(void *payload)
{
    CA_DisableService((TAG)((SVM_PL_DISABLE_CA_SERVICE *)payload)->xconnection);

    return OK;
}



/*******************************************************************************
 *
 *  Function Name : ActionAC3PreferenceChange
 *  Description   : The Application has changed one of the AC3 preferences i.e
 *                  downmixing type or IEC 958 output. This may affect the audio
 *                  component selected and hardware config., so update the audio
 *                  component.
 *  Parameters    : Null payload
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS ActionAC3PreferenceChange(void *payload)
{
    XCONNECTION xc;
    STATUS retval = NOT_OK;
    CORE_CONNECTION *pcc;

    payload = payload;  /*To remove lint warning 715*/

    /* Get XConnection currently being displayed on the screen */
    xc = XCGetDefaultDecoderXconnection();

    if (xc != XCONNECTION_INVALID)
    {
        /* obtain core connection and hence service_id */
        if (XCGetCoreConnection(xc, &pcc) == OK)
        {
            EnterRunningEsPids(pcc);
            retval = OK;
        }
    }

    return (retval);
}
/*
This function is used to fetch config document. This is executed when ipsthldr
post even to svmtask after receiving valid ip address.
*/
#ifdef ENABLE_CONFIG_DOC_SUPPORT

/*******************************************************************************
 *
 *  Function Name : ActionNewConfigDocAcq
 *  Description   : This function will be called when there  is a new Localization file acquired
 *              which triggers for the SI, CA and SW information from Localization.
 *
 *  Parameters    : service_oct_handle -  contains an OCT handler
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionNewConfigDocAcq(void *payload)
{
    STATUS ret_val = OK;
    static BOOLEAN create_null_xconnection = FALSE; /* This will be used to create the Null Xconenction */
    PRIV_PROV_SI_STREAM_INFO priv_prov_si_stream_info = {0};
    SI_STREAM_INFO si_group_info[SI_IP_ADDRESS_LIST_LENGTH] = {0};
    IP_ADDRESS_INFO emm_group_info[CA_IP_ADDRESS_LIST_LENGTH] = {0};
    CA_ATTRIBUTE ca_attr={0};
    PRIV_PROV_EMM_STREAM_INFO priv_prov_emm_stream_info = {0};
    static DELIVERY_DESC ip_delivery = {0};
    SHORT loop_index = 0;
    XCONNECTION si_xconnection = XCONNECTION_INVALID;
    IP_STREAM_INFORMATION ip_stream_info = {0};

    payload = payload;  /*To remove lint warning 715*/

    XCONN_LEVEL2_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionNewConfigDocAcq", "New Config doc acquired"));

    /* It is required to get the SI multicast information from provisioning manager */
    /*lint -e717*/
    do
    {
        priv_prov_si_stream_info.si_stream_info = si_group_info;
        priv_prov_si_stream_info.size = SI_IP_ADDRESS_LIST_LENGTH;
        priv_prov_si_stream_info.index = 0;

        if(GetProvisionInformation(PRIV_SI_IP_GROUP_TAG_INFO, &priv_prov_si_stream_info, TRUE) != OK )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionNewConfigDocAcq", "ERROR In getting the SI IP Group informatio"));
            ret_val = ERROR;
            break;
        }
        else
        {
            if(priv_prov_si_stream_info.index == 0)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDocAcq", "There are No SI address which Need to be joined"));
            }
            else
            {
                if(create_null_xconnection == FALSE) /* Need to create Null Xconnection for SI address. */
                {
                    /* GET IP CQ1134276, we need to get SI information from config doc
                       There was a bug in GET IPTV, where we were joining to a first multicast IP
                       which doesn't correspond to SI tables(the table ID was 0), hence we join to the
                       multicast IP corresponding to SI tables only*/
                    for(loop_index = 0; loop_index < priv_prov_si_stream_info.size; loop_index++ )
                    {
                        /* Check whether We are intrested with the matching table-ID of SI*/
                        if(DBM_CheckSITableFromTid(priv_prov_si_stream_info.si_stream_info[loop_index].table_id))
                        {
                                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewConfigDocAcq","Matched  Table-ID %u\n",
                                    priv_prov_si_stream_info.si_stream_info[loop_index].table_id));
                                break;
                        }

                    }
                    /* No Match found exit */
                    if(loop_index == priv_prov_si_stream_info.size)
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDocAcq", "No multicast group with matching table ID found exit with ERROR.........!\n"));
                        ret_val = ERROR;
                        break;
                    }

                    /* Mention that the IP address is of type SI. */
                    ip_delivery.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
                    ip_delivery.network.ip.stream_type = IP_STREAM_TYPE_SI_DATA;
                    ip_delivery.network.ip.address_type = ADDRESS_TYPE_IP_ADDRESS;

                    ip_delivery.network.ip.address.ip_address.type = priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info.inet_address_family;

                    if(priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info.inet_address_family == IPV4_ADDRESS_TYPE)
                    {
                        ip_delivery.network.ip.address.ip_address.address.IPv4_Address = inet_aton((char *)priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info.address_type.ip_v4_address.ip_address);
                    }
                    else
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDocAcq", "IPv6 Format Not Supported"));

                        ret_val = ERROR;
                        break;
                    }
                    ip_delivery.network.ip.port = priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info.port_no;

                    /* Save this ip delivery descriptor to be used every time a
                    null consumer has to be created */
                    UpdateNULLConsumerDescriptor(&ip_delivery);

                    /* Reset the TS and networ ID for null connection */
                    null_ts_id = 0;
                    null_network_id = 0;
                    /* CQ:ULive01727567, Adding a condition to check and create the Null
                       consumer xconnection. Since the null consumer was not getting created
                       for the Projects which use config doc.*/
                    if(( ret_val = XCCheckNullConsumer(&si_xconnection)) != OK)
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDocAcq", "Error In creating the Null Xconnection ret_val = %d",ret_val));
                        ret_val = ERROR;
                        break;
                    }

                    create_null_xconnection = TRUE; /* Null connection will be created only for the first time. */

                    si_xconnection = (XCONNECTION)NULL_CONSUMER_XCONNECTION;
                    loop_index++;
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDocAcq", "Null Xconnection is created successfully"));
                }
                else /* If Null Xconnection exist then we need to remove all SI List */
                {
                    si_xconnection = XCGetXConnectionGlobalSiTables(XCONNECTION_INVALID);
#ifdef CDI
                    RemoveSpecificIPStreamFromXconnection(si_xconnection,IP_STREAM_TYPE_SI_DATA,TRUE);
#endif
                }

                /* GET IP CQ1134276 */
                for(; loop_index < priv_prov_si_stream_info.size; loop_index++ )
                {
                    /* Check whether We are intrested with the matching table-ID */
                    if(DBM_CheckSITableFromTid(priv_prov_si_stream_info.si_stream_info[loop_index].table_id))
                    {
                        ip_stream_info.stream_type = IP_STREAM_TYPE_SI_DATA;
                        ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;
                        memcpy(&ip_stream_info.ip_desc.dest_ip_info,
                        &priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info,
                        sizeof(IP_ADDRESS_INFO));

                        ip_stream_info.ip_desc.dest_ip_info.inet_address_family = IPV4_ADDRESS_TYPE;
#ifdef CDI
                        AddStreamToXconnection(si_xconnection,&ip_stream_info,TRUE);
#endif
                    }

                }
            }
        }

        /* Update the ca-id from which we will be getting the multicast address and port information. */
        if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) == NULL)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionNewConfigDocAcq", "Error NOT able to get system ID"));
            ret_val = ERROR;
            break;
        }

        priv_prov_emm_stream_info.cas_id = ca_attr.ca_system_id;
        priv_prov_emm_stream_info.emm_group_info = emm_group_info;
        priv_prov_emm_stream_info.index = 0;
        priv_prov_emm_stream_info.size = CA_IP_ADDRESS_LIST_LENGTH;

        if(GetProvisionInformation(PRIV_CA_IP_GROUP_TAG_INFO, &priv_prov_emm_stream_info, TRUE) != OK )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionNewConfigDocAcq", "ERROR In getting the CA IP Group information"));
            ret_val = ERROR;
            break;
        }
        else
        {
            if (priv_prov_emm_stream_info.size == 0)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionNewConfigDocAcq", "There are No CA address to be joined"));
            }
            else
            {
                /* Added the CA information into the front end device. */
                for(loop_index = 0; loop_index < priv_prov_emm_stream_info.size; loop_index++ )
                {
                    memcpy(&ip_stream_info.ip_desc.dest_ip_info, &priv_prov_emm_stream_info.emm_group_info[loop_index],sizeof(IP_ADDRESS_INFO));

                    ip_stream_info.stream_type = IP_STREAM_TYPE_CA_DATA;
                    ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;
                    ip_stream_info.ip_desc.dest_ip_info.inet_address_family = IPV4_ADDRESS_TYPE;
#ifdef CDI
                    AddStreamToXconnection(si_xconnection,&ip_stream_info,TRUE);
#endif
                }
            }
        }
    }while(FALSE);
    /*lint +e717*/

    return ret_val;
}

#endif
/*******************************************************************************
 *
 *  Function Name : AddSICAStreamInfoToXconnection
 *  Description   : This function will be called for adding the multicast address
 *                  of SI and CA to Xconnection.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK- If SI and CA Information is added successfully.
 *                  ERROR - If there is an error in adding the Group information.
 *
 ******************************************************************************/
STATUS AddSICAStreamInfoToXconnection(XCONNECTION xconnection)
{
    STATUS ret_val = OK;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," AddSICAStreamInfoToXconnection:"," New Config doc acquired"));

    ret_val = AddSIStreamInfoToXconnection(xconnection);
    ret_val |= AddCAStreamInfoToXconnection(xconnection);


    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : AddSIStreamInfoToXconnection
 *  Description   : This function will be called for adding the multicast address
 *                  of SI to Xconnection.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK- If SI Information is added successfully.
 *                  ERROR - If there is an error in adding the Group information.
 *
 ******************************************************************************/

static STATUS AddSIStreamInfoToXconnection(XCONNECTION xconnection)
{
    STATUS ret_val = OK;
#ifndef ENABLE_IP_MPF_SUPPORT
    PRIV_PROV_SI_STREAM_INFO priv_prov_si_stream_info = {0};
    SI_STREAM_INFO si_group_info[SI_IP_ADDRESS_LIST_LENGTH] = {{{0}}};
    SHORT loop_index = 0;
    IP_STREAM_INFORMATION ip_stream_info = {0};

    priv_prov_si_stream_info.si_stream_info = si_group_info;
    priv_prov_si_stream_info.size = SI_IP_ADDRESS_LIST_LENGTH;
    priv_prov_si_stream_info.index = 0;

    /* It is required to get the SI multicast information from provisioning manager */
    if(GetProvisionInformation(PRIV_SI_IP_GROUP_TAG_INFO, &priv_prov_si_stream_info, TRUE) != OK )
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " AddSIStreamInfoToXconnection",
                        "ERROR In getting the SI IP Group information\n"));
        ret_val = ERROR;

    }
    else
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AddSIStreamInfoToXconnection",
                        "priv_prov_si_stream_info.size is %u\n",
                        priv_prov_si_stream_info.size));


        for(loop_index = 0; loop_index < priv_prov_si_stream_info.size; loop_index++ )
        {
            /* Check whether We are intrested with the matching table-ID */
            if(DBM_CheckSITableFromTid(priv_prov_si_stream_info.si_stream_info[loop_index].table_id))
            {
                ip_stream_info.stream_type = IP_STREAM_TYPE_SI_DATA;
                ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;
                memcpy(&ip_stream_info.ip_desc.dest_ip_info,
                &priv_prov_si_stream_info.si_stream_info[loop_index].si_group_info,
                sizeof(IP_ADDRESS_INFO));

                ip_stream_info.ip_desc.dest_ip_info.inet_address_family = IPV4_ADDRESS_TYPE;
#ifdef CDI
                AddStreamToXconnection(xconnection,&ip_stream_info,FALSE);
#endif
            }
        }
    }
#else
    //TODO: Use NCM interfaces to get the provisioning info.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return ret_val;
}




/*******************************************************************************
 *
 *  Function Name : AddSICAStreamInfoToXconnection
 *  Description   : This function will be called for adding the multicast address
 *                  of CA to Xconnection.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK-  CA Information is added successfully.
 *                  ERROR - If there is an error in adding the Group information.
 *
 ******************************************************************************/

static STATUS AddCAStreamInfoToXconnection(XCONNECTION xconnection)
{
    STATUS ret_val = OK;
#ifndef ENABLE_IP_MPF_SUPPORT
    PRIV_PROV_EMM_STREAM_INFO priv_prov_emm_stream_info = {0};
    IP_ADDRESS_INFO emm_group_info[CA_IP_ADDRESS_LIST_LENGTH] = {{0}, {0}, {0},
    {0},{0}};
    CA_ATTRIBUTE ca_attr={0};
    SHORT loop_index = 0;
    IP_STREAM_INFORMATION ip_stream_info = {0};

    do
    {
        /* Update the ca-id from which we will be getting the multicast address and port information. */
        if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) == NULL)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            " AddCAStreamInfoToXconnection",
                            "Error NOT able to get system ID \n"));
            ret_val = ERROR;
            break;

        }

        priv_prov_emm_stream_info.cas_id = ca_attr.ca_system_id;
        priv_prov_emm_stream_info.emm_group_info = emm_group_info;
        priv_prov_emm_stream_info.index = 0;
        priv_prov_emm_stream_info.size = CA_IP_ADDRESS_LIST_LENGTH;

        if(GetProvisionInformation(PRIV_CA_IP_GROUP_TAG_INFO, &priv_prov_emm_stream_info, TRUE) != OK )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            " AddCAStreamInfoToXconnection",
                            "Not able to get CA IP Group information\n"));
            ret_val = ERROR;
            break;

        }

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         " AddCAStreamInfoToXconnection",
                         "priv_prov_emm_stream_info.size is %u\n",
                         priv_prov_emm_stream_info.size));


        /* Added the CA information into the front end device. */
        for(loop_index = 0; loop_index < priv_prov_emm_stream_info.size; loop_index++ )
        {
            memcpy(&ip_stream_info.ip_desc.dest_ip_info, &priv_prov_emm_stream_info.emm_group_info[loop_index],sizeof(IP_ADDRESS_INFO));

            ip_stream_info.stream_type = IP_STREAM_TYPE_CA_DATA;
            ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;
            ip_stream_info.ip_desc.dest_ip_info.inet_address_family = IPV4_ADDRESS_TYPE;
#ifdef CDI
            AddStreamToXconnection(xconnection,&ip_stream_info,FALSE);
#endif
        }

    }while(FALSE);
#else
    //TODO: Use NCM interfaces to get the provisioning info.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return ret_val;
}




/*******************************************************************************
 *
 *  Function Name : NotifyPATTimedOut
 *  Description   : Notifies Servmon about the PAT Time out.
 *
 *  Parameters    : xconnection - Xconn whose PAT Timed out
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS NotifyPATTimedOut(XCONNECTION xconnection)
{

    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    status = XCGetCoreConnection(xconnection, &pcc);

    if(status == OK)
    {
       EnterServiceFailure(pcc, SERV_CTRL_PAT_TIME_OUT);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NotifyMismatchedTS
 *  Description   : Notifies Servmon about the mismatched TS ID in PAT.
 *
 *  Parameters    : xconnection - Xconn whose PAT had been acquired
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS NotifyMismatchedTS(XCONNECTION xconnection)
{
   return (NotifyServiceInfo(xconnection, MISMATCHED_TS_ID_IN_PAT));
}

/*******************************************************************************
 *
 *  Function Name : NotifyDeliveryUnavailable
 *  Description   : Notifies Servmon about delivery not found in NIT.
 *                  CQ687065
 *  Parameters    : xconnection
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS NotifyDeliveryUnavailable(XCONNECTION xconnection)
{
   xconnection = xconnection;  /*To remove lint warning 715*/
   return (NotifyServiceInfo(xconnection, DELIVERY_NOT_FOUND_IN_NIT));
}


/*******************************************************************************
 *
 *  Function Name : NotifyServiceInfo
 *  Description   : Notifies Servmon about the mismatched TS ID in PAT
 *
 *  Parameters    : xconnection
 *                 SERVICE_CONTROL_STATUS - service status to be updated
 *  Changes       : None
 *  Returns       : OK
 *
 ******************************************************************************/

static STATUS NotifyServiceInfo(XCONNECTION xconnection, SERVICE_CONTROL_STATUS new_state)
{
    CORE_CONNECTION *pcc;
    PL_SERVICE_STATUS payload;
    DVB_EVENT_REF dvb_event_ref = {0};
    SERVICE_REF service_ref = {0};
    STATUS status = NOT_OK;

    status = XCGetCoreConnection(xconnection, &pcc);
    if(status == OK)
    {
        GetCurrentServiceRef(pcc, &service_ref);

        /* CQ687065: In case of TS unavailable services, notify to application here itself. */
        if((DELIVERY_NOT_FOUND_IN_NIT == new_state) && (INVALID_SERVICE == service_ref.service_id))
        {
            /* Make a record of the current Service Control Status */
            XCGetLock();
            pcc->service_state.control_status = (SERVICE_CONTROL_STATUS)SS_DELIVERY_NOT_FOUND_IN_NIT;
            XCFreeLock();

            ConvertXLocatorToDVB(&(pcc->src_cfg.type.event), &dvb_event_ref);

            service_ref.original_network_id = dvb_event_ref.original_network_id;
            service_ref.transport_stream_id = dvb_event_ref.transport_stream_id;
            service_ref.service_id          = dvb_event_ref.service_id;

            payload.service_ref = service_ref;
            payload.status      = SS_DELIVERY_NOT_FOUND_IN_NIT;
            payload.xconnection = pcc->xconnection;

            /* We don't post directly the event using the OS function because the
               frontend can be associated to a pending xconnection and the application
               shouldn't receive this event until the xconn is active */
            XCSendEventFromProducer(
                 pcc->xconnection,
                 &payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                 SVM_TASK, APP_TASK, EV_SERVICE_STATUS,
                 SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);
        }
        else
        {
            UpdateServiceControlState(pcc, new_state); /* Shud notify client (XTV/other)?? */
        }
    }
    return status;
}

/* ULive01121467, ULive01267003 */
#ifdef PLAYER_USED
/*******************************************************************************
 *
 *  Function Name : IsVODSession
 *  Description   : Check if a PLAYER session is ongoing & using the decoder for VOD playback
 *
 *  Parameters    Input : SERVICE_REF *service_ref
 *                Output: PLAYER_SESSION_CLASS **player_session_object
 *                        ULONG *player_flags
 *  Changes       : None
 *  Returns       : TRUE  - Success.
 *                  FALSE - Failure.
 *
 ******************************************************************************/
BOOLEAN IsVODSession(SERVICE_REF *service_ref, PLAYER_SESSION_CLASS **player_session_object, ULONG *player_flags)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_PARAMETER_EVENT_REF player_param_event_ref;
    BOOLEAN is_vod_session = FALSE, flag = FALSE;

    do
    {
        /* Check if a PLAYER session is ongoing & using the decoder for VOD playback */
        if(NOT_OK == PLAYER_FindSessionByStreamOperation(PLAYER_STREAM_OPERATION_PLAYBACK,
                                                    &player_object,
                                                    player_session_object))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "PLAYER_FindSessionByStreamOperation FAILED!!!"));
            break;
        }

        if(NOT_OK == PLAYER_GetParameter(player_object,
                                       *player_session_object,
                                       PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF,
                                       (void *)&player_param_event_ref))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "PLAYER_GetParameter for PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF - FAILED!!!"));
            break;
        }

        if(NOT_OK == PLAYER_GetParameter(player_object,
                                       *player_session_object,
                                       PLAYER_PRIV_PARAM_TYPE_FLAGS,
                                       (void *)player_flags))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "PLAYER_GetParameter for PLAYER_PRIV_PARAM_TYPE_FLAGS - FAILED!!!"));
            break;
        }

        if(player_param_event_ref.event_ref.event_ref.dvb_ref.original_network_id != service_ref->original_network_id)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "Network ID doesn't match!!!"));
            break;
        }

        if(player_param_event_ref.event_ref.event_ref.dvb_ref.transport_stream_id != service_ref->transport_stream_id)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "Transport stream ID doesn't match!!!"));
            break;
        }

        if(player_param_event_ref.event_ref.event_ref.dvb_ref.service_id != service_ref->service_id)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                " IsVODSession()", "Service ID doesn't match!!!"));
            break;
        }

        is_vod_session = TRUE;

    }while(flag);

    return is_vod_session;
}

/*******************************************************************************
 *
 *  Function Name : EnableVODPlaybackMode
 *  Description   : Updates default stop mode with FZ_FRAME which will be used
 *                  when not decoding video ES.
 *
 *  Parameters    :
 *  Changes       : Updates default stop mode to FZ_FRAME
 *  Returns       :
 *
 ******************************************************************************/
static void EnableVODPlaybackMode(void)
{
    /* CORE has to set the default video stop mode to FZ_FRAME at the start of VOD/TSTV playback
       and reset it back to the original video stop mode.This is to take care of scenarios like
       pause which are handled by different VOD servers differently. Some VOD servers repeat the
       paused frame,in which case the video decoder wouldn't generate the
       VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT, whereas some other VOD servers don't send any data
       in which case the video decoder would generate the VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT
       event. To be on the safer side, CORE needs to set/reset the default video stop mode to
       FZ_FRAME for VOD playbacks.
       */

    (void)HDISetDefaultStopModeXt(FZ_FRAME);
}
#endif

#ifdef CAL_CONFIG_DOC_SUPPORT
STATUS ActionNewCMDCConfigDocAcq(void)
{
    DELIVERY_DESC ip_delivery = {0};
    PRIV_PROV_SI_STREAM_INFO si_prov_info = {0};
    SI_STREAM_INFO si_stream_data = {{0}};
    STATUS ret_status = NOT_OK;

    si_prov_info.si_stream_info = &si_stream_data;
    si_prov_info.index = 0;
    si_prov_info.size = PROV_SIZE_NULL_CONSUMER;

    ret_status = GetProvisionInformation(PRIV_SI_IP_GROUP_TAG_INFO, (void *)&si_prov_info, TRUE);

    /*Create the NULL consumer if not created with SI Multicast address */
    if (OK == ret_status)
    {
        ip_delivery.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM; /* This is to avoid null_consumer_descriptor.tag = 0 issue*/
        ip_delivery.network.ip.port = si_prov_info.si_stream_info[PROV_SIZE_NULL_CONSUMER-1].si_group_info.port_no;
        ip_delivery.network.ip.stream_type = IP_STREAM_TYPE_SI_DATA;
        ip_delivery.network.ip.address_type = ADDRESS_TYPE_IP_ADDRESS;
        ip_delivery.network.ip.address.ip_address.type = IPV4_ADDRESS_TYPE;
        ip_delivery.network.ip.address.ip_address.address.IPv4_Address = inet_aton((char*)(si_prov_info.si_stream_info[PROV_SIZE_NULL_CONSUMER-1].si_group_info.address_type.ip_v4_address.ip_address));

        ret_status = XCCheckFrontEndAndCreateNullConsumerIPProd(&ip_delivery);
    }
    return ret_status;
}

#endif

#ifdef ENABLE_SARFT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ActionAITStartApplnDownload
 *  Description   : Extracts the DSI pid from PMT and set to Demux filter to start acquiring DSMCC sections
 *  Parameters    : void *payload
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionAITStartApplnDownload(void *payload)
{
    STATUS status = OK;
    XCONNECTION xconnection;
    USHORT dsi_pid = NOT_PRESENT;
    UBYTE component_tag;
    CORE_CONNECTION *pcc;
    XC_DECODER_CONSUMER *pdc;
    MODULE *dsmcc_module;
    SERVICE_REF serv_ref;
    SVM_PL_CA_DECODING_CONTROL ca_payload = {0};

    xconnection = ((SVM_PL_AIT_START_APPLICATION *)payload)->xconnection;
    component_tag = ((SVM_PL_AIT_START_APPLICATION *)payload)->component_tag;

    do
    {
        if (OK != XCGetServiceRef(xconnection, &serv_ref))
        {
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Service reference not obtained. Xconn[%u]",xconnection));
            break;
        }

        /* Search for DSI pid in PMT for the matched component tag */
        status = ExtractDSIPidFromPMT(serv_ref.service_id, component_tag, &dsi_pid, xconnection);
        if (OK != status)
        {
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Association tag to PID mapping failed. Xconn[%u] ServID[%u] comptag[%d]",
                    xconnection,
                    serv_ref.service_id,
                    component_tag));
            break;
        }

        if (OK != XCGetCoreConnection(xconnection, &pcc))
        {
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Failed to obtain COre Connection. Xconn[%u]", xconnection));
            break;
        }

        SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Component_tag[%d] DSI_Pid[%u]",
                component_tag,
                dsi_pid));

        pdc = XCGetDecoderConsumer(pcc);

        if (pdc == NULL)
        {
            SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Failed to obtain Decoder Consumer. Xconn[%u]", xconnection));
            break;
        }

        dsmcc_module = pdc->modules[CT_DSMCC];

        {
            /* !!!!!!!!!!!!!!!!Need to check this condiion is necessary or not? */
            if (!dsmcc_module->api_component_enabled)
            {
                status = NOT_OK;
                break;
            }

            dsmcc_module->component_tag = component_tag;

            if ((dsi_pid != NOT_PRESENT) && (dsmcc_module->current_es_pid != dsi_pid))
            {
                /* update current running pid if pids are different */
                (void)XCGetLock();
                dsmcc_module->current_es_pid = dsi_pid;
                (void)XCFreeLock();

                /* stops module decoding and clearing the timer related to that module */
                StopModule(dsmcc_module);

                /* update only the demux pid, as dsi pid is updated above */
                dsmcc_module->method->update->Pids(dsmcc_module, serv_ref.service_id);

                /* Start the module */
                ca_payload.xconnection = (TAG)xconnection;
                ca_payload.elementary_pid = dsmcc_module->current_es_pid;
                (void)ActionCaStartDecoding (&ca_payload);
            }
            else if (dsi_pid == NOT_PRESENT)
            {
                SARFT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionAITStartApplnDownload","Invalid DSI PID"));
                DisableModule(dsmcc_module);
                break;
            }
        }

        /* notify Verifier of ES through CASM */
        UpdateCaSystem(xconnection);
    } while (FALSE);

    return status;
}
#endif /* ENABLE_SARFT_SUPPORT */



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
*  Project Name        :  CORE 2.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmmain.c
*  Author              :  John Wood
*  Originated          :  02/12/96 21:48:51
*
*  Description         : Service Monitor Master Control
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.78  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:52  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"
#if defined(IP_VOD_PLAYER_USED) && defined (CDI)
#include "shimip.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiplay.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apiprov.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "cmi_cmm.h"
#include "play.h"
#include "coredbg.h"

#ifdef ENABLE_HDCP2_2
#include "ed_edid.h"
#include "hdtv.h"
#endif

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#ifdef NVRAM_MANAGER_SUPPORTED
#include "apinvram.h"
#else
#include "svmnvram.h"
#endif

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "hdwrctrl.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "dvb.h"
#include "core_cfg.h"
#include "amsmgr.h"
#include "stepscan.h"
#include "appevent.h"
#include "dbconfig.h"
#include "svmnvram.h"
#include "svmmhc.h"
#include "svmmhsi.h"
#ifdef ENABLE_MHC_SDLM_CLIENT
#include "svmsdlm.h"
#endif /* ENABLE_MHC_SDLM_CLIENT */
#include "svmhybrid.h"
#ifdef IP_VOD_PLAYER_USED
#include "svmip.h"
#endif
#include "provmgr.h"
#include "dbm_svm.h"
#ifdef ENABLE_CONTENT_STREAMING
#include "svm_remote_device.h"
#include "svm_play_to_http.h"
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "db_init.h"
#endif
#include "null_cons_desc.h"
#include "fro_prod.h"
#include "plbsvm.h"
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#include "svmipcdld.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
#include "svm_xcon_resmon.h"
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */


/* SERVICE REQUEST INSPECTION RESULTS */
typedef enum
{
    CURRENT_SERVICE,
    CURRENT_TS,
    NEW_TS,
    NEW_TS_UNAVAILABLE,
    NEW_TS_UNAVAILABLE_FOR_REGION,
    CURRENT_TS_NEW_IP_DELIVERY
} SERVICE_LOCATION_STATUS;


/* To store the descriptor to be used to open the null consumer */
extern USHORT null_ts_id;
extern USHORT null_network_id;

extern UBYTE num_of_ts_id_registered;

#ifdef ENABLE_HOME_TS_UPDATE
extern BOOLEAN g_null_descriptor_updated;
#endif/*ENABLE_HOME_TS_UPDATE*/
BOOLEAN g_ip_null_xconnection_created = FALSE;
static BOOLEAN g_frontend_type_changed = FALSE;
/* Each bit represents one frontend */
static USHORT f_frontends_registered = 0x0000;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
extern USHORT f_current_Installation_Mode;
#endif
static SERVICE_LOCATION_STATUS LocateService(CORE_CONNECTION *pcorecon,
    SERVICE_REF *service_ref, DELIVERY_DESC *delivery);
static STATUS RequestDigitalLockStatus(DEVICE_NO device_no, DELIVERY_DESC *delivery);
static UBYTE DTTVConvertHDIToApiBandwidth(DTTV_BANDWIDTH bandwidth);
static UBYTE DTTVConvertHDIToApiQam(DTTV_QAM_MODE qam_mode);
static UBYTE DTTVConvertHDIToApiCodeRate(DTTV_CODE_RATE code_rate);
static UBYTE DTTVConvertHDIToApiHierarchy(DTTV_HIERARCHY hierarchy);
#ifdef ENABLE_MHC_SUPPORT
static void NotifyClientsOnServiceChange(CORE_CONNECTION *pcc);
#endif
static void NotifyConnectionLockStatus(CORE_CONNECTION *pcc);

static BOOLEAN IsServiceStatusUpdateRequired(CORE_CONNECTION *pcc);
#ifdef ENABLE_SDT_FAST_LOAD
extern void SDTFL_SetAcquisitionState(SDTFL_ACQUISITION_STATE state);
#endif /* ENABLE_SDT_FAST_LOAD */

#ifdef SDT_OPEN_FILTER_MONITORING
extern void SDTOFM_SetAcquisitionState(SDTOFM_ACQUISITION_STATE state);
#endif /* SDT_OPEN_FILTER_MONITORING */

/* CQ 877839 */
#ifdef VOLUME_COMPENSATION_SDT
extern void SetVolumeCompensation(const SERVICE_REF service_reference);
#endif


extern STATUS SvmGetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);
extern STATUS NotifyDeliveryUnavailable(XCONNECTION xconnection);/*CQ687065*/

/* ULive01267003 */
#ifdef PLAYER_USED
extern BOOLEAN IsVODSession(SERVICE_REF *service_ref, PLAYER_SESSION_CLASS **player_session_object, ULONG *player_flags) ;
#endif

#ifdef CORE_DVBT2_SUPPORT
static STATUS GetAlternateDeliveryDescriptor(XC_PRODUCER *pprod, SERVICE_REF *transport_ref, DELIVERY_DESC *delivery);
#endif /* CORE_DVBT2_SUPPORT */

extern STATUS InvokeIPHandlersOnManualTune(DELIVERY_DESC * delivery_data);

extern void ResetNullTunedBeforeFlag(void);
extern void ResetIpNullTunedBeforeFlag(void);
extern void ResetNfwNullTunedBeforeFlag(void);
extern STATUS SvmStoreIPManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);
extern void NewTransportStreamforAllXconn(void);


/*******************************************************************************
 *
 *  Function Name : InitialiseServiceMain
 *  Description   : Initialises the parts in the CORE_CONNECTION structure
 *                    managed by svmmain.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void InitialiseServiceMain(CORE_CONNECTION *pcc)
{
    SET_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
    pcc->service_state.status                = SS_STARTUP;
}

#ifdef ENABLE_MHC_SUPPORT
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For notifying service change to client */
static void NotifyServiceChangeToClient(CORE_CONNECTION *pcc, UBYTE service_change_status)
{
    UBYTE client_index;

    if (pcc->notify_client)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "NotifyServiceChangeToClient",
                          "XCON %u: conn_type %d notifying service_change_status %u",
                          pcc->xconnection, pcc->conn_type, service_change_status));

        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_service_change))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_service_change)
                                                            (pcc->xconnection,
                                                             service_change_status,
                                                             pcc->conn_type);
            }
        }
    }
}
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/* CQ 783983 */
/* Changes to support xconenction update in Zapper Evolution */
/*******************************************************************************
 *  Function Name : NotifyClientsOnServiceChange
 ******************************************************************************/
/*!
 * \brief           Notify Client(MHC) on service change for Zapper. Then Notify
 *                  MHSI to suspend the session. And then notify MHC that new
 *                  xconnection is created changed. Then notify MHSI to resume.
 *
 *                  There should be some one to resume MHC when it suspends.
 *                  Its clients responsibility to resume when MHC suspends.
 *                  So, MHSI resumes MHC when it suspends, for that MHSI also
 *                  has to suspend when MHC suspends and then resume itself.
 *
 *  \param[in]      IN: pcc
 *
 *  \pre            PSC Calls Core to Change the service for zapper
 *
 *  \post           Core should inform MHC to suspend & MHSI to suspend and
 *                  resume.
 *
 ******************************************************************************/
static void NotifyClientsOnServiceChange(CORE_CONNECTION *pcc)
{
#ifdef ENABLE_MHSI_SUPPORT
    SVM_MHSI_ACTION_PL     action_pl;
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
    SVM_SDLM_ACTION_PL     sdlm_action_pl;
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to notify regarding service change */
    /* NOT_OK says that the xconnection is destroyed */
    NotifyServiceChangeToClient(pcc, NOT_OK);
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_MHSI_SUPPORT
    action_pl.action = SVM_MHSI_ACTION_SUSPEND_MHSI;
    SVM_MHSI_TakeAction(&action_pl);
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
    sdlm_action_pl.action = SVM_SDLM_ACTION_SUSPEND_SDLM;
    SVM_SDLM_TakeAction(&sdlm_action_pl);
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to notify regarding service change */
    /* OK says that the xconnection is created */
    NotifyServiceChangeToClient(pcc, OK);
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_MHSI_SUPPORT
    action_pl.action = SVM_MHSI_ACTION_RESUME_MHSI;
    SVM_MHSI_TakeAction(&action_pl);
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
    sdlm_action_pl.action = SVM_SDLM_ACTION_RESUME_SDLM;
    SVM_SDLM_TakeAction(&sdlm_action_pl);
#endif

}
#endif

/*******************************************************************************
 *
 *  Function Name : ActionTuneToService
 *  Description   : Changes to a new service.
 *
 *  Parameters    : void * payload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionTuneToService(void *payload)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    status = XCGetCoreConnection(((SVM_PL_TUNE_TO_SERVICE *)payload)->xconnection, &pcc);
    if((status == OK) && (pcc != NULL))
    {
        status = XCStopXconnection(pcc, XC_CONFIGURED);
        if(status == OK)
        {
            status = ActionSelectAVService(payload);
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionTuneToService","status=%d ", status ));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSelectAVService
 *  Description   : Changes to a new service.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ActionSelectAVService(void *payload)
{
    SERVICE_REF service_ref;
    SERVICE_LOCATION_STATUS location;
    DELIVERY_DESC delivery;
    STATUS api_status = OK;
    CORE_CONNECTION *pcc;
    XC_FRONTEND_PRODUCER * pfp = NULL;
    DVB_EVENT_REF dvb_event_ref = {0};
    UBYTE pmt_timeout = 50;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    UBYTE prod_delivary_tag;
#endif
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    service_ref = ((SVM_PL_SELECT_AV_SERVICE *)payload)->service_ref;

    if ( ( XCGetCoreConnection(((SVM_PL_SELECT_AV_SERVICE *)payload)->xconnection, &pcc) == OK ) &&
         ( pcc->state > XC_PENDING ) ) /* ulive00880783 */
    {
        if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
        {
            SetClearingPidRequiredFlagForDemux(pcc->pdemux->demux_device.dev_no);

            /* CQ780842: For zapper boxes, store the service reference in pcc for further use. */
            dvb_event_ref.service_id          = service_ref.service_id;
            dvb_event_ref.transport_stream_id = service_ref.transport_stream_id;
            dvb_event_ref.original_network_id = service_ref.original_network_id;
            XCGetLock();
            ConvertDVBtoXLocator(&dvb_event_ref, &(pcc->src_cfg.type.event));
            XCFreeLock();

#ifdef ENABLE_DAI_SDK_SESSION
            /* For Zapper boxes same xconenction is used for consecutive tune requests
            So in this function we send live tune events for Zapper STB tune request to dai-sdk */
            (void)XCONN_GetDAISessionCallback(&callback);
            if((callback != NULL) && (pcc->state > XC_ESTABLISHED))
            {
                data.xconn = pcc->xconnection;
                data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                /* Send Notifications for previous tune call */
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);
            }
#endif

            /* BEGIN_IRIS_LIVE */
            /* PURPOSE: To notify XCONN events for zapper CORE_SelectAVService */
#ifdef IRIS_LIVE
            /* For Zapper boxes same xconnection is used for consecutive tune
             * requests. So in this function we send live tune events for
             * Zapper STB tune request to dai-sdk. Send stop notification for
             * previous tune call */
            XCON_IRIS_HandleStop(pcc);
#endif
            /* END_IRIS_LIVE */

            /* CQ 783983 */
            /* This is required to support multiple PMT and multiple ROOT for MHC.
             * For Zapper STB, When Channel zap happens, need to notify MHC
             * to avoid overflow of service info structure for same MC.
             */
#ifdef ENABLE_MHC_SUPPORT
            MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSelectAVService",
                            "Notifying MHC on Service change for zapper"));
            NotifyClientsOnServiceChange(pcc);
#endif

            /*ULive01707992: Post and pend the semaphore on every channel change on the same xconn in zapper case
            In PVR case its already handled in XCInitXConnResources and XCDestroyXConnection*/
            PostPMTSemaphore();
            PendPMTSemaphore(pmt_timeout);
        }
        else
        {
            ResetClearingPidRequiredFlagForDemux(pcc->pdemux->demux_device.dev_no);
        }

        location = LocateService(pcc, &service_ref, &delivery);

        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSelectAVService","XCONN_DBG - at[%u] ActionSelectAVService location %d", OSTimeGet(), location ));
        switch(location)
        {
            case CURRENT_TS:
                /*ULive01104254*/
                NotifyConnectionLockStatus(pcc);

#ifdef ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
#ifndef ENABLE_XTV_SUPPORT
            /* CQ 772072 - Diseq command to be sent on every channel change */

            if(pcc->pprod->selected_fe == PDT_SATFRONTEND)
            {
                /* Resend diseqc command */
                (void)ResendDiseqcCommand((XC_FRONTEND_PRODUCER *)pcc->pprod, &delivery);
            }
#endif /* !ENABLE_XTV_SUPPORT */
#endif /* ENABLE_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */

            /*lint -fallthrough*/
            case CURRENT_SERVICE:
                /* Even if the service is the same, we are going to disable and
                enable again to request the PMT to the DBM. This is necessary because
                this function is called every time the frontend changes from
                unlocked to locked and in this case the arrival of the PMT is the only
                event which moves the xconnection state-machine
                from CONFIGURED TO ESTABLISHED */

                /* Initialise the new service */
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSelectAVService","CCA  - %d.%d.%d SAME TS",
                                        service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

                DisableService(pcc);


                /* CQ1291363 - [LIVE]- Subtitle language changes when ethernet connection is removed & reconnected */
                /* To reset the overidden language and all component specific information for each service during channel zap condiontion in Zapper platform.
                In zapper platform, box will not reach the service control status not running state, So the fix
                provided in XCEstablishXConnection will not work for zapper case, so resetting of overridden language and component information is needed here. */

                /* CQ1477257. Only reset all module's pid.Get() for PVR boxes */
                if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
                {
                    ResetAllComponents(pcc);
                }

                NewServiceId(pcc, service_ref.service_id);
                XCGetLock();
                CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                XCFreeLock();
                EnableService(pcc);
                /*CQ894170*/
                (void)CheckTSIDMismatch(pcc->xconnection, &service_ref);
                break;
            case CURRENT_TS_NEW_IP_DELIVERY:
                /* for IP boxes diff services may be with same TS id but will have diff multicast IP,
                     hence needs to be retuned even within same TS*/
             case NEW_TS:
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSelectAVService","CCA  - %d.%d.%d NEW TS",
                            service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
#if defined(ENABLE_PMT_CACHING_SUPPORT) && ( defined(DVRLITE_OFF) || defined(IRIS_PMT_CACHE_AVOID_MULTI_TUNE_NOTIFICATION))
                pcc->config_service_requested = XTRUE;
#endif
/* END_IRIS_LIVE_PMT_CACHE */

                DisableService(pcc);

                /* CQ1291363 - [LIVE]- Subtitle language changes when ethernet connection is removed & reconnected */
                /* To reset the overidden language and all component specific information for each service during channel zap condiontion in Zapper platform.
                In zapper platform, box will not reach the service control status not running state, So the fix
                provided in XCEstablishXConnection will not work for zapper case, so resetting of overridden language and component information is needed here. */

                /* CQ1477257. Only reset all module's pid.Get() for PVR boxes */
                if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
                {
                    ResetAllComponents(pcc);
                }

                if ((api_status = NewTransportStream(pcc, &delivery, service_ref.transport_stream_id,
                                                     service_ref.original_network_id, TRUE )) == OK)
                {
                    NewServiceId(pcc, service_ref.service_id);
                    XCGetLock();
                    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                    XCFreeLock();
                    EnableService(pcc);
                }
                break;
            case NEW_TS_UNAVAILABLE:
                /* CQ687065: Delivery descriptor for the TS is unavailable in the NIT. Notify it to
                             application to display 'please migrate to new satellite' OSD. */
                /* CQ780842: Tune to null desciptor in the background if TS descriptor unavailable
                     in NIT. Invalidate service id, to avoid tuning wrongly to a service of null ts
                     and n/w id, which has the same service id as that of TS unavailable service.*/
                api_status = TS_NOT_FOUND_IN_NETWORK;
                DisableService(pcc);

                /* CQ1291363 - [LIVE]- Subtitle language changes when ethernet connection is removed & reconnected */
                /* To reset the overidden language and all component specific information for each service during channel zap condiontion in Zapper platform.
                In zapper platform, box will not reach the service control status not running state, So the fix
                provided in XCEstablishXConnection will not work for zapper case, so resetting of overridden language and component information is needed here. */

                /* CQ1477257. Only reset all module's pid.Get() for PVR boxes */
                if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
                {
                    ResetAllComponents(pcc);
                }

                NewServiceId(pcc, INVALID_SERVICE);

                pfp = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

                (void)XCGetLock();
                CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                pfp->current_service.transport_stream_id = null_ts_id;
                pfp->current_service.original_network_id = null_network_id;
                (void)XCFreeLock();
                GetNULLConsumerDescriptor(&delivery);
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSelectAVService","NEW_TS_UNAVAILABLE for FrontEnd:%d",
                                            pcc->pprod->selected_fe));
                prod_delivary_tag = GetDeliveryDescTagFromProdType((ULONG)pcc->pprod->selected_fe);
                if(delivery.tag != prod_delivary_tag)
                {
                    delivery.tag = prod_delivary_tag;
                    GetNULLConsumerDescbyTag(&delivery);
                }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/



                /* Try to tune the front-end with the delivery descriptor */
                api_status = NewTransportStream(pcc,
                                        &delivery,
                                        pfp->current_service.transport_stream_id,
                                        pfp->current_service.original_network_id,
                                        TRUE);

                NotifyDeliveryUnavailable(((SVM_PL_SELECT_AV_SERVICE *)payload)->xconnection);
                break;

            case NEW_TS_UNAVAILABLE_FOR_REGION:
                api_status = NO_DELIVERY_DESC_FOR_REGION;
                break;

            default:
                api_status = NOT_OK;
                break;
        }
#ifdef ENABLE_DAI_SDK_SESSION
        if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
        {
            if(callback != NULL)
            {
                data.xconn = pcc->xconnection;
                data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                /* Send Notifications for previous tune call */
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE, data);
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROY, data);
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED, data);

                /* Send Notifications for Current tune call */
                data.is_sat_frontend = (pcc->pprod->selected_fe == PDT_SATFRONTEND);
                data.service_ref = service_ref;
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE, data);
                callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED, data);
            }
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify XCONN events for zapper CORE_SelectAVService */
#ifdef IRIS_LIVE
        if(((SVM_PL_SELECT_AV_SERVICE *)payload)->service_change_on_same_xconn == TRUE)
        {
            /* Send Notifications for previous tune call */
            XCON_IRIS_HandleFree(pcc);
            XCON_IRIS_HandleDestroyed(pcc);

            /* Send Notifications for Current tune call */
            XCON_IRIS_HandleCreate(pcc);
            XCON_IRIS_HandleConfigure(pcc);
            XCON_IRIS_HandleConfigured(pcc);
        }
#endif
        /* END_IRIS_LIVE */

    }
    else
    {   /* ulive00880783 */
        api_status = NOT_OK;
    }

    return(api_status);
}


/***************************************************************************
 Name:          ActionFavouriteService
 Function:      Changes to a favourite service.
 Parameters:    Message payload containing the favourite id.
 Changes:       system parameters.
 Returns:       Indication of whether change to favourite service has been
                initiated.
 ***************************************************************************/

STATUS ActionFavouriteService (void *payload)
{
    UBYTE fav_service;
    STATUS api_status = OK;
    SERVICE_REF service_ref;
    DELIVERY_DESC delivery;
    SERVICE_LOCATION_STATUS location;
    CORE_CONNECTION *pcc;

    /* check valid favourite service */
    fav_service = ((SVM_PL_FAV_SERVICE *)payload)->fav_service ;

    /* check if fav_service number is in a valid range and */
    /* it is possible to retrieve a service reference for this favourite channel */
    if (fav_service >= FavChGetNumberChannels())
    {
        api_status = NUMBER_OUT_OF_RANGE;
    }

    if ((api_status == OK) && (GetNvFavServiceRef(fav_service, &service_ref) != OK))
    {
        api_status = NO_SERVICE_DATA;
    }

    if (api_status == OK)
    {
        if (XCGetCoreConnection(((SVM_PL_FAV_SERVICE *)payload)->xconnection, &pcc) == OK)
        {
            location = LocateService(pcc, &service_ref, &delivery);

            switch(location)
            {
                case CURRENT_SERVICE:
                    break;

                case CURRENT_TS:
                    DisableService(pcc);
                    NewServiceId(pcc, service_ref.service_id);
                    XCGetLock();
                    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                    XCFreeLock();
                    EnableService(pcc);
                    break;
                case CURRENT_TS_NEW_IP_DELIVERY:
                    /* for IP boxes diff services may be with same TS id but will have diff delivery descriptors ,hence needs to be retuned */
                case NEW_TS:
                    DisableService(pcc);
                    if ((api_status = NewTransportStream(pcc, &delivery, service_ref.transport_stream_id,
                                                         service_ref.original_network_id, TRUE )) == OK)
                    {
                        NewServiceId(pcc, service_ref.service_id);
                        XCGetLock();
                        CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                        XCFreeLock();
                           EnableService(pcc);
                    }
                    break;

                case NEW_TS_UNAVAILABLE:
                    if ((api_status = GetNvFavDeliveryDesc(fav_service, &delivery)) == OK)
                    {
                        /* disable current service */
                        DisableService(pcc);
                        if ((api_status = NewTransportStream(pcc, &delivery,
                                                             service_ref.transport_stream_id,
                                                             service_ref.original_network_id,
                                                             FALSE)) == OK)
                        {
                            NewServiceId(pcc, service_ref.service_id);
                            XCGetLock();
                            CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                            XCFreeLock();
                         }
                    }
                    break;
                default:
                    api_status = NOT_OK;
                    break;

            } /* switch */

        } /* If XCGetCoreConn... */

    } /* if api_status == OK... */

    return(api_status);
}

/*******************************************************************************
 *
 *  Function Name : ActionRegisterFrontEndTypes
 *  Description   : Register front types
 *
 *  Parameters    : payload : number of front ends and front ends
 *
 *  Returns       : STATUS: OK - Success
 *                          ILLEGAL_PARAMETER - On parameter check failure
 *
 ******************************************************************************/
STATUS ActionRegisterFrontEndTypes(void *payload)
{
    SVM_PL_REGISTER_FRONT_END_TYPES  *pld = (SVM_PL_REGISTER_FRONT_END_TYPES *)payload;
    UBYTE indx = 0;
    STATUS ret_status = ILLEGAL_PARAMETER;

    if((NULL != pld) &&
       (NULL != pld->frontend_type) &&
       (0 < pld->num_of_frontend_types) &&
       (MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED >= pld->num_of_frontend_types))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY,
                          INS_FILE_LINE,
                          "ActionRegisterFrontEndTypes",
                          "num_of_frontend_types = %d",
                          pld->num_of_frontend_types));

        f_frontends_registered = 0x0000;
        g_frontend_type_changed = TRUE;
        for(indx = 0; indx < pld->num_of_frontend_types; indx++)
        {
            switch(pld->frontend_type[indx])
            {
                case SATELLITE_FRONTEND:
                {
                    f_frontends_registered |= SATELLITE_FRONTEND_BIT_MASK;
                }
                break;

                case CABLE_FRONTEND:
                {
                    f_frontends_registered |= CABLE_FRONTEND_BIT_MASK;
                }
                break;

                case IP_FRONTEND:
                {
                    f_frontends_registered |= IP_FRONTEND_BIT_MASK;
                }
                break;

                case TERRESTRIAL_FRONTEND:
                {
                    f_frontends_registered |= TERRESTRIAL_FRONTEND_BIT_MASK;
                }
                break;

                case NWF_FRONTEND:
                {
                    f_frontends_registered |= NWF_FRONTEND_BIT_MASK;
                }
                break;

                case OTT_FRONTEND:
                {
                    f_frontends_registered |= OTT_FRONTEND_BIT_MASK;
                }
                break;

                default:
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY,
                                      INS_FILE_LINE,
                                      "ActionRegisterFrontEndTypes",
                                      "Invalid frontend type %d",
                                      pld->frontend_type[indx]));
                }
                break;
            }
        }
        ret_status = OK;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        ret_status = ResetNullConsFrontEndInfo();
        if(ret_status == OK)
        {
            ret_status = ResetHybridServiceFrontEndInfo();
        }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
    }
return ret_status;
}

/*******************************************************************************
 *  Function Name : ActionSVMSetPlayPosition
 *  Description   : Sets the play position of the given xconnection.
 *
 *  Parameters    : payload
 *
 *  Returns       : STATUS: OK - Success
 *                          NOT_OK - Failure
 *
 ******************************************************************************/
STATUS ActionSVMSetPlayPosition(void *payload)
{
    STATUS status = NOT_OK;

    status = PlbSetPlayPosition(payload);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMSetPlayPosition", "Returns %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : ActionSVMSetPlaySpeed
 *  Description   : Sets the play speed of the given xconnection.
 *
 *  Parameters    : payload
 *
 *  Returns       : STATUS: OK - Success
 *                          NOT_OK - Failure
 *
 ******************************************************************************/
STATUS ActionSVMSetPlaySpeed(void *payload)
{
    STATUS status = NOT_OK;

    status = PlbSetPlaySpeed(payload);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMSetPlaySpeed", "Returns %d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetInstallationMode
 *  Description   : This function will be used to get the current installation mode
 *
 *  Parameters    : [OUT] USHORT installation_Mode - current installated mode,
                      INSTALLATION_MODE enum has the different type of modes
 *                    & it is defined in apisvm.h
 *
 *  Comments      : This function should is used to get the current Installation mode
 *
 ******************************************************************************/
USHORT GetInstallationMode(void)
{
    USHORT installation_mode = INVALID_MODE;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    installation_mode =  f_current_Installation_Mode;
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInstallationMode", "Returns installation mode %d",installation_mode));
    return installation_mode;
}

/*******************************************************************************
 *
 *  Function Name : GetFrontendTypes
 *  Description   : This function will be used to get the number of frontend types
 *                  used in the selected mode of STB operation.
 *
 *  Parameters    : [OUT] FRONTEND_TYPE *frontend_type - array of frontendtypes
 *                  [OUT] UBYTE *num_of_frontend_types - number of frontendtypes
 *
 *  Returns       : STATUS: OK - Success
 *                          ILLEGAL_PARAMETER - On parameter check failure
 *
 *  Comments      : APISetFrontEndTypes should be called first, before calling this function
 *
 ******************************************************************************/
STATUS GetFrontendTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    UBYTE num_of_fe = 0;

    if(NULL != frontend_type)
    {
        do
        {
            if(f_frontends_registered & SATELLITE_FRONTEND_BIT_MASK)
            {
                num_of_fe++;
                (*frontend_type) = SATELLITE_FRONTEND;
                frontend_type++;
            }

            if(MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED <= num_of_fe)
            {
                break;
            }

            if(f_frontends_registered & CABLE_FRONTEND_BIT_MASK)
            {
                num_of_fe++;
                (*frontend_type) = CABLE_FRONTEND;
                frontend_type++;
            }

            if(MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED <= num_of_fe)
            {
                break;
            }

            if(f_frontends_registered & IP_FRONTEND_BIT_MASK)
            {
                num_of_fe++;
                (*frontend_type) = IP_FRONTEND;
                frontend_type++;
            }

            if(MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED <= num_of_fe)
            {
                break;
            }

            if(f_frontends_registered & TERRESTRIAL_FRONTEND_BIT_MASK)
            {
                num_of_fe++;
                (*frontend_type) = TERRESTRIAL_FRONTEND;
                frontend_type++;
            }

            if(MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED <= num_of_fe)
            {
              break;
            }

            if(f_frontends_registered & NWF_FRONTEND_BIT_MASK)
            {
                num_of_fe++;
                (*frontend_type) = NWF_FRONTEND;
                frontend_type++;
            }

           if(MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED <= num_of_fe)
           {
               break;
           }

           if(f_frontends_registered & OTT_FRONTEND_BIT_MASK)
           {
               num_of_fe++;
               (*frontend_type) = OTT_FRONTEND;
               frontend_type++;
           }
        }while(FALSE);

        *num_of_frontend_types = num_of_fe;

        ret_status = OK;
    }

    return ret_status;
}


/***************************************************************************
 Name:          ActionManualTune
 Function:      Provides a manual tune to a user specified delivery syatem.
 Parameters:    Message  payload containing a delivery descriptor.
 Changes:       system states to initial.
 Returns:       OK.
 ***************************************************************************/

STATUS ActionManualTune (void *payload)
{
    STATUS status = NOT_OK;
    DELIVERY_DESC *requested_delivery = &((SVM_PL_MANUAL_TUNE *)payload)->delivery;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER * pprod=NULL;
    XCONNECTION ref_xconnection = XCONNECTION_INVALID;
    XCONNECTION xconnection = ((SVM_PL_MANUAL_TUNE *)payload)->xconnection;
    FRONTEND_TYPE   prod_frontend_type = INVALID_FRONTEND;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune","XCONN_DBG - at[%u] ActionManualTune", OSTimeGet() ));

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
    SVM_IpcSwDld_ConnectionUpdate(xconnection, NULL_UPDATED, UPDATE_REASON_MANUALTUNE);
#endif

    /* In projects supporting multiple FE mode selections(SAT->IP or HYBRID to IP etc)
       on selecting any FE, APISetFrontEndType is called and whenever front end is updated
       destroy the NULL consumer xconnection and reset the global variables.*/
    if (g_frontend_type_changed)
    {
        g_frontend_type_changed = FALSE;
        status = XCDestroyNullConsumer();
        if (OK == status)
        {
            ResetNULLConsumerDescriptorTag();
            null_ts_id = 0;
            null_network_id = 0;
            ResetNullTunedBeforeFlag();

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            ResetIpNullTunedBeforeFlag();
#ifdef ENABLE_NWFILE_PLAYBACK
            ResetNfwNullTunedBeforeFlag();
#endif
#endif
            xconnection = XCONNECTION_INVALID;
        }
    }

    if (requested_delivery->tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
    {
        ResetIpNullXconnCreateFlag();
        ResetIpNullTunedBeforeFlag();

#ifdef ENABLE_NWFILE_PLAYBACK
        ResetNfwNullTunedBeforeFlag();
#endif

        status = InvokeIPHandlersOnManualTune(requested_delivery);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune","InvokeIPHandlersOnManualTune status =%d", status ));
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        if(OK != UpdateRegisteredNULLConsDesc(requested_delivery, TRUE))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune",
                "UpdateRegisteredNULLConsDesc failed"));
        }
#endif
    }
    else
    {
        status = NOT_OK;

        if(requested_delivery->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)
        {
            requested_delivery->network.satellite.FEC_inner = ConvertDVBFecInnerToCoreFecInner(requested_delivery->network.satellite.FEC_inner);
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune","Satellite %u-%u-%u-%u-%u-%u-%u",
                requested_delivery->network.satellite.frequency,
                requested_delivery->network.satellite.symbol_rate,
                requested_delivery->network.satellite.orbital_position,
                requested_delivery->network.satellite.modulation,
                requested_delivery->network.satellite.FEC_inner,
                requested_delivery->network.satellite.west_east_flag,
                requested_delivery->network.satellite.polarisation));
        }
        else if(requested_delivery->tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
        {
            requested_delivery->network.cable.FEC_inner = ConvertDVBFecInnerToCoreFecInner(requested_delivery->network.cable.FEC_inner);
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune","Cable %u-%u-%u-%u-%u",
                requested_delivery->network.cable.frequency,
                requested_delivery->network.cable.symbol_rate,
                requested_delivery->network.cable.modulation,
                requested_delivery->network.cable.FEC_inner,
                requested_delivery->network.cable.FEC_outer));
        }
        else if(requested_delivery->tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune","Terrestrial %u-%u-%u-%u-%u-%u-%u-%u-%u",
                requested_delivery->network.terrestrial.frequency,
                requested_delivery->network.terrestrial.bandwidth,
                requested_delivery->network.terrestrial.hierarchy_info,
                requested_delivery->network.terrestrial.code_rate_lo,
                requested_delivery->network.terrestrial.code_rate_hi,
                requested_delivery->network.terrestrial.constellation,
                requested_delivery->network.terrestrial.guard_interval,
                requested_delivery->network.terrestrial.transmission_mode,
                requested_delivery->network.terrestrial.other_frequency_flag));
        }

        if ((xconnection == (XCONNECTION)NULL_CONSUMER_XCONNECTION) || (xconnection == (XCONNECTION)XCONNECTION_INVALID))
        {
            /* Save this delivery descriptor to be used every time a
            null consumer has to be created */
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            if(OK != UpdateRegisteredNULLConsDesc(requested_delivery, TRUE))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionManualTune",
                    "UpdateRegisteredNULLConsDesc failed"));
            }
#else
            UpdateNULLConsumerDescriptor(requested_delivery);
#endif
            /* Reset the TS and networ ID for null connection */
            null_ts_id = 0;
            null_network_id = 0;
#ifdef COMMON_XCONNECTION_ENHANCEMENT
            ResetNullTunedBeforeFlag(); /* Reset this flag for null connection. Flag is to deschedule and schedule tables.*/
#endif
        }

        if ((xconnection != XCONNECTION_INVALID) && (XCGetCoreConnection(xconnection, &pcc) == OK))
        {
            (void)ConvertCoreFrontEndTypeToApiType(
                &prod_frontend_type,
                pcc->pprod->selected_fe);

            /* If null consumer is in another delivery, null consumer has to be created in requested delivery */
            if(prod_frontend_type == ConvertCoreDelTagToAPIFEType(requested_delivery->tag))
            {
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                /* If NULL_CONSUMER is being ReTuned, Notify RESMON first so
                   that RESMON can release any XCON sharing TUNER and DEMUX
                   with this NULL_CONSUMER (such as SCD XCON) */
                SVM_XCON_RESMON_Notify_ReTune(pcc->xconnection);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                /* disable current service selection (if any) */
                DisableService(pcc);

                if(xconnection == (XCONNECTION)NULL_CONSUMER_XCONNECTION)
                {
                    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
                    pprod->current_service.transport_stream_id = 0;
                    pprod->current_service.original_network_id = 0;
                }

                if(IsTuneRequestDvbT2Level1(requested_delivery) == TRUE)
                {
                    status = NewTransportStreamLevel1(pcc, requested_delivery, 0, 0, FALSE);
                }
                else
                {
                    if(requested_delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
                    {
                        SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
                    }
                    status = NewTransportStream(pcc, requested_delivery, 0, 0, FALSE);
                }

                if (status == OK)
                {
                    /*
                    * HDI drivers are now tuning to the new transport stream.
                    */
                       NewServiceId(pcc, 0);
                    XCGetLock();
                    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                    XCFreeLock();
                    status = OK;
                }
            }
            else
            {
                /* Destroy the existing null consumer and create in requested delivery */
                (void)XCDestroyNullConsumer();
                status = XCCheckNullConsumer(&ref_xconnection);
            }
        }
        else
        {
            /* Initialisation, Null consumer has to be created */
            status = XCCheckNullConsumer(&ref_xconnection);
        }
    }

#ifdef ENABLE_SDT_FAST_LOAD
    /* Allow Open Filter to be set for SDT after every Manual Tune */
    SDTFL_SetAcquisitionState(SDTFL_ACQ_NOT_STARTED);
#endif /* ENABLE_SDT_FAST_LOAD */

#ifdef SDT_OPEN_FILTER_MONITORING
    SDTOFM_SetAcquisitionState(SDTOFM_FTA_NOT_STARTED);
#endif /* SDT_OPEN_FILTER_MONITORING */

#ifdef ENABLE_MEDIA_GATEWAY
    SendSystemStatusInfoUpdate(HNSM_SI_NO_TABLE_ID_MASK);
#endif

    return(status);
}

/***************************************************************************
 Name:          LocateService
 Function:      Compares the new service reference to the previous to
                determine the location of the new service.
 Parameters:    Service Reference and Delivery Descriptor.
 Changes:       None.
 Returns:       Transport stream location for the new service.
 ***************************************************************************/
static SERVICE_LOCATION_STATUS LocateService(CORE_CONNECTION *pcc,
    SERVICE_REF *service_ref, DELIVERY_DESC *delivery)
{
    TRANSPORT_REF transport_ref;

    USHORT service_id;
    SERVICE_LOCATION_STATUS location = NEW_TS_UNAVAILABLE;
    UBYTE delivery_tag;
    STATUS status = NOT_OK;

    /* get the current delivery contains correct tag */
    GetCurrentDelivery (pcc, delivery);

    /* check if service on this transport stream */
    if (GetCurrentTransportRef(pcc, &transport_ref))
    {
        if ((service_ref->original_network_id == transport_ref.original_network_id) &&
            (service_ref->transport_stream_id == transport_ref.transport_stream_id))
        {
            /* service on same TS - check if same service */
            location = CURRENT_TS ;

            if(GetCurrentServiceId(pcc, &service_id) &&
              (delivery->tag != (UBYTE)DT_IP_STREAM) &&
              (delivery->tag != (UBYTE)DT_IP_ABR_DELIVERY_SYSTEM) &&
              (delivery->tag != (UBYTE)DT_IP_NTW_NON_TS_STREAMING) &&
              (delivery->tag != (UBYTE)DT_IP_NTW_TS_STREAMING))
            {
                /* CQ780842: Retune required only if previous tune is made on the null descriptor TS.
                   Retune done to get no sig OSD, in case feed is removed in TS unavailable service. */
                /* Service id check is added to avoid NewTransportStream call in case of PVR. */
                if((SS_DELIVERY_NOT_FOUND_IN_NIT == pcc->service_state.status) &&
                                (INVALID_SERVICE != service_ref->service_id))
                {
                    location = NEW_TS;
                }
                else if (service_ref->service_id == service_id)
                {
                    GetCurrentDelivery(pcc, delivery);    /* use current delivery descriptor */

                    /* same service on same transport stream */
                    location = CURRENT_SERVICE ;
                }
#ifdef PRIVATE_IP_DELIVERY_SYSTEM
                else if(delivery->tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
                {
                    /*service different to current, hence different IP delivery descriptor  but TS id same */
                    status = GetDeliveryDescriptor(service_ref, delivery);
                    if (status == OK)
                    {
                        location = CURRENT_TS_NEW_IP_DELIVERY;
                    }
                    else if (status == NO_DELIVERY_DESC_FOR_REGION)
                    {
                        location = NEW_TS_UNAVAILABLE_FOR_REGION;
                    }
                    /* for other error cases, default value of location will be returned */
                }
#endif  /* PRIVATE_IP_DELIVERY_SYSTEM */

            }
        }
        else
        {
            delivery_tag = delivery->tag;
            if(delivery_tag == (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM)
            {
                delivery->tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
            }
            if (delivery_tag == (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM)
            {
                delivery->tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            }
#ifdef CORE_DVBT2_SUPPORT
            status = GetAlternateDeliveryDescriptor(pcc->pprod, service_ref, delivery);
            if(PDT_DTTVFRONTEND == pcc->pprod->selected_fe)
            {
                delivery_tag = delivery->tag;
            }
#else
            /* transport stream different to current */
            status = GetDeliveryDescriptor(service_ref, delivery);
#endif
            if (status == OK)
            {
                location = NEW_TS;
            }
            else if (status == NO_DELIVERY_DESC_FOR_REGION)
            {
                location = NEW_TS_UNAVAILABLE_FOR_REGION;
            }

            delivery->tag = delivery_tag;
        }
    }
    else
    {
        /* check if new transport stream known */

        delivery_tag = delivery->tag;
        if(delivery_tag == (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM)
        {
            delivery->tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
        }
        if(delivery_tag == (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM)
        {
            delivery->tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
        }

#ifdef CORE_DVBT2_SUPPORT
        status = GetAlternateDeliveryDescriptor(pcc->pprod, service_ref, delivery);
        if(PDT_DTTVFRONTEND == pcc->pprod->selected_fe)
        {
            delivery_tag = delivery->tag;
        }
#else
        status = GetDeliveryDescriptor(service_ref, delivery);
#endif
        if (status == OK)
        {
            location = NEW_TS;
        }
        else if (status == NO_DELIVERY_DESC_FOR_REGION)
        {
            location = NEW_TS_UNAVAILABLE_FOR_REGION;
        }
        delivery->tag = delivery_tag;
    }

    return location ;
}

#ifdef ENABLE_ATSC_SUPPORT
/*******************************************************************************
 *  Function Name : ActionProcessTVCT
 *  Description   : Processes the received TVCT subtable
 *
 *  Parameters    : [in]payload => Payload containing the TVCT subtable details
 *  Changes       : None
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ActionProcessTVCT(void *payload)
{
    STATUS status = OK;
    SVM_PL_ACTUAL_TRANSPORT_REF_XT *tvct_ts_ref = (SVM_PL_ACTUAL_TRANSPORT_REF_XT *)payload;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                      "ActionProcessTVCT","Got TVCT notification in Servmon, Ts status: %d",
                      tvct_ts_ref->transport.valid));

    if(StepScan_IsSearching() == TRUE)
    {
        status = StepScan_ProcessTVCT(&tvct_ts_ref->transport,tvct_ts_ref->xconnection);
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : ActionActualTransportRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS ActionActualTransportRef(void *payload)
{
    SVM_PL_ACTUAL_TRANSPORT_REF_XT *ts_ref;
    TRANSPORT_REF tmp_ref;
    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER * pprod;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(((SVM_PL_ACTUAL_TRANSPORT_REF_XT *)payload)->xconnection,
            &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        ts_ref = payload;

        /* if performing step scan then inform step scan object */
        if ( StepScan_IsSearching() == TRUE )
        {
            StepScan_AddTransportStream(&ts_ref->transport);
        }

        /* check to see if transport reference passed in the payload has been set to be valid */
        if (ts_ref->transport.valid == TRUE)
        {
            /* check to see if we are actually tuned */
            if (!GetCurrentTransportRef(pcc, &tmp_ref))
            {
                /* overwrite what we think is the current transport stream */

                TransportRef(pcc, ts_ref->transport.transport_stream_id,
                             ts_ref->transport.original_network_id);

                /* determine whether service should be enabled */

                if (CHECK_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION))
                {
                    if ((ts_ref->transport.transport_stream_id ==
                            pprod->current_service.transport_stream_id) &&
                        (ts_ref->transport.original_network_id ==
                            pprod->current_service.original_network_id))
                    {
                        XCGetLock();
                        CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                        XCFreeLock();
                        EnableService(pcc);
                    }
                    else
                    {
                        /*
                         * Actual transport stream is not as expected when service was
                         * selected.  Notify application that this service is unavailable.
                         */
                        XCGetLock();
                        CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                        XCFreeLock();

                        /*
                         * Note; shouldnt need to disable current service, as none should
                         * be enabled when pending validation
                         */
                        /* Update the Service Control State Machine */
                        UpdateServiceControlState(pcc, SERV_CTRL_INVALID_TS);
                    }
                } /* else not expecting this message */
            } /* else SVM not yet tuned to transport stream */

            /* StepScan process SDT_actual for services */
            if ( StepScan_IsSearching() == TRUE )
            {

#if defined (HOME_NETWORK_SCAN)
                StepScan_ProcessSDTActual(&ts_ref->transport);
#else
                /* 1. If NIT is not scheduled directly call StepScan_ProcessSDTActual */
                /* 2. If NIT is scheduled directly then check whether nit is acquired */
                if ((!Stepscan_IsNitScheduled()) || ((Stepscan_IsNitAcquired())))
                {
                    StepScan_ProcessSDTActual(&ts_ref->transport);
                }
#endif
                if (Stepscan_CheckToProceedNextEntry())
                {
                    StepScan_FindNextIndexToTune();
                    StepScan_ProcessNextTableEntry();
                }
            }
        } /* else actual transport reference is not valid */

        status = OK;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : NewNitReceived
 *  Description   : Check if the xconnection structure given as a parameter
 *        needs to be updated because of the arrival of a new NIT.
 *
 *  Parameters    : pointer to the xconnection structure
 *  Changes       : several fields in XC_FRONTEND_PRODUCER
 *  Returns       : OK.
 *
 ******************************************************************************/
STATUS NewNitReceived(CORE_CONNECTION *pcc)
{
    SERVICE_REF service_ref;
    DELIVERY_DESC delivery;
    UBYTE fav_chan;
    XC_FRONTEND_PRODUCER * pprod;

       /* if performing step scan then inform step scan object */
    if ( StepScan_IsSearching() == TRUE )
    {
        /*CQ 876134: Auto scan hangs if third party services feature is enabled*/
        StepScan_ProcessNit();
    }
    else
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);

        service_ref.service_id = XCGetServiceId(pcc);
        service_ref.transport_stream_id = pprod->current_service.transport_stream_id;
        service_ref.original_network_id = pprod->current_service.original_network_id;

#ifdef NORTH_AMERICAN_CABLE
        /* OOB-SI Initialisation.
         *
         * Detect here for manual tune wheather the ts_ref == NULL,
         * if so get the ts_ref from the NIT and then extract the
         * transport stream reference
         *
         * This will have no effect in IB operation as the
         * requested_service->service_ref will not be NULL at this
         * stage
         */
        if((service_ref.transport_stream_id == 0) &&
           (service_ref.original_network_id == 0))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NewNitReceived", "Init OOB"));
            if(MatchDeliveryDescriptor(&delivery,
                                       &service_ref) == TRUE)
            {
                /* set the DB Managers current_transport_reference */
                NewTransportStream(pcc, &delivery, service_ref.transport_stream_id,
                                    service_ref.original_network_id, TRUE);
            }
        }
#endif /* NORTH_AMERICAN_CABLE */

        /*
         * do we need to re-tune to a different transport stream
         * check transport stream id and original network id in payload to see if the
         * the transport stream that we are currently tuned to has changed identity
         * currently payload does not represent anything sensible, so leave this for now
         */

        /* but for now lets make an SIENQ call for the current service delivery */
        /* In fro_prod.c[XCFrontendTuneNewTS()], if GetDeliveryDescriptor() had failed
            for this service ref, we would have tuned to previous null consumer delivery.
            Now that we have received NIT, if we find it, we should tune correctly.
            Otherwise, the delivery structure points to something different than what
            current_service is related to. */
        /* get the current delivery contains correct tag */

        if (pprod->current_service.tsref_valid == TRUE)
        { /* CQ621925: STB shows "NO SERVICE" for all services if
             ts_id = 0 & nwk_id = 0. */

#if 0
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NewNitReceived",
                        "Current TS <TS ID 0x%X, ON ID 0x%X> is valid to process New NIT",
                        service_ref.transport_stream_id, service_ref.original_network_id));
#endif

            delivery.tag = pprod->current_service.delivery.tag;
            if(delivery.tag == (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM)
            {
                delivery.tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
            }
            if(delivery.tag == (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM)
            {
                delivery.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            }
            if (GetDeliveryDescriptor(&service_ref, &delivery) == OK)
            {
                if (FALSE == DeliveryEquivalent(&pprod->current_service.delivery, &delivery))
                {
#if 0
                        CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "NewNitReceived",
                                   "Tuning Params update found in New NIT"));
#endif

                    delivery.tag = pprod->current_service.delivery.tag;
                    /* Update the delivery descriptor for null consumer on new nit based on tag */
                    /* Null consumer shall not be updated for a) IP delivery system b) If home ts */
                    /* is registered for monitoring */
                    if ((delivery.tag == GetNULLConsumerDescriptorTag()) &&
                        (delivery.tag != DT_IP_DELIVERY_SYSTEM) &&
                        (num_of_ts_id_registered == 0))
                    {
                        UpdateNULLConsumerDescriptor(&delivery);
                    }
                    XCGetLock();
                    CLEAR_SERVICE_STATUS_MASK_BIT(pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
                    XCFreeLock();
                    DisableService(pcc);
                    if (NewTransportStream(pcc, &delivery,
                        pprod->current_service.transport_stream_id,
                        pprod->current_service.original_network_id,
                        TRUE) == OK)
                    {
                        EnableService(pcc);
                    }
                }
            }
        }


        /* check all allocated favourive channels and update their delivery decriptors */

        for (fav_chan = 0; fav_chan < FavChGetNumberChannels(); fav_chan++)
        {
            GetNvFavServiceRef(fav_chan, &service_ref);
            if (GetDeliveryDescriptor(&service_ref, &delivery) == OK)
            {
                UpdateNvFavDeliveryDesc(fav_chan, &delivery);
            }
        }
    }
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : EnquireRequestedService
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void EnquireRequestedService(CORE_CONNECTION *pcc, SERVICE_REF *service)
{
    service->service_id = XCGetServiceId(pcc);
    service->transport_stream_id =
        ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.transport_stream_id;
    service->original_network_id =
        ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.original_network_id;
}

/*******************************************************************************
 *
 *  Function Name : IsServiceStatusUpdateRequired
 *  Description   :
 *
 *  Parameters    : CORE_CONNECTION *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN IsServiceStatusUpdateRequired(CORE_CONNECTION *pcc)
{
    BOOLEAN update_required = TRUE;

    if ((pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        || (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        || (pcc->conn_type == XCONNTYPE_PLAYBACK))
    {
        update_required = FALSE;
    }

    return update_required;
}
 /*******************************************************************************
 *
 *  Function Name :  UpdateServiceStatus
 *  Description   :  Update new Service Status and inform Application if necessary
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void UpdateServiceStatus(CORE_CONNECTION *pcc)
{
    USHORT current_service_id;
    TRANSPORT_REF present_transport_ref;
    SERVICE_REF service;
    HARDWARE_STATE transport_stream_state;
    SERVICE_STATUS  new_status = SS_STARTUP;
    BOOLEAN check_service_control_status = FALSE;
    PL_SERVICE_STATUS payload;
    SERVICE_STATUS_UNAVAILABLE_REASONS serv_unavail_reasons = SERVICE_STATUS_INFO_PAT_TIMEOUT;
    SERVICE_CONTROL_STATUS service_ctrl_status = NOT_RUNNING_SERVICE;
    /* ULive01267003 , ULive01281012 */
    #if defined(PLAYER_USED)
    PLAYER_SESSION_CLASS *player_session_object = NULL;
    ULONG player_flags = 0;
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
    #endif

    if (IsServiceStatusUpdateRequired(pcc) == TRUE)
    {
        GetCurrentServiceId(pcc, &current_service_id);
        GetCurrentTransportRef(pcc, &present_transport_ref);
        /* CQ780842: For live and recording xconnection, do not notify
                      any update to application for invalidated services.*/
        if(!(((XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
                (XCONNTYPE_USBCAM_LIVE_VIEWING  == pcc->conn_type) ||
                    (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type)) &&
                             (INVALID_SERVICE == current_service_id)))
        {
            service.service_id = current_service_id;
            service.transport_stream_id = present_transport_ref.transport_stream_id;
            service.original_network_id = present_transport_ref.original_network_id;

            /* Check on state of Transport Stream lock */
            EnquireCurrentHardwareControlState(pcc, &transport_stream_state);

            switch (transport_stream_state)
            {
                case HS_STARTUP:
                    new_status = SS_STARTUP;
                    break;
                case HS_AWAITING_SIGNAL_LOCK:
                    /* ULive01267003 */
                    #if defined(PLAYER_USED)
                    if(OK == XCGetNwProducerSubTypeByXconn(pcc->xconnection, &nw_prod_sub_type))
                    {
                        if( IP_UDP_PLAYBACK == nw_prod_sub_type )
                        {
                            /* Check if a PLAYER session is ongoing & using the decoder for VOD playback */
                            if(TRUE == IsVODSession(&service, &player_session_object, &player_flags))
                            {
                                /* Check if current speed is PAUSED */
                                if( 0 == player_session_object->speed_numerator)
                                {
                                    /* In case of RestartTV / TSTV playback, if playback starts with PAUSE
                                       update Service SUSPENDED reason for Awaiting Lock service status */
                                    XCGetLock();
                                    pcc->service_state.serv_status_additional_info.serv_status_info. \
                                       service_awaiting_lock_info.reason = SERVICE_STATUS_AWAITING_LOCK_REASON_SERVICE_SUSPENDED;
                                    XCFreeLock();
                                }
                            }
                        }
                    }
                    #endif
                    new_status =  SS_AWAITING_SIGNAL_LOCK;
                    break;
                case HS_SIGNAL_NOT_LOCKED:
                    new_status = SS_NO_SIGNAL_LOCK;
                    break;
                case HS_SIGNAL_LOCKED:
                    check_service_control_status = TRUE;
                    break;
                case HS_ATTEMPTING_ALTERNATE_FREQ:
                    new_status = SS_ATTEMPTING_ALTERNATE_FREQ;
                    break;
                default:
                    break;
            }

            if (check_service_control_status == TRUE)
            {
                service_ctrl_status = ServiceControlState(pcc);

                switch (service_ctrl_status)
                {
                    case NOT_RUNNING_SERVICE:
                        new_status = SS_NO_SERVICE_SELECTED;
                        break;
                    case WAITING_ES_PIDS:
                        new_status = SS_AWAITING_SERVICE_INFORMATION;
                        break;
                    case RUNNING_ES_PIDS:
                        new_status = SS_SERVICE_RUNNING;
                        break;

                    case SERV_CTRL_PAT_TIME_OUT:
                    case SERV_CTRL_PMT_TIME_OUT:
                    case SERV_CTRL_PMT_PID_NOT_FOUND:
                    case SERV_CTRL_INVALID_TS:
                        {
                            XCGetLock();
                            if(service_ctrl_status == SERV_CTRL_PAT_TIME_OUT)
                            {
                                pcc->service_state.serv_status_additional_info. \
                                   serv_status_info.serv_unavailable_info.reason = SERVICE_STATUS_INFO_PAT_TIMEOUT;
                                serv_unavail_reasons = SERVICE_STATUS_INFO_PAT_TIMEOUT;
                            }
                            else if(service_ctrl_status == SERV_CTRL_PMT_TIME_OUT)
                            {
                                pcc->service_state.serv_status_additional_info. \
                                   serv_status_info.serv_unavailable_info.reason = SERVICE_STATUS_INFO_PMT_TIMEOUT;
                                serv_unavail_reasons = SERVICE_STATUS_INFO_PMT_TIMEOUT;
                            }
                            else if(service_ctrl_status == SERV_CTRL_PMT_PID_NOT_FOUND)
                            {
                                pcc->service_state.serv_status_additional_info. \
                                   serv_status_info.serv_unavailable_info.reason = SERVICE_STATUS_INFO_PMT_PID_NOT_FOUND;
                                serv_unavail_reasons = SERVICE_STATUS_INFO_PMT_PID_NOT_FOUND;
                            }
                            else if(service_ctrl_status == SERV_CTRL_INVALID_TS)
                            {
                                pcc->service_state.serv_status_additional_info. \
                                   serv_status_info.serv_unavailable_info.reason = SERVICE_STATUS_INFO_INVALID_TS;
                                serv_unavail_reasons = SERVICE_STATUS_INFO_INVALID_TS;
                            }

                            XCFreeLock();
                            new_status = SS_SERVICE_UNAVAILABLE;

                            #if defined(PLAYER_USED)
                            if( (service_ctrl_status == SERV_CTRL_PAT_TIME_OUT) ||
                                (service_ctrl_status == SERV_CTRL_PMT_TIME_OUT) ||
                                (service_ctrl_status == SERV_CTRL_PMT_PID_NOT_FOUND) )
                            {
                                /* ULive01281012, ULive01459482 */
                                if(TRUE == IsVODSession(&service, &player_session_object, &player_flags))
                                {
                                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateServiceStatus","player_flags = %2X", player_flags ));
                                    /* Check if its VOD-TSTV and current speed is PAUSED */
                                    if( ((player_flags & TSTV_ASSET) || (player_flags & RESTART_TV)) &&
                                        (0 == player_session_object->speed_numerator) )
                                    {
                                        /* In case of RestartTV / TSTV playback, if playback starts with PAUSE
                                           update Service SUSPENDED reason for Service Unavailable service status */
                                        XCGetLock();
                                        pcc->service_state.serv_status_additional_info.serv_status_info. \
                                           serv_unavailable_info.reason = SERVICE_STATUS_INFO_STREAM_PAUSED;
                                        XCFreeLock();
                                    }
                                }
                            }
                            #endif

                        }
                        break;

                    case MISMATCHED_TS_ID_IN_PAT:
                        new_status = SS_MISMATCHED_TS_ID_IN_PAT;
                        break;
                    case DELIVERY_NOT_FOUND_IN_NIT:
                        new_status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                        break;
                    default:
                        break;
                }
            }

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "UpdateServiceStatus",
                            "xconn = %d current status = %d new status = %d ",
                            pcc->xconnection,
                            pcc->service_state.status,
                            new_status));

            /* Send an event to the Application */
            /* CQ687065: In case two zaps one after the other are for services in TS, which does not have
                         delivery descriptor in NIT, it needs to be notified to application. */

            if ((new_status == SS_DELIVERY_NOT_FOUND_IN_NIT) || (new_status != pcc->service_state.status))
            {
                XCGetLock();
                pcc->service_state.status = new_status;
                XCFreeLock();

                if(SS_SERVICE_UNAVAILABLE == new_status)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UpdateServiceStatus","XCONN_DBG - service_ctrl_status : %d new_status %d serv_unavail_reasons : %d",
                    service_ctrl_status, new_status, serv_unavail_reasons));
                } /* end if */

                payload.service_ref = service;
                payload.status = new_status;
                payload.xconnection = pcc->xconnection;

                /* CR2245751: we should not post  EV_SERVICE_STATUS event to APP_TASK for
                                 XCONNTYPE_LIVE_TO_VERTICAL_DEVICE Xconnection*/
                if((XCONNTYPE_LIVE_TO_VERTICAL_DEVICE != pcc->conn_type) &&
                   (XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE != pcc->conn_type))
                {
                /* We don't post directly the event using the OS function because the
                frontend can be associated to a pending xconnection and the application
                shouldn't receive this event until the xconn is active */
                XCSendEventFromProducer(
                    pcc->xconnection,
                    &payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                    SVM_TASK, APP_TASK, EV_SERVICE_STATUS,
                    SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);
                }


                /* post status change to AMS manager */
                AMSMGR_GenerateServiceStatus(&payload, GetFrontEndID(pcc->xconnection) );
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : GetCurrentServiceStatus
 *  Description   : Obtains service/hardware state of present service when
 *                    given a CORE_CONNECTION structure. Should only be called
 *                    by the SVM process.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Service or hardware state.
 *
 ******************************************************************************/

void GetCurrentServiceStatus(CORE_CONNECTION *pcc, SERVICE_STATUS *current_service_status)
{
    *current_service_status = pcc->service_state.status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetCurrentServiceStatus
 *  Description   : Obtains service/hardware state of present service from an
 *                    Xconnection argument. Safe for any process to call.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Service or hardware state.
 *
 ******************************************************************************/

STATUS XCGetCurrentServiceStatus(XCONNECTION xconnection, SERVICE_STATUS *current_service_status)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        GetCurrentServiceStatus (pcc, current_service_status);
        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetCurrentServiceRef
 *  Description   : Obtains the present service reference for a given
 *                    CORE_CONNECTION structure. Should only be called by the
 *                    SVM process.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Service ref for present service.
 *
 ******************************************************************************/

void GetCurrentServiceRef(CORE_CONNECTION *pcc, SERVICE_REF *service_ref)
{
    USHORT service_id = 0;
    STATUS status = NOT_OK;
    service_ref->service_id = XCGetServiceId(pcc);

   switch(pcc->conn_type)
   {
    case XCONNTYPE_PLAYBACK:
    case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
    case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        service_ref->transport_stream_id = 0;
        service_ref->original_network_id = 0;
        break;

    case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        service_ref->transport_stream_id = 0;
        service_ref->original_network_id = 0;
        status = ExtractPlaybackServiceId(&service_id, pcc->xconnection);
        if(OK == status)
        {
            service_ref->service_id = service_id;
        }
         break;

    case XCONNTYPE_VOD_PLAYBACK:
#ifdef ENABLE_NWFILE_PLAYBACK
    case XCONNTYPE_NETWORK_FILE_PLAYBACK:
#endif
    case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
    default:
        service_ref->transport_stream_id =
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.transport_stream_id;
        service_ref->original_network_id =
            ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.original_network_id;
        break;
    }
}


/*******************************************************************************
 *
 *  Function Name : XCGetCurrentServiceRef
 *  Description   : Obtains the present service reference for the given
 *                    Xconnection. Safe to call from any process.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : Service ref for present service.
 *
 ******************************************************************************/

STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *service_ref)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* if pending and pprod != null then we should have a valid service_ref */
        if ((pcc->state >= XC_PENDING) && (pcc->pprod != NULL))
        {
            GetCurrentServiceRef(pcc, service_ref);
            status = OK;
        }
    }

    return(status);
}
/******************************************************************************
 *
 *  Function Name : GetCurrentDeliveryTag
 *  Description   : This fucntion will get the currently tuned delivery tag
 *
 *  Parameters    : OUT : UBYTE* delivery_tag
 *  Returns       : none
 *
 *****************************************************************************/

void GetCurrentDeliveryTag ( UBYTE* delivery_tag )
{
    XCONNECTION xconnection = 0;
    CORE_CONNECTION *pcc = NULL;
    DELIVERY_DESC current_delivery = {0};

    /* get xconnection */
    xconnection = GetCommonXconnectionNumber();

    /* get core_connection */
    XCGetCoreConnection (xconnection, &pcc);

    /* get the delivery Descriptor */
    GetCurrentDelivery(pcc, &current_delivery);

    /* update the delivery tag */
    *delivery_tag = current_delivery.tag;
}

/*******************************************************************************
 *
 *  Function Name : TuneToTransportStream
 *  Description   : Tunes to transport stream and informs DB Manager.
 *
 *  Parameters    : *delivery  tuning parameters
 *  Changes       :
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/

STATUS TuneToTransportStream(DELIVERY_DESC *delivery, XCONNECTION xconnection, TRANSPORT_REF *ts_ref)
{
    STATUS status = NOT_OK;
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};
    CORE_CONNECTION *pcc = NULL;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* sending event to db manager informing of loss of lock */
        new_ts_status.ts_status = TRANSPORT_STREAM_INACTIVE;
        new_ts_status.xconnection = pcc->xconnection;

        XCSendEventFromProducer(
            pcc->xconnection,
            &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
            DBM_EV_NEW_TS_STATUS, 1, 0);

        status = NewTransportStream(pcc, delivery, ts_ref->transport_stream_id, ts_ref->original_network_id, ts_ref->valid );
    }

    EITSCAN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TuneToTransportStream","status=%d",status));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertAPIFETypeToCoreFEType
 *  Description      : ConvertAPIFETypeToCoreFEType
 *  Parameters      : Input: FE_TYPE
 *  Returns           : PRODUCER_DEV_TYPE
 *
 ******************************************************************************/
PRODUCER_DEV_TYPE ConvertAPIFETypeToCoreFEType (FRONTEND_TYPE fe_type)
{
    PRODUCER_DEV_TYPE prod_dev_type = PDT_UNSPECIFIED;

    switch (fe_type)
    {
         case SATELLITE_FRONTEND:
            prod_dev_type = PDT_SATFRONTEND;
         break;

         case CABLE_FRONTEND:
            prod_dev_type = PDT_CABLEFRONTEND;
         break;

         case TERRESTRIAL_FRONTEND:
            prod_dev_type = PDT_DTTVFRONTEND;
         break;

         case IP_FRONTEND:
#if defined(IPSERVICE_ON_MEMORY_FRONTEND)||defined(ENABLE_ABR_LIVE_STREAMING)
          prod_dev_type = PDT_MEMORYFRONTEND;
#else
          prod_dev_type = PDT_IPFRONTEND;
#endif /* IPSERVICE_ON_MEMORY_FRONTEND */
         break;

        case NWF_FRONTEND:
            prod_dev_type = PDT_MEMORYFRONTEND;
         break;

         default:
         break;
    }

    return (prod_dev_type);
}

/******************************************************************************
 *
 *  Function Name : GetCurrentDelTagFromat
 *  Description   : This fucntion checks whether given del tag is a Core/HDI level tag or an
 *                    application level tag
 *
 *  Parameters    : UBYTE del_tag
 *  Changes       : None.
 *  Returns       : del_tag_format
 *
 *****************************************************************************/
UBYTE GetCurrentDelTagFromat(UBYTE del_tag)
{
    DELIVERY_TAG_FORMAT del_tag_format = DELIVERY_TAG_INVALID_FORMAT;

    switch (del_tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
        case DT_DMV_SAT_DELIVERY_SYSTEM:
        case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
        case DT_CABLE_DELIVERY_SYSTEM:
        case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
        case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_SC_SAT_DELIVERY_SYSTEM:
        case DT_SC_CABLE_DELIVERY_SYSTEM:
        case DT_IP_ABR_DELIVERY_SYSTEM:
        case DT_IP_NTW_TS_STREAMING:
        case DT_IP_NTW_NON_TS_STREAMING:
        case DT_IP_DELIVERY_SYSTEM:
        case DT_IP_STREAM:
        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
        case DT_IP_NTW_UDP_PLAYBACK:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
            del_tag_format = DELIVERY_TAG_CORE_FORMAT;
            break;
        case SATELLITE_DELIVERY_TAG:
        case CABLE_DELIVERY_TAG:
        case TERRESTRIAL_DELIVERY_TAG:
        case SC_SATELLITE_DELIVERY_TAG:
        case SC_CABLE_DELIVERY_TAG:
        case T2_TERRESTRIAL_DELIVERY_TAG:
        case ISDBTb_DELIVERY_TAG:
        case ATSC_TERRESTRIAL_DELIVERY_TAG:
        case IP_DELIVERY_TAG:
            del_tag_format = DELIVERY_TAG_API_FORMAT;
            break;
        default:
            del_tag_format = DELIVERY_TAG_INVALID_FORMAT;
            break;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetCurrentDelTagFromat",
                                           "del_tag_format[%d]",
                                           del_tag_format));
    return((UBYTE)del_tag_format);
}

/******************************************************************************
 *
 *  Function Name : ConvertCoreDelTagToAPIFEType
 *  Description   : Maps core delivery descriptor to corresponding frontend type
 *
 *  Parameters    : UBYTE core_tag
 *  Changes       : None.
 *  Returns       : FRONTEND_TYPE
 *
 *****************************************************************************/
FRONTEND_TYPE ConvertCoreDelTagToAPIFEType(UBYTE core_tag)
{
    FRONTEND_TYPE prod_dev_type = SATELLITE_FRONTEND;

    switch (core_tag)
    {
        default:
        case DT_SAT_DELIVERY_SYSTEM:
        case DT_SC_SAT_DELIVERY_SYSTEM:
            prod_dev_type = SATELLITE_FRONTEND;
            break;

        case DT_CABLE_DELIVERY_SYSTEM:
        case DT_SC_CABLE_DELIVERY_SYSTEM:
            prod_dev_type = CABLE_FRONTEND;
            break;

        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
            prod_dev_type = TERRESTRIAL_FRONTEND;
            break;

        case DT_IP_NTW_TS_STREAMING:
        case DT_IP_NTW_NON_TS_STREAMING:
        case DT_IP_ABR_DELIVERY_SYSTEM:
        case DT_IP_NTW_UDP_PLAYBACK:
            prod_dev_type  = NWF_FRONTEND;
            break;

        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
        case DT_IP_DELIVERY_SYSTEM:
            if( XCGetNumberOfIPFrontends() > 0 )
            {
                prod_dev_type = IP_FRONTEND;
            }
            else
            if( XCGetNumberOfNwfFrontends()  > 0 )
            {
                prod_dev_type = NWF_FRONTEND;
            }
            break;

    }

    return(prod_dev_type);
}

/******************************************************************************
 *
 *  Function Name : ConvertCoreDelTagToApiDelTag
 *  Description   : This fucntion converts a Core/HDI level tag to an
 *                    application level tag
 *
 *  Parameters    : UBYTE core_tag
 *  Changes       : None.
 *  Returns       : OK
 *
 *****************************************************************************/
UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag)
{
    UBYTE api_tag;
    /* ULive01464264
     * Some of the core delivery descriptors were not mapped properly to APP
     * delivery descriptors.
     */
    switch (core_tag)
    {
        default:
        case DT_SAT_DELIVERY_SYSTEM:
        case DT_DMV_SAT_DELIVERY_SYSTEM:
        case DT_DMV_S2_SAT_DELIVERY_SYSTEM:
            api_tag = SATELLITE_DELIVERY_TAG;
            break;
        case DT_CABLE_DELIVERY_SYSTEM:
        case DT_PRIVATE_CABLE_DELIVERY_SYSTEM:
        case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
            api_tag = CABLE_DELIVERY_TAG;
            break;
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = TERRESTRIAL_DELIVERY_TAG;
            break;
        case DT_SC_SAT_DELIVERY_SYSTEM:
            api_tag = SC_SATELLITE_DELIVERY_TAG;
            break;
        case DT_SC_CABLE_DELIVERY_SYSTEM:
            api_tag = SC_CABLE_DELIVERY_TAG;
            break;
        case DT_IP_ABR_DELIVERY_SYSTEM:
        case DT_IP_NTW_TS_STREAMING:
        case DT_IP_NTW_NON_TS_STREAMING:
        case DT_IP_DELIVERY_SYSTEM:
        case DT_IP_STREAM:
        case DT_PRIVATE_IP_DELIVERY_SYSTEM:
        case DT_IP_NTW_UDP_PLAYBACK:
            api_tag = IP_DELIVERY_TAG;
            break;
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = T2_TERRESTRIAL_DELIVERY_TAG;
            break;
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = ISDBTb_DELIVERY_TAG;
            break;
        case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
            api_tag = ATSC_TERRESTRIAL_DELIVERY_TAG;
            break;
    }

    return(api_tag);
}

/******************************************************************************
 *
 *  Function Name : ConvertApiDelTagToCoreTag
 *  Description   : This fucntion converts an application level tag to a
 *                : Core/HDI level tag
 *
 *  Parameters    : UBYTE api_tag
 *  Changes       : None.
 *  Returns       : OK
 *
 *****************************************************************************/
UBYTE ConvertApiDelTagToCoreTag(UBYTE api_tag)
{
    UBYTE core_tag;

    switch (api_tag)
    {
        default:
        case SATELLITE_DELIVERY_TAG:
            core_tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
            break;
        case CABLE_DELIVERY_TAG:
            core_tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            break;
        case TERRESTRIAL_DELIVERY_TAG:
            core_tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
            break;
        case SC_SATELLITE_DELIVERY_TAG:
            core_tag = (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM;
            break;
        case SC_CABLE_DELIVERY_TAG:
            core_tag = (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM;
            break;
        case T2_TERRESTRIAL_DELIVERY_TAG:
            core_tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
            break;
        case ISDBTb_DELIVERY_TAG:
            core_tag = (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM;
            break;
        case ATSC_TERRESTRIAL_DELIVERY_TAG:
            core_tag = (UBYTE)DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM;
            break;
        case IP_DELIVERY_TAG:
            core_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
            break;
    }

    return(core_tag);
}
/******************************************************************************
 *
 *  Function Name : ConvertApiDelTagToCoreProdDevType
 *  Description   : This fucntion converts an application level tag to a
 *                : Core/HDI level tag
 *
 *  Parameters    : UBYTE api_tag
 *  Changes       : None.
 *  Returns       : OK
 *
 *****************************************************************************/
PRODUCER_DEV_TYPE ConvertApiDelTagToCoreProdDevType(UBYTE api_tag)
{
    PRODUCER_DEV_TYPE prod_dev_type;

    switch (api_tag)
    {
        default:
        case SATELLITE_DELIVERY_TAG:
        case SC_SATELLITE_DELIVERY_TAG:
            prod_dev_type =  PDT_SATFRONTEND;
            break;
        case CABLE_DELIVERY_TAG:
        case SC_CABLE_DELIVERY_TAG:
            prod_dev_type =  PDT_CABLEFRONTEND;
            break;
        case TERRESTRIAL_DELIVERY_TAG:
            prod_dev_type =  PDT_DTTVFRONTEND;
            break;
     }

    return(prod_dev_type);
}
/*******************************************************************************
 *
 *  Function Name : LookupDeliveryDescriptor
 *  Description      : Wraper for StepScan_LookupDeliveryDescriptor
 *                          check state
 *                          if NORMAL then act as normal
 *                          if SEARCH_COMPLETE then call look in the tuning table
 *
 *  Parameters     :    IN    - transport_ref
 *                             OUT - delivery_desc
 *  Changes          :   delivery_desc
 *  Returns            :  STATUS
 *
 ******************************************************************************/
STATUS LookupDeliveryDescriptor(SERVICE_REF* transport_ref, DELIVERY_DESC* delivery_desc )
{
    STATUS status = ERROR;

    status = StepScan_LookupDeliveryDescriptor (transport_ref, delivery_desc);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendAppNewDeliveryDescriptor
 *  Description   : This function will post a new channel definition event to
 *                : the applciation
 *
 *  Parameters    : DELIVERY_DESC   delivery_desc
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SendAppNewDeliveryDescriptor(DELIVERY_DESC *delivery_desc, USHORT transport_stream_id, USHORT original_network_id)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
#endif
#if defined (HOME_NETWORK_SCAN) || defined (MFN_SCAN)

    PL_SEARCH_MODE_TS_FOUND_EX ts_found_payload_ex={{0}};

    PL_SIGNAL_QUALITY_XT signal_quality = { /* error_count  */ 1,
                                            /* error_window  */ 1,
                                            /* signal_level */ 0,
                                            /* signal_margin */ 0,
                                            /*carrier_noise*/0,
                                            /* invalid xconn */ XCONNECTION_INVALID,
                                            0} ;

    CORE_CONNECTION *pcc = NULL;
    XC_FRONTEND_PRODUCER *pprod = NULL;
    XCONNECTION xconnection;
    DELIVERY_DESC delivery = {0};

    xconnection = GetXconnectionFromStepScanObj();

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
        status = GetSignalStrengthAndQuality(pcc, &signal_quality);
        if(pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
        {
            delivery.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
            if(RequestDigitalLockStatus(pcc->pprod->prod_device.dev_no, &delivery) == OK)
            {
                /*code_rate_lo and other_frequency_flag are not obtained from HDI,
                so override these two values from the scan table delivery entries*/
                delivery.network.terrestrial.code_rate_lo = delivery_desc->network.terrestrial.code_rate_lo;
                delivery.network.terrestrial.other_frequency_flag = delivery_desc->network.terrestrial.other_frequency_flag;
                ts_found_payload_ex.found = delivery;
            }
            else
            {
                /*If digital lock status fails, atleaset copy delivery from stepscan table*/
                ts_found_payload_ex.found = *delivery_desc;
            }
        }
        else
        {
            ts_found_payload_ex.found = *delivery_desc;
        }

        ts_found_payload_ex.original_network_id = original_network_id;
        ts_found_payload_ex.transport_stream_id = transport_stream_id;
        /*ts_found_payload_ex.signal_strength = ;//remove signal_strength from payload itself */
        ts_found_payload_ex.signal_quality = signal_quality;

        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendAppNewDeliveryDescriptor",
                                           "EV_NETWORK_SEARCH_MODE_TS_FOUND_EX ts_id=0x%x, net_id=0x%x",
                                           transport_stream_id,
                                           original_network_id));
        if((UBYTE)DELIVERY_TAG_CORE_FORMAT == GetCurrentDelTagFromat(ts_found_payload_ex.found.tag))
        {
            ts_found_payload_ex.found.tag = ConvertCoreDelTagToApiDelTag(ts_found_payload_ex.found.tag );
        }
#ifndef ENABLE_EMD_SUPPORT
        status = OSQEasyPost(&ts_found_payload_ex,
                                    sizeof(PL_SEARCH_MODE_TS_FOUND_EX),
                                    APP_EV_QUEUE,
                                    SVM_TASK,
                                    APP_TASK,
                                    EV_NETWORK_SEARCH_MODE_TS_FOUND_EX);
#else
        system_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE,
                EV_NETWORK_SEARCH_MODE_TS_FOUND_EX,
                (void *)&ts_found_payload_ex, sizeof(PL_SEARCH_MODE_TS_FOUND_EX));
        status = SYSTEM_STATUS_IS_OK(system_status) ? OK : ERROR;
#endif
    }
#else
    PL_SEARCH_MODE_TS_FOUND pld;
    if((UBYTE)DELIVERY_TAG_CORE_FORMAT == GetCurrentDelTagFromat(delivery_desc->tag))
    {
        delivery_desc->tag = ConvertCoreDelTagToApiDelTag(delivery_desc->tag);
    }
    pld.found = *delivery_desc;
#ifndef ENABLE_EMD_SUPPORT
    status = OSQEasyPost(&pld,
                               sizeof(pld),
                               APP_EV_QUEUE,
                               SVM_TASK,
                               APP_TASK,
                               EV_NETWORK_SEARCH_MODE_TS_FOUND);
#else
    system_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE,
            EV_NETWORK_SEARCH_MODE_TS_FOUND,
            (void *)&pld, sizeof(PL_SEARCH_MODE_TS_FOUND));
    status = SYSTEM_STATUS_IS_OK(system_status) ? OK : ERROR;
#endif
#endif
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetSignalStrengthAndQuality
 *  Description   : This function will get signal strength and Quality
 *
 *  Parameters    : input CORE_CONNECTION
 *                         output PL_SIGNAL_QUALITY_XT
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetSignalStrengthAndQuality(CORE_CONNECTION *pcc, PL_SIGNAL_QUALITY_XT *signal_quality)
{
    XC_FRONTEND_PRODUCER *pprod = NULL;
    RF_FRONT_ENDS front_end;
    STATUS status = NOT_OK;
    FEC_RATES lfec_rate = FEC_NONE;
#ifdef ACTUAL_CNR
    USHORT cnr = 0;
    RF_CNR_CAPS cnr_caps = {0};
#else
    UBYTE cnrByte = 0;
#endif /* ACTUAL_CNR */

    if(pcc != NULL)
    {
        pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
#ifndef ENABLE_ISDBTb_SUPPORT
        if((pprod->current_service.delivery.tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM) ||
           (pprod->current_service.delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM))
#else
        if(pprod->current_service.delivery.tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
#endif /* !ENABLE_ISDBTb_SUPPORT */
            front_end = TERRESTRIAL;
        else if(pprod->current_service.delivery.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
            front_end = CABLE;
        else
            front_end = SATELLITE;

        /* Get signal strength */
        status = HDIGetRfSignalStrengthXt(front_end, pcc->pprod->prod_device.dev_no,
                                                            &(signal_quality->signal_level));
        if (status == OK)
        {
            signal_quality->xconnection = pcc->xconnection;

            status = SHIM_HDIGetSignalBERXt(front_end,
                                            pcc->pprod->prod_device.dev_no,
                                            &(signal_quality->error_count),
                                            &(signal_quality->error_window),
                                            &lfec_rate);
            signal_quality->signal_margin = CalculateSNRmargin(pcc, signal_quality->error_count,
                                                                    signal_quality->error_window,
                                                                    lfec_rate);
#ifndef ACTUAL_CNR
            status = HDIGetRfCNRXt(front_end, pcc->pprod->prod_device.dev_no, &cnrByte);

            if (status == OK)
            {
                signal_quality->carrier_noise = cnrByte;
                status = OK;
            }
            else
            {
                /* Intializing signal carrier noise with zero on failure */
                signal_quality->carrier_noise = 0;
                /* If CNR feature not supported returning status OK */
                if (FEATURE_NOT_SUPPORTED == status)
                {
                    status = OK;
                }
            }
#else
        status = HDIGetRfCNRXtEx(front_end, pcc->pprod->prod_device.dev_no, &cnr);
        status = HDIGetRfCNRCapabilityXt(front_end, pcc->pprod->prod_device.dev_no, &cnr_caps);
        if (status == OK)
        {
            /* As per the CDI spec a scale factor value 0 shall mean the raw CNR value in DB */
            /* are multiplied by 256 before being reported, for any other value cnr scale factor */
            /* is considered. CNR is given to EPG in units of 10 DB */
            /*CSCuy17200-changed the data type of CNR to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/
            if (cnr_caps.cnr_scale_factor == 0)
            {
                signal_quality->carrier_noise = ((cnr * TEN_DB) / CNR_SCALE_FACTOR_ZERO);
            }
            else
            {
                signal_quality->carrier_noise = ((cnr * TEN_DB) / (cnr_caps.cnr_scale_factor));
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSignalStrengthAndQuality","HDIGetRfCNRCapabilityXt FAIL: status %x ",status));
        }
#endif
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendAppNewDeliveryDescriptor
 *  Description   : This function will post a new channel definition event to
 *                : the applciation
 *
 *  Parameters    : DELIVERY_DESC   delivery_desc
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SendAppTSInfo(DELIVERY_DESC *delivery_desc)
{
    STATUS status = NOT_OK;
    PL_SEARCH_MODE_TS_STATUS pld_ts_status;

    memset(&pld_ts_status, 0, sizeof(PL_SEARCH_MODE_TS_STATUS));
    if((UBYTE)DELIVERY_TAG_CORE_FORMAT == GetCurrentDelTagFromat(delivery_desc->tag))
    {
        delivery_desc->tag = ConvertCoreDelTagToApiDelTag(delivery_desc->tag);
    }

    pld_ts_status.desc = *delivery_desc;
    GetTSInfoFromStepScanObj(&pld_ts_status);
    status = OSQEasyPost(&pld_ts_status,
                           sizeof(pld_ts_status),
                           APP_EV_QUEUE,
                           SVM_TASK,
                           APP_TASK,
                       EV_NETWORK_SEARCH_MODE_TS_STATUS);
    return status;
}


/*ULive01149891*/
/*******************************************************************************
 *
 *  Function Name : SendAppNewChannelDefinition
 *  Description   : This function will post a new channel definition event to
 *                : the application
 *
 *  Parameters    : void *buffer : pointer to buffer containing channel information
 *                         ULONG no_of_services : number of services contained in the buffer
 *
 *  Returns       : STATUS : OK if successfully posted to application
 *                                      NOT_OK otherwise
 *
 ******************************************************************************/

STATUS SendAppNewChannelDefinition(void *buffer, ULONG no_of_services)
{
    STATUS status = NOT_OK;
    ULONG msg_event = 0;
    PL_NEW_CHANNEL_DEFINITION_EX pld;
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
#endif

    msg_event = EV_NEW_CHANNEL_DEFINITION_EX;

    pld.service_list_buff = buffer;
    pld.no_of_services = no_of_services;

#ifndef ENABLE_EMD_SUPPORT
    status = OSQEasyPost(&pld,
                         sizeof(pld),
                         APP_EV_QUEUE,
                         SVM_TASK,
                         APP_TASK,
                         msg_event);
#else
    system_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE, EV_NEW_CHANNEL_DEFINITION_EX,
                    (void *)&pld, sizeof(PL_NEW_CHANNEL_DEFINITION_EX));
    status = SYSTEM_STATUS_IS_OK(system_status) ? OK : ERROR;
#endif

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActionRegisterSIMonitoringTS
 *  Description   : Handler for SVM_EV_REGISTER_SI_MONITORING_TS
 *                :
 *
 *  Parameters    : payload
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionRegisterSIMonitoringTS(void *payload)
{
    XCONNECTION ref_xcon = XCONNECTION_INVALID;
    payload = payload;  /*To remove Lint warning 715*/

#ifdef ENABLE_HOME_TS_UPDATE
    g_null_descriptor_updated = FALSE;
#endif /*ENABLE_HOME_TS_UPDATE*/
    if(FALSE == IsNullConsumerPresent())
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRegisterSIMonitoringTS",
            "null consumer does not exist, hence update null consumer delivery descriptor"));
        UpdateNullConsumerWithRegisteredTS();
    }
    XCCheckNullConsumer(&ref_xcon);
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ActionCheckNullConsumer
 *  Description   : Handler for SVM_EV_CHECK_NULL_CONSUMER
 *                :
 *
 *  Parameters    : payload
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionCheckNullConsumer(void *payload)
{
    XCONNECTION ref_xcon = XCONNECTION_INVALID;
    payload = payload;  /*to remove Lint warning 715*/
    XCCheckNullConsumer(&ref_xcon);

    return(OK);
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ActionDestroyNullConsumer
 *  Description   : Handler for SVM_EV_DESTROY_NULL_CONSUMER
 *                :
 *
 *  Parameters    : payload
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionDestroyNullConsumer(void *payload)
{
    STATUS status = NOT_OK;
    payload = payload;  /*to remove Lint warning 715*/

    status = XCDestroyNullConsumer();
    return (status);
}
#endif

/*******************************************************************************
 *
 *  Function Name : ActionUpdateCommonTableXconnection
 *  Description   : Genrally common table is updated when a new xconnection is
 *                : or created. But in cases where an xconnection already exists
 *                : and only common xcoonection needs to be updated, this SVM
 *                : handle is used.
 *  Parameters    : void *payload: new common xconnection to be used.
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionUpdateCommonTableXconnection(void *payload)
{
    XCONNECTION new_common_xconnection;
    DBM_PL_COMMON_XCONN pld;
    STATUS status = OK;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
            USHORT installation_Mode = INVALID_MODE;
            XCONNECTION ref_xcon = XCONNECTION_INVALID;
#endif

#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
        status = APIGetInstallationMode(&installation_Mode);
        if( (OK == status) && (IPMC_OTT_MODE != installation_Mode) )
        {
            XCCheckNullConsumer(&ref_xcon);
        }
#elif !defined(COMMON_XCONNECTION_ENHANCEMENT)
    XCONNECTION ref_xcon = XCONNECTION_INVALID;

        /*CQ 766142 - [India] Message - 381 (OTA download trigger) not seen
             while in VOD asset playback is in progress and 1SR is active in background */

        /* Since NULL consumer is destroyed when SI monitoring is stoppped, need to create
         * NULL consumer if there is no xconnection on home TS */

        XCCheckNullConsumer(&ref_xcon);

#endif /* COMMON_XCONNECTION_ENHANCEMENT */

    payload = payload; /* to avoid compiler warning */

 /* Just update the common table xconnection with the one in Home TS by taking stock of
          the currently active xconnections */

    new_common_xconnection = XCGetXConnectionGlobalSiTables(XCONNECTION_INVALID);

    /* No need to post if the new xconnection is same as the current common table
     * xconnection */
    if (new_common_xconnection != GetCommonXconnectionNumber())
    {
        pld.common_xconnection = new_common_xconnection;
        pld.force_update = FALSE;
        if (OSQEasyPost(&pld, sizeof(DBM_PL_COMMON_XCONN), DBM_EV_QUEUE,
            SVM_TASK, DBM_TASK, DBM_EV_UPDATE_COMMON_XCONN) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              "ActionUpdateCommonTableXconnection",
                              "OSQ Post to DBMan task failed"));

            status = NOT_OK;
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiCarrierMode
 *  Description   : converts HDI to API carrier mode
 *
 *  Parameters    : carrier_mode
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE DTTVConvertHDIToApiCarrierMode(DTTV_CARRIER_MODE carrier_mode)
{
    UBYTE transmission_mode = 0;

    switch(carrier_mode)
    {
        case ONE_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_1K;
            break;
        case TWO_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_2K;
            break;
        case FOUR_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_4K;
            break;
        case EIGHT_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_8K;
            break;
        case SIXTEEN_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_16K;
            break;
        case THIRTY_TWO_K_OFDM:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_32K;
            break;
        case AUTO_OFDM:
        default:
            transmission_mode = (UBYTE)DVB_TRANSMISSION_MODE_AUTO;
            break;
    }
    return transmission_mode;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiBandwidth
 *  Description   : converts HDI to API bandwidth
 *
 *  Parameters    : bandwidth
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE DTTVConvertHDIToApiBandwidth(DTTV_BANDWIDTH bandwidth)
{
    UBYTE ret_bandwidth = 0;

    switch(bandwidth)
    {
        case BANDWIDTH_8MHZ:
            ret_bandwidth = (UBYTE)DVB_BANDWIDTH_8MHZ;
            break;
        case BANDWIDTH_7MHZ:
            ret_bandwidth = (UBYTE)DVB_BANDWIDTH_7MHZ;
            break;
        case BANDWIDTH_6MHZ:
            ret_bandwidth = (UBYTE)DVB_BANDWIDTH_6MHZ;
            break;
        default:
            /*No Auto value for Bandwidth*/
            break;
    }
    return ret_bandwidth;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiGuardInterval
 *  Description   : converts HDI to API guard interval
 *
 *  Parameters    : guard
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE DTTVConvertHDIToApiGuardInterval(DTTV_GUARD_INTERVAL guard)
{
    UBYTE guard_interval = 0;
    switch(guard)
    {
        case PACKET_1_32:
            guard_interval = (UBYTE)DVB_GUARD_1_32;
            break;
        case PACKET_1_16:
            guard_interval = (UBYTE)DVB_GUARD_1_16;
            break;
        case PACKET_1_8:
            guard_interval = (UBYTE)DVB_GUARD_1_8;
            break;
        case PACKET_1_4:
            guard_interval = (UBYTE)DVB_GUARD_1_4;
            break;
        case PACKET_1_128:
            guard_interval = (UBYTE)DVB_GUARD_1_128;
            break;
        case PACKET_19_128:
            guard_interval = (UBYTE)DVB_GUARD_19_128;
            break;
        case PACKET_19_256:
            guard_interval = (UBYTE)DVB_GUARD_19_256;
            break;
        case PACKET_AUTO:
        default:
            guard_interval = (UBYTE)DVB_GUARD_AUTO;
            break;
    }
    return guard_interval;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiQam
 *  Description   : converts HDI to API qam_mode
 *
 *  Parameters    : qam_mode
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE DTTVConvertHDIToApiQam(DTTV_QAM_MODE qam_mode)
{
    UBYTE constellation = 0;
    switch(qam_mode)
    {
        case MOD_4QAM:
            constellation = (UBYTE)DVB_CONST_QPSK;
            break;
        case MOD_16QAM:
            constellation = (UBYTE)DVB_CONST_16QAM;
            break;
        case MOD_64QAM:
            constellation = (UBYTE)DVB_CONST_64QAM;
            break;
        default:
            constellation = (UBYTE)DVB_CONST_AUTO;
            break;
    }
    return constellation;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiCodeRate
 *  Description   : converts HDI to API code_rate
 *
 *  Parameters    : code_rate
 *
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE DTTVConvertHDIToApiCodeRate(DTTV_CODE_RATE code_rate)
{
    UBYTE code_rate_hi = 0;

    switch(code_rate)
    {
        case CODE_RATE_1_2:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_1_2;
            break;
        case CODE_RATE_2_3:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_2_3;
            break;
        case CODE_RATE_3_4:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_3_4;
            break;
        case CODE_RATE_5_6:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_5_6;
            break;
        case CODE_RATE_7_8:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_7_8;
            break;
        default:
            code_rate_hi = (UBYTE)DVB_FEC_INNER_AUTO;
            break;
    }
    return code_rate_hi;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiHierarchy
 *  Description   : converts HDI to API hierarchy
 *                :
 *
 *  Parameters    : hierarchy
 *
 *  Changes       : None
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE DTTVConvertHDIToApiHierarchy(DTTV_HIERARCHY hierarchy)
{
    UBYTE hierarchy_info = 0;

    switch(hierarchy)
    {
        case NON_HIERARCHICAL:
            hierarchy_info = (UBYTE)DVB_NON_HIERARCHICAL;
            break;
        case HIERARCHY_ALPHA_ONE:
            hierarchy_info = (UBYTE)DVB_HIERARCHY_ALPHA_ONE;
            break;
        case HIERARCHY_ALPHA_TWO:
            hierarchy_info = (UBYTE)DVB_HIERARCHY_ALPHA_TWO;
            break;
        case HIERARCHY_ALPHA_FOUR:
            hierarchy_info = (UBYTE)DVB_HIERARCHY_ALPHA_FOUR;
            break;
        default:
            hierarchy_info = (UBYTE)DVB_HIERARCHY_AUTO;
            break;
    }
    return hierarchy_info;
}

/*******************************************************************************
 *
 *  Function Name : DTTVConvertHDIToApiHierarchy
 *  Description   : converts HDI to API hierarchy
 *                :
 *
 *  Parameters    : hierarchy
 *
 *  Changes       : None
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE DTTVConvertHDIToApiIOMode(DTTV_IN_OUT_MODE in_out_mode)
{
    UBYTE io_mode;

    switch(in_out_mode)
    {
        case SISO:
            io_mode =  DVB_SISO;
            break;

        case MISO:
            io_mode =  DVB_MISO;
            break;

        default:
            io_mode = DVB_IO_AUTO;
            break;
    }
    return io_mode;

}

/*******************************************************************************
 *
 *  Function Name : RequestDigitalLockStatus
 *  Description   : Get the actual delivery parameters with which front end had locked.
 *                :
 *
 *  Parameters    : device_no,lock_status,delivery
 *
 *  Changes       : lock_status,delivery
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS RequestDigitalLockStatus(DEVICE_NO device_no, DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;
    DIGITAL_TUNE_PARAMS tune_params = {DVB_TERRESTRIAL};
    DTTV_MODULATION_PARAMS modulation = {0};
    DIGITAL_LOCK_STATUS lock_status = DIGITAL_FRONT_END_NOT_LOCKED;

    tune_params.digital_type.dvb_request = &modulation;
    status = HDIRequestDigitalStatusXt(DVB_TERRESTRIAL, device_no, &lock_status, &tune_params);

    if((status == OK) && (lock_status == DIGITAL_FRONT_END_LOCKED))
    {
        delivery->network.terrestrial.frequency = tune_params.digital_type.dvb_request->frequency;
        delivery->network.terrestrial.transmission_mode = DTTVConvertHDIToApiCarrierMode(tune_params.digital_type.dvb_request->carrier_mode);
        delivery->network.terrestrial.bandwidth = DTTVConvertHDIToApiBandwidth(tune_params.digital_type.dvb_request->bandwidth);
        delivery->network.terrestrial.guard_interval = DTTVConvertHDIToApiGuardInterval(tune_params.digital_type.dvb_request->guard);
        delivery->network.terrestrial.constellation = DTTVConvertHDIToApiQam(tune_params.digital_type.dvb_request->qam_mode);
        delivery->network.terrestrial.code_rate_hi = DTTVConvertHDIToApiCodeRate(tune_params.digital_type.dvb_request->code_rate);
        delivery->network.terrestrial.hierarchy_info = DTTVConvertHDIToApiHierarchy(tune_params.digital_type.dvb_request->hierarchy);

    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RequestDigitalLockStatus",
    "status=%d f=%d,trans_mode=%d,bw=%d,guard_interval=%d,const=%d,code_rate_hi=%d,hier_info=%d",
    status,
    delivery->network.terrestrial.frequency,
    delivery->network.terrestrial.transmission_mode,
    delivery->network.terrestrial.bandwidth,
    delivery->network.terrestrial.guard_interval,
    delivery->network.terrestrial.constellation,
    delivery->network.terrestrial.code_rate_hi,
    delivery->network.terrestrial.hierarchy_info));
    return status;
}

#ifdef CDI

/***************************************************************************
 Name:          IPManualTune
 Function:      Provides a IP manual tune to a user specified delivery syatem.
 Parameters:    None
 Changes:       system states to initial.
 Returns:       OK.
 ***************************************************************************/

STATUS IPManualTune ()
{
    STATUS status = NOT_OK;
    XCONNECTION ref_xconnection = XCONNECTION_INVALID;
    IP_STREAM_INFORMATION ip_stream_info = {0};
    DELIVERY_DESC delivery_desc = {0};
    SHORT loop_index = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;
#ifndef ENABLE_IP_MPF_SUPPORT
    PRIV_PROV_EMM_STREAM_INFO priv_prov_emm_stream_info = {0};
#endif /* ENABLE_IP_MPF_SUPPORT */
    IP_ADDRESS_INFO emm_group_info[CA_IP_ADDRESS_LIST_LENGTH];
    CA_ATTRIBUTE ca_attr;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IPManualTune","XCONN_DBG - at[%u] IPManualTune", OSTimeGet() ));

    status = SvmGetManualTuneDeliveryDesc(&delivery_desc);

    xconnection = XCGetXConnectionGlobalSiTables(XCONNECTION_INVALID);

    if(delivery_desc.tag == IP_DELIVERY_TAG)
    {
        delivery_desc.tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    }

    if(GetIpNullXconnCreateFlag() == FALSE) /* Need to create Null Xconnection for SI address only first time */
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IPManualTune",
            "IpNullXconnCreateFlag is FALSE, need to create null consumer"));
        if((xconnection == (XCONNECTION)NULL_CONSUMER_XCONNECTION) || (xconnection == (XCONNECTION)XCONNECTION_INVALID))
        {
            /* Save this delivery descriptor to be used every time a
                           null consumer has to be created */
            UpdateNULLConsumerDescriptor(&delivery_desc);

            /* Reset the TS and network ID for null connection */
            null_ts_id = 0;
            null_network_id = 0;
        }
        /* In projects supporting multiple FE mode selections(SAT->IP or HYBRID to IP etc)
           going back from IP diagnostics screen in FTI and coming back again to same screen,
           IPManualTune will be called, since Null conn is not destroyed in ActionManualTune,
           destroying the null consumer and recreate it here again*/
        if(xconnection == (XCONNECTION)NULL_CONSUMER_XCONNECTION)
        {
            status = XCDestroyNullConsumer();
        }

        /* Initialisation, Null consumer has to be created */
        status = XCCheckNullConsumer(&ref_xconnection);

        if((OK == status) && (delivery_desc.network.ip.stream_type == IP_STREAM_TYPE_SI_DATA))
        {
            SetIpNullXconnCreateFlag();

#ifndef ENABLE_IP_MPF_SUPPORT
            /* Update the ca-id from which we will be getting the multicast address and port information. */
            if(CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr) == NULL)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," AddSICAStreamInfoToXconnection","Error NOT able to get system ID \n"));
                priv_prov_emm_stream_info.cas_id = 0;
            }
            else
            {
                priv_prov_emm_stream_info.cas_id = ca_attr.ca_system_id;
            }
            priv_prov_emm_stream_info.emm_group_info = emm_group_info;
            priv_prov_emm_stream_info.index = 0;
            priv_prov_emm_stream_info.size = CA_IP_ADDRESS_LIST_LENGTH;

            status = GetProvisionInformation(PRIV_CA_IP_GROUP_TAG_INFO, &priv_prov_emm_stream_info, TRUE);

            if((OK == status) || (STATUS_PROV_OVERFLOW == status))
            {
                ip_stream_info.stream_type = IP_STREAM_TYPE_CA_DATA;
                ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;

                /* Add the CA IP into the front end device. */
                for(loop_index = 0; loop_index < priv_prov_emm_stream_info.size; loop_index++ )
                {
                    memcpy(&ip_stream_info.ip_desc.dest_ip_info, &priv_prov_emm_stream_info.emm_group_info[loop_index],sizeof(IP_ADDRESS_INFO));
                    ip_stream_info.ip_desc.dest_ip_info.inet_address_family = IPV4_ADDRESS_TYPE;
#ifdef CDI
                    AddStreamToXconnection((XCONNECTION)NULL_CONSUMER_XCONNECTION, &ip_stream_info, FALSE);
#endif
                }
            }
#else
            //TODO: Use NCM interfaces to get the provisioning info.
#endif /* ENABLE_IP_MPF_SUPPORT */
        }
    }
    else
    {
        /* CR 1273069 - IP PVR - Demux Sharing support */
        /* Stop the Playback */
        StopNwfPlayback();

        /* CQ780198: Whenever there is a change in IP Address, we need to */
        /* remove the older multicast and re-join (setsockopt needs to be called again) */
        status = IPFrontendRenewMulticastGroup();

        /* Start the Playback */
        StartNwfPlayback();

        NewTransportStreamforAllXconn();
    }

#ifdef ENABLE_SDT_FAST_LOAD
    /* Allow Open Filter to be set for SDT after every Manual Tune */
    SDTFL_SetAcquisitionState(SDTFL_ACQ_NOT_STARTED);
#endif /* ENABLE_SDT_FAST_LOAD */

#ifdef SDT_OPEN_FILTER_MONITORING
    SDTOFM_SetAcquisitionState(SDTOFM_FTA_NOT_STARTED);
#endif /* SDT_OPEN_FILTER_MONITORING */

    return(status);
}
#endif

/***********************************************************************************
 *
 *  Function Name    :ActionNewSdta
 *  Description      :Event Handler for SVM_PL_NEW_SDTA for setting the Volume Compensation based on the
 *                    service reference. This function also sets the Null TS id and Null Network ID in case both
 *                    these ids are not set from NIT
 *
 *
 *  Parameters      : Message payload containing the Transport Reference
 *  Changes         : NONE
 *  Returns         : NONE
 *
 ***************************************************************************************/

STATUS ActionNewSdta(void *payload)
{
    STATUS status = OK;
    /* CQ 877839 */
#ifdef VOLUME_COMPENSATION_SDT
    XCONNECTION     live_xconn = XCONNECTION_INVALID;
    SERVICE_REF     live_service_ref;
#endif
    SVM_PL_NEW_SDTA *svm_pl_new_sdta = ((SVM_PL_NEW_SDTA *)payload);
    DBM_PL_COMMON_XCONN dbm_pld;

/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD riding on NULL connection, need to notify
 * connected notification to start SCD*/
#if defined (FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN) || defined (IRIS_DATA)
    CORE_CONNECTION* pcc = NULL;
    XC_FRONTEND_PRODUCER* pprod = NULL;
#endif
/*END_IRIS_DATA*/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewSdta", "In ActionNewSdta"));

    if(svm_pl_new_sdta != NULL)
    {
        if((null_ts_id == 0)||(null_network_id == 0))
        {
            if(StepScan_IsSearching() != TRUE)
            {
                if(svm_pl_new_sdta->xconn == NULL_CONSUMER_XCONNECTION)
                {
                        null_ts_id = svm_pl_new_sdta->transport.transport_stream_id;
                        null_network_id = svm_pl_new_sdta->transport.original_network_id;

                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewSdta", "Updated null ts id: %d, null network id: %d from SDTA",null_ts_id,null_network_id));

                        dbm_pld.common_xconnection = NULL_CONSUMER_XCONNECTION;
                        dbm_pld.force_update = TRUE;
                        /*Forcing the reschedule of all the common tables as since
                          the NULL ts id and NULL network id is updated with correct
                          ids. This will enable the scheduling of all the common tables*/
                        OSQEasyPost(&dbm_pld,sizeof(DBM_PL_COMMON_XCONN),
                                                 DBM_EV_QUEUE,SVM_TASK, DBM_TASK,
                                                 DBM_EV_UPDATE_COMMON_XCONN);
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                        if (XCGetCoreConnection(NULL_CONSUMER_XCONNECTION, &pcc) != OK)
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionNewSdta",
                                              "XCGetCoreConnection(%u) failed", NULL_CONSUMER_XCONNECTION));
                        }
                        else
                        {
                            /* Update TSID and ONID in producer */
                            if (pcc->pprod)
                            {
                                pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
                                pprod->current_service.transport_stream_id = null_ts_id;
                                pprod->current_service.original_network_id = null_network_id;
                                pprod->current_service.tsref_valid = TRUE;

                                /* Notify to RESMON that TSID and ONID are set for NULL_CONSUMER */
                                SVM_XCON_RESMON_Notify_NullConsumerTsIdSet();
                            }
                        }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                 }
            }
        }
/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD riding on NULL connection, need to notify
 * connected notification to start SCD*/
#ifdef IRIS_DATA
    if((svm_pl_new_sdta != NULL))
    {
        if((svm_pl_new_sdta->xconn == NULL_CONSUMER_XCONNECTION) && ((StepScan_IsSearching() != TRUE)))
        {
            if (XCGetCoreConnection(NULL_CONSUMER_XCONNECTION, &pcc) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionNewSdta",
                                  "XCGetCoreConnection(%u) failed", NULL_CONSUMER_XCONNECTION));
            }
            else
            {
                /* Update TSID and ONID in producer */
                if (pcc->pprod)
                {
                    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
                    pprod->current_service.transport_stream_id = svm_pl_new_sdta->transport.transport_stream_id;
                    pprod->current_service.original_network_id = svm_pl_new_sdta->transport.original_network_id;
                    pprod->current_service.tsref_valid = TRUE;

                    /* Notify to RESMON that TSID and ONID are set for NULL_CONSUMER */
                    if((svm_pl_new_sdta->transport.transport_stream_id !=0) &&
                        (svm_pl_new_sdta->transport.original_network_id != 0))
                    {
                        XCON_IRIS_HandleNullConnnected(pcc);
                    }
                }
            }
        }
    }
#endif
/*END_IRIS_DATA*/

#ifdef VOLUME_COMPENSATION_SDT
        live_xconn = XCGetLiveXconnectionValue();
        if (OK == (status = XCGetCurrentServiceRef(live_xconn, &live_service_ref)))
        {

            if((live_service_ref.transport_stream_id == svm_pl_new_sdta->transport.transport_stream_id) &&
                (live_service_ref.original_network_id == svm_pl_new_sdta->transport.original_network_id))
            {
                SetVolumeCompensation(live_service_ref);
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionNewSdta",
                "XCGetCurrentServiceRef() failed xconn = %d, status 0x%X ", live_xconn, status));
        }
#endif /*VOLUME_COMPENSATION_SDT */

#ifdef ENABLE_HDCP2_2
        HDTVApplyCopyProtection(svm_pl_new_sdta->xconn);
#endif

    }

    return status;
}

/***********************************************************************************
 *
 *  Function Name    :ActionNewSDT
 *  Description      :Event Handler for SVM_PL_NEW_SDT for applying copy protection based on the
 *                         current service reference.
 *
 *
 *  Parameters      : Message payload containing the Transport Reference
 *  Changes         : NONE
 *  Returns         : NONE
 *
 ***************************************************************************************/

STATUS ActionNewSDT(void *payload)
{
    STATUS status = OK;
    XCONNECTION     live_xconn_sdt = XCONNECTION_INVALID;
    SERVICE_REF     live_service_ref_sdt;
    SVM_PL_NEW_SDT *svm_pl_new_sdt = ((SVM_PL_NEW_SDT *)payload);


#ifdef ENABLE_HDCP2_2
        live_xconn_sdt = XCGetLiveXconnectionValue();
        if (OK == (status = XCGetCurrentServiceRef(live_xconn_sdt, &live_service_ref_sdt)))
        {
            if((live_service_ref_sdt.transport_stream_id == svm_pl_new_sdt->transport.transport_stream_id) &&
                (live_service_ref_sdt.original_network_id == svm_pl_new_sdt->transport.original_network_id))
            {
                status = HDTVApplyCopyProtection(svm_pl_new_sdt->xconn);
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionNewSDT",
                "XCGetCurrentServiceRef() failed xconn = %d, status 0x%X ", live_xconn_sdt, status));
        }
#endif

    return status;
}

/***********************************************************************************
 *
 *  Function Name    :NotifyConnectionLockStatus
 *  Description      :Notifies the client if the signal is not locked
 *                    For DVR Lite which uses same xconn across channel change,
 *                    if channel change is done on same TS then XTV is unaware of lock status.
 *                    So XTV should be notified if it is signal is not locked.
 *  Parameters      : pcc
 *  Changes         : NONE
 *  Returns         : NONE
 *
 ***************************************************************************************/
static void NotifyConnectionLockStatus(CORE_CONNECTION *pcc)
{
    HARDWARE_STATE current_hardware_state = HS_AWAITING_SIGNAL_LOCK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    EnquireCurrentHardwareControlState(pcc,&current_hardware_state);
    if (current_hardware_state == HS_SIGNAL_NOT_LOCKED)
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
        }
#endif
    }
}



#ifdef CORE_DVBT2_SUPPORT
/*******************************************************************************
 *
 *  Function Name : TuneToTransportStreamLevel1
 *  Description   : Tunes to transport stream
 *
 *  Parameters    : *delivery  tuning parameters
 *  Changes       :
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS TuneToTransportStreamLevel1(DELIVERY_DESC *delivery, XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        status = NewTransportStreamLevel1(pcc, delivery, 0, 0, FALSE);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TuneToTransportStreamLevel1","status=%d",status));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetAlternateDeliveryDescriptor
 *  Description      : This function is called when channel change is done between DVBT2 -DVBT.
 *                          So preference order is DVB-T2, DVB-T, ATSC
 *
 *  Parameters     : pprod, transport_ref, delivery
 *  Changes         : delivery
 *  Returns          : OK if successful else NOT_OK
 *
 ******************************************************************************/
static STATUS GetAlternateDeliveryDescriptor(XC_PRODUCER *pprod, SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    STATUS status = NOT_OK;

    if(PDT_DTTVFRONTEND == pprod->selected_fe)
    {
        /*Always give first preference for DVB-T2*/
        delivery->tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
        status = GetDeliveryDescriptor(transport_ref, delivery);
        if(status != OK)
        {
            /*If getting T2 delivery fails try getting DVB-T params*/
            delivery->tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor(transport_ref, delivery);
            if(status != OK)
            {
                /*At last check for ATSC terrestrial*/
                delivery->tag = (UBYTE)DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM;
                status = GetDeliveryDescriptor(transport_ref, delivery);
            }
        }
    }
    else
    {
        /*This would required for Hybrid boxes*/
        status = GetDeliveryDescriptor(transport_ref, delivery);
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAlternateDeliveryDescriptor","status=%d", status));
    return status;
}
#endif /*CORE_DVBT2_SUPPORT*/

/***************************************************************************
 Name:          ActionRemoteActionError
 Function:      handles any errors in processing remote action.
                Progrates the error based on the remote action.
 Parameters:    SVM_PL_REMOTE_ACTION_ERROR.
 Changes:       None.
 Returns:       OK, NOT_OK.
 ***************************************************************************/
STATUS ActionRemoteActionError(void *payload)
{
    STATUS          status = OK;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    /* Currently it is implemented only for Content Streaming. */
    CONTEXT *p_context;
    SVM_PL_REMOTE_ACTION_ERROR  *pl_error = (SVM_PL_REMOTE_ACTION_ERROR *)payload;

    /* Get the Context on which the error has to be propogated. */
    status = CONTEXT_GetContextByID(pl_error->identifier.context_id, &p_context);

    if (status == OK)
    {
        /* Notify the error in initiating the content streaming. */
        SVM_NotifyPlayToHttpStartError(p_context->player_context.param.streaming.client_id, pl_error->error_code);
        SVM_RemovePlayToHttpClient(p_context->player_context.param.streaming.client_id);
        /* The Context is no more valid, as the streaming request is declined. */
        CONTEXT_FreeContext(pl_error->identifier.context_id);
    }

#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
    return status;
}

#ifdef ENABLE_DATA_SERVICE
/***************************************************************************
 Name:          DataServicePmtReceived
 Function:      Inform SVM that dat service pmt is received
 Parameters:    [IN] : Xconn
                [IN] : service id
 Changes:       None.
 Returns:       STATUS
 ***************************************************************************/
STATUS DataServicePmtReceived(XCONNECTION xconnection, USHORT service_id)
{
    SVM_PL_DATA_SERVICE_PMT_RECEIVED  data_service_pmt;
    STATUS status = NOT_OK;

    data_service_pmt.xconnection = xconnection;
    data_service_pmt.service_id  = service_id;

    status  = OSQEasyPost(
                    &data_service_pmt,
                    sizeof(data_service_pmt),
                    SVM_EV_QUEUE,
                    APP_TASK,
                    SVM_TASK,
                    SVM_EV_DATA_SERVICE_PMT_RECEIVED);
    if(OK != status)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "DataServicePmtReceived",
            "SVM_EV_DATA_SERVICE_PMT_RECEIVED posting failed 0x%x",status));
    }
    return status;
}

/***************************************************************************
 Name:          ActionDataServicePmt
 Function:      Inform MHC that dat service pmt is received
 Parameters:    [IN] : Xconn
                [IN] : service id
 Changes:       None.
 Returns:       STATUS
 ***************************************************************************/
STATUS ActionDataServicePmt(void *payload)
{
    SVM_PL_DATA_SERVICE_PMT_RECEIVED  *pld = (SVM_PL_DATA_SERVICE_PMT_RECEIVED *)payload;
    CORE_CONNECTION *pcc;
    STATUS  status = NOT_OK;

    if(NULL != pld)
    {
        if (XCGetCoreConnection(pld->xconnection, &pcc) == OK)
        {

            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionDataServicePmt",
                "invoked for service id %d",pld->service_id));

#ifdef ENABLE_MHC_SUPPORT
            /* ULIVE02231556 : Notification needs to be sent to MHC */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionDataServicePmt", "Notify Connected %d to MHC", pcc->xconnection));
            (void)Client_MHC.xconn_notify_connected(pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
#endif

            status = UpdateMhcWithPmt(pcc, pld->service_id);
            if(OK != status)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ActionDataServicePmt",
                    "UpdateMhcWithPmt is failed with 0x%x",status));
            }
        }
    }
    return status;
}
#endif /* ENABLE_DATA_SERVICE */

/*******************************************************************************
 *
 *  Function Name : ResetIpNullXconnCreateFlag
 *  Description   : Resets g_ip_null_xconnection_created flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ResetIpNullXconnCreateFlag(void)
{
    g_ip_null_xconnection_created = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : SetIpNullXconnCreateFlag
 *  Description   : Sets g_ip_null_xconnection_created flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetIpNullXconnCreateFlag(void)
{
    g_ip_null_xconnection_created = TRUE;
}

/*******************************************************************************
 *
 *  Function Name : GetIpNullXconnCreateFlag
 *  Description   : Gets g_ip_null_xconnection_created flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN - g_ip_null_xconnection_created flag
 *
 ******************************************************************************/
BOOLEAN GetIpNullXconnCreateFlag(void)
{
    return g_ip_null_xconnection_created;
}

/*******************************************************************************
 *
 *  Function Name : CORE_IsBoxInIPMultiCastOTTMode
 *  Description   : Checks whether the box is in IPMultiCastMode or not
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN - g_ip_null_xconnection_created flag
 *
 ******************************************************************************/

BOOLEAN CORE_IsBoxInIPMultiCastOTTMode( void)
{
    BOOLEAN IsBoxInIPMultiCastOTTMode = FALSE;

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    if(IPMC_OTT_MODE == GetInstallationMode())
         IsBoxInIPMultiCastOTTMode = TRUE;
#endif
    return IsBoxInIPMultiCastOTTMode;
}


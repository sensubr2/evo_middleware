/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE40
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  network_cons.c
*  Author              :  Ramesh babu P
*  Originated          :  02/12/2013
*
*  Description         :  Source file to handle the streaming content to
*                         vertical devices using network consumers.
*
*
******************************************************************************/

#ifdef ENABLE_MEDIA_GATEWAY

/* ANSI includes */
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "xtvtypes.h"
#include "type.h"
#include "ucos.h"
#include "shim_ip.h"


/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hdisectn.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "api_cmm.h"


/* Intermodule includes*/
#include "tv_core.h"
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coretask.h"
#include "xtvfsapi.h"
#include "plbsvm.h"
#include "recsvm.h"
#include "enqutils.h"
#include "coredbg.h"
#include "dvb.h"
#include "svmdvbsi.h"
#include "drv_adapt.h"
#include "cmi_cmm.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "hx_vcr.h"
#include "pmt_rcpb.h"
#include "file_hdl.h"
#include "compctrl.h"
#include "servctrl.h"
#include "network_cons.h"
#include "httpserver_api.h"
#include "context.h"
#include "svm_remote_device.h"
#include "svm_client.h"
#include "svmdrm.h"
#include "hnsm_common.h"
#include "hnsm_srv_svm.h"
#include "svmhnsm.h"
#include "psi_gen.h"

#define SET_BIT(value, i) (value |= (1 << i))
#define CLEAR_BIT(value, i) (value &= ~(1U << i))
#define MAX_PMT_SIZE                (1024)
#define MAX_VALID_PCR   (0x1FFE)

static USHORT GetFreePATPMTSlotForHorizontalDevice(void);
static void ClearPATPMTSlotForHorizonatalDevice(XCONNECTION xconnection);

STATUS NetworkConsumerGetPatPmtForHorizontalDevice(XCONNECTION xconnection, SHIM_MS_PAT_AND_PMT *pat_pmt);

extern STATUS SendCADRMFingerPrintInfoToClientVerticalDevice(SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info);

/*****************************************************************************
        PRIVATE FUNCTION PROTOTYPES
******************************************************************************/
static STATUS XCNetworkConsumerConfig(XC_CONSUMER *pcons);
static void XCNetworkConsumerAllocate (XC_CONSUMER *pcons);
static STATUS XCNetworkConsumerRun(XC_CONSUMER *pcons);
static STATUS XCNetworkConsumerStopRun(XC_CONSUMER *pcons);
static STATUS XCNetworkConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCNetworkConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static void XCNetworkConsumerEnd(XC_CONSUMER *pcons);
static void XCNetworkConsumerNotifyNewPmt(XC_CONSUMER *pcons);
static void XCNetworkConsumerError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error);
static STATUS XCNetworkConsumerOpenPlay(XC_CONSUMER *pcons);
static STATUS XCNetworkConsumerGetCompInfo(XC_CONSUMER * pcons,
            MW_XSTREAM_TYPE psc_stream_type, COMPONENT_STATUS *comp_status, USHORT *pid);

static STATUS SelectStreamsForStreaming(XCONNECTION xconnection);
static STATUS SelectStreamsForLiveStreaming(XCONNECTION xconnection);
static STATUS SelectStreamsForRecordedContentStreaming(XCONNECTION xconnection);
static STATUS GetStreamingPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version);
static STATUS SetStreamingPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version);
static STATUS SetStreamingPmtTagByXconnection(XCONNECTION xconnection, void* tag );
static UBYTE NumOfPids(ESDESC *es_desc);
static STATUS SendPMTToClientVerticalDevice(XCONNECTION xconnection);
static STATUS GetStreamingPmtTagByXconnection(XCONNECTION xconnection, void** tag);
static STATUS NetworkConsumerOpenPlayForLiveToVerticalDevice(XC_CONSUMER *pcons);
static STATUS NetworkConsumerOpenPlayForLiveToHorizontalDevice(XC_CONSUMER *pcons);
static USHORT GetPmtPIDForContentStreaming(XCONNECTION xconn);
static void UpdateEsPidListFromPMT(UBYTE *section,XCONNECTION xconn);


typedef struct STREAMING_PMT
{
    XCONNECTION     xconnection;
    MEMORY_TAG      pmt_tag;
    UBYTE           saved_pmt_version;
} STREAMING_PMT;


STREAMING_PMT streaming_pmt[XC_MAX_NUM_NETWORK_CONSUMERS];



/*****************************************************************************
                NETWORK CONSUMER HANDLING CODE
******************************************************************************/
/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerInitMethods
 *  Description   : Initialises Function pointers for Network Consumer ( Record)
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCNetworkConsumerInitMethods(CONSUMER_CLASS *cons_class)
{
    /* Initialise internal producer methods */
    cons_class->config = XCNetworkConsumerConfig;
    cons_class->allocate = XCNetworkConsumerAllocate;
    cons_class->xconn_run = XCNetworkConsumerRun;
    cons_class->xconn_stop = XCNetworkConsumerStopRun;
    cons_class->end = XCNetworkConsumerEnd;
    cons_class->cons_notify_new_pmt = XCNetworkConsumerNotifyNewPmt;
    cons_class->ca_run = XCNetworkConsumerCARun;
    cons_class->ca_stop = XCNetworkConsumerCAStop;
    cons_class->get_comp_info = XCNetworkConsumerGetCompInfo;
    cons_class->xconn_error = XCNetworkConsumerError;
}

/*********************************************************************/
/* Function: XCNetworkConsumerInitConstruct                           */
/*                                                                   */
/* Description: Initialise the function pointers and private data    */
/*   for a structure of type XC_NETWORK_CONSUMER                        */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_NETWORK_CONSUMER * IN Pointer to the Network-consumer structure to */
/*                         be initialised.                           */
/*********************************************************************/
void XCNetworkConsumerInitConstruct(XC_NETWORK_CONSUMER *pfc, DEVICE_NO indx)
{
    XCGetLock();

    /* Pointers to object functions initialistion */
    pfc->cons.cons_device.dev_no = indx;  /* indx of network-consumer array */

    pfc->cons.ca_enable_service = CA_EnableStreamToVerticalDevice;
    /* Initialise Network-consumer state machine */
    pfc->cons.cons_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise consumer type as a network consumer */
    pfc->cons.cons_device.dev_type = DEVICE_TYPE_NETWORK_CONSUMER;

    XCFreeLock();
}


/*********************************************************************
 * Function: XCNetworkConsumerConfig
 *
 * Description: Just set the state to configured.
 *
 * Returns: OK
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the Network-consumer to be initialised
 *********************************************************************/
static STATUS XCNetworkConsumerConfig(XC_CONSUMER *pcons)
{
    XC_NETWORK_CONSUMER *pfc = (XC_NETWORK_CONSUMER *)pcons;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerConfig","XCONN_DBG - at[%u] XCNetworkConsumerConfig (change consumer availability to configured)", OSTimeGet() ));

    XCGetLock();

    pfc->cons.cons_device.dev_state = DEVICE_CONFIGURED;

    if (pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)
    {
        pfc->cons.ca_enable_service = CA_EnableStreamToVerticalDevice;

    }
    else if (pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)
    {
        pfc->cons.ca_enable_service = CA_EnableLiveStreamToHorizontalDevice;
    }
    else if((pcons->pcc->conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK) || (pcons->pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
    {
        pfc->cons.ca_enable_service = CA_EnableServiceDRMContentStreaming;
    }

    XCFreeLock();

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerAllocate
 *  Description   : Change status of the network consumer. Now it is assigned to an
 *                  active xconnection (not pending).
 *
 *  Parameters    : XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCNetworkConsumerAllocate (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerAllocate","XCONN_DBG - at[%u] XCNetworkConsumerAllocate (change consumer availability to allocated)", OSTimeGet() ));

    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pcons->cons_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }
}


/*********************************************************************
 * Function: XCNetworkConsumerRun
 *
 * Description: Executed when Unified player request the xconnection to be running.
 *              We call open play then we set the select the PID's to be streamed.
 *              The PIDs are configured in the Demux.
 *              The list of PIDs to be streamed are given to the verifier.
 *              Notification of being running will be done as soon
 *              as the Verifier allow this program to be streamed
 *
 * Returns:
 *   STATUS: notifying if the open play was successful.
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be started.
 *********************************************************************/
static STATUS XCNetworkConsumerRun(XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerRun",
                        "XCONN_DBG - at[%u] calling XCNetworkConsumerOpenPlay Xconn %d",
                        OSTimeGet(),
                        pcons->pcc->xconnection));

    if (XCNetworkConsumerOpenPlay(pcons) == OK)
    {
        /* This function is going to program the PIDs in the demux and save the
        partial PMT using the HDI with the information extracted from favourite
        language, subtitles, etc */
        status = SelectStreamsForStreaming(pcons->pcc->xconnection);

        if (status == OK)
        {
            if((pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
               (pcons->pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
            {
                status = SendPMTToClientVerticalDevice(pcons->pcc->xconnection);
            }
            else if((pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
                    (pcons->pcc->conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK))
            {
                /* Live/Play to Horizontal case PMT is part of stream so set the handle to MS */
                status = HDISHIM_SetPATPMTHandle(pcons->pcc->xconnection);
            }

        /* Notify Verifier through CASM to enable authorisation */
        UpdateCaSystem(pcons->pcc->xconnection);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"XCNetworkConsumerRun",
                "xconn_type %d failed to select stream", pcons->pcc->conn_type));
        }
    }
    else
    {
        /* Notify the PSC that there was an error starting xconnection */
        if (pcons->pcc->notify_client)
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
            {
                 if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                 {
                    (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                 }
            }
#else
            if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
            {
                (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
            }
#endif
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerRun", "Notify error open file %d", pcons->pcc->xconnection));
        }
    }
    return (status);
}


/*********************************************************************
 * Function: XCNetworkConsumerStopRun
 *
 * Description: Stop recording, notify to PSC if the recording has not
 *   been stopped properly. Due to limitations with the XTVFS and the
 *   XTV Verifier, we need to close the file when we stop recording
 *   and re-open the file in appending mode, even if we are still in
 *   the same xconnection.
 *
 * Returns:
 *  OK: if stopped properly.
 *  NOT_OK: if not stopped properly.
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be stopped.
 *********************************************************************/
static STATUS XCNetworkConsumerStopRun(XC_CONSUMER *pcons)
{
    XC_NETWORK_CONSUMER *pfc = (XC_NETWORK_CONSUMER *)pcons;
    STATUS status = OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    TAG file_tag;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNetworkConsumerStopRun",
                        "XCONN_DBG - at[%u] XCNetworkConsumerStopRun (calling HDIStopPlayXt)",
                        OSTimeGet(),
                        pcons->pcc->xconnection));

    /* Follow the same sequences of recording */

    /* Check if we have to stop streaming */

    if((XCONNTYPE_PLAY_DRM_TO_NETWORK == pcons->pcc->conn_type) || (XCONNTYPE_PLAY_TO_VERTICAL_DEVICE == pcons->pcc->conn_type))
    {
        status = PlbGetFileTag(pcons->pcc->xconnection, &file_tag);
    }
    else
    {
        file_tag = pfc->open_play_tag;
    }

    if(pcons->pcc->state == XC_RUNNING)
    {
        MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 3-1", "XCNetworkConsumerStopRun calling HDIStopPlayXt %d", pcons->pcc->xconnection));

        if (HDIStopPlayXt(file_tag) != OK)
        {
            status = NOT_OK;

            /* Notify the PSC that there was an error starting recording */
            if (pcons->pcc->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                     if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                     {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_ERROR_FILE_FAILED);
                     }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_ERROR_FILE_FAILED);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerStopRun", "Notify error stop file %d", pcons->pcc->xconnection));
            }
        }

        MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 3-2", "XCNetworkConsumerStopRun HDIStopPlayXt returned %d", pcons->pcc->xconnection));
    }

     /* inform verifier through CASM that current service has ceased */
    CA_DisableService((TAG)pcons->pcc->xconnection);

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 4-1", "XCNetworkConsumerStopRun calling HDICloseFileXt %d", pcons->pcc->xconnection));

    HDICloseFileXt(file_tag);

    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 4-2", "XCNetworkConsumerStopRun HDICloseFileXt returned %d", pcons->pcc->xconnection));

    return(status);
}


/*********************************************************************
 * Function: XCNetworkConsumerEnd
 *
 * Description: Nothing to do here, the file has been already closed
 *  when the xconnection was stopped.
 *
 * Returns:
 *   Void
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be
 *                         finished.
 *********************************************************************/
static void XCNetworkConsumerEnd(XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNetworkConsumerEnd",
                        "XCONN_DBG - at[%u] XCNetworkConsumerEnd(change consumer availability to unallocated)",
                        OSTimeGet() ));

    XCGetLock();

    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;

    XCFreeLock();
}


/*********************************************************************/
/* Function: XCNetworkConsumerNotifyNewPmt                              */
/*                                                                   */
/* Description: Function to handle an new PMT being passed up from   */
/*       the producer device.                                        */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_PRODUCER * IN Pointer to the file-consumer whose PMT         */
/*                         has arrived                               */
/*********************************************************************/
static void XCNetworkConsumerNotifyNewPmt(XC_CONSUMER *pcons)
{
#ifdef ENABLE_MHC_SUPPORT
     UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNetworkConsumerNotifyNewPmt",
                    "XCONN_DBG - at[%u] XCNetworkConsumerNotifyNewPmt Xconn %d",
                    OSTimeGet(),
                    pcons->pcc->xconnection ));

    if (pcons->pcc->state > XC_PENDING)
    {
        if (pcons->pcc->state == XC_CONFIGURED)    /* First PMT received */
        {
            XCGetLock();
            pcons->pcc->state = XC_ESTABLISHED;
            XCFreeLock();

            if (pcons->pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerNotifyNewPmt", "Notify Connected %d", pcons->pcc->xconnection));
                MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 13", "Notify Connected for %u", pcons->pcc->xconnection));
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                }
#endif
              }
        }
        else if (pcons->pcc->state > XC_ESTABLISHED)
        /* Notification of PID list to the Verifier. When 1st PMT arrives they not
        notified here; they are notified when the PSC runs the xconnection */
        {
            /* This function is going to program the PIDs in the demux and save the
            partial PMT using the HDI with the information extracted from favourite
            language, subtitles, etc */
            SelectStreamsForStreaming(pcons->pcc->xconnection);

            if((pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
               (pcons->pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
            {
                (void)SendPMTToClientVerticalDevice(pcons->pcc->xconnection);
            }
            else if((pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)
                ||(pcons->pcc->conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK))
            {
                /* Live to Horizontal case PMT update is not handled right now */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerNotifyNewPmt", "PMT Update Not Handled for XCON TYPE: %d XCON %d",
                pcons->pcc->conn_type,pcons->pcc->xconnection));
#if 0
                status = HDISHIM_SetPATPMTHandle(pcons->pcc->xconnection);
#endif /* 0 */
            }

            /* Notify Verifier through CASM to enable authorisation */
            UpdateCaSystem(pcons->pcc->xconnection);
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerCARun
 *  Description   : Called when CASM (Verifier) enables the decoding of some
 *                  stream.
 *                  We only start recording after we have received the required
 *                  number of notifications.
 *
 *  Parameters    :
 *            XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *            None
 *  Returns       :
 *            OK
 *
 ******************************************************************************/
static STATUS XCNetworkConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_NETWORK_CONSUMER * pfc = (XC_NETWORK_CONSUMER *)pcons;
    ULONG i;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;
    STATUS status;
    XCONN_RUN_RESULT run_result = XCONN_RUN_RESULT_OKAY;
    TAG file_tag;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCARun",
                       "pcons->pcc->state:%d; xconn:%d",pcons->pcc->state, pcons->pcc->xconnection ));

    /*For XCONNTYPE_PLAY_DRM_TO_NETWORK, we have called OpenPlay from producer. This is needed as MS will notify playback PMT  after
          calling PrepareItem from Openplay flow.HDIStartPlay is called after authorisation and StopPlay is also called from NetworkConsumerStop.
          This will be re-factored later to call open, start and stop from either producer or consumer.(ULive02398257)*/
    if((FALSE == pcons->pcc->drm_licenseinfo_set)&&(XCONNTYPE_PLAY_DRM_TO_NETWORK == pcons->pcc->conn_type))
    {
        if(FALSE == pcons->pcc->drm_licenseinfo_set)
        {
            status = VGSS_SetDRMLicenseId(pcons->pcc->xconnection);
            pcons->pcc->drm_licenseinfo_set = TRUE;
        }
        status = PlbGetFileTag(pcons->pcc->xconnection, &file_tag);
        status = HDIStartPlayXt(file_tag);

        if(OK != status)
        {
            run_result = XCONN_RUN_RESULT_ERROR_UNKNOWN;
        }

#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
            {
                (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, run_result);
            }
        }
#else
        if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
        {
            (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, run_result);
        }
#endif
    }
    else
    {

        if (pcons->pcc->state == XC_WAITING_CA)
        {
            /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT */
            for (i=0; pfc->elementary_pid_list[i] != NOT_PRESENT; i++)
            {
                if (pfc->elementary_pid_list[i] == elementary_pid)
                {
                    XCGetLock();
                    /*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
                    CLEAR_BIT(pfc->es_ca_not_authorised[(i / (sizeof(ULONG) * BITS_IN_BYTE))], (i % (sizeof(ULONG) * BITS_IN_BYTE)));
                    XCFreeLock();
                    break;
                }
            }

            /*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
            for(i = 0; i < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE; i++)
            {
                if(pfc->es_ca_not_authorised[i])
                {
                    b_es_ca_not_authorised = TRUE;
                }
            }

            if (!b_es_ca_not_authorised) /* all elementary streams authorised */
            {
                MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 20", "XCNetworkConsumerCARun called for Xconnection %u", pcons->pcc->xconnection));

                VGSS_SetDRMLicenseId(pcons->pcc->xconnection);


                if((pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || (pcons->pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
                {
                    VGSS_UpdateLicenseData(pcons->pcc->xconnection);
                }

                STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCARun",
                                               "Calling HDIStartPlayXt Xconn %d", pcons->pcc->xconnection));

                MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 23-1", "Calling HDIStartPlayXt for Xconnection %u", pcons->pcc->xconnection));

                if(pcons->pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
                {
                    status = PlbGetFileTag(pcons->pcc->xconnection, &file_tag);
                    PlbNewCAServiceStatus(pcons->pcc->xconnection, SERVICE_AUTHORISED);
                }
                else if(pcons->pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)
                {
                    file_tag = pfc->open_play_tag;
                }
                status = HDIStartPlayXt(file_tag);

                MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 23-2", "HDIStartPlayXt called for Xconnection %u, status is %d",pcons->pcc->xconnection, status));
                STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCARun",
                                               "HDIStartPlayXt Xconn %d; status:%d", pcons->pcc->xconnection, status));

                if (OK == status)
                {
                    XCGetLock();
                    pcons->pcc->state = XC_RUNNING;
                    XCFreeLock();

                    /* Notify the PSC that the xconnection is running */
                    if (pcons->pcc->notify_client)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCARun", "Notify running %d", pcons->pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                        for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                        {
                            if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                            {
                                (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                            }
                        }
#else
                        if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                        }
#endif
                    }
                }
                else
                {
                    /* Notify the PSC that there was an error starting recording */
                    if (pcons->pcc->notify_client)
                    {
#ifdef ENABLE_MHC_SUPPORT
                        for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                        {
                            if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                            {
                                (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_START_RECORD_FAIL);
                            }
                        }
#else
                        if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_START_RECORD_FAIL);
                        }
#endif
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCARun", "Notify error start file %d", pcons->pcc->xconnection));
                    }
                }
            }
        }
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerCAStop
 *  Description   : Called when CASM (Verifier) disables the decoding of some
 *                  stream.
 *                  If we have received at least one start notification then
 *                  call XCNetworkConsumerCARun.
 *                  Otherwise, merely decrement the notification count.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS XCNetworkConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_NETWORK_CONSUMER * pfc = (XC_NETWORK_CONSUMER *)pcons;
    ULONG i;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;


    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCAStop","XCONN_DBG - at[%u] XCNetworkConsumerCAStop", OSTimeGet() ));

    /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT */

    for (i=0; pfc->elementary_pid_list[i] != NOT_PRESENT; i++)
    {
        if (pfc->elementary_pid_list[i] == elementary_pid)
        {
            XCGetLock();
            /*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
            SET_BIT(pfc->es_ca_not_authorised[(i / (sizeof(ULONG) * BITS_IN_BYTE))], (i % (sizeof(ULONG) * BITS_IN_BYTE)));
            XCFreeLock();
            break;
        }
    }

    /*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
    for(i = 0; i < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE; i++)
    {
        if(pfc->es_ca_not_authorised[i])
        {
            b_es_ca_not_authorised = TRUE;
        }
    }

    /* Stop xconnection if any of the elementary streams is not authorised */
    if (b_es_ca_not_authorised)
    {
        if (pcons->pcc->state == XC_RUNNING)
        {
            /*For live streaming to vertical device do not stop xconn, otherwise http connection shall be closed*/
            if(pcons->pcc->conn_type != XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)
            {
                XCStopXconnection(pcons->pcc, XC_ESTABLISHED);
            }

            if (pcons->pcc->notify_client)
            {
                /* Notify PSC that the xconnection has been stopped due to CA */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCAStop", "Notify (stop) warning CA %d", pcons->pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                       (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_WARN_CA);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_WARN_CA);
                }
#endif
                /* Notify PSC that from Core point of view, the xconn is again ready to run */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCAStop", "Notify Connected %d", pcons->pcc->xconnection));
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                       (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                }
#endif
            }
        }
        else if (pcons->pcc->state == XC_WAITING_CA)
        {
            if (pcons->pcc->notify_client)
            {
                  XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerCAStop", "Notify (running) warning CA %d", pcons->pcc->xconnection));
                /* Notify PSC that the xconnection is not running OK due to CA */
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    /* Notify PSC that the xconnection is not running OK due to CA */
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_WARN_CA);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_WARN_CA);
                }
#endif
            }
        }
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerOpenPlay
 *  Description   : Post event to record task to open file
 *
 *  Parameters    :
 *                  XC_CONSUMER * pcons
 *  Changes       :
 *                  None
 *  Returns       :
 *                  OK
 *                  NOT_OK
 *
 ******************************************************************************/
static STATUS XCNetworkConsumerOpenPlay(XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;

    switch(pcons->pcc->conn_type)
    {
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        {
            status = NetworkConsumerOpenPlayForLiveToVerticalDevice(pcons);
        }
        break;

        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
        {
            status = NetworkConsumerOpenPlayForLiveToHorizontalDevice(pcons);
        }
        break;

        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
        {
            status = OK;
        }
        break;

        default:
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"XCNetworkConsumerOpenPlay", "Not Expected %d", pcons->pcc->xconnection));
        }
        break;
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : NetworkConsumerOpenPlayForLiveToVerticalDevice
 *  Description   : Call SHIM Open Play for Live to Vertical device
 *
 *  Parameters    :
 *                  XC_CONSUMER * pcons
 *  Changes       :
 *                  None
 *  Returns       :
 *                  OK
 *                  NOT_OK
 *
 ******************************************************************************/
static STATUS NetworkConsumerOpenPlayForLiveToVerticalDevice(XC_CONSUMER *pcons)
{
    SHIM_OPEN_PARAMS params;
    XC_NETWORK_CONSUMER *pfc = (XC_NETWORK_CONSUMER *)pcons;
    STATUS status;
    CONTEXT *streaming_context = NULL;
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE *remote_device;
    ULONG client_id;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToVerticalDevice",
                                    "context_id %d\n",
                                    pcons->pcc->dest_cfg.type.context.context_id));

    status = CONTEXT_GetContextByID(
                        pcons->pcc->dest_cfg.type.context.context_id,
                        &streaming_context);
    if(status == OK)
    {
        client_id = streaming_context->player_context.param.streaming.client_id;
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        status = SVM_ClientGetInfo(client_id, &client_params);
        STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToVerticalDevice",
                                        "SVM_ClientGetInfo remote device id %d status %d\n",
                                        client_params.params.remote_device_id,
                                        status));

        status = SVM_GetRemoteDeviceInfo(client_params.params.remote_device_id, &remote_device);
        STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToVerticalDevice",
                                        "SVM_ClientGetInfo dev_ip %s dev_name %s status %d\n",
                                        remote_device->dev_ip,
                                        remote_device->dev_name,
                                        status));

        params.open_params.live2net_params.unique_device_name = (UBYTE*)&remote_device->dev_name[0];

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID;
        status = SVM_ClientGetInfo(client_id, &client_params);
        STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToVerticalDevice",
                                        "SVM_ClientGetInfo cm_id %d status %d\n",
                                        client_params.params.cm_id,
                                        status));
        params.open_params.live2net_params.connection_manager_id = client_params.params.cm_id;

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER;
        status = SVM_ClientGetInfo(client_id, &client_params);
        STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToVerticalDevice",
                                        "SVM_ClientGetInfo http_req_identifier %d status %d\n",
                                        client_params.params.http_request_identifier,
                                        status));
        params.open_params.live2net_params.http_request_id = client_params.params.http_request_identifier;

        params.type = SHIM_PLAYER_TYPE_LIVE_TO_NETWORK;

        status = HDISHIM_OpenPlayXt(pcons->pcc->xconnection, &params, (TAG *)(&(pfc->open_play_tag)));
        MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 15", "HDISHIM_OpenPlayXt called for Xconnection %u", pcons->pcc->xconnection));
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : NetworkConsumerOpenPlayForLiveToHorizontalDevice
 *  Description   : Call SHIM Open Play for Live to Horizontal device
 *
 *  Parameters    :
 *                  XC_CONSUMER * pcons
 *  Changes       :
 *                  None
 *  Returns       :
 *                  OK
 *                  NOT_OK
 *
 ******************************************************************************/
static STATUS NetworkConsumerOpenPlayForLiveToHorizontalDevice(XC_CONSUMER *pcons)
{
    SHIM_OPEN_PARAMS params;
    XC_NETWORK_CONSUMER *pfc = (XC_NETWORK_CONSUMER *)pcons;
    STATUS status;
    CONTEXT *streaming_context = NULL;
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE *remote_device;
    ULONG client_id;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToHorizontalDevice",
                                    "context_id %d\n",
                                    pcons->pcc->dest_cfg.type.context.context_id));

    status = CONTEXT_GetContextByID(
                        pcons->pcc->dest_cfg.type.context.context_id,
                        &streaming_context);
    if(status == OK)
    {
        client_id = streaming_context->player_context.param.streaming.client_id;
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        status = SVM_ClientGetInfo(client_id, &client_params);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToHorizontalDevice",
                                        "SVM_ClientGetInfo remote device id %d status %d\n",
                                        client_params.params.remote_device_id,
                                        status));

        status = SVM_GetRemoteDeviceInfo(client_params.params.remote_device_id, &remote_device);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToHorizontalDevice",
                                        "SVM_GetRemoteDeviceInfo dev_ip %s dev_name %s status %d\n",
                                        remote_device->dev_ip,
                                        remote_device->dev_name,
                                        status));

        params.open_params.live2_horizontal_client_params.client_address = (UBYTE*)&remote_device->dev_ip[0];

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;
        status = SVM_ClientGetInfo(client_id, &client_params);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "NetworkConsumerOpenPlayForLiveToHorizontalDevice",
                                        "SVM_ClientGetInfo content uri %s status %d\n",
                                        client_params.params.content_uri,
                                        status));
        params.open_params.live2_horizontal_client_params.content_url = (UBYTE*)client_params.params.content_uri;

        params.type = SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT;

        status = HDISHIM_OpenPlayXt(pcons->pcc->xconnection, &params, (TAG *)(&(pfc->open_play_tag)));
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "NetworkConsumerOpenPlayForLiveToHorizontalDevice",
                            "HDISHIM_OpenPlayXt called for Xconnection %u", pcons->pcc->xconnection));

    }

    return(status);
}




/*******************************************************************************
 *
 *  Function Name : XCNetworkConsumerGetCompInfo
 *  Description   : Get status and PID of given component (XTV only)
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons IN
 *          MW_XSTREAM_TYPE psc_stream_type IN
 *          COMPONENT_STATUS *comp_status OUT
 *          USHORT *pid OUT
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS XCNetworkConsumerGetCompInfo(XC_CONSUMER * pcons,
            MW_XSTREAM_TYPE psc_stream_type, COMPONENT_STATUS *comp_status, USHORT *pid)
{
    /* Nothing to be handled */

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : SelectStreamsForStreaming
 *  Description   : This function will compare a PMT associated with this
 *                : COREconnection with the favourite values recorded in NVRam,
 *                : if matches are found the favourite languages will be
 *                : selected for recording, and the demultiplexer informed to
 *                : record only these PID's. Where the function comes across an
 *                : unknown descriptor in the PMT it will record this PID too.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SelectStreamsForStreaming(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type;

    XCGetXconnType(xconnection, &xconn_type);

    if((xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
       (xconn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))
    {
        status = SelectStreamsForLiveStreaming(xconnection);
    }
    else if((xconn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK) || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
    {
        /*As of now this function called to populate es pid list from PMT, later we can add logic to chose specific ES pids for streaming */
        status = SelectStreamsForRecordedContentStreaming(xconnection);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"SelectStreamsForStreaming", "xconn_type %d not supported", xconn_type));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SelectStreamsForRecordedContentStreaming
 *  Description   : As of now, this function will call UpdateEsPidListFromPMT to parse cached PMT and
 *                       update the es pid list in consumer structure.It also caches the PMT tag & version
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SelectStreamsForRecordedContentStreaming(XCONNECTION xconnection)
{

    UBYTE *p_saved_pmt;
    UBYTE *p_full_pmt = NULL;
    UBYTE new_pmt_version = INVALID_PMT_VERSION;
    UBYTE saved_pmt_version = INVALID_PMT_VERSION;
    STATUS status;
    CORE_CONNECTION *pcc;
    USHORT service_id;
    PRODUCER_CLASS *prod_class;
    MEMORY_TAG saved_pmt_tag = NULL;
    USHORT actual_full_pmt_size;
    DB_ACCESS_CONTROL access;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectStreamsForRecordedContentStreaming",
                        "XCONN_DBG - at[%u] xconnection %d",
                        OSTimeGet(),
                        xconnection));

    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        /* we can assume that the PMT is its max size, if it is bigger wee can deal with this case later */
        /* request memory to copy the PMT to */

        /* Extract current service_id from CORE_CONNECTION */
        service_id = XCGetServiceId(pcc);

        /* Lock PMT and get pointer */
        status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
        if(OK == status)
        {
            status = (*(prod_class->lock_pmt))(xconnection, &p_full_pmt, &access, service_id);
        }

        if ((p_full_pmt != NULL) && (status == OK))
        {
            new_pmt_version = ExtractPmtVersion(p_full_pmt);

            GetStreamingPMTVersionByXconnection(xconnection, &saved_pmt_version);

            if(new_pmt_version != saved_pmt_version)
            {
                /* we have locked the PMT from section memory to a
                            local buffer */
                if(CMIMemoryRequest(&saved_pmt_tag, 0, MAX_PMT_SIZE) == OK)
                {
                    if(CMIMemoryLock(saved_pmt_tag, (void **)&p_saved_pmt) == OK)
                    {
                       actual_full_pmt_size = ExtractPmtSectionSize(p_full_pmt);
                       memcpy((char *)p_saved_pmt, p_full_pmt, actual_full_pmt_size);
                       UpdateEsPidListFromPMT(p_saved_pmt,xconnection);
                       (void)SetStreamingPMTVersionByXconnection(xconnection,new_pmt_version);
                       status = SetStreamingPmtTagByXconnection( pcc->xconnection, (void*)saved_pmt_tag);
                       CMIMemoryUnlock(saved_pmt_tag);
                    }
                    else
                    {
                       (void)CMIMemoryRelease(&saved_pmt_tag);
                    }
                }
            }
             /* Free PMT */
        (*(prod_class->unlock_pmt))(xconnection, &access);
        }
    }
	 return(status);
}



/*******************************************************************************
 *
 *  Function Name : SelectStreamsForLiveStreaming
 *  Description   : This function will compare a PMT associated with this
 *                : COREconnection with the favourite values recorded in NVRam,
 *                : if matches are found the favourite languages will be
 *                : selected for recording, and the demultiplexer informed to
 *                : record only these PID's. Where the function comes across an
 *                : unknown descriptor in the PMT it will record this PID too.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SelectStreamsForLiveStreaming(XCONNECTION xconnection)
{
    ESDESC desc_to_record[MAX_NUMBER_OF_ES_PIDS] = {{0}};
    ESDESC *es_desc = &desc_to_record[0];
    XTVSTREAM_INFO  multi_stream[MAX_NUMBER_OF_ES_PIDS];
    CURRENT_STREAM_INFO xtv_stream = {&multi_stream[0], 0};
    PMT_RECORD_STREAM_INFO   rec_stream = {&desc_to_record[0], &xtv_stream};
    PRODUCER_CLASS *prod_class;
    MEMORY_TAG partial_pmt_tag = NULL;
    BOOLEAN release_pmt_tag = TRUE;
    USHORT bytes_processed_partial_pmt = 0;
    USHORT bytes_processed_full_pmt = 0;
    USHORT outer_loop_length;
    USHORT actual_full_pmt_size;
    UBYTE *p_partial_pmt;
    UBYTE *p_full_pmt = NULL;
    UBYTE new_pmt_version = INVALID_PMT_VERSION;
    UBYTE saved_pmt_version = INVALID_PMT_VERSION;
    STATUS status;
    CORE_CONNECTION *pcc;
    DB_ACCESS_CONTROL access;
    UBYTE service_type = SRVC_TYPE_DIGITAL_TV;
    SERVICE_REF  service_ref = {0};
    USHORT service_id;
    USHORT i;
    UBYTE rec_es_array_idx = 0;
    UBYTE rec_es_array_size = 0;
    USHORT pcr_pid = 0;
    USHORT number_of_pids_with_pcr = 0;
    USHORT number_of_pids_without_pcr = 0;
#ifdef ENABLE_LIVESTREAMING_WITH_PAT_PMT
    USHORT pmt_pid =0;
#endif  /*ENABLE_LIVESTREAMING_WITH_PAT_PMT*/


    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectStreamsForLiveStreaming",
                        "XCONN_DBG - at[%u] xconnection %d",
                        OSTimeGet(),
                        xconnection));

    status = XCGetCoreConnection(xconnection, &pcc);

    XCGetCurrentServiceRef(xconnection,&service_ref);
    GetServiceType(&service_ref, &service_type);

    if (status == OK)
    {
        /* we can assume that the PMT is its max size, if it is bigger wee can deal with this case later */
        /* request memory to copy the PMT to */

        /* Extract current service_id from CORE_CONNECTION */
        service_id = XCGetServiceId(pcc);

        /* Lock PMT and get pointer */
        status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
        if(OK == status)
        {
            status = (*(prod_class->lock_pmt))(xconnection, &p_full_pmt, &access, service_id);
        }

        if ((p_full_pmt != NULL) && (status == OK))
        {
            new_pmt_version = ExtractPmtVersion(p_full_pmt);

            GetStreamingPMTVersionByXconnection(xconnection, &saved_pmt_version);

            if(new_pmt_version != saved_pmt_version)
            {
                /* we have locked the PMT from section memory to a
                local buffer, now we can create the a buffer for
                the partial pmt */
                if(CMIMemoryRequest(&partial_pmt_tag, 0, MAX_PMT_SIZE) == OK)
                {
                    if(CMIMemoryLock(partial_pmt_tag, (void **)&p_partial_pmt) == OK)
                    {
                        /* Copy the PMT header and program information loop */
                        CopyPmtDataBeforeDescriptors(p_partial_pmt, p_full_pmt,
                        &bytes_processed_full_pmt, &outer_loop_length);

                        /* the bytes processed are the same at this point */
                        bytes_processed_partial_pmt = bytes_processed_full_pmt;

                        /* get the actual size of the PMT section */
                        actual_full_pmt_size = ExtractPmtSectionSize(p_full_pmt);

                        /* PCR Pid to be streamed to IPC, so get it */
                        pcr_pid = ExtractRecordingPcrPid(p_full_pmt);

                        /* now we can process the inner pmt loop */
                        /* we have a buffer for the partial pmt */
                        ProcessPmtForRecordedDescriptors(
                                                xconnection,
                                                p_partial_pmt,
                                                p_full_pmt,
                                                actual_full_pmt_size,
                                                &rec_stream,
                                                &bytes_processed_partial_pmt,
                                                service_type);

                        /* Generate the correct section length in the
                        partial pmt by passing the total section length */
                        bytes_processed_partial_pmt += LEN_CRC;
                        CorrectNewSectionLength(p_partial_pmt, (USHORT)(bytes_processed_partial_pmt));

                        /* Generate a new CRC for the partial PMT */
                        if(AddCrcToBuffer(p_partial_pmt) == TRUE)
                        {
                            (void)SetStreamingPMTVersionByXconnection(xconnection,new_pmt_version);
                            status = SetStreamingPmtTagByXconnection( pcc->xconnection, (void*)partial_pmt_tag );
                            release_pmt_tag = FALSE;

                            number_of_pids_without_pcr = NumOfPids(es_desc);

                            /* If pid value is greater than 0x1ffe then we can not add it to remux pid list */
                            if(pcr_pid <= MAX_VALID_PCR)
                            {
                                /* PCR Pid to be streamed to IPC, so add it to remux pid list */
                                desc_to_record[number_of_pids_without_pcr].es_pid = pcr_pid;
                                desc_to_record[number_of_pids_without_pcr].type = ESD_PCR;

                                /* Increment 1 as PCR is added into the list */
                                number_of_pids_with_pcr = number_of_pids_without_pcr+1;
                            }
                            else
                            {
                                STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SelectStreamsForLiveStreaming",
                                    "PCR Pid out of range so not adding to remux pid list xconnection %d pcr_pid %d",
                                    xconnection,
                                    pcr_pid));

                                number_of_pids_with_pcr = number_of_pids_without_pcr;
                            }
                            /*This is for CD support for MGW profile,we need to stream PAT PMT additionally in live to vertical streaming
                                Need to handle differently when move to live horizontal*/
#ifdef ENABLE_LIVESTREAMING_WITH_PAT_PMT
                            /*Add PAT */
                            desc_to_record[number_of_pids_with_pcr].es_pid = 0;
                            desc_to_record[number_of_pids_with_pcr].type = ESD_PRIVATE_DATA;
                            number_of_pids_with_pcr++;

                            /*Add PMT */
                            ExtractServicePmtPID(service_id, &pmt_pid,xconnection);
                            desc_to_record[number_of_pids_with_pcr].es_pid = pmt_pid;
                            desc_to_record[number_of_pids_with_pcr].type = ESD_PRIVATE_DATA;
                            number_of_pids_with_pcr++;
#endif  /*ENABLE_LIVESTREAMING_WITH_PAT_PMT*/

                            /* CR 1273069 - IP PVR - Demux Sharing support */
                            status = SetConsumerPids  ( pcc->pdemux->demux_device.dev_no, pcc->xconnection,
                                                        number_of_pids_with_pcr, &desc_to_record[0]);

                            STREAM_TO_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForLiveStreaming", "SetConsumerPids returns %d, num pids %d", status, number_of_pids_with_pcr));
                        }
                        CMIMemoryUnlock(partial_pmt_tag);
                    }

                    if(TRUE == release_pmt_tag)
                    {
                        (void)CMIMemoryRelease(&partial_pmt_tag);
                    }
                }


                XCGetLock();

                /* Update list of PIDs in file consumer structure */
                ((XC_NETWORK_CONSUMER *)pcc->pcons)->video_recorded = (UBYTE)FALSE;

                /* we don't need to give PCR to verifier for authorisation so don't store PCR Pid in the list */
                for (i=0; ( (i < number_of_pids_without_pcr) && ( i < MAX_NUMBER_OF_ES_PIDS ) ); i++)
                {
                    if (i < (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                    {
                        ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = desc_to_record[i].es_pid;
                    }
                    if (   (desc_to_record[i].type == ESD_VIDEO)
                        || (desc_to_record[i].type == ESD_VIDEO_MPEG4)
                        )
                    {
                        /* check if this event has video */
                        if ((((XC_NETWORK_CONSUMER *)pcc->pcons)->video_recorded != (UBYTE)TRUE) &&
                                (i >= (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1)))
                        {
                            ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM - 2] = desc_to_record[i].es_pid;
                        }
                        ((XC_NETWORK_CONSUMER *)pcc->pcons)->video_recorded = (UBYTE)TRUE;
                    }
                }

                /* While terminating the list - check if index has gone beyond boundary */
                if (i > (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                {
                    i = MAX_ELEMENTARY_PID_LIST_TO_CASM - 1;
                }

                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT as Termination*/
                ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = NOT_PRESENT;    /* terminate list */

                rec_es_array_size = (i/(sizeof(ULONG) * BITS_IN_BYTE));

                /* Initialise all pids as not authorised */
                while((rec_es_array_idx < rec_es_array_size) && (rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE))
                {
                    /* Setting of 1 in all bits of current index of array to make as not authorised */
                    ((XC_NETWORK_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx++] = (ULONG)(-1);
                 }

                if(rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE)
                {
                    ((XC_NETWORK_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx] = (1 << (i % (sizeof(ULONG) * BITS_IN_BYTE))) - 1;
                }

                XCFreeLock();
            }
        }

        /* Free PMT */
        (*(prod_class->unlock_pmt))(xconnection, &access);

    } /* End if status XCGetCoreConnection */
    else /* xconnection invalid */
    {
        status = NOT_OK;
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SelectStreamsForLiveStreaming",
                        "Status [%d] xconnection %d",
                        status,
                        xconnection));
    return (status);
}


/****************************************************************************
 *
 *  Function Name : GetStreamingPMTVersionByXconnection
 *  Description   : Returns version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection
 *                      OUT: *pmt_version
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/
static STATUS GetStreamingPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version)
{
    STATUS status = NOT_OK;
    int i;

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == xconnection)
        {
            *pmt_version = streaming_pmt[i].saved_pmt_version;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetStreamingPMTVersionByXconnection",
                       "XCONN:%u PMT:%x status:%d",xconnection, *pmt_version, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetStreamingPMTVersionByXconnection
 *  Description   : Sets version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection, pmt_version
 *  Changes       : saved_pmt_version
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/

static STATUS SetStreamingPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version)
{
    STATUS status = NOT_OK;
    int i;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStreamingPMTVersionByXconnection",
                       "XCONN:%u PMT:%x",xconnection,pmt_version));

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == xconnection)
        {
            streaming_pmt[i].saved_pmt_version = pmt_version;
            status = OK;
            break;
        }
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetStreamingPmtTagByXconnection
 *  Description   : Sets the PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : streaming_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in streaming_pmt[] .
 *
 ******************************************************************************/
static STATUS SetStreamingPmtTagByXconnection(XCONNECTION xconnection, void* tag )
{
    int i;
    STATUS status = NOT_OK;
    MEMORY_TAG mem_tag = NULL;

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == xconnection)
        {
            if ( streaming_pmt[i].pmt_tag != NULL )
            {
                XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStreamingPmtTagByXconnection",
                       "Freed: XCONN:%u; PMT:%x",xconnection, streaming_pmt[i].pmt_tag ));
                /* Store it locally and free it after XCFreeLock */
                mem_tag = streaming_pmt[i].pmt_tag;
            }
            XCGetLock();
            streaming_pmt[i].pmt_tag = (MEMORY_TAG)tag;
            XCFreeLock();

            if (mem_tag != NULL)
            {
                (void)CMIMemoryRelease (&mem_tag);
            }

            status = OK;
            break;
        }
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStreamingPmtTagByXconnection",
                       "XCONN:%u PMT:%x status %d",xconnection, tag, status ));

    return(status);
}


/****************************************************************************
 *
 *  Function Name : GetStreamingPmtTagByXconnection
 *  Description   : Gets the stored PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : streaming_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in streaming_pmt[] .
 *
 ******************************************************************************/
static STATUS GetStreamingPmtTagByXconnection(XCONNECTION xconnection, void** tag )
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == xconnection)
        {
            *tag = streaming_pmt[i].pmt_tag;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetStreamingPmtTagByXconnection",
                       "XCONN:%u PMT:%x status:%d",xconnection, *tag, status ));

    return(status);
}


/****************************************************************************
 *
 *  Function Name : GetStreamingPmtTagByXconnection
 *  Description   : Gets the stored PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : streaming_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in streaming_pmt[] .
 *
 ******************************************************************************/
static STATUS GetStreamingPmtDataByXconnection(XCONNECTION xconnection, UBYTE *pmt_data, USHORT *pmt_length)
{
    STATUS status = NOT_OK;
    MEMORY_TAG pmt_tag = NULL;
    UBYTE *pmt_section_data = NULL;
    USHORT pmt_section_length;

    /* This function is called from MS Context so use XCGetLock so that servmon will not free the PMT memory */
    XCGetLock();

    if ((GetStreamingPmtTagByXconnection(xconnection, ((void**)&pmt_tag)) == OK) &&
        (pmt_tag != NULL))
    {
        if(CMIMemoryLock(pmt_tag, (void**)&pmt_section_data) == OK)
        {
            pmt_section_length = GET_SECTION_LENGTH(pmt_section_data);
            pmt_section_length += 3; /* To account for table_id & section length fields */

            memcpy((char *)pmt_data, pmt_section_data, pmt_section_length);
            *pmt_length = pmt_section_length;

            status = OK;

            CMIMemoryUnlock(pmt_tag);
        }
        else
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetStreamingPmtDataByXconnection",
                              "CMIMemoryLock failed for PMT tag; xconn:%d", xconnection ));
        }
    }
    else
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetStreamingPmtDataByXconnection",
                          "GetStreamingPmtTagByXconnection failed: xconn:%d", xconnection ));
    }

    XCFreeLock();

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetStreamingXconnection
 *  Description   : Stores xconnection no & initialises save PMT version in streaming_pmt[] .
 *
 *  Parameters    : IN: xconnection
 *  Changes       : streaming_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in streaming_pmt[] .
 *
 ******************************************************************************/

STATUS SetStreamingXconnection(XCONNECTION xconnection)
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == XCONNECTION_INVALID)
        {
            streaming_pmt[i].xconnection        = xconnection;
            streaming_pmt[i].saved_pmt_version  = INVALID_PMT_VERSION;
            streaming_pmt[i].pmt_tag            = NULL;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetStreamingXconnection",
                       "xconnection:%d status:%d", xconnection, status ));

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ClearStreamingXconnection
 *  Description   : Clears xconnection no & saved PMT version in streaming_pmt[] .
 *
 *  Parameters    : IN: xconnection
 *  Changes       : streaming_pmt
 *  Returns       : OK:
 *                  NOT_OK: no match available for the xconnection in streaming_pmt[] .
 *
 ******************************************************************************/

STATUS ClearStreamingXconnection(XCONNECTION xconnection)
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_NETWORK_CONSUMERS; i++)
    {
        if (streaming_pmt[i].xconnection == xconnection)
        {
            XCGetLock();
            streaming_pmt[i].xconnection = XCONNECTION_INVALID;
            streaming_pmt[i].saved_pmt_version = INVALID_PMT_VERSION;
            if ( streaming_pmt[i].pmt_tag != NULL )
            {
                XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearStreamingXconnection",
                                   "XCONN:%u PMT:%x",xconnection, streaming_pmt[i].pmt_tag ));
                (void)CMIMemoryRelease(&(streaming_pmt[i].pmt_tag));
                streaming_pmt[i].pmt_tag = NULL;
            }
            status = OK;
            XCFreeLock();
            break;
        }
    }

    /*To be removed once PAT PMT update is handled */
    ClearPATPMTSlotForHorizonatalDevice(xconnection);
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : NumOfPids
 *  Description   : This function will count the number of ES PID's found and
 *                : recorded for this partail PMT.
 *                    We are using PID=0xFFFF and Type=0x00 to set the end of the
 *                    PID list because type 0x00 is reserved and PID 0xFFFF is
 *                    not used by valid elementary streams.
 *
 *  Parameters    : ESDESC *es_desc         IN
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE NumOfPids(ESDESC *es_desc)
{
    UBYTE i = 0;

    /* count the number of pids in the array */
    while((es_desc->es_pid != 0xFFFF) &&
          (es_desc->type != 0x00))
    {
        es_desc++;
        i++;
    }
    return(i);
}

/*******************************************************************************
 *
 *  Function Name : SendPMTToClientVerticalDevice
 *  Description   : This function will send the PMT HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SendPMTToClientVerticalDevice(XCONNECTION xconnection)
{
    XCONNTYPE xconn_type;
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    UBYTE *pmt_data = NULL;
    MEMORY_TAG pmt_tag = NULL;
    USHORT pmt_length = 0;
    STATUS status = NOT_OK;

    XCGetXconnType(xconnection, &xconn_type);

    if((xconn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || (xconn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
    {
        CONTEXT_GetContextIDByXconnection(xconnection, &context_id);

        notification.event = HNSMS_SVM_EVENT_PMT_AQUIRED;
        notification.payload.pmt_update.context_id = context_id;

        if ((GetStreamingPmtTagByXconnection( xconnection, ((void**)&pmt_tag)) == OK) &&
            (pmt_tag != NULL))
        {
            if(CMIMemoryLock(pmt_tag, (void**)&pmt_data) == OK)
            {
                pmt_length = GET_SECTION_LENGTH(pmt_data);
                pmt_length += 3; /* To account for table_id & section length fields */

                notification.payload.pmt_update.pmt_data = pmt_data;
                notification.payload.pmt_update.pmt_size = pmt_length;

                STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendPMTToClientVerticalDevice",
                                  "xconnection %d context id %d, PMT size %d PMT ptr 0x%X",
                                  xconnection,
                                  context_id,
                                  pmt_length,
                                  pmt_data));

                status = HNSMS_SVMNotifications(&notification);

                CMIMemoryUnlock(pmt_tag);
            }
            else
            {
                STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendPMTToClientVerticalDevice",
                                  "CMIMemoryLock failed for PMT tag; xconn:%d", xconnection ));
            }

        }
        else
        {
            STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendPMTToClientVerticalDevice",
                              "GetStreamingPmtTagByXconnection failed: xconn:%d", xconnection ));
        }

    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SendPMTToClientVerticalDevice",
                            "xconnection %d xconn_type %d not supported",
                            xconnection,
                            xconn_type));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : GetClientVerticalDeviceSAC4SessionId
 *  Description   : This function will send the License Blob HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS GetClientVerticalDeviceSAC4SessionId(XCONNECTION xconnection, ULONG *drm_session_id)
{
    SVM_CLIENT_PARAMS client_params;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        XCGetLock();

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_DRM_SESSION_ID;
        if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
        {
            *drm_session_id = client_params.params.drm_session_id;
            ret_status = OK;
        }
        XCFreeLock();

        STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetClientVerticalDeviceSAC4SessionId",
                                      "xconnection %d drm_session_id %d",
                                      xconnection,
                                      *drm_session_id));
    }
    else
    {
        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetClientVerticalDeviceSAC4SessionId",
                          "CONTEXT_GetContextByXconnection Failed for xconnection %d",
                          xconnection));
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetClientHorizontalDeviceSAC4SessionId
 *  Description   : This function will send the License Blob HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS GetClientHorizontalDeviceSAC4SessionId(XCONNECTION xconnection, ULONG *drm_session_id)
{
    SVM_CLIENT_PARAMS client_params;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        XCGetLock();

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID;
        if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
        {
            *drm_session_id = client_params.params.drm_session_id;
            ret_status = OK;
        }
        XCFreeLock();

        STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetClientHorizontalDeviceSAC4SessionId",
                                      "xconnection %d drm_session_id %d",
                                      xconnection,
                                      *drm_session_id));
    }
    else
    {
        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetClientHorizontalDeviceSAC4SessionId",
                          "CONTEXT_GetContextByXconnection Failed for xconnection %d",
                          xconnection));
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SendLicenseDataToClientVerticalDevice
 *  Description   : This function will send the License Blob HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS SendLicenseDataToClientVerticalDevice(XCONNECTION xconnection, CA_DRM_LICENSE_INFO *drm_license_info)
{
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    status = CONTEXT_GetContextIDByXconnection(xconnection, &context_id);

    if(status == OK)
    {
        notification.event = HNSMS_SVM_EVENT_LICENSE_BLOB_AQUIRED;
        notification.payload.license_data_update.context_id = context_id;

        notification.payload.license_data_update.license_blob_size = drm_license_info->license_body_length;;
        notification.payload.license_data_update.license_blob = drm_license_info->p_license_body;
        notification.payload.license_data_update.license_id_size = drm_license_info->sublicense_index_length;
        notification.payload.license_data_update.license_id = drm_license_info->p_sublicense_index;;

        STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendLicenseDataToClientVerticalDevice",
                                      "xconnection %d context id %d, license_id_size %d license_id 0x%X license_blob_size %d license_blob 0x%X",
                                      xconnection,
                                      context_id,
                                      notification.payload.license_data_update.license_id_size,
                                      notification.payload.license_data_update.license_id,
                                      notification.payload.license_data_update.license_blob_size,
                                      notification.payload.license_data_update.license_blob));

        status = HNSMS_SVMNotifications(&notification);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SendLicenseDataToClientVerticalDevice",
                            "CONTEXT_GetContextIDByXconnection failed",
                            xconnection));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : SendParentalRatingToClientVerticalDevice
 *  Description      : This function will send the parenal rating to HNSM Server so that it
 *                : can be transferred to IP Client.
 *
 *  Parameters    : XCONNECTION connection       IN
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS SendParentalRatingToClientVerticalDevice(XCONNECTION xconnection, PL_MW_PARENTAL_RATING_INFO pr_info)
{
    CONTEXT_ID context_id;
    HNSMS_SVM_EVENT_NOTIFY notification;
    STATUS status = NOT_OK;

    status = CONTEXT_GetContextIDByXconnection(xconnection, &context_id);

    if(status == OK)
    {
        notification.event = HNSM_SVM_EVENT_PARENTAL_RATING;
        notification.payload.pr_update.context_id = context_id;

        notification.payload.pr_update.parental_rating = pr_info.parental_rating;

        STREAM_TO_VERTICAL_DEVICE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SendParentalRatingToClientVerticalDevice",
                                      "xconnection %d context id %d parental rating %ld",
                                      pr_info.xconnection,
                                      context_id,
                                      pr_info.parental_rating));

        status = HNSMS_SVMNotifications(&notification);
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "SendParentalRatingToClientVerticalDevice",
                            "CONTEXT_GetContextIDByXconnection failed",
                            xconnection));
    }

    return status;

}

/*******************************************************************************
*  Function Name : XCNetworkConsumerError
*  Description: Process file errors reported by drivers during
*                    live streaming. Those errors are reported via
*                    HDISHIM_EV_ERROR_XT and passed here from ActionXconnError
*  Parameters:
*  XC_CONSUMER * IN Pointer to the NW-consumer
*  HDISHIM_FILE_STATUS  IN Error reported by drivers
*  Returns: void
******************************************************************************/
static void XCNetworkConsumerError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    XCONN_CONNECT_RESULT xconn_result;
    XC_NETWORK_CONSUMER *pnc = (XC_NETWORK_CONSUMER *)pcons;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNetworkConsumerError", "Error (0x%x) for xconn:%d",
                        error,
                        pnc->cons.pcc->xconnection));

    switch(error)
    {
        /* Run time errors */
        case HDISHIM_WRITE_DELAY:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_WRITE_DELAY;
            break;

        case HDISHIM_CLIENT_CONNECTION_LOST:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_NETWORK;
            /*  If xconnection running, we have to stop it */
            break;

        /* HDIStartPlayXt failed errors.
         * Errors coming for HDIStartPlayXt, For Live Streamin HDIStartPlayXt
         * is not waiting MS Response for the MS_RunItem Call, So if Any Error
         * Happens for the MS_RunItem Calls it it handled Below.
         */
        case HDISHIM_CLIENT_CONNECTION_FAILED:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_NETWORK;
            /* If xconnection running, we have to stop it */
            break;

        case HDISHIM_CDI_ERROR:
        default:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;
            break;
    }

    if (pnc->cons.pcc->state > XC_ESTABLISHED)
    {
        XCStopXconnection(pnc->cons.pcc, XC_ESTABLISHED);
    }
    if (pnc->cons.pcc->notify_client)
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pnc->cons.pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pnc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                 (void)(*pnc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pnc->cons.pcc->xconnection, xconn_result);
            }
        }
#else
        if(NULL != (pnc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
             (void)(*pnc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pnc->cons.pcc->xconnection, xconn_result);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerError", "Notify Connect Error (0x%x) for xconn:%d xconn_result %d",
                            error,
                            pnc->cons.pcc->xconnection,
                            xconn_result));
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNetworkConsumerError", "Client handler is not available"));
    }
}


/*******************************************************************************
*  Function Name : XCNetworkConsumerHandleCADRMViewingProblem
*  Description   : Receives the live streaming viewing problem and sends it to
*                  client vertical device.
*
*  Parameters:
*  SVM_PL_CADRM_VIEWING_PROBLEM * IN CA DRM Viewing problem.
*  Returns: STATUS
******************************************************************************/
STATUS XCNetworkConsumerHandleCADRMViewingProblem(SVM_PL_CADRM_VIEWING_PROBLEM *problem)
{
    CA_ATTRIBUTE attribute;
    ULONG ca_card_status = 0;
    STATUS status = NOT_OK;

    if (CA_GetAttribute(CA_SMART_CARD_STATUS, &attribute) != NULL)
    {
        ca_card_status = (ULONG)attribute.ca_smart_card_status;
    }

    status = SendCADRMStatusToClientVerticalDevice( problem->xconnection,
                                                    problem->ca_viewing_problem,
                                                    problem->drm_license_status,
                                                    ca_card_status);

    return status;
}


/*******************************************************************************
*  Function Name : XCNetworkConsumerHandleCADRMFingerPrintInfo
*  Description   : Receives the Finger print information and sends it to
*                  client vertical device.
*
*  Parameters:
*  SVM_PL_CADRM_FINGER_PRINT_INFO * IN CA DRM Finger print.
*  Returns: STATUS
******************************************************************************/
STATUS XCNetworkConsumerHandleCADRMFingerPrintInfo(SVM_PL_CADRM_FINGER_PRINT_INFO *fp_info)
{
    STATUS status = NOT_OK;

    status = SendCADRMFingerPrintInfoToClientVerticalDevice(fp_info);
    return status;
}




/*
 * Added this code here becuase we have to remove this, this will be done when we bring PMT update handling.
 * currently MS is taking CORE Pointer which is not good, this should be changed like MS should pass allocated
 * memory pointer where core will copy the PAT and PMT section data, so what ever the variables added
 * below should be removed, we can directly copy the data present in streaming_pmt[].pmt_tag;
 */
#define MPEG2_TS_PSI_SECTION_MAX_LENGTH  (1024)
#define INVALID_PAT_PMT_SESSION_HANDLE (0xFFFF)

typedef struct _pat_pmt_for_horizontal_device_
    {
    XCONNECTION xconnection;
    UBYTE   pat[MPEG2_TS_PSI_SECTION_MAX_LENGTH];
    USHORT  pat_length;
    UBYTE   pmt[MPEG2_TS_PSI_SECTION_MAX_LENGTH];
    USHORT  pmt_length;
}PAT_PMT_FOR_HORIZONTAL_CLIENT;

PAT_PMT_FOR_HORIZONTAL_CLIENT pat_pmt_for_horizontal_device[MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS] = {0};

STATUS NetworkConsumerGetPatPmtForHorizontalDevice(XCONNECTION xconnection, SHIM_MS_PAT_AND_PMT *pat_pmt)
{
    XCONNTYPE xconn_type;
    STATUS status = NOT_OK;
    USHORT slot = INVALID_PAT_PMT_SESSION_HANDLE;
    SERVICE_REF service_ref = {0};
    USHORT serv_pmt_pid;

    status = XCGetXconnType(xconnection, &xconn_type);

    if (((xconn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)||(xconn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK)) &&\
        (INVALID_PAT_PMT_SESSION_HANDLE != (slot = GetFreePATPMTSlotForHorizontalDevice())))
    {
        pat_pmt_for_horizontal_device[slot].xconnection = xconnection;

         /* Not Expecting Failure */
        (void)XCGetCurrentServiceRef(xconnection, &service_ref);

        /* Not Expecting Failure */
        (void)GetServicePmtPID(service_ref.service_id, &serv_pmt_pid, pat_pmt_for_horizontal_device[slot].xconnection);

        if(xconn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK)
        {
            serv_pmt_pid = GetPmtPIDForContentStreaming(pat_pmt_for_horizontal_device[slot].xconnection);
        }

        /* Not Expecting Failure */
        (void)PSI_PAT_GenerateSptsPat(service_ref.transport_stream_id,
                                      service_ref.service_id,
                                      serv_pmt_pid,
                                      &pat_pmt_for_horizontal_device[slot].pat[0],
                                      &pat_pmt_for_horizontal_device[slot].pat_length);

        status = GetStreamingPmtDataByXconnection(xconnection,
                                                &pat_pmt_for_horizontal_device[slot].pmt[0],
                                                &pat_pmt_for_horizontal_device[slot].pmt_length);

        pat_pmt->pat = (char *)&pat_pmt_for_horizontal_device[slot].pat[0];
                pat_pmt->pat_size = pat_pmt_for_horizontal_device[slot].pat_length;
        pat_pmt->pmt = (char *)&pat_pmt_for_horizontal_device[slot].pmt[0];
                pat_pmt->pmt_size = pat_pmt_for_horizontal_device[slot].pmt_length;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "NetworkConsumerGetPatPmtForHorizontalDevice",
                        "get PAT PMT failed",
                        xconnection));
    }

    return status;
}

static USHORT GetFreePATPMTSlotForHorizontalDevice(void)
{
    USHORT idx = 0;
    USHORT slot = INVALID_PAT_PMT_SESSION_HANDLE;

    for (idx = 0; idx < MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS; idx++)
    {
        if (pat_pmt_for_horizontal_device[idx].xconnection == XCONNECTION_INVALID)
        {
            slot = idx;
            break;
        }
    }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetFreePATPMTSlotForHorizontalDevice",
          "slot %d ", slot));
    return slot;
}

static void ClearPATPMTSlotForHorizonatalDevice(XCONNECTION xconnection)
{
    USHORT idx = 0;
    STATUS status = NOT_OK;

        for (idx = 0; idx < MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS; idx++)
        {
            if (pat_pmt_for_horizontal_device[idx].xconnection == xconnection)
            {
                pat_pmt_for_horizontal_device[idx].xconnection = XCONNECTION_INVALID;
                memset(pat_pmt_for_horizontal_device[idx].pat, 00, MPEG2_TS_PSI_SECTION_MAX_LENGTH);
                memset(pat_pmt_for_horizontal_device[idx].pmt, 00, MPEG2_TS_PSI_SECTION_MAX_LENGTH);
                pat_pmt_for_horizontal_device[idx].pat_length = 0;
                pat_pmt_for_horizontal_device[idx].pmt_length = 0;
                status = OK;
                break;
            }
        }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ClearPATPMTSlotForHorizonatalDevice",
          "idx %d status %d", idx, status));
}

/*******************************************************************************
*  Function Name : GetPmtPIDForContentStreaming
*  Description   : Parse PMT section data  and return a pid value which is not used by any ES
*.......................As of now hard coded value is returned.
*
*  Parameters:
*  XCONNECTION xconn
*  Returns: USHORT pid
******************************************************************************/
static USHORT GetPmtPIDForContentStreaming(XCONNECTION xconn)
{
    return 0x1ffb; /*return hard coded pid value for now. The value 0x1ffb is used for ATSC metadata.
                                    So this will not be  assigned to any ES pids in PMT. Later we could add logic to parse
                                    PMT and ensure that the pid returnec is not used for any ES streams
                                    */

}
/*******************************************************************************
*  Function Name : UpdateEsPidListFromPMT
*  Description   : Receives the PMT section data  and assigns  list of es pids in consumer structure
*
*  Parameters:
*  UBYTE *section,XCONNECTION xconn
*  Returns: void
******************************************************************************/
static void UpdateEsPidListFromPMT(UBYTE *section,XCONNECTION xconn)
{
    USHORT              bits_processed = 0;
    PMT_HEADER          pmt_header;
    ES_LOOP_HEADER      es_header;
    CORE_CONNECTION     *pcc;
    STATUS status       = NOT_OK;
    UBYTE               i = 0;

    (void)ExtractPmtHeader(section, &bits_processed, &pmt_header);

    bits_processed = pmt_header.end_of_program_info;

    status = XCGetCoreConnection(xconn,&pcc);

    if(OK == status)
    {
        XCGetLock();
        while  ( bits_processed < pmt_header.end_of_section )
        {
            ExtractEsLoopHeader(section, &es_header, &bits_processed);
            ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = es_header.elementary_pid;
            i++;
            bits_processed = es_header.end_of_es_loop;
        }
        ((XC_NETWORK_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = NOT_PRESENT;
        XCFreeLock();
    }
}
#endif /* ENABLE_MEDIA_GATEWAY */


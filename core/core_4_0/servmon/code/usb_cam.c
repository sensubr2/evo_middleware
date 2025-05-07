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
*  Project Name         :  core_4_0
*  Task/Module Name :  Service Monitor (Core) (Servmon)
*  File Name              :  usb_cam.c
*  Author                   :  Ramesh Babu H
*  Originated              :  16-02-23
*
*  Description         :  This file contain the prototypes of public functions
*                              in module usbcam.c (usbcam consumer handling code).
*                         .
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.66  $$Author:   rababu2 $$Date:   Feb 16 2023 10:18:48  $
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "xtvtypes.h"
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdievent.h"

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

/* Intermodule includes*/
#include "tv_core.h"
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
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
#include "svmdrm.h"
#include "shim_ip.h"
#include "usbcamtask.h"
#include "usb_cam.h"
#include "dvb.h"
#include "api_cmm.h"
#include "si_nq.h"

#define MAX_PMT_SIZE                (1024)
#define SET_BIT(value, i) (value |= (1 << i))
#define CLEAR_BIT(value, i) (value &= ~(1 << i))
#define XC_MAX_NUM_USB_CAM_PMT_XCONN (1)
#define MAX_FILE_PATH                (128)
#define PMT_STORE_TMP_LOCATION "/tmp"
#define DEMUX_DEVICE_UNALLOCATED          (0xFF)
#define INVALID_DEVICE_NUM          0xFFFFFFFF
#ifndef MAX_USB_CAM_ECM_PIDS
#define MAX_USB_CAM_ECM_PIDS    (10)
#endif
#ifndef MAX_USB_CAM_EMM_PIDS
#define MAX_USB_CAM_EMM_PIDS    (10)
#endif

typedef struct usbcam_pmt
{
    XCONNECTION     xconnection;
    MEMORY_TAG      pmt_tag;
    BOOLEAN            is_metadata_copied;
    UBYTE                saved_pmt_version;
} USB_CAM_PMT;

typedef struct usbcam_ecm_data
{
    USHORT      ecm_pid;
    UBYTE       type;
} USBCAM_ECM_DATA;

USBCAM_ECM_DATA ecm_pid_usb_cam[MAX_USB_CAM_ECM_PIDS] = {{0}};
USHORT total_ecm_pid_count = 0;

USB_CAM_PMT usbcam_pmt[XC_MAX_NUM_USB_CAM_PMT_XCONN];

ESDESC desc_recorded[MAX_NUMBER_OF_ES_PIDS] = {{0}};
USHORT no_recorded_pids;

TAG usb_cam_tag;

/*****************************************************************************
        PRIVATE FUNCTION PROTOTYPES
******************************************************************************/
static STATUS UsbCamStartLive(XCONNECTION xconnection);
static STATUS UsbCamOpen(XC_CONSUMER *pcons);
static STATUS UsbCamStopLive(XCONNECTION xconnection);
static STATUS UsbCamCloseLive(XCONNECTION xconnection);
static STATUS SelectStreamsForUsbCam(XCONNECTION xconnection);
static STATUS FreeResourceForUsbCAM(XCONNECTION xconnection);
static UBYTE NumOfPids(ESDESC *es_desc);
static void AddEcmPidUsbCam(USHORT ca_pid, USHORT ca_pid_type);
static void ShortListEcmOuterLoopPidUsbCam(UBYTE *p_section, USHORT full_pmt_size);
static void ShortListEcmInnerLoopPidUsbCam(UBYTE *p_full_pmt,USHORT full_pmt_size,
                                             USHORT *bytes_processed_partial_pmt);


static STATUS GetUsbCamPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version);
static STATUS SetUsbCamPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version);
static STATUS SetUsbCamPmtTagByXconnection(XCONNECTION xconnection, void* tag );
static STATUS UpdateUsbCamMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag);
static HDI_STATUS HDISavePmtDatatoTmp (XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData);
static STATUS SaveUsbCamMetaDataToTmp( XCONNECTION xconnection );
static STATUS SetUsbCamXconnectionforPMT(XCONNECTION xconnection);
HDI_STATUS CoreResolveDemuxUsbCam (XCONNECTION xconnection, DEVICE_NO *demux_no);
HDI_STATUS CoreGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type);
BOOLEAN CoreIsUSBCAMLiveXConnection(XCONNECTION xconnection);

void UsbCamHandleXconnError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error)
{
    XCONN_CONNECT_RESULT xconn_result;
    XC_DECODER_CONSUMER *pnc = (XC_DECODER_CONSUMER*)pcons;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleXconnError","XCONN_DBG - at[%u] XCONNTYPE_USBCAM_LIVE_VIEWING", OSTimeGet() ));

    switch(error)
    {
        /* Run time errors */
        case HDISHIM_CREATE_FAILURE:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
            break;

        case HDISHIM_READ_ERROR:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
            /*  If xconnection running, we have to stop it */
            break;

        /* HDIStartPlayXt failed errors.
         * Errors coming for HDIStartPlayXt, For Live Streamin HDIStartPlayXt
         * is not waiting MS Response for the MS_RunItem Call, So if Any Error
         * Happens for the MS_RunItem Calls it it handled Below.
         */
        case HDISHIM_WRITE_ERROR:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
            /* If xconnection running, we have to stop it */
            break;

        case HDISHIM_CDI_ERROR:
        default:
            xconn_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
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
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleXconnError", "Notify Connect Error (0x%x) for xconn:%d xconn_result %d",
                            error,
                            pnc->cons.pcc->xconnection,
                            xconn_result));
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleXconnError", "Client handler is not available"));
    }
}


/*******************************************************************************
 *
 *  Function Name : UsbCamHandleOpenandSelectStream
 *  Description   : It only checks if the state-machine is in the correct
 *                state to be start the USB CAM. If everything is correct, it sends the
 *                notification of xconnection running to PSC.
 *
 *  Parameters    :
 *            XC_CONSUMER *: pointer to the consumer to be started.
 *  Changes       :
 *            None.
 *  Returns       :
 *            STATUS: notifying if decoder has been started properly.
 *
 ******************************************************************************/
STATUS UsbCamHandleOpenandSelectStream (XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleOpenandSelectStream",
                "pcons->pcc->dev_no_usbcam [%d]", pcons->pcc->dev_no_usbcam)); 

    if ((pcons->pcc->dev_no_usbcam != INVALID_DEVICE_NUM) && (UsbCamOpen(pcons) == OK))
    {
        /* This function is going to program the PIDs in the demux and save the
        partial PMT using the HDI with the information extracted from favourite
        language, subtitles, etc */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleOpenandSelectStream", "SelectStreams %d", pcons->pcc->xconnection));
        SelectStreamsForUsbCam(pcons->pcc->xconnection);

        /* Ulive01912923 */
        UpdateCaSystem(pcons->pcc->xconnection);
        status = OK;
    }
    else
    {
        /* Notify the PSC that there was an error starting usb cam */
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
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleOpenandSelectStream", "Notify error for open %d", pcons->pcc->xconnection));
        }
    }
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : UsbCamHandleStopLiveandClose
 *  Description   : Stop the USB CAM and notify psc about stopped in case of failure
  *
 *  Parameters    :
 *        XC_CONSUMER *: usb cam play to be stopped.
 *  Changes       :
 *        None
 *  Returns       :
 *        STATUS: notifing if the decoder has been stopped properly.
 *
 ******************************************************************************/
STATUS UsbCamHandleStopLiveandClose (XC_CONSUMER *pcons)
{
    STATUS status = OK;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopLiveandClose","XCONN_DBG - at[%u] XCONNTYPE_USBCAM_LIVE_VIEWING", OSTimeGet() ));

    /* Check if we have to stop usb cam play */
    if(pcons->pcc->state == XC_RUNNING)
    {
        if (UsbCamStopLive(pcons->pcc->xconnection) != OK)
        {
            status = NOT_OK;

            /* Notification wil be sent to PSC for not properly stopping the usb cam play */
            X48_CONN_Notify_Stopped(pcons->pcc->xconnection, XCONN_STOP_RESULT_ERROR_UNKNOWN);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopLiveandClose", "Notify error stop failed xconn %d", pcons->pcc->xconnection));
        }
    }

    /* inform verifier through CASM that current service has ceased */
    CA_DisableService((TAG)pcons->pcc->xconnection);

    UsbCamCloseLive(pcons->pcc->xconnection);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopLiveandClose", "xconn %d status %d", pcons->pcc->xconnection,status));
    return(status);


}

/*********************************************************************
 * Function: UsbCamHandleEnd
 *
 * Description: Nothing to do here, the usb cam has been already closed
 *  when the xconnection was stopped.
 *
 * Returns:
 *   Void
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be
 *                         finished.
 *********************************************************************/
STATUS UsbCamHandleEnd (XC_CONSUMER *pcons)
{
    STATUS status = OK;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleEnd","XCONN_DBG - at[%u]  XCONNTYPE_USBCAM_LIVE_VIEWING", OSTimeGet() ));

    status = FreeResourceForUsbCAM(pcons->pcc->xconnection);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleEnd","Completed status %d",status ));
    return(status);
}

/*********************************************************************/
/* Function: UsbCamHandleNotifyNewPmt                              */
/*                                                                   */
/* Description: Function to handle an new PMT being passed up from   */
/*       the producer device.                                        */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_CONSUMER * IN Pointer to the file-consumer whose PMT         */
/*                         has arrived                               */
/*********************************************************************/
STATUS UsbCamHandleNotifyNewPmt(XC_CONSUMER *pcons)
{
    BOOLEAN valid_comp_present = FALSE;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

   XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleNotifyNewPmt",
                      "xconn:%d; xconn_state:%d", pcons->pcc->xconnection, pcons->pcc->state ));
    switch ( pcons->pcc->state )
    {
        case XC_AVAILABLE:
        case XC_ALLOCATED:
        case XC_PENDING:
            break;

        case XC_CONFIGURED:
        {
            XCGetLock();
            pcons->pcc->state = XC_ESTABLISHED;
            XCFreeLock();

            if (pcons->pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleNotifyNewPmt", "Notify Connected %d", pcons->pcc->xconnection));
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
        break;

        case XC_ESTABLISHED:
        {
            if ( TRUE == pcons->pcc->stopped_internally )
            {
                /* This flag is set to TRUE only when there is a PMT update during usb cam play back
                 * This is set to FALSE once we get a valid PMT & PSC has been informed.
                 * Changes made for CQ634549.
                 */
                valid_comp_present = ValidComponentInNewPmt( pcons->pcc->xconnection, XCGetServiceId(pcons->pcc) );

                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleNotifyNewPmt",
                                   "PMT Update after Invalid PMT: New PMT valid:%s; xconn:%d",
                                   ( (valid_comp_present == TRUE ) ? ("TRUE") : ("FALSE") ),
                                   pcons->pcc->xconnection ));

                if ( valid_comp_present == TRUE )
                {
                    pcons->pcc->stopped_internally = FALSE;

#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)( pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME );
                        }
                    }
#else
                    if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)( pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME );
                    }
#endif
                }
            }
        }
        break;

        case XC_WAITING_CA:
        case XC_RUNNING:
        {
            /* If there is a PMT update, then XTV cannot handle the situation without
             * restarting the RASP and MDI modules. Hence we need to stop the xconnection
             * & notify them. Once there are done, they will come and call XMW_CONN_Run().
             * This is a fix for CQ634549.
             *
             * If required in future, we can compare the pids that are currently being
             * usb cam play and the incoming pids; then decide whether to stop the play
             * or not.
             *
             * Currently flow of logic:
             * 1. We blindly stop the recording. (xconn state is moved to XC_ESTABLISHED.
             * 2. Check if there are valid pids in the incoming PMT. If so, tell XTV it is
             *    ok to resume the recording. Else, we shall set the flag in the pcc
             *    structure and wait for valid PMT. It is then notified in the
             *    XC_ESTABLISHED case above.
             */

            if ( XCStopXconnection( pcons->pcc, XC_ESTABLISHED ) == OK )
            {
                pcons->pcc->stopped_internally = TRUE;
                /* Notify that the xconnection is stopped. */
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_WARN_PMT_CHANGE );
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, XCONN_STOP_RESULT_WARN_PMT_CHANGE );
                }
#endif

                valid_comp_present = ValidComponentInNewPmt( pcons->pcc->xconnection, XCGetServiceId(pcons->pcc) );

                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleNotifyNewPmt",
                                   "PMT Update: New Pmt Valid:%s; xconn:%d",
                                   ( (valid_comp_present == TRUE ) ? ("TRUE") : ("FALSE") ),
                                   pcons->pcc->xconnection ));
                if ( TRUE == valid_comp_present )
                {
                    /* Since the PMT is valid, tell XTV that it is
                     * OK to resume the xconnection.
                     */
                     pcons->pcc->stopped_internally = FALSE;
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)( pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME );
                        }
                    }
#else
                    if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)( pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME );
                    }
#endif
                }
                else
                {
                    XCONN_LEVEL1_DBG(( CORE_SEVERITY_WARNING, INS_FILE_LINE,"UsbCamHandleNotifyNewPmt",
                                   "Invalid PMT obtained for xconn:%d", pcons->pcc->xconnection ));
                }
            }

        }
        break;

        default:
        break;
    }


}


/*******************************************************************************
 *
 *  Function Name : UsbCamHandleStartLiveConnection
 *  Description   : Called when the decoding of USB CAM some stream.
 *
 *  Parameters    :
 *            XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *            None
 *  Returns       :
 *            OK
 *
 ******************************************************************************/
STATUS UsbCamHandleStartLiveConnection (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_DECODER_CONSUMER* pfc = (XC_DECODER_CONSUMER *)pcons;
    ULONG i;
    STATUS status = OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStartLiveConnection",
                       "pcons->pcc->state:%d; xconn:%d",pcons->pcc->state, pcons->pcc->xconnection ));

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
               XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStartLiveConnection",
                             "Loop b_es_ca_not_authorised:%d",pfc->es_ca_not_authorised[i]));
            if(pfc->es_ca_not_authorised[i])
            {
                b_es_ca_not_authorised = TRUE;
            }
        }

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStartLiveConnection",
                       "b_es_ca_not_authorised:%d",b_es_ca_not_authorised ));

        if (!b_es_ca_not_authorised) /* all elementary streams authorised */
        {
                if (UsbCamStartLive(pcons->pcc->xconnection) == OK)
                {
                    XCGetLock();
                    pcons->pcc->state = XC_RUNNING;
                    XCFreeLock();

                    /* Notify the PSC that the xconnection is running */
                    if (pcons->pcc->notify_client)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStartLiveConnection", "Notify running %d", pcons->pcc->xconnection));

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
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStartLiveConnection", "Notify error start file %d", pcons->pcc->xconnection));
                    }
                }
        }
    }
    return OK;

}

/*******************************************************************************
 *
 *  Function Name : UsbCamHandleStopConnection
 *  Description   : Called when disables the decoding of USB CAM stream.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
STATUS UsbCamHandleStopConnection (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_DECODER_CONSUMER * pfc = (XC_DECODER_CONSUMER *)pcons;
    ULONG i;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;


    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopConnection","XCONN_DBG - at[%u] UsbCamHandleStopConnection", OSTimeGet() ));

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
            XCStopXconnection(pcons->pcc, XC_ESTABLISHED);

            if (pcons->pcc->notify_client)
            {
                /* Notify PSC that the xconnection has been stopped due to CA */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopConnection", "Notify (stop) warning CA %d", pcons->pcc->xconnection));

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
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopConnection", "Notify Connected %d", pcons->pcc->xconnection));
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
                  XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamHandleStopConnection", "Notify (running) warning CA %d", pcons->pcc->xconnection));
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
 *  Function Name : UsbCamOpen
 *  Description   : Stores xconnection and posts an event to open
 *                  the USB CAM device using the USB CAM Task.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS UsbCamOpen(XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
    USB_CAM_OPEN usbcam_open;
    USB_CAM_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamOpen","XCONN_DBG - at[%u] UsbCamOpen (calling HDISHIM_OpenLiveFromUSBCAM)", OSTimeGet() ));

    usbcam_open.xconnection = pcons->pcc->xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&usbcam_open,
                               sizeof(usbcam_open),
                               USB_CAM_EV_QUEUE,
                               SVM_TASK,
                               USB_CAM_TASK,
                               USB_CAM_EV_USB_CAM_OPEN,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
          XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamOpen", "EasyPost Failed status = %d",os_stat));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamOpen", "Returns %d for xconn %d",status,usbcam_open.xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UsbCamStartLive
 *  Description   : Posts an event to start usb cam play of the given xconnection
 *                  using the usb cam task.
 *
 *  Parameters    :
 *          XCONNECTION xconnection
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS UsbCamStartLive(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    USB_CAM_START_LIVE usb_cam_start_live;
    USB_CAM_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    usb_cam_start_live.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&usb_cam_start_live,
                               sizeof(usb_cam_start_live),
                               USB_CAM_EV_QUEUE,
                               SVM_TASK,
                               USB_CAM_TASK,
                               USB_CAM_EV_START_LIVE,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
           XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamStartLive", "EasyPost Failed status = %d",os_stat));
     }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamStartLive", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UsbCamStopLive
 *  Description   : Posts an event to stop usb cam play of the given xconnection
 *                  using the usb cam task.
 *
 *  Parameters    :
 *          XCONNECTION xconnection
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS UsbCamStopLive(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    USB_CAM_START_LIVE usb_cam_start_live;
    USB_CAM_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    usb_cam_start_live.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&usb_cam_start_live,
                               sizeof(usb_cam_start_live),
                               USB_CAM_EV_QUEUE,
                               SVM_TASK,
                               USB_CAM_TASK,
                               USB_CAM_EV_USB_CAM_STOP_LIVE,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
        status = return_payload.status;
    }
    else
    {
           XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamStopLive", "EasyPost Failed status = %d",os_stat));
     }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamStopLive", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UsbCamCloseLive
 *  Description   : Posts an event to close usb cam of the given xconnection
 *                  using the usb cam task.
 *
 *  Parameters    :
 *          XCONNECTION xconnection
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS UsbCamCloseLive(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    USB_CAM_CLOSE usb_cam_close;
    USB_CAM_SYNC_RETURN return_payload;
    ULONG return_event;
    OS_STATUS os_stat;

    usb_cam_close.xconnection = xconnection;

    if ((os_stat=OSQEasyPostSyncTimeout(&usb_cam_close,
                               sizeof(usb_cam_close),
                               USB_CAM_EV_QUEUE,
                               SVM_TASK,
                               USB_CAM_TASK,
                               USB_CAM_EV_USB_CAM_CLOSE,
                               &return_event,
                               &return_payload,
                               sizeof(return_payload),
                               OS_NO_TIMEOUT)) == OK)
    {
          status = return_payload.status;
    }
    else
    {
          XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCloseLive", "EasyPost Failed status = %d",os_stat));
     }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UsbCamCloseLive", "Returns %d for xconn %d",status,xconnection));
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ActionOpenUsbCam
 *  Description   : The event posted by SVM is received in USB CAM Task context and processed for Open the USB CAM
 *                       by invoking the SHIM for opening the USB CAM devices.
 *
 *  Parameters    :
 *          void *payload

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
STATUS ActionOpenUsbCam(void *payload)
{
    XCONNECTION xconnection = ((USB_CAM_OPEN*)payload)->xconnection;
    HDI_STATUS hdi_status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOpenUsbCam", "xconn %d",xconnection));

   if(xconnection != XCONNECTION_INVALID)
   {
       hdi_status = SetUsbCamXconnectionforPMT(xconnection);
       if(hdi_status == OK)
      {
               XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOpenUsbCam", "SaveUsbCamMetaDataToTmp Returns %d for xconn %d is %x",hdi_status,xconnection));
               hdi_status = HDISHIM_OpenLiveFromUSBCAM(xconnection, &usb_cam_tag);
       }
   }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOpenUsbCam", "Returns %d for xconn %d and tag is %x",hdi_status,xconnection,usb_cam_tag));
    return((STATUS)((hdi_status == OK) ? OK : NOT_OK));
}


/*******************************************************************************
 *
 *  Function Name : ActionStartLiveUsbCam
 *  Description   : The event posted by SVM is received in USB CAM Task context and processed for
 *                       starting the USB CAM by invoking the SHIM for opening the USB CAM devices.
 *
 *  Parameters    :
 *          void *payload

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
STATUS ActionStartLiveUsbCam(void *payload)
{
    XCONNECTION xconnection = ((USB_CAM_START_LIVE *)payload)->xconnection;
    HDI_STATUS hdi_status = NOT_OK;
    USHORT number_of_pids = 0;
    ESDESC desc_to_play[MAX_NUMBER_OF_ES_PIDS] = {{0}};
    USHORT loop_index=0;
    UBYTE section_data[MAX_PMT_SIZE+1] = {0};
    UBYTE file_pmt[MAX_FILE_PATH]= {0};
    SHORT  fseek_status = -1;
    USHORT data_length=0;
    FILE *fp = NULL;
    USHORT audio_pid=0;
    USHORT subtitle_pid=0;
    CORE_CONNECTION *pcc;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartLiveUsbCam", "xconn %d",xconnection));

   if((xconnection != XCONNECTION_INVALID) && (XCGetCoreConnection(xconnection, &pcc) == OK))
   {
       hdi_status = SaveUsbCamMetaDataToTmp(xconnection);
       if(hdi_status == OK)
       {
              XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartLiveUsbCam", 
              "SaveUsbCamMetaDataToTmp Success for xconn %d",xconnection));
              strcpy(file_pmt, PMT_STORE_TMP_LOCATION);
              strcat(file_pmt, "\/pmt.si");
              fp = fopen(file_pmt, "r+");
              if(fp != NULL)
              {
                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                    "fopen Success"));

                    fseek_status = fseek(fp, 0, 0);

                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                        "fseek_status=%d",fseek_status));
                    fseek_status = fseek(fp, 0, 0);
                    while( fread(&section_data[data_length], 1,1, fp) == 1 )
                    {
                                   data_length++;
                    }
                    section_data[data_length+1] = '\0';
                    hdi_status = fclose(fp);
                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                        "data_length=%d hdi_status %d",data_length,hdi_status));
                    GetPreferedAudioPid(xconnection,section_data, &audio_pid);
                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                    "GetPreferedAudioPid audio_pid %d",audio_pid));

                    GetPreferedSubtitlePid(xconnection,section_data,&subtitle_pid);
                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                    "GetPreferedSubtitlePid subtitle_pid %d",subtitle_pid));

                    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                    "no_recorded_pids %d",no_recorded_pids));
               }

               for(loop_index=0;loop_index<no_recorded_pids;loop_index++)
               {
                        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                    "loop_index %d desc_recorded[loop_index].type %d",loop_index,desc_recorded[loop_index].type));

                         switch(desc_recorded[loop_index].type)
                         {
                                     case ESD_AUDIO:
                                     case ESD_AUDIO_AC3:
                                     case ESD_AUDIO_DOLBY_PLUS:
                                     case ESD_AUDIO_MPEG4:
                                     case ESD_AUDIO_MPEG4_HE_AAC:
                                     case ESD_AUDIO_MPEG4_HE_AAC_V2:
                                     case ESD_AUDIO_MPEG2_AAC:
                                             XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                                  "audio_pid %d and desc_recorded[loop_index].es_pid %d  ",audio_pid ,desc_recorded[loop_index].es_pid));
                                             if(audio_pid == desc_recorded[loop_index].es_pid)
                                             {
                                                  desc_to_play[number_of_pids].type = desc_recorded[loop_index].type;
                                                  desc_to_play[number_of_pids].es_pid = desc_recorded[loop_index].es_pid;
                                                  XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                                  "Audio Pid Matching %d",desc_to_play[number_of_pids].es_pid));
                                                  number_of_pids++;
                                             }
                                             break;

                                     case ESD_SUBTITLE:
                                             if(subtitle_pid  == desc_recorded[loop_index].es_pid)
                                             {
                                                  desc_to_play[number_of_pids].type = desc_recorded[loop_index].type;
                                                  desc_to_play[number_of_pids].es_pid = desc_recorded[loop_index].es_pid;
                                                   XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                                  "Subtitle Pid Matching %d",desc_to_play[number_of_pids].es_pid));
                                                  number_of_pids++;
                                             }
                                             break;

                                     default:
                                             desc_to_play[number_of_pids].type = desc_recorded[loop_index].type;
                                             desc_to_play[number_of_pids].es_pid = desc_recorded[loop_index].es_pid;
                                             XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionStartLiveUsbCam",
                                                    "Default case Pid %d",desc_to_play[number_of_pids].es_pid));
                                             number_of_pids++;
                                             break;
                                }
                            }
           }
           hdi_status = HDISHIM_StartLiveFromUSBCAM(usb_cam_tag);
           XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartLiveUsbCam", 
                   "HDISHIM_StartLiveFromUSBCAM Returns %d for xconn %d is %x",hdi_status,xconnection));
   }
   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartLiveUsbCam", 
                                       "Returns %d for xconn %d and tag is %x",hdi_status,xconnection,usb_cam_tag));
   return((STATUS)((hdi_status == OK) ? OK : NOT_OK));
}


/*******************************************************************************
 *
 *  Function Name : ActionStartLiveUsbCam
 *  Description   : The event posted by SVM is received in USB CAM Task context and processed for
 *                       stoping the USB CAM by invoking the SHIM for opening the USB CAM devices.
 *
 *  Parameters    :
 *          void *payload

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
STATUS ActionStopLiveUsbCam(void *payload)
{
    XCONNECTION xconnection = ((USB_CAM_START_LIVE *)payload)->xconnection;
    HDI_STATUS hdi_status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopLiveUsbCam", "xconn %d",xconnection));

   if(xconnection != XCONNECTION_INVALID)
   {
         hdi_status = HDISHIM_StopLiveFromUSBCAM(usb_cam_tag);
   }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopLiveUsbCam", "Returns %d for xconn %d and tag is %x",hdi_status,xconnection,usb_cam_tag));
    return((STATUS)((hdi_status == OK) ? OK : NOT_OK));
}

/*******************************************************************************
 *
 *  Function Name : ActionCloseUsbCam
 *  Description   : The event posted by SVM is received in USB CAM Task context and processed for
 *                       closing the USB CAM by invoking the SHIM for opening the USB CAM devices.
 *
 *  Parameters    :
 *          void *payload

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
STATUS ActionCloseUsbCam(void *payload)
{
    XCONNECTION xconnection = ((USB_CAM_CLOSE *)payload)->xconnection;
    HDI_STATUS hdi_status = NOT_OK;
    CORE_CONNECTION *pcc;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCloseUsbCam", "xconn %d",xconnection));

    if((xconnection != XCONNECTION_INVALID) && (XCGetCoreConnection(xconnection, &pcc) == OK))
    {
        hdi_status = HDISHIM_CloseLiveFromUSBCAM(usb_cam_tag);
        if(hdi_status == OK)
        {
            usb_cam_tag = NULL;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCloseUsbCam",
                                   "HDISHIM_CloseLiveFromUSBCAM Failed for xconn %d and status %x TAG Not freed",xconnection,hdi_status));
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCloseUsbCam", "Returns %d for xconn %d and tag is %x",hdi_status,xconnection,usb_cam_tag));
    return((STATUS)((hdi_status == OK) ? OK : NOT_OK));
}


/***************************************************************************
 *
 *  Function Name : FreeResourceForUsbCAM
 *  Description   : This will Free the resource for USB CAM
 *
 *  Parameters    :
 *          XCONNECTION xconnection

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS FreeResourceForUsbCAM(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    HDI_STATUS hdi_status = NOT_OK;
    char file_pmt[MAX_FILE_PATH]= {0};
    USHORT loop_index=0;

    if((xconnection != XCONNECTION_INVALID) && (XCGetCoreConnection(xconnection, &pcc) == OK))
    {
        if(pcc->dev_no_usbcam != INVALID_DEVICE_NUM)
        {
            hdi_status =  ReleaseAllocatedDemuxDeviceNum(xconnection,pcc->dev_no_usbcam);
        }
        pcc->dev_no_usbcam = INVALID_DEVICE_NUM;
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FreeResourceForUsbCAM",
                            "ReleaseAllocatedDemuxDeviceNum for xconn %d and status %d",xconnection,hdi_status));

        strcpy(file_pmt, PMT_STORE_TMP_LOCATION);
        strcat(file_pmt, "\/pmt.si");
        remove(file_pmt);
        no_recorded_pids =0;
        for(loop_index = 0; loop_index < MAX_NUMBER_OF_ES_PIDS; loop_index++)
        {
            memset(&desc_recorded[loop_index], 0, sizeof(ESDESC));
        }
        total_ecm_pid_count = 0;
        for(loop_index = 0 ; loop_index < MAX_USB_CAM_ECM_PIDS ; loop_index++)
        {
            memset(&ecm_pid_usb_cam[loop_index], 0, sizeof(USBCAM_ECM_DATA));
        }
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FreeResourceForUsbCAM", "removed the  file %s",file_pmt));
    }
    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : SelectStreamsForUsbCam
 *  Description   : This will select the stream for USB Play.
 *
 *  Parameters    :
 *          XCONNECTION xconnection

 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS
 *
 ******************************************************************************/
static STATUS SelectStreamsForUsbCam(XCONNECTION xconnection)
{
    ESDESC desc_to_record[MAX_NUMBER_OF_ES_PIDS] = {{0}};
    XTVSTREAM_INFO  multi_stream[MAX_NUMBER_OF_ES_PIDS];
    CURRENT_STREAM_INFO xtv_stream = {&multi_stream[0], 0};
    PMT_RECORD_STREAM_INFO   rec_stream = {&desc_to_record[0], &xtv_stream};
    ESDESC *es_desc = &desc_to_record[0];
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
    USHORT serv_pmt_pid;
    USHORT i = 0;
    USHORT j = 0;
    UBYTE file_locator_tag;
    UBYTE rec_es_array_idx = 0;
    UBYTE rec_es_array_size = 0;
    USHORT number_of_pids = 0;
    USHORT number_of_pids_without_pcr = 0;
    USHORT loop_index=0;
    USHORT bytes_processed_partial_pmt_inrloop =0;
    USHORT emm_pid_usb_cam[MAX_USB_CAM_EMM_PIDS] = {0};
    USHORT total_emm_pid_count = 0;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam","XCONN_DBG - at[%u] SelectStreamsForCAM Live Record", OSTimeGet() ));
    status = XCGetCoreConnection(xconnection, &pcc);

    XCGetCurrentServiceRef(xconnection,&service_ref);
    GetServiceType(&service_ref, &service_type);

    if (status == OK)
    {
        /* we can assume that the PMT is its max size, if it is bigger wee can deal with this case later */
        /* request memory to copy the PMT to */

        /* Extract current service_id from CORE_CONNECTION */
        service_id = XCGetServiceId(pcc);
        /*Extract the pmt pid for the current service_id*/
        (void)GetServicePmtPID(service_id, &serv_pmt_pid,xconnection);

        /* Lock PMT and get pointer */
        status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
        if(OK == status)
        {
            status = (*(prod_class->lock_pmt))(xconnection, &p_full_pmt, &access, service_id);
        }

        if ((p_full_pmt != NULL) && (status == OK))
        {
            new_pmt_version = ExtractPmtVersion(p_full_pmt);

            GetUsbCamPMTVersionByXconnection(xconnection,&saved_pmt_version);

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

                        total_ecm_pid_count = 0;
                        for(loop_index=0;loop_index <MAX_USB_CAM_ECM_PIDS;loop_index++)
                        {
                            memset(&ecm_pid_usb_cam[loop_index], 0, sizeof(USBCAM_ECM_DATA));
                        }
                        bytes_processed_partial_pmt_inrloop = bytes_processed_partial_pmt;
                        ShortListEcmOuterLoopPidUsbCam(p_full_pmt,actual_full_pmt_size);
                        ShortListEcmInnerLoopPidUsbCam(p_full_pmt,actual_full_pmt_size,&bytes_processed_partial_pmt_inrloop);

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
                            if(XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
                            {
                                (void)SetUsbCamPMTVersionByXconnection(xconnection,new_pmt_version);
                                {
                                    /* CQ1491334 */
                                    /* Metadata was not stored in disk when xconnection was created, PMT arrived, waiting
                                       for CA authorisation and then signal was lost. MS will create session with MDI and
                                       store PMT in Disk only when Recording is started. So Metadata transfer operation
                                       for Recording event will happen after CA authorisation. */
                                    status = UpdateUsbCamMetadataCopyFlag(pcc->xconnection, FALSE);
                                    status = SetUsbCamPmtTagByXconnection( pcc->xconnection, (void*)partial_pmt_tag );
                                    release_pmt_tag = FALSE;
                                    number_of_pids_without_pcr = NumOfPids(es_desc);
                                    number_of_pids = number_of_pids_without_pcr;
                                    no_recorded_pids =number_of_pids;
                                    for(i=0;i<MAX_NUMBER_OF_ES_PIDS;i++)
                                    {
                                        memcpy(&desc_recorded[i], &desc_to_record[i],sizeof(ESDESC));
                                    }
                                    for(i=0;i<total_ecm_pid_count;i++)
                                    {
                                        desc_to_record[number_of_pids].es_pid = ecm_pid_usb_cam[i].ecm_pid;
                                        desc_to_record[number_of_pids].type = ecm_pid_usb_cam[i].type;
                                        number_of_pids = number_of_pids  + 1 ;
                                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", 
                                                 "number_of_pids %d for xconn %d",number_of_pids,xconnection));
                                    }

                                    /*Add CAT PID*/
                                    desc_to_record[number_of_pids].es_pid = PID_CAT;
                                    desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                    number_of_pids = number_of_pids +1;
                                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", 
                                                 "Adding the CAT PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));

                                   /*Add PMT PID*/
                                   desc_to_record[number_of_pids].es_pid = serv_pmt_pid;
                                   desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                   number_of_pids = number_of_pids +1;
                                   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam",
                                                "Adding the PMT PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));

                                   /*Add EMM PIDs*/
                                   total_emm_pid_count = 0;
                                   memset(emm_pid_usb_cam,0,sizeof(emm_pid_usb_cam));

                                   CA_GetEMMPidsForUsbCam(&total_emm_pid_count,&emm_pid_usb_cam[0]);

                                   for(j=0;j<total_emm_pid_count;j++)
                                   {
                                       desc_to_record[number_of_pids].es_pid = emm_pid_usb_cam[j];
                                       desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                       number_of_pids = number_of_pids +1;
                                       XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam",
                                                   "Adding the EMM PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));
                                   }

                                   /*Add PAT PID*/
                                   desc_to_record[number_of_pids].es_pid = PID_PAT;
                                   desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                   number_of_pids = number_of_pids +1;
                                   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam",
                                                "Adding the PAT PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));

                                   /*Add NIT PID*/
                                   desc_to_record[number_of_pids].es_pid = PID_NIT;
                                   desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                   number_of_pids = number_of_pids +1;
                                   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam",
                                                "Adding the NIT PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));

                                   /*Add SDT PID*/
                                   desc_to_record[number_of_pids].es_pid = PID_SDT;
                                   desc_to_record[number_of_pids].type = ESD_PRIVATE_DATA;
                                   number_of_pids = number_of_pids +1;
                                   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam",
                                                "Adding the SDT PID and total number_of_pids is %d for xconn %d",number_of_pids,xconnection));
                                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", "HDISetConsumerPidsUsbCamXt USB_CAM_RECORD number_of_pids %d for xconn %d",number_of_pids,xconnection));
                                    status = HDISetConsumerPidsUsbCamXt(pcc->pdemux->demux_device.dev_no, number_of_pids, &desc_to_record[0],USB_CAM_RECORD);
                                    for (i=0; i<number_of_pids;i++)
                                    {
                                         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", "HDISetConsumerPidsUsbCamXt USB_CAM_RECORD esc_to_record es_pid  0x%x, desc_to_record[i].type 0x%x pcc->pdemux->demux_device.dev_no %d",
                                             desc_to_record[i].es_pid,desc_to_record[i].type,pcc->pdemux->demux_device.dev_no));
                                    }
                                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", "SetConsumerPids for USB_CAM_RECORD returns %d, num pids %d ", status, number_of_pids));
                                    UpdateProgramInfo(pcc->xconnection, &xtv_stream);
                                }
                            }
                        }
                        CMIMemoryUnlock(partial_pmt_tag);
                    }

                    if(TRUE == release_pmt_tag)
                    {
                        CMIMemoryRelease(&partial_pmt_tag);
                    }
                }

                XCGetLock();

                /* Update list of PIDs in file consumer structure */
                ((XC_DECODER_CONSUMER *)pcc->pcons)->video_presence = (UBYTE)FALSE;
                for (i=0; ( ( i < number_of_pids_without_pcr) && ( i < MAX_NUMBER_OF_ES_PIDS ) ); i++)
                {
                    /*We need to send PCR data to client STB in case of live streaming.To handle cases where live streaming and DRM recording happens on same service,
                                        we  need to record PCR pid. We are not setting the PCR pid to CASM for authorisation*/
                    if (i < (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                    {
                        ((XC_DECODER_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = desc_to_record[i].es_pid;
                    }
                    if (   (desc_to_record[i].type == ESD_VIDEO)
                        || (desc_to_record[i].type == ESD_VIDEO_MPEG4)
                        )
                    {
                        /* check if this event has video */
                        if ((((XC_DECODER_CONSUMER *)pcc->pcons)->video_presence != (UBYTE)TRUE) &&
                                (i >= (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1)))
                        {
                            ((XC_DECODER_CONSUMER *)pcc->pcons)->elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM - 2] = desc_to_record[i].es_pid;
                        }
                        ((XC_DECODER_CONSUMER *)pcc->pcons)->video_presence = (UBYTE)TRUE;
                    }
                }

                /* While terminating the list - check if index has gone beyond boundary */
                if (i > (MAX_ELEMENTARY_PID_LIST_TO_CASM - 1))
                {
                    i = MAX_ELEMENTARY_PID_LIST_TO_CASM - 1;
                }

                /* CQ 1104554 - Changes for Non TS streaming as 0 can be a valid elementary pid for Non TS format  so Changing from 0 to NOT_PRESENT as Termination*/
                ((XC_DECODER_CONSUMER *)pcc->pcons)->elementary_pid_list[i] = NOT_PRESENT;    /* terminate list */

                rec_es_array_size = (i/(sizeof(ULONG) * BITS_IN_BYTE));

                /* Initialise all pids as not authorised */
                while((rec_es_array_idx < rec_es_array_size) && (rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE))
                {
                    /* Setting of 1 in all bits of current index of array to make as not authorised */
                    ((XC_DECODER_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx++] = (ULONG)(-1);
                }

                if(rec_es_array_idx < MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE)
                {
                    ((XC_DECODER_CONSUMER *)pcc->pcons)->es_ca_not_authorised[rec_es_array_idx] = (1 << (i % (sizeof(ULONG) * BITS_IN_BYTE))) - 1;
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
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectStreamsForUsbCam", "status %d", status));
    return (status);
}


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


/****************************************************************************
 *
 *  Function Name : InitUsbCamPmtStructures
 *  Description   : Initialise usb cam array slots as not used.
 *
 *  Parameters    : None
 *  Changes       : usb cam
 *  Returns       : None
 *
 ******************************************************************************/
void InitUsbCamPmtStructures(void)
{
    int i;

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        usbcam_pmt[i].xconnection = XCONNECTION_INVALID;
        usbcam_pmt[i].saved_pmt_version = INVALID_PMT_VERSION;
        usbcam_pmt[i].pmt_tag             = NULL;
        usbcam_pmt[i].is_metadata_copied = FALSE;
        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"InitUsbCamPmtStructures",
                       "XCONN:%u PMT:%x status:%d",usbcam_pmt[i].xconnection, usbcam_pmt[i].saved_pmt_version ));

    }
}

/****************************************************************************
 *
 *  Function Name : GetUsbCamPMTVersionByXconnection
 *  Description   : Returns version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection
 *                      OUT: *pmt_version
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/
static STATUS GetUsbCamPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version)
{
    STATUS status = NOT_OK;
    int i;

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        if (usbcam_pmt[i].xconnection == xconnection)
        {
            *pmt_version = usbcam_pmt[i].saved_pmt_version;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetUsbCamPMTVersionByXconnection",
                       "XCONN:%u PMT:%x status:%d",xconnection, *pmt_version, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecPMTVersionByXconnection
 *  Description   : Sets version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection, pmt_version
 *  Changes       : saved_pmt_version
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/
static STATUS SetUsbCamPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version)
{
    STATUS status = NOT_OK;
    int i;

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetUsbCamPMTVersionByXconnection",
                       "XCONN:%u PMT:%x",xconnection,pmt_version));

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        if (usbcam_pmt[i].xconnection == xconnection)
        {
            usbcam_pmt[i].saved_pmt_version = pmt_version;
            status = OK;
            break;
        }
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : GetUsbCamPmtTagByXconnection
 *  Description   : Gets the stored PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/
STATUS GetUsbCamPmtTagByXconnection(XCONNECTION xconnection, void** tag )
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        if (usbcam_pmt[i].xconnection == xconnection)
        {
            *tag = usbcam_pmt[i].pmt_tag;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetUsbCamPmtTagByXconnection",
                       "XCONN:%u PMT:%x status:%d",xconnection, *tag, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetUsbCamPmtTagByXconnection
 *  Description   : Sets the PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/
static STATUS SetUsbCamPmtTagByXconnection(XCONNECTION xconnection, void* tag )
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetUsbCamPmtTagByXconnection",
                       "XCONN:%u",xconnection));

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        if (usbcam_pmt[i].xconnection == xconnection)
        {
            if ( usbcam_pmt[i].pmt_tag != NULL )
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetUsbCamPmtTagByXconnection",
                       "Freed: XCONN:%u; PMT:%x",xconnection, usbcam_pmt[i].pmt_tag ));
                (void)CMIMemoryRelease ( &(usbcam_pmt[i].pmt_tag) );
            }
            usbcam_pmt[i].pmt_tag = (MEMORY_TAG)tag;
            status = OK;
            break;
        }
    }
    return(status);
}


/****************************************************************************
 *
 *  Function Name : SetUsbCamXconnectionforPMT
 *  Description   : Sets the  xconnection for PMT handling
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/
static STATUS SetUsbCamXconnectionforPMT(XCONNECTION xconnection)
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetUsbCamXconnectionforPMT",
                       "XCONN:%u",xconnection));

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
         if ((usbcam_pmt[i].xconnection == XCONNECTION_INVALID) || (usbcam_pmt[i].xconnection == xconnection))
        {
             usbcam_pmt[i].xconnection = xconnection;
             status = OK;
             break;
        }
    }
    return(status);
}



/****************************************************************************
 *
 *  Function Name : UpdateUsbCamMetadataCopyFlag
 *  Description   : This function updates metadata copy flag information if
 *                  recording xconnection is active.
 *
 *  Parameters    : IN: xconnection
 *  Changes       : IN metadata_copy_flag
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[].
 *
 ******************************************************************************/
static STATUS UpdateUsbCamMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag)
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateUsbCamMetadataCopyFlag",
                       "XCONN:%u md_copy:%lu",xconnection, metadata_copy_flag ));

    for (i = 0; i < XC_MAX_NUM_USB_CAM_PMT_XCONN; i++)
    {
        if (usbcam_pmt[i].xconnection == xconnection)
        {
            usbcam_pmt[i].is_metadata_copied = metadata_copy_flag;
            status = OK;
            break;
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SaveUsbCamMetaDataToTmp
 *  Description   : This function is responsible to store the PMT & EIT-PF data
 *                  for the recording xconnection. The data tags are stored as
 *                  & when EIT-PF & PMT tables arrive, separately.
 *                  This function is called from both the places blindly.
 *                  In turn, this function validate what to store.
 *                  1. If only EIT is available, it will NOT store.
 *                  2. If only PMT is available, it will store.
 *                  3. If both are available, it will store both.
 *
 *  Parameters    : xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SaveUsbCamMetaDataToTmp( XCONNECTION xconnection )
{
    STATUS status = NOT_OK;
    UBYTE *pmt_data = NULL;
    UBYTE *complete_data = NULL;
    MEMORY_TAG pmt_tag = NULL;
    USHORT pmt_length = 0;
    USHORT complete_length = 0;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveUsbCamMetaDataToTmp",
                      "Entry: xconn:%d", xconnection ));

    do
    {
        if ( ( GetUsbCamPmtTagByXconnection( xconnection, ((void**)&pmt_tag) ) != OK ) ||
             ( pmt_tag == NULL ) )
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveUsbCamMetaDataToTmp",
                              "GetRecPmtTagByXconnection failed: xconn:%d", xconnection ));
            break;
        }

        if ( CMIMemoryLock(pmt_tag, (void**)&pmt_data ) != OK )
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveUsbCamMetaDataToTmp",
                              "CMIMemoryLock failed for PMT tag; xconn:%d", xconnection ));
            break;
        }

        pmt_length = GET_SECTION_LENGTH(pmt_data);
        pmt_length += 3; /* To account for table_id & section length fields */

        complete_data = pmt_data;
        complete_length = pmt_length;
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveUsbCamMetaDataToTmp",
                          "SaveUsbCamMetaDataToTmp called with length:%d for xconn:%d",
                          complete_length, xconnection));

        status = HDISavePmtDatatoTmp( xconnection, complete_length, complete_data );

        if(OK == status)
        {

            (void)UpdateUsbCamMetadataCopyFlag(xconnection, TRUE);
        }

        CMIMemoryUnlock(pmt_tag);
    } while ( FALSE );

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveUsbCamMetaDataToTmp",
                      "Exit: status:%d", status ));

    return ( status );
}


static HDI_STATUS HDISavePmtDatatoTmp (XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    char file_pmt[MAX_FILE_PATH]= {0};
    HDI_STATUS status = NOT_OK;
    FILE *fp = NULL;
    SHORT  fseek_status = -1;
    USHORT bytes_written = 0;
    USHORT bytes_read = 0;
    UBYTE read_data[MAX_PMT_SIZE+1] = {0};

    strcpy(file_pmt, PMT_STORE_TMP_LOCATION);
    strcat(file_pmt, "\/pmt.si");

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "HDISavePmtDatatoTmp",
                          "HDISavePmtDatatoTmp called with data_length:%d for xconn:%d full pmt file path is file_pmt %s",
                          data_length, xconnection,file_pmt));

    fp = fopen(file_pmt, "w+");
    if(fp != NULL)
    {
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "HDISavePmtDatatoTmp",
                          "fopen Success"));

        bytes_written = fwrite(PmtData, 1, data_length, fp);

        fseek_status = fseek(fp, 0, 0);

        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "HDISavePmtDatatoTmp",
                          "fseek_status=%d",fseek_status));

        bytes_read = fread(&read_data[0], 1, data_length, fp);
        status = fclose(fp);
    }

     XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "HDISavePmtDatatoTmp",
                          "data_length=%d bytes_written=%d bytes_read=%d status=%d",
                          data_length,bytes_written,bytes_read,status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : CoreGetXConnectionType
 *  Description   : This function is used to check and return the xconn type.
 *
 *  Parameters    : IN: xconnection
                        : OUT: conn_type xconnection type is the output.
 *  Changes        : This will fetch the core xconnection type and return it
 *  Returns         : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS CoreGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type)
{
    HDI_STATUS status=NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreGetXConnectionType",
                               "xconn %d ",xconnection));

    if ((conn_type != NULL) && (xconnection != XCONNECTION_INVALID))
    {
        status = XCGetXconnType(xconnection, conn_type);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreGetXConnectionType",
                               "xconn %d status %d conn_type %d",xconnection,status,*conn_type));

    return status;
}

/****************************************************************************
 *
 *  Function Name : CoreResolveDemuxUsbCam
 *  Description   : This function is called from SHIM to resolve the additional Demux used for 
 *                       play back part.
 *
 *  Parameters    : IN: xconnection
                        : OUT: demux_no demux number
 *  Changes        : This will fetch the core xconnection and identify if the xconn type is 
 *                        USB CAM Live or Not and fetch the required demux number and return it.
 *  Returns         : OK or NOT_OK
 *
 ******************************************************************************/
HDI_STATUS CoreResolveDemuxUsbCam (XCONNECTION xconnection, DEVICE_NO *demux_no)
{
    HDI_STATUS hdi_status = NOT_OK;
    CORE_CONNECTION *pcc;
    STATUS status;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreResolveDemuxUsbCam",
                               "xconn %d ",xconnection));

    if((demux_no != NULL) && (xconnection != XCONNECTION_INVALID))
    {
        (void)XCGetLock();
        status = XCGetCoreConnection(xconnection, &pcc);
        if((status == OK) && (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) 
                && (pcc->dev_no_usbcam != INVALID_DEVICE_NUM))
        {
            *demux_no = pcc->dev_no_usbcam;
            hdi_status = OK;
        }
        (void)XCFreeLock();
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreResolveDemuxUsbCam",
                        "hdi_status %d for xconn %d demux_no is %d",
                        hdi_status,xconnection,*demux_no));
    return hdi_status;
}


/****************************************************************************
 *
 *  Function Name : CoreIsUSBCAMLiveXConnection
 *  Description   : This function is called from SHIM to check if it is USB CAM Live 
 *                       Xconnection or Not.
 *
 *  Parameters    : IN: xconnection
 *  Changes        : This will fetch the core xconnection and identify if the xconn type is 
 *                        USB CAM Live or Not and return the status as either True or False.
 *  Returns         : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN CoreIsUSBCAMLiveXConnection(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    BOOLEAN isUsbCamLiveXcon = FALSE;
    STATUS status=NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreIsUSBCAMLiveXConnection",
                               "xconn %d ",xconnection));

    if(xconnection != XCONNECTION_INVALID)
    {
        (void)XCGetLock();
        status = XCGetCoreConnection(xconnection, &pcc);
        if((status == OK) && (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING))
        {
            isUsbCamLiveXcon = TRUE;
        }
        (void)XCFreeLock();
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreIsUSBCAMLiveXConnection",
                        "isUsbCamLiveXcon %d for xconn %d",
                        isUsbCamLiveXcon,xconnection));
    return isUsbCamLiveXcon;
}


/****************************************************************************
 *
 *  Function Name : ShortListEcmInnerLoopPidUsbCam
 *  Description   : This function is search the inner loop of the PMT for the non nds ca ecm pid.
 *
 *  Parameters    : IN: p_full_pmt,full_pmt_size,bytes_processed_partial_pmt
 *  Changes        : ecm_pid_usb_cam array with values
 *  Returns         : None
 *
 ******************************************************************************/
static void ShortListEcmInnerLoopPidUsbCam(
                                             UBYTE *p_full_pmt,
                                             USHORT full_pmt_size,
                                             USHORT *bytes_processed_partial_pmt
                                             )
{
    ES_LOOP_HEADER es_loop_header= {{0}};
    USHORT full_pmt_bits_processed=0;
    USHORT full_pmt_byte_offset_to_es_header=0;
    USHORT partial_pmt_byte_offset_to_es_header=0;
    USHORT es_descriptors_index=0;
    USHORT ecm_pid[MAX_USB_CAM_ECM_PIDS]= {0};
    USHORT ecm_pid_count=0;
    USHORT ca_pid_type=0;
    USHORT ivar=0;

    /* the bits processed in the full pmt is the
    same as in the partial pmt at this point */
    full_pmt_bits_processed = (USHORT)(bytes_processed_partial_pmt[0] * BITS_IN_BYTE);

    /* must use actual size here, not guessed size */
    while(full_pmt_bits_processed < ((full_pmt_size - LEN_CRC) * BITS_IN_BYTE))
    {
        full_pmt_byte_offset_to_es_header       = full_pmt_bits_processed >> BITS_TO_BYTES;
        partial_pmt_byte_offset_to_es_header    = bytes_processed_partial_pmt[0];

        /* get the descriptor header */
        ExtractEsLoopHeader(p_full_pmt, &es_loop_header, &full_pmt_bits_processed);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ShortListEcmInnerLoopPidUsbCam",
                        "es_loop_header.elementary_pid. 0x%x es_loop_header.stream_type 0x%x ",
                        es_loop_header.elementary_pid,es_loop_header.stream_type));

        es_descriptors_index = full_pmt_bits_processed;
        ecm_pid_count =0;
        es_descriptors_index = es_descriptors_index >> BITS_TO_BYTES;

        CA_SearchForNonNDSCaEcmPid(&p_full_pmt[es_descriptors_index],es_loop_header.es_info_length,&ecm_pid_count,&ecm_pid[0]);
        for(ivar=0;ivar<ecm_pid_count;ivar++)
        {
             switch(es_loop_header.stream_type)
             {
                 case MPEG_1_AUDIO:
                 case MPEG_2_AUDIO:
                 case MPEG_4_AUDIO:
                 case MPEG_4_AAC_AUDIO:
                 case MPEG_2_AAC_AUDIO:
                     ca_pid_type  = ESD_AUDIO;
                     break;

                 default:
                     ca_pid_type = ESD_VIDEO;
                     break;
             }
             AddEcmPidUsbCam(ecm_pid[ivar],ca_pid_type);
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ShortListEcmInnerLoopPidUsbCam",
                        "ecm_pid_count %d",
                        ecm_pid_count));
        full_pmt_bits_processed = es_loop_header.end_of_es_loop;
    }
}

/****************************************************************************
 *
 *  Function Name : ShortListEcmInnerLoopPidUsbCam
 *  Description   : This function is search the outer loop of the PMT for the non nds ca ecm pid.
 *
 *  Parameters    : IN: p_section,full_pmt_size
 *  Changes        : ecm_pid_usb_cam array with values
 *  Returns         : None
 *
 ******************************************************************************/
static void ShortListEcmOuterLoopPidUsbCam(UBYTE *p_section, USHORT full_pmt_size)
{
    USHORT bits_processed = 0;
    USHORT program_info_length=0;
    USHORT bytes_processed=0;
    USHORT ecm_pid[MAX_USB_CAM_ECM_PIDS]= {0};
    USHORT ecm_pid_count = 0;
    USHORT ivar = 0;

    /* get to the program_info_length field of the PMT header */
    bits_processed = BITS_TABLE_ID +
                     BITS_SECTION_SYNTAX_IND +
                     BITS_RESERVED_1 +
                     BITS_RESERVED_2 +
                     BITS_SECTION_LENGTH +
                     BITS_PROGRAM_NUMBER +
                     BITS_RESERVED_2 +
                     BITS_VERSION_NUMBER +
                     BITS_CURRENT_NEXT +
                     BITS_SECTION_NUMBER +
                     BITS_LAST_SECTION_NUM +
                     BITS_RESERVED_3 +
                     BITS_PCR_PID +
                     BITS_RESERVED_4;

    /* extract the program_info_length */
    program_info_length = RetrieveThreeNibblesFromSection(p_section, &bits_processed);

    /* convert the bits processed thus far to bytes */
    bytes_processed = bits_processed >> BITS_TO_BYTES;

    CASM_CI_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ShortListEcmOuterLoopPidUsbCam",
                        "bits_processed %d program_info_length %d bytes_processed %d",bits_processed,program_info_length,bytes_processed));
    CA_SearchForNonNDSCaEcmPid(&p_section[bytes_processed],program_info_length,&ecm_pid_count,&ecm_pid[0]);
    for(ivar=0;ivar<ecm_pid_count;ivar++)
    {
        AddEcmPidUsbCam(ecm_pid[ivar],ESD_VIDEO);
        CASM_CI_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ShortListEcmOuterLoopPidUsbCam",
                        "ecm_pid_count %d ecm_pid[ivar] 0x%x ",ecm_pid_count,ecm_pid[ivar]));
    }
}

/****************************************************************************
 *
 *  Function Name : AddEcmPidUsbCam
 *  Description   : This function will add the ecm pid to the array ecm_pid_usb_cam and 
 *
 *  Parameters    : IN: ca_pid,ca_pid_type
 *  Changes        : ca_pid and  ca_pid_type are added to the array, total_ecm_pid_count is updated
 *  Returns         : None
 *
 ******************************************************************************/
static void  AddEcmPidUsbCam(USHORT ca_pid, USHORT ca_pid_type)
{
    STATUS status=OK;
    USHORT ivar = 0;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddUsbCamEcmPid",
                        "ca_pid 0x%x for ca_pid_type 0x%x",
                        ca_pid,ca_pid_type));

    for(ivar=0;ivar<total_ecm_pid_count;ivar++)
    {
        if(ecm_pid_usb_cam[ivar].ecm_pid == ca_pid)
        {
            break;
        }
    }
    if((ivar == total_ecm_pid_count) && (ivar < MAX_USB_CAM_ECM_PIDS))
    {
        ecm_pid_usb_cam[total_ecm_pid_count].ecm_pid = ca_pid;
        ecm_pid_usb_cam[total_ecm_pid_count].type = ca_pid_type;
        total_ecm_pid_count++;
    }

    for(ivar=0;ivar<total_ecm_pid_count;ivar++)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddUsbCamEcmPid",
                        "ecm_pid_usb_cam[%d].ecm_pid = 0x%x ecm_pid_usb_cam[%d].type = 0x%x total_ecm_pid_count %d",
                        ivar,ecm_pid_usb_cam[ivar].ecm_pid,ivar,ecm_pid_usb_cam[ivar].type,total_ecm_pid_count));
     }
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddUsbCamEcmPid",
                        "total_ecm_pid_count %d status %d",
                        total_ecm_pid_count,status));
}

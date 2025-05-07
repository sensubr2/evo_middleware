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
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  file_hdl.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  20/09/01
*
*  Description         :  Source file to the XTV functions file objects
*                         managging: file-consumer in recording and
*                         file-producer in playback.
*                         .
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.66  $$Author:   pramodm  $$Date:   Jan 24 2007 10:18:48  $
******************************************************************************/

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

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdievent.h"
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
#include "shim_ip.h"
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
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

#define SET_BIT(value, i) (value |= (1 << i))
#define CLEAR_BIT(value, i) (value &= ~(1 << i))

/*****************************************************************************
        PRIVATE FUNCTION PROTOTYPES
******************************************************************************/

static STATUS XCFileProducerConfig(XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCFileProducerAllocate (XC_PRODUCER *pprod);
static STATUS XCFileProducerRun(XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCFileProducerStopRun(XC_PRODUCER *pprod);
static void XCFileProducerEnd(XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCFileProducerLockPmt(XCONNECTION xconnection, UBYTE **pmt,
            DB_ACCESS_CONTROL * pmt_access_ctrol, USHORT service_id);
static void XCFileProducerUnlockPmt(XCONNECTION xconnection, DB_ACCESS_CONTROL * pmt_access_ctrol);
static void XCFileProducerFileError(XC_FILE_PRODUCER *pfp, FILE_STATUS error);

static STATUS XCFileConsumerConfig(XC_CONSUMER *pcons);
static void XCFileConsumerAllocate (XC_CONSUMER *pcons);
static STATUS XCFileConsumerRun(XC_CONSUMER *pcons);
static STATUS XCFileConsumerStopRun(XC_CONSUMER *pcons);
static STATUS XCFileConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCFileConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static void XCFileConsumerEnd(XC_CONSUMER *pcons);
static void XCFileConsumerNotifyNewPmt(XC_CONSUMER *pcons);
static void XCFileConsumerFileError(XC_FILE_CONSUMER *pfp, FILE_STATUS error);
static STATUS XCFileConsumerOpenFile(XC_CONSUMER *pcons);
static STATUS XCFileConsumerGetCompInfo(XC_CONSUMER * pcons,
            MW_XSTREAM_TYPE psc_stream_type, COMPONENT_STATUS *comp_status, USHORT *pid);
extern void DisableFECMRequests(XCONNECTION xconnection);

static void XCFileConvertSHIMErrorToXconnError(FILE_STATUS error,
                                                   XCONN_CONNECT_RESULT *xconn_error);

#ifdef METADATA_NOT_INCLUDED
HDI_STATUS ReadPmtFromDisk(XCONNECTION xconnection);
void RemoveOldPmt(XCONNECTION xconnection);
#endif

typedef struct xconn_result
{
    XCONN_CONNECT_RESULT connect_result_reason;
    XCONN_STOP_RESULT    stop_result_reason;
    XCONN_RUN_RESULT     run_result_reason;
}XCONN_RESULT;

#ifdef ENABLE_PVR_WITH_DRM
static void GetXConnResult(XCONN_RESULT *xconn_result_reason,CORE_CONNECTION *pcc);
#endif

#ifdef ENABLE_XTV_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCGetPurchaseDataBundleOnEventBoundary
 *  Description   : Put a request for FECM in the stream if the event reference has changed.
 *                  Also change the current event_id to new event_id got from EITPF
 *
 *  Parameters    :
 *            XCONNECTION xconnection, SERVICE_REF *service_ref
 *  Changes       :
 *            None
 *  Returns       :
 *            OK : If FECM request is placed.
 *            NOT_OK : If FECM request is not placed.
 *
 ******************************************************************************/
STATUS XCGetPurchaseDataBundleOnEventBoundary(XCONNECTION xconnection, SERVICE_REF *service_ref)
{
    STATUS status = NOT_OK;
    DVB_EVENT_REF event_ref = {0};
    USHORT event_id;
    CORE_CONNECTION *pcc = NULL;
#ifdef CORE_BLOCK_PURCHASE_BUNDLE_REQ_FOR_RB
    XCONN_EXT_INFO  Xcon_ext_Info;
#endif

    do
    {

        status = XCGetCoreConnection(xconnection, &pcc);
        if(OK != status)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "XCGetCoreConnection failed 0x%x",status));
            break;
        }
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                          "XCGetCoreConnection for xconn:%d status 0x%x pcc->conn_type %d\n",xconnection,status, pcc->conn_type));
        if(XCONNTYPE_SCHEDULED_RECORD != pcc->conn_type)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "This is not record xconn, hence FECM request is not required"));

            break;
        }
#ifdef CORE_BLOCK_PURCHASE_BUNDLE_REQ_FOR_RB
        if((XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type) &&
            (X48_GetXconnExtendedInfo(xconnection, RECORD_EXT_INFO, &Xcon_ext_Info) == X_OK) &&
            (Xcon_ext_Info.INFO.record.recording_con_type == CONTENT_TYPE_RB))
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "This is RB record xconn, hence FECM request is not required"));
            break;
    }
#endif

        status = XCGetDvbEventRef(xconnection,&event_ref);
        if(OK != status)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "XCGetDvbEventRef failed 0x%x",status));
            break;
        }

        status = ExtractPFEventId(service_ref, &event_id, xconnection);
        if(OK != status)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "ExtractPFEventId failed 0x%x",status));
            break;
        }

        if(event_id == event_ref.event_id)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "There is no change in event id %d",event_ref.event_id));

            break;
        }

        status = XCSetDvbEventId(xconnection, event_id);
        if(OK != status)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "XCSetDvbEventId failed 0x%x",status));
            break;
        }

        event_ref.event_id = event_id;

        /*Disable further requests on FECM<Purchase Bundles for this Xconnection>*/
        DisableFECMRequests(xconnection);

        /* Enable FECM with new event id */
        status = (STATUS)CA_GetPurchaseDataBundle((TAG)xconnection,&event_ref);
        if(OK != status)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XC_GetPurchaseDataBundleOnEventBoundary",
                "CA_GetPurchaseDataBundle failed 0x%x",status));
        }

    }while(FALSE);

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : XCInitializeFileProdClassMethods
 *  Description   : Initialises Function pointers for File Producer ( Playback)
 *
 *  Parameters    :
 *        PRODUCER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeFileProdClassMethods(PRODUCER_CLASS * prod_class)
{
    /* Initialise internal producer methods */
    prod_class->allocate                    = XCFileProducerAllocate;
    prod_class->xconn_run                   = XCFileProducerRun;
    prod_class->xconn_stop                  = XCFileProducerStopRun;
    prod_class->lock_pmt                    = XCFileProducerLockPmt;
    prod_class->unlock_pmt                  = XCFileProducerUnlockPmt;
    prod_class->file_error                  = XCFileProducerFileError;
}

/*****************************************************************************
        FILE PRODUCER HANDLING CODE
******************************************************************************/


/*********************************************************************/
/* Function: XCFileProducerInitConstruct                           */
/*                                                                   */
/* Description: Initialise function pointers and other fields        */
/*   for a structure of type XC_FILE_PRODUCER                        */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_FILE_PRODUCER * IN Pointer to the file-producer structure to */
/*                         be initialised.                           */
/*********************************************************************/
void XCFileProducerInitConstruct(XC_FILE_PRODUCER *pfp, DEVICE_NO indx)
{
    UBYTE num_xconn;

    XCGetLock();

    /* Pointers to object functions initialistion */
    pfp->prod.prod_device.dev_no = indx;  /* used as indx of file-producer array */

    pfp->prod.config_before_demux_init = XCFileProducerConfig;
    pfp->prod.config_after_demux_init = NULL;
    pfp->prod.end = XCFileProducerEnd;

    /* Initialise file-producer state machine */
    pfp->prod.prod_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise producer type as a FILE */
    pfp->prod.prod_device.dev_type = DEVICE_TYPE_FILE;
    pfp->prod.prod_device.dev_sub_type = (ULONG)DEVICE_FILE_PLAYBACK;

    /* Initialise core_connection pointers */
    for (num_xconn=0; num_xconn<MAX_XCONN_SHARING_PRODUCER; num_xconn++)
    {
        pfp->prod.pcc[num_xconn] = NULL;
    }

    pfp->drm_protected = FALSE;

    XCFreeLock();
}

#ifdef ENABLE_PVR_WITH_DRM

/*******************************************************************************
 *
 *  Function Name : XCFileProducerSetDRMProtectection
 *  Description   : retrieved the drm protection property for the recorded file and sets it in file producer
 *
 *  Parameters    : pprod: pointer to the file producer structure.
 *  Changes       : File producer drm protection
 *  Returns       :  void
 *
 ******************************************************************************/
static void XCFileProducerSetDRMProtectection(XC_FILE_PRODUCER* pprod)
{
    XCONN_EXT_INFO xconn_ext_info;

    memset((void*)&xconn_ext_info, 0 , sizeof(xconn_ext_info));

    xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_ENCRYPTION_TYPE;

    if (X_OK == X48_GetXconnExtendedInfo(pprod->prod.pcc[NOT_SHARED_INDEX]->xconnection, PROGRAM_EXT_INFO, &xconn_ext_info))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "XCFileProducerSetDRMProtectection",
                    "xconn '%d', encryption_type '%d'",
                    pprod->prod.pcc[NOT_SHARED_INDEX]->xconnection,xconn_ext_info.INFO.program.prog_info.encryption_type ));

        if(xconn_ext_info.INFO.program.prog_info.encryption_type == XCONTENT_ENCRYPTION_TYPE_DRM)
        {
            pprod->drm_protected = TRUE;
        }
        else /*else encryption_type is CA*/
        {
            pprod->drm_protected = FALSE;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerSetDRMProtectection",
            "Error for xconn '%d'",
            pprod->prod.pcc[NOT_SHARED_INDEX]->xconnection));
    }
}

/*******************************************************************************
 *
 *  Function Name : XCFileConsumerSetDRMProtectection
 *  Description   : retrieved the drm protection property for the recorded file and sets it in file consumer
 *
 *  Parameters    : pcons: pointer to the file producer structure.
 *  Changes       : File producer drm protection
 *  Returns       :  void
 *
 ******************************************************************************/
static void XCFileConsumerSetDRMProtectection(XC_FILE_CONSUMER* pcons)
{
    XCONN_EXT_INFO xconn_ext_info;

    memset((void*)&xconn_ext_info, 0 , sizeof(xconn_ext_info));

    xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_ENCRYPTION_TYPE;

    if (X_OK == X48_GetXconnExtendedInfo(pcons->cons.pcc->xconnection, PROGRAM_EXT_INFO, &xconn_ext_info))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "XCFileConsumerSetDRMProtectection",
                    "xconn '%d', encryption_type '%d'",
                    pcons->cons.pcc->xconnection,xconn_ext_info.INFO.program.prog_info.encryption_type ));

        if(xconn_ext_info.INFO.program.prog_info.encryption_type == XCONTENT_ENCRYPTION_TYPE_DRM)
        {
            pcons->drm_protected = TRUE;
        }
        else /*else encryption_type is CA*/
        {
            pcons->drm_protected = FALSE;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerSetDRMProtectection",
            "Error for xconn '%d'",
            pcons->cons.pcc->xconnection));
    }
}

/*******************************************************************************
 *
 *  Function Name : XCIsContentDRMProtected
 *  Description   : retrieved the drm protection property from file producer struct
 *
 *  Parameters    : pcc: core connection structure
 *  Changes       : None
 *  Returns       :  TRUE: if file is drm protected
                           FALSE: otherwise
 *
 ******************************************************************************/
BOOLEAN XCIsContentDRMProtected(CORE_CONNECTION *pcc )
{
    XC_FILE_PRODUCER *pfp = NULL;
    XC_FILE_CONSUMER *pfc = NULL;
    BOOLEAN drm_protected = FALSE;

    if(XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type)
    {
        pfc = (XC_FILE_CONSUMER*)pcc->pcons;

        drm_protected = pfc->drm_protected;
    }
    else
    {
        pfp = (XC_FILE_PRODUCER *)pcc->pprod;

        drm_protected = pfp->drm_protected;
    }

    return drm_protected;
}

/*******************************************************************************
 *
 *  Function Name : XCIsContentAuthorisedForDecoding
 *  Description   :
 *  Parameters    : pcc: core connection structure
 *  Changes       : None
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN XCIsContentAuthorisedForDecoding(CORE_CONNECTION *pcc )
{
    BOOLEAN is_authorised = FALSE;
    if(TRUE == XCIsContentDRMProtected(pcc))
    {
        if(TRUE == pcc->drm_licenseinfo_set)
        {
            is_authorised = TRUE;
        }
    }
    else
    {
        is_authorised = TRUE;
    }
    return is_authorised;
}

#endif


/*********************************************************************/
/* Function: XCFileProducerConfig                                    */
/*                                                                   */
/* Description: Open the file to do playback, report an error to PSC */
/*       if the file was not correctly opened and change state       */
/*       machine to ALLOCATED if everything ok.                      */
/*                                                                   */
/* Returns:                                                          */
/*   OK: if initialised properly                                     */
/*   NOT_OK: if not initialised properly                             */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_PRODUCER * IN Pointer to the file-producer to be initialised */
/*   UBYTE IN: xconn index, not used if producer is a file           */
/*********************************************************************/
static STATUS XCFileProducerConfig(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_FILE_PRODUCER *pfp = (XC_FILE_PRODUCER *)pprod;
    STATUS status  = NOT_OK;

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

#ifdef ENABLE_PVR_WITH_DRM
    XCFileProducerSetDRMProtectection(pfp);
#endif

    xconn_index = xconn_index;      /*To Solve PCLint warning 715:Symbol not referenced*/
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFileProducerConfig","XCONN_DBG - at[%u] XCFileProducerConfig (calling PlbOpenPlayback ) DRM protection[%d]", OSTimeGet(), pfp->drm_protected));

    if(pfp->prod.prod_device.dev_state == DEVICE_UNALLOCATED)
    {
        /* Allocate a buffer to PMT retrieval */
        XconnectionCreatedPlaybackPmt(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection);

        /* Note.- prod_device is used as file tag */
        if (PlbOpenPlayback(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection,
                            pfp->file_name, pfp->drm_protected) == OK)
        {
            XCGetLock();
            pfp->prod.prod_device.dev_state = DEVICE_CONFIGURED;
            XCFreeLock();

#ifdef METADATA_NOT_INCLUDED
            ReadPmtFromDisk(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection);
#endif
        }
        else
        {
             XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerConfig", "PlbOpenPlayback failed for '%s'", pfp->file_name));
        }
    }

    if(pfp->prod.prod_device.dev_state == DEVICE_CONFIGURED)
    {
        status = OK;    /* If it was initialised or it had been already initialised */
    }

    if ((status != OK) && (pprod->pcc[NOT_SHARED_INDEX]->notify_client)) /* Notify error to PSC */
    {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.num_clients; client_index++)
            {
                if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
                }
            }
#else
            if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_connected))
            {
                 (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_connected)(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
            }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerConfig", "Notify error file %d", pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCFileProducerAllocate
 *  Description   : Change status of the file producer. Now it is assigned to an
 *                  active xconnection (not pending).
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          None
 *
 ******************************************************************************/
static void XCFileProducerAllocate (XC_PRODUCER *pprod)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerAllocate","XCONN_DBG - at[%u] XCFileProducerAllocate", OSTimeGet() ));

    if (pprod->prod_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pprod->prod_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }

}


/*********************************************************************/
/* Function: XCFileProducerRun                                       */
/*                                                                   */
/* Description: Start playback, report an error to PSC if file is    */
/*       not running properly and change state machine to RUNNING    */
/*       if everything ok.                                           */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS: notifying if the file was started properly for playback */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_PRODUCER * IN Pointer to the file-producer to be             */
/*                         started.                                  */
/*********************************************************************/
static STATUS XCFileProducerRun(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    xconn_index = xconn_index;      /*To Solve PCLint warning 715:Symbol not referenced*/
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerRun","XCONN_DBG - at[%u] XCFileProducerRun (Calling PlbStartPlayback)", OSTimeGet() ));

    /*Check for xconn type added to avoid calling HDIStartPlay from producer run. It is called from XCNetworkConsumerCaRun after authorisation*/
    if((XCONNTYPE_PLAY_DRM_TO_NETWORK != pprod->pcc[NOT_SHARED_INDEX]->conn_type) && (XCONNTYPE_PLAY_TO_VERTICAL_DEVICE != pprod->pcc[NOT_SHARED_INDEX]->conn_type))
    {

    if(PlbStartPlayback(pprod->pcc[NOT_SHARED_INDEX]->xconnection) == OK)
    {
        status = OK;
    }
    else    /* Notification to PSC */
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pprod->pcc[NOT_SHARED_INDEX]->client_list.num_clients; client_index++)
        {
           if(NULL != (pprod->pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
           {
               (void)(*pprod->pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pprod->pcc[NOT_SHARED_INDEX]->xconnection, XCONN_RUN_RESULT_ERROR_PLAYBACK_START_FAIL);
           }
        }
#else
        if(NULL != (pprod->pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_running))
        {
            (void)(*pprod->pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_running)(pprod->pcc[NOT_SHARED_INDEX]->xconnection, XCONN_RUN_RESULT_ERROR_PLAYBACK_START_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerRun", "Notify error start file %d", pprod->pcc[NOT_SHARED_INDEX]->xconnection));
    }
    }
    else
    {
        status = OK;
    }
    return(status);
}


/*********************************************************************/
/* Function: XCFileProducerStopRun                                   */
/*                                                                   */
/* Description: Stop playback, notify to PSC if file was stopped     */
/*       properly or because some error, and change state machine to */
/*       ALLOCATED.                                                  */
/*                                                                   */
/* Returns:                                                          */
/*  OK: if stopped properly.                                         */
/*  NOT_OK: if not stopped properly.                                 */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_PRODUCER * IN Pointer to the file-producer to be             */
/*                         stopped.                                  */
/*********************************************************************/
static STATUS XCFileProducerStopRun(XC_PRODUCER *pprod)
{
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerStopRun","XCONN_DBG - at[%u] XCFileProducerStopRun (Calling PlbStopPlayback)", OSTimeGet() ));

    /*Check for xconn type added to avoid calling HDIStopPlay from producer stop run. It is called from consumer stop run.*/
    if (( pprod->pcc[NOT_SHARED_INDEX]->conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK) || ( pprod->pcc[NOT_SHARED_INDEX]->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE))
    {
            status = OK;
    }
    else
    {
        if(PlbStopPlayback(pprod->pcc[NOT_SHARED_INDEX]->xconnection) == OK)
        {
            status = OK;
        }
        else
        {
        /* Notification will be sent to PSC for not properly stopping the playback */
        X48_CONN_Notify_Stopped(pprod->pcc[NOT_SHARED_INDEX]->xconnection, XCONN_STOP_RESULT_ERROR_FILE_FAILED);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerStopRun", "Notify error stop file %d", pprod->pcc[NOT_SHARED_INDEX]->xconnection));
        }
    }

    return(status);
}


/*********************************************************************/
/* Function: XCFileProducerEnd                                     */
/*                                                                   */
/* Description: Close the file opened to playback and change the     */
/*       status machine to UNALLOCATED. Free playback resource.      */
/*      Take care, when this fuction is called, the xconnection      */
/*      has been destroyed!!!                                        */
/*                                                                   */
/* Returns:                                                          */
/*   void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_PRODUCER * IN Pointer to the file-producer to be finished    */
/*   UBYTE IN: xconn index, not used if producer is a file           */
/*********************************************************************/
static void XCFileProducerEnd(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = OK;

    xconn_index = xconn_index;      /*To Solve PCLint warning 715:Symbol not referenced*/
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerEnd", "XCONN_DBG - at[%u] XCFileProducerEnd (Calling PlbEndPlayback)", OSTimeGet() ));
    /* Free PMT playback buffer. This has to be done only if
    the file was properly allocated before. */
    XconnectionDestroyedPlaybackPmt(pprod->pcc[NOT_SHARED_INDEX]->xconnection);

    /* Notify Playback task */
    status = PlbEndPlayback(pprod->pcc[NOT_SHARED_INDEX]->xconnection);
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerEnd", "xconn %d PlbEndPlayback returns %d ", pprod->pcc[NOT_SHARED_INDEX]->xconnection, status));

    XCGetLock();
    pprod->prod_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
}


/*********************************************************************/
/* Function: XCFileProducerLockPmt                                   */
/*                                                                   */
/* Description: Function to obtain a PMT in a thread-safe manner.    */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS: notifying if the PMT was correctly locked               */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION IN Xconnection where PMT should be locked           */
/*   UBYTE ** OUT Pointer to the PMT data                            */
/*   DB_ACCESS_CONTROL * OUT Not used in this function but it has    */
/*      to be defined because this is a method in XC_PRODUCER        */
/*   USHORT IN service id, not used when playback but it is also     */
/*      in the prototype of the general method.                      */
/*********************************************************************/
static STATUS XCFileProducerLockPmt(XCONNECTION xconnection, UBYTE **pmt,
        DB_ACCESS_CONTROL * pmt_access_ctrol, USHORT service_id)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;

    service_id = service_id;  /*To Solve PCLint warning 715:Symbol not referenced*/
    pmt_access_ctrol = pmt_access_ctrol;      /*To Solve PCLint warning 715:Symbol not referenced*/
    if (XCGetCoreConnection(xconnection, &pcc) == OK)    /* xconnection exists */
    {
        if (pcc->state > XC_CONFIGURED)
        {
            status = LockPmtPlayBuff(xconnection, pmt);
        }
    }
    return status;
}


/*********************************************************************/
/* Function: XCFileProducerUnlockPmt                                 */
/*                                                                   */
/* Description: Function to release a PMT in a thread-safe manner    */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNECTION IN xconnection to where PMT should be unlocked      */
/*   DB_ACCESS_CONTROL * IN Not used here. Declared because it is    */
/*      necessary because this is a method of the generic object     */
/*      XC_PRODUCER                                                  */
/*********************************************************************/
static void XCFileProducerUnlockPmt(XCONNECTION xconnection,
        DB_ACCESS_CONTROL * pmt_access_ctrol)
{
    CORE_CONNECTION *pcc = NULL;

    pmt_access_ctrol = pmt_access_ctrol;      /*To Solve PCLint warning 715:Symbol not referenced*/
    if (XCGetCoreConnection(xconnection, &pcc) == OK)    /* xconnection exists */
    {
        if (pcc->state > XC_CONFIGURED)
        {
            (void)UnlockPmtPlayBuff(xconnection);
        }
    }
}

/*********************************************************************
* Function: XCFileConvertSHIMErrorToXconnError
*
* Description: Function to Convert SHIM Error code To Xconn Error code
*
* Returns:     Void
*
*
* Parameters:[IN] FILE_STATUS error
*                 [OUT]XCONN_CONNECT_RESULT *xconn_error
*********************************************************************/

static void XCFileConvertSHIMErrorToXconnError(FILE_STATUS error,
                                                   XCONN_CONNECT_RESULT *xconn_error)
{

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConvertSHIMErrorToXconnError Entry",
                                                         "SHIM Error = %x ",error));

    switch(error)
    {
        case READ_ERROR:
        case SHARE_ERROR:
        case RESOURCE_ERROR:
        case NOT_FOUND:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;
        }
        break;

        case SERVER_CONNECTION_ERROR:
        {
            *xconn_error = XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR;
        }
        break;

        case SERVER_ACCESS_FORBIDDEN:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN;
        }
        break;

        case SERVER_BUSY:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_MAX_SESSION_REACHED;
        }
        break;

        case CLIENT_CONNECTION_FAILED:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED;
        }
        break;

        case CLIENT_CONNECTION_LOST:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN;
        }
        break;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        case HDISHIM_NO_PMT:
        case HDISHIM_NETWORK_MDI_ERROR:
        {
            *xconn_error = XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED;
        }
        break;

        /* Need to Map Proper Error to xtv*/
        case HDISHIM_CDI_ERROR:
        {
            *xconn_error = XCONN_CONNECT_RESULT_WARN_UNEXPECTED_RUN;
        }
        break;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

        default:
        {
            *xconn_error = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;
        }
        break;

    }


    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConvertSHIMErrorToXconnError Exit",
                           "SHIM Error = %x, xconn_error = %d",error, *xconn_error));

}


/*********************************************************************
* Function: XCFileProducerFileError
*
* Description: Process file errors reported by drivers when playback
*      Those errors are reported via HDI_EV_FILE_ERROR_XT
*      and passed here from ActionFileError if it is a playback
*      xconnection.
*
* Returns:
*   Void
*
* Parameters:
*   XC_PRODUCER * IN Pointer to the file-producer
*   FILE_STATUS * IN Error reported by Drivers (Defined in HDI)
*********************************************************************/
static void XCFileProducerFileError(XC_FILE_PRODUCER *pfp, FILE_STATUS error)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_CONNECT_RESULT xconn_error = XCONN_CONNECT_RESULT_ERROR_FILE_FAILED;

    switch(error)
    {
        case FILE_EOF:
        case FILE_START_OF_FILE:
        case NETWORK_READ_TIME_OUT:

            if(pfp->prod.pcc[NOT_SHARED_INDEX]->state > XC_ESTABLISHED)
            {
                /* Notify Playback task */
                if (pfp->prod.pcc[NOT_SHARED_INDEX]->notify_client)
                {
                    if(error == FILE_EOF)
                    {
                        PlbReachedEOF(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection);
                    }
                    else if(error == FILE_START_OF_FILE)
                    {
                        PlbReachedBOF(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection);
                    }
                    else
                    {
                        /* CQ 1152647 : Exposing ARA error code To EPGE for MRDVR Phase-1.*/
                        PlbNwReadTimeOut(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection);
                    }
                }
            }
            break;
/* Unsafe removal of hdd for dvrlite can cause read error. Ignoring that error as it results in blank screen */
#if !(defined ENABLE_USB_XTVLITE_SUPPORT) || !(defined ALIGN_WITH_OVP)
        case READ_ERROR:
#endif
        case SHARE_ERROR:
        case RESOURCE_ERROR:
        case NOT_FOUND:
        case SERVER_CONNECTION_ERROR:
        case SERVER_ACCESS_FORBIDDEN:
        case SERVER_BUSY:
        case CLIENT_CONNECTION_FAILED:
        case CLIENT_CONNECTION_LOST:

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        case HDISHIM_NO_PMT:
        case HDISHIM_NETWORK_MDI_ERROR:
        case HDISHIM_CDI_ERROR:
        case WRITE_ERROR:
        case DELETE_FAILURE:
        case CREATE_FAILURE:
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

            /* If xconnection running, we have to stop producer and consumer */
            if (pfp->prod.pcc[NOT_SHARED_INDEX]->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pfp->prod.pcc[NOT_SHARED_INDEX], XC_CONFIGURED);
            }
            if (pfp->prod.pcc[NOT_SHARED_INDEX]->notify_client)
            {
                /* CQ 1152647 : Exposing ARA error code To EPGE for MRDVR Phase-1.*/
                XCFileConvertSHIMErrorToXconnError(error,&xconn_error);

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.num_clients; client_index++)
                {
                    if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, xconn_error);
                    }
                }
#else
                if(NULL != (pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pfp->prod.pcc[NOT_SHARED_INDEX]->notification_functions.xconn_notify_handler.xconn_notify_connected)(pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection, xconn_error);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileProducerFileError",
                                           "Notify (conn) error accessing file %d",
                                            pfp->prod.pcc[NOT_SHARED_INDEX]->xconnection));
            }
            break;

        /* Imposible or not processed values */
        case FILE_OK:           /* no action is taken */
        default:
            break;
    }
}



/*****************************************************************************
                FILE CONSUMER HANDLING CODE
******************************************************************************/
/*******************************************************************************
 *
 *  Function Name : XCInitializeFileConsClassMethods
 *  Description   : Initialises Function pointers for File Consumer ( Record)
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeFileConsClassMethods(CONSUMER_CLASS *cons_class)
{
    /* Initialise internal producer methods */
    cons_class->config              = XCFileConsumerConfig;
    cons_class->allocate            = XCFileConsumerAllocate;
    cons_class->xconn_run           = XCFileConsumerRun;
    cons_class->xconn_stop          = XCFileConsumerStopRun;
    cons_class->end                 = XCFileConsumerEnd;
    cons_class->cons_notify_new_pmt = XCFileConsumerNotifyNewPmt;
    cons_class->ca_run              = XCFileConsumerCARun;
    cons_class->ca_stop             = XCFileConsumerCAStop;
    cons_class->get_comp_info       = XCFileConsumerGetCompInfo;
    cons_class->file_error          = XCFileConsumerFileError;
}

/*********************************************************************/
/* Function: XCFileConsumerInitConstruct                           */
/*                                                                   */
/* Description: Initialise the function pointers and private data    */
/*   for a structure of type XC_FILE_CONSUMER                        */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_FILE_CONSUMER * IN Pointer to the file-consumer structure to */
/*                         be initialised.                           */
/*********************************************************************/
void XCFileConsumerInitConstruct(XC_FILE_CONSUMER *pfc, DEVICE_NO indx)
{
    XCGetLock();

    /* Pointers to object functions initialistion */
    pfc->cons.cons_device.dev_no = indx;  /* indx of file-consumer array */

    pfc->cons.ca_enable_service = CA_EnableServiceRecord;

    /* Initialise file-consumer state machine */
    pfc->cons.cons_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise consumer type as a FILE */
    pfc->cons.cons_device.dev_type = DEVICE_TYPE_FILE;

    pfc->cons.cons_device.dev_sub_type = (ULONG)DEVICE_FILE_RECORD;

    pfc->drm_protected = FALSE;

    XCFreeLock();
}


/*********************************************************************
 * Function: XCFileConsumerConfig
 *
 * Description: Due to limitations in the XTVFS and Verifier,
 *   we have to close the file every time we stop the recording
 *   xconnection. Because of this and to be consistant, we don't open
 *   the file in this function but in XCFileConsumerRun.
 *
 * Returns:
 *   OK
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be initialised
 *********************************************************************/
static STATUS XCFileConsumerConfig(XC_CONSUMER *pcons)
{
    XC_FILE_CONSUMER *pfc = (XC_FILE_CONSUMER *)pcons;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerConfig","XCONN_DBG - at[%u] XCFileConsumerConfig (change consumer availability to configured)", OSTimeGet() ));

#ifdef ENABLE_PVR_WITH_DRM
    XCFileConsumerSetDRMProtectection(pcons);
#endif

    XCGetLock();

    pfc->cons.cons_device.dev_state = DEVICE_CONFIGURED;

    XCFreeLock();

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCFileConsumerAllocate
 *  Description   : Change status of the file consumer. Now it is assigned to an
 *                  active xconnection (not pending).
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          None
 *
 ******************************************************************************/
static void XCFileConsumerAllocate (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerAllocate","XCONN_DBG - at[%u] XCFileConsumerAllocate (change consumer availability to allocated)", OSTimeGet() ));

    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pcons->cons_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }

}


/*********************************************************************
 * Function: XCFileConsumerRun
 *
 * Description: Executed when PSC request the xconnection to be running.
 *              We open the file at this stage due to
 *              limitations on XTVFS and Verifier.
 *              The PIDs are configured in the Demux and the first
 *              PMT stored in the HDD.
 *              The list of PIDs to be recorded are given to the verifier.
 *              Notification of being running will be done as soon
 *              as the Verifier allow this program to be recorded
 *
 * Returns:
 *   STATUS: notifying if the file was open properly for recording
 *
 * Parameters:
 *   XC_CONSUMER * IN Pointer to the file-consumer to be started.
 *********************************************************************/
static STATUS XCFileConsumerRun(XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
#ifdef METADATA_NOT_INCLUDED
    XCONNECTION xconnection;
#endif
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerRun","XCONN_DBG - at[%u] XCFileConsumerRun (calling XCFileConsumerOpenFile)", OSTimeGet() ));
    if (XCFileConsumerOpenFile(pcons) == OK)
    {
        /* This function is going to program the PIDs in the demux and save the
        partial PMT using the HDI with the information extracted from favourite
        language, subtitles, etc */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerRun", "SelectStreams %d", pcons->pcc->xconnection));
        SelectStreamsForRecording(pcons->pcc->xconnection);

#ifdef METADATA_NOT_INCLUDED
        if (XCGetXconnByType(&xconnection,XCONNTYPE_PLAYBACK) == OK)
        {
            ReadPmtFromDisk(xconnection);
        }
#endif
        /* Ulive01912923 */
        UpdateCaSystem(pcons->pcc->xconnection);

        status = OK;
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
                    (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                 }
            }
#else
            if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
            {
                (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
            }
#endif
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerRun", "Notify error open file %d", pcons->pcc->xconnection));
        }
    }
    return (status);
}


/*********************************************************************
 * Function: XCFileConsumerStopRun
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
static STATUS XCFileConsumerStopRun(XC_CONSUMER *pcons)
{
	STATUS status = OK;

	XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerStopRun","XCONN_DBG - at[%u] XCFileConsumerStopRun (calling RecStopRecord)", OSTimeGet() ));

	/* CQ 1257661 - Modification of Stop Recording sequence flow at CORE component
	 *
	 * Reason for the Modification of existing Recording stop flow
	 * ===========================================================
	 * As per our current implementation, we are calling the HDI and CASM interfaces in the following order.
	 *
	 *	a.  RecStopRecord ( )
	 *	b.  DisableCaSystem ( ) (Async msg to SVM)
	 *	c.  RecCloseFile
	 *
	 * When we do the order of calls like above, we are getting the "Invalid handle error" from RECCTL_CloseRecordControl ( )
	 * function at verifier module while making the condition check like whether remux handle is valid or not. But that
	 * remux handle was already closed at RecCloseFile ( ) function if it was called before RECCTL_CloseRecordControl ()
	 * function. This RECCTL_CloseRecordControl () function is called from
	 * X_ServiceComponentInfo <- DisableService <- CA_DisableService <- DisableCaSystem.
	 *
	 * So that only we planned to change the existing order like below to avoid this error, But end user level it will not
	 * be cause for any issue.
	 *
	 * a.  CA_DisableService ( )
	 * b.  RecStopRecord ( )
	 * c.  RecCloseFile ( )
	 */

    /* ULive01473270 : CLONE of 1462494: Recording Failures because of sequence
     * change in XCFileConsumerStopRun() in the Main.
     * Because of the latest call sequence change as part of CQ 1257661, close
     * of ECM corruptor device is happening before the REMUX_CLOSE.
     * And hence in between these two calls the data recorded in HDD is non ECM
     * corrupted data. So changing the call sequence as below.
     *
     * a.  RecStopRecord ( )
     * b.  CA_DisableService ( )
     * c.  RecCloseFile ( )
     *
     */

    /* Check if we have to stop recording */
    if(pcons->pcc->state == XC_RUNNING)
    {
        if (RecStopRecord(pcons->pcc->xconnection) != OK)
        {
            status = NOT_OK;

            /* Notification wil be sent to PSC for not properly stopping the recording */
            X48_CONN_Notify_Stopped(pcons->pcc->xconnection, XCONN_STOP_RESULT_ERROR_FILE_FAILED);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerStopRun", "Notify error stop file %d", pcons->pcc->xconnection));
        }
    }

#ifdef XPUSH_USED
    /*Disable further requests on FECM<Purchase Bundles for this Xconnection>*/
    DisableFECMRequests(pcons->pcc->xconnection);
#endif
    /* inform verifier through CASM that current service has ceased */
    CA_DisableService((TAG)pcons->pcc->xconnection);

    RecCloseFile(pcons->pcc->xconnection);

    return(status);
}


/*********************************************************************
 * Function: XCFileConsumerEnd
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
static void XCFileConsumerEnd(XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerEnd","XCONN_DBG - at[%u] XCFileConsumerEnd(change consumer availability to unallocated)", OSTimeGet() ));
    XCGetLock();
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
}


/*********************************************************************/
/* Function: XCFileConsumerNotifyNewPmt                              */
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
static void XCFileConsumerNotifyNewPmt(XC_CONSUMER *pcons)
{
#ifdef ENABLE_MHC_SUPPORT
     UBYTE client_index;
#endif

#ifndef HANDLE_PMT_UPDATE_DURING_RECORD

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt", "XCONN_DBG - at[%u] XCFileConsumerNotifyNewPmt", OSTimeGet() ));
    if (pcons->pcc->state > XC_PENDING)
    {
        if (pcons->pcc->state == XC_CONFIGURED)    /* First PMT received */
        {
            XCGetLock();
            pcons->pcc->state = XC_ESTABLISHED;
            XCFreeLock();

            if (pcons->pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt", "Notify Connected %d", pcons->pcc->xconnection));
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

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt", "SelectStreams %d", pcons->pcc->xconnection));
            SelectStreamsForRecording(pcons->pcc->xconnection);

            /* Ulive01912923 */
            /* Notify Verifier through CASM. */
            UpdateCaSystem(pcons->pcc->xconnection);
        }
    }

#else /* HANDLE_PMT_UPDATE_DURING_RECORD not defined. */

    BOOLEAN valid_comp_present = FALSE;

   XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt",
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
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt", "Notify Connected %d", pcons->pcc->xconnection));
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
                /* This flag is set to TRUE only when there is a PMT update during recording.
                 * This is set to FALSE once we get a valid PMT & PSC has been informed.
                 * Changes made for CQ634549.
                 */
                valid_comp_present = ValidComponentInNewPmt( pcons->pcc->xconnection, XCGetServiceId(pcons->pcc) );

                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt",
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
             * recorded and the incoming pids; then decide whether to stop the recording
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

                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt",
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
                    XCONN_LEVEL1_DBG(( CORE_SEVERITY_WARNING, INS_FILE_LINE,"XCFileConsumerNotifyNewPmt",
                                   "Invalid PMT obtained for xconn:%d", pcons->pcc->xconnection ));
                }
            }

        }
        break;

        default:
        break;
    }
#endif /* HANDLE_PMT_UPDATE_DURING_RECORD */
}

/*******************************************************************************
 *
 *  Function Name : XCFileConsumerCARun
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
static STATUS XCFileConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_FILE_CONSUMER * pfc = (XC_FILE_CONSUMER *)pcons;
    ULONG i;
    STATUS status = OK;
#if defined (XPUSH_USED) || defined (ENABLE_PPV_REMOTE_BOOKING)
    DVB_EVENT_REF event_ref;
#endif
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun",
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
            if(pfc->es_ca_not_authorised[i])
            {
                b_es_ca_not_authorised = TRUE;
            }
        }

        if (!b_es_ca_not_authorised) /* all elementary streams authorised */
        {
#ifdef ENABLE_PVR_WITH_DRM
            if (pfc->drm_protected == TRUE)
            {
                status = VGSS_SetDRMLicenseId(pcons->pcc->xconnection);
            }

            if(status == OK)
            {
                if (pfc->drm_protected == TRUE)
                {
                    status = VGSS_UpdateLicenseData(pcons->pcc->xconnection);
                }

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "license updation status %d xconn[%d] ", status, pcons->pcc->xconnection));
                if(OK == status)
                {
#endif
                if (RecStartRecord(pcons->pcc->xconnection) == OK)
                {
                    XCGetLock();
                    pcons->pcc->state = XC_RUNNING;
                    XCFreeLock();

                    /* Notify the PSC that the xconnection is running */
                    if (pcons->pcc->notify_client)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "Notify running %d", pcons->pcc->xconnection));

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
    /* ULive01470582: Removed the multiple FECM request for the same event if MHC is enabled. It is moved out of xconnection notification */
	/* Added the define:ENABLE_PPV_REMOTE_BOOKING to get the purchase bundles for remotely booked PPV events */
#if defined(XPUSH_USED) || defined(ENABLE_PPV_REMOTE_BOOKING)
                    /* CQ2360945 : Getting the event reference from xconnection, if not available get it from src xlocator */
                    if(XCGetDvbEventRef(pcons->pcc->xconnection, &event_ref) == OK)
                    {
                        if(event_ref.event_id == 0)
                        {
                            ConvertXLocatorToDVB(&(pcons->pcc->src_cfg.type.event), &event_ref);
                        }

                        /*Disable further requests on FECM<Purchase Bundles for this Xconnection>*/
                        DisableFECMRequests(pcons->pcc->xconnection);
                        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", " Disable FECM and Request FECM thru CA_GetPurchaseDataBundle :%d",pcons->pcc->xconnection));
                        CA_GetPurchaseDataBundle((TAG)pcons->pcc->xconnection, &event_ref);
                    }
#endif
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
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "Notify error start file %d", pcons->pcc->xconnection));
                    }
                }
#ifdef ENABLE_PVR_WITH_DRM
        }
        else
        {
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
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "Notify error start file %d", pcons->pcc->xconnection));
                    }
                }
            }
            else
            {
            /* Notify the PSC that there was an error during DRM configuration while recording */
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

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "Notify error start file %d", pcons->pcc->xconnection));
            }
        }
#endif
        }
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCFileConsumerCAStop
 *  Description   : Called when CASM (Verifier) disables the decoding of some
 *                  stream.
 *                  If we have received at least one start notification then
 *                  call XCFileConsumerCARun.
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
static STATUS XCFileConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XC_FILE_CONSUMER * pfc = (XC_FILE_CONSUMER *)pcons;
    ULONG i;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    BOOLEAN b_es_ca_not_authorised = FALSE;
    XCONN_RESULT xconn_result_reason;


    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCAStop","XCONN_DBG - at[%u] XCFileConsumerCAStop", OSTimeGet() ));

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
        xconn_result_reason.stop_result_reason = XCONN_STOP_RESULT_WARN_CA;
        xconn_result_reason.run_result_reason = XCONN_RUN_RESULT_WARN_CA;
#ifdef ENABLE_PVR_WITH_DRM
        GetXConnResult(&xconn_result_reason,pcons->pcc);
#endif
        if (pcons->pcc->state == XC_RUNNING)
        {
            XCStopXconnection(pcons->pcc, XC_ESTABLISHED);

            if (pcons->pcc->notify_client)
            {
                /* Notify PSC that the xconnection has been stopped due to CA */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCAStop", "Notify (stop) warning CA %d", pcons->pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                       (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, xconn_result_reason.stop_result_reason);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pcons->pcc->xconnection, xconn_result_reason.stop_result_reason);
                }
#endif
                /* Notify PSC that from Core point of view, the xconn is again ready to run */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCAStop", "Notify Connected %d", pcons->pcc->xconnection));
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
                  XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCAStop", "Notify (running) warning CA %d", pcons->pcc->xconnection));
                /* Notify PSC that the xconnection is not running OK due to CA */
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    /* Notify PSC that the xconnection is not running OK due to CA */
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, xconn_result_reason.run_result_reason);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, xconn_result_reason.run_result_reason);
                }
#endif
            }
        }
    }

    return OK;
}


/*********************************************************************/
/* Function: XCFileConsumerFileError                              */
/*                                                                   */
/* Description: Process file errors reported by drivers when         */
/*         recording. Those errors are reported via                  */
/*         HDI_EV_FILE_ERROR_XT and passed here from ActionXConnFileError */
/*         if it is a recording xconnection.                         */
/*                                                                   */
/* Returns:                                                          */
/*   Void                                                            */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_CONSUMER * IN Pointer to the file-consumer                   */
/*   FILE_STATUS * IN Error reported by drivers (defined in HDI)     */
/*********************************************************************/
static void XCFileConsumerFileError(XC_FILE_CONSUMER *pfc, FILE_STATUS error)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_DEMUX_BUFFER_OVERFLOW_HANDLING
    STATUS status = NOT_OK;
#endif /*ENABLE_DEMUX_BUFFER_OVERFLOW_HANDLING*/

    switch(error)
    {
#ifdef ENABLE_DEMUX_BUFFER_OVERFLOW_HANDLING
        case WRITE_DELAY:
            /*  When MS (Media streamer XTV) detects a demux overflow, it notifies Shim.
                The same is notified to core as 'WRITE_DELAY'.Core stops the recording.
                Core sends a notification to PVR. This is a special notification that
                indicates that the connection is re-startable, after Core send a  OK to
                Resume notification */

            /*  If xconnection running, we have to stop it */
            if (pfc->cons.pcc->state > XC_ESTABLISHED)
            {
                status = XCStopXconnection(pfc->cons.pcc, XC_ESTABLISHED);
            }

            /*  If the xconnection is established but not running, Notify_Stopped is used
                to inform PSC. This is what PSC is expecting */
            /*  Notify that the xconnection has not been establised to PSC */
            if ((pfc->cons.pcc->notify_client) && (status == OK))
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pfc->cons.pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pfc->cons.pcc->xconnection, XCONN_STOP_RESULT_WARN_NEED_RESET);
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify XCONN_STOP_RESULT_WARN_NEED_RESET on xconn %d", pfc->cons.pcc->xconnection));
                    }
                    if(NULL != (pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pfc->cons.pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME);
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify XCONN_RUN_RESULT_OKAY_TO_RESUME on xconn %d", pfc->cons.pcc->xconnection));
                    }
                }
#else
                if(NULL != (pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pfc->cons.pcc->xconnection, XCONN_STOP_RESULT_WARN_NEED_RESET);
                     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify XCONN_STOP_RESULT_WARN_NEED_RESET on xconn %d", pfc->cons.pcc->xconnection));
                }
                if(NULL != (pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pfc->cons.pcc->xconnection, XCONN_RUN_RESULT_OKAY_TO_RESUME);
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify XCONN_RUN_RESULT_OKAY_TO_RESUME on xconn %d", pfc->cons.pcc->xconnection));
                }
#endif
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Client handler is not available, status %d", status));
            }
            break;
#endif /*ENABLE_DEMUX_BUFFER_OVERFLOW_HANDLING*/

        case WRITE_ERROR:
        case SHARE_ERROR:
        case CREATE_FAILURE:
        case RESOURCE_ERROR:
            /* If xconnection running, we have to stop it */
            if (pfc->cons.pcc->state > XC_ESTABLISHED)
            {
                XCStopXconnection(pfc->cons.pcc, XC_ESTABLISHED);
            }
            /* If the xconnection is established but not running, Notify_Stopped is used
            to inform PSC. This is what PSC is expecting */
            /* Notify that the xconnection has not been establised to PSC */
            if (pfc->cons.pcc->notify_client)
            {
                if(error == RESOURCE_ERROR)
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pfc->cons.pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                             (void)(*pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pfc->cons.pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE);
                        }
                    }
#else
                    if(NULL != (pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                         (void)(*pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pfc->cons.pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE);
                    }
#endif
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify (conn) error no HDD %d", pfc->cons.pcc->xconnection));
                }
                else
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pfc->cons.pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pfc->cons.pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pfc->cons.pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
                        }
                    }
#else
                    if(NULL != (pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                         (void)(*pfc->cons.pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pfc->cons.pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FILE_FAILED);
                    }
#endif
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerFileError", "Notify (conn) error access file %d", pfc->cons.pcc->xconnection));
                }
            }
            break;

        /* Imposible or not processed values */
        case FILE_EOF:            /* not posible in record */
        case READ_ERROR:        /* not posible in record */
        case NOT_FOUND:            /* not posible in record */
        case DELETE_FAILURE:    /* deleting is not controlled in Core */
        case FILE_OK:            /* no action is taken */
        case SERVER_CONNECTION_ERROR:
        case SERVER_ACCESS_FORBIDDEN:
        case SERVER_BUSY:
        case CLIENT_CONNECTION_FAILED:
        case CLIENT_CONNECTION_LOST:
        case NETWORK_READ_TIME_OUT:

        default:
            break;
    }
}


/*******************************************************************************
 *
 *  Function Name : XCFileConsumerOpenFile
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
static STATUS XCFileConsumerOpenFile(XC_CONSUMER *pcons)
{
    XC_FILE_CONSUMER *pfc = (XC_FILE_CONSUMER *)pcons;
    STATUS status;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerOpenFile","XCONN_DBG - at[%u] XCFileConsumerOpenFile (calling RecOpenRecord)", OSTimeGet() ));

    status = RecOpenRecord(pcons->pcc->xconnection, pfc->file_name, pfc->drm_protected);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCFileConsumerGetCompInfo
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
static STATUS XCFileConsumerGetCompInfo(XC_CONSUMER * pcons,
            MW_XSTREAM_TYPE psc_stream_type, COMPONENT_STATUS *comp_status, USHORT *pid)
{
    STATUS status = NOT_OK;

    pcons = pcons;                      /*To Solve PCLint warning 715:Symbol not referenced*/
    psc_stream_type = psc_stream_type;  /*To Solve PCLint warning 715:Symbol not referenced*/
    comp_status = comp_status;          /*To Solve PCLint warning 715:Symbol not referenced*/
    pid = pid;                          /*To Solve PCLint warning 715:Symbol not referenced*/

#if 0
    XC_FILE_CONSUMER * pfc = (XC_FILE_CONSUMER *)pcons;
    int i;
    int comp_index = 0xFF;

    /* Look for entry in PIDs list for that component */
    for (i=0; pfc->es_comp_list[i].es_scid != 0; i++)
    {
        if (((psc_stream_type == MW_XSTREAM_VIDEO_T) ||
            (psc_stream_type == MW_XSTREAM_PRIMARY_T)) &&
            ((pfc->es_comp_list[i].stream_type == MPEG_1_VIDEO) ||
            (pfc->es_comp_list[i].stream_type == MPEG_2_VIDEO)))
        {
            comp_index = i;
            break;
        }
        else if (((psc_stream_type == MW_XSTREAM_AUDIO_T) ||
            (psc_stream_type == MW_XSTREAM_PRIMARY_T)) &&
            ((pfc->es_comp_list[i].stream_type == MPEG_1_AUDIO) ||
            (pfc->es_comp_list[i].stream_type == MPEG_2_AUDIO) ||
            (pfc->es_comp_list[i].stream_type == STREAM_ATSC_AC3)))
        {
            comp_index = i;
            /* don't break loop for PRIMARY_T, carry on looking for video */
            if (psc_stream_type == MW_XSTREAM_AUDIO_T)
            {
                break;
            }
        }
        else if((psc_stream_type == MW_XSTREAM_DATA_T) &&
            (pfc->es_comp_list[i].stream_type == DSMCC_DATA))
        {
            comp_index = i;
            break;
        }
    }

    if (comp_index != 0xFF) /* found the component */
    {
        *pid = pfc->es_comp_list[comp_index].es_scid;
        /* When recording, comp_status = xconn_status */
        if (pcons->pcc->state == XC_RUNNING)
        {
            *comp_status = CS_RUNNING;
        }
        else
        {
            *comp_status = CS_NOT_RUNNING;
        }
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCIsVideoRecording
 *  Description   : Auxiliary function to check if there is video in the
 *                  event being recorded.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons
 *  Changes       :
 *          None
 *  Returns       :
 *          OK
 *          NOT_OK
 *
 ******************************************************************************/
UBYTE XCIsVideoRecording(XC_CONSUMER *pcons)
{
    return(((XC_FILE_CONSUMER *)pcons)->video_recorded);
}


/*****************************************************************************
        HDI INTERFACE FUNCTIONS
******************************************************************************/


/*********************************************************************/
/* Function: ActionXConnFileError                                    */
/*                                                                   */
/* Description: This is the function executed when the event         */
/*              HDI_EV_FILE_ERROR_XT arrives from Drivers.           */
/*              It checks if the involved file is a producer or a    */
/*              consumer and it calls the private function in the    */
/*              file object to process the envent.                   */
/*                                                                   */
/* Returns:                                                          */
/*   OK                                                              */
/*   PARAMETER_ERROR                                                 */
/*                                                                   */
/* Parameters:                                                       */
/*   XC_CONSUMER * IN Pointer to the file-consumer                   */
/*   FILE_STATUS * IN Error reported by drivers (defined in HDI)     */
/*********************************************************************/
STATUS ActionXConnFileError(void *payload)
{
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;
    CORE_CONNECTION *pcc;
    STATUS status;
    XC_FILE_PRODUCER *pfp;
    XC_FILE_CONSUMER *pfc;
    XCONNECTION xconnection;
    FILE_STATUS error;


    /* Extract xconnection and error from payload */
    xconnection = ((HDI_PL_FILE_ERROR_XT *)payload)->xconnection;
    error = ((HDI_PL_FILE_ERROR_XT *)payload)->error;

    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        if(pcc->pprod->selected_fe == PDT_FILE)   /* check if it is a file-producer */
        {
            pfp = (XC_FILE_PRODUCER *)pcc->pprod;
            if(OK == RESGetProducerClass(DEVICE_TYPE_FILE,0,&prod_class))
            {
                (*(prod_class->file_error))(pfp, error);
            }

        }
        else if(pcc->pcons->cons_device.dev_type == DEVICE_TYPE_FILE)  /* check if it is a file-consumer */
        {
            pfc = (XC_FILE_CONSUMER *)pcc->pcons;
            if(OK == RESGetConsumerClass(DEVICE_TYPE_FILE, &cons_class))
            {
                (*(cons_class->file_error))(pfc, error);
            }

        }
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        else if(pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            pfp = (XC_FILE_PRODUCER *)(pcc->pprod);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXConnFileError", "xcon %u status %u", xconnection, status));
            if(OK == RESGetProducerClass(DEVICE_TYPE_NW_PRODUCER, DEVICE_NW_PROD_MEMORY,&prod_class))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXConnFileError", "xcon %u status %u", xconnection, status));
                (*(prod_class->file_error))(pfp, error);
            }
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXConnFileError", "xcon %u status %u", xconnection, status));
        }
#endif
        else    /* error, no file involved in this xconnection */
        {
            status = PARAMETER_ERROR;
        }
    }
    else    /* error, invalid xconnection */
    {
        status = PARAMETER_ERROR;
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionXConnFileError", "xcon %u status %u", xconnection, status));

    return(status);
}

#ifdef ENABLE_PVR_WITH_DRM
/*********************************************************************/
/* Function: GetXConnResult                                                                               */
/*                                                                                                                     */
/* Description: Calls CASm to get the Xconn result reason                                     */
/*         and returns the corresponding XCONN stop & run result                             */
/* Returns:   void                                                                                               */
/*                                                                                                                     */
/* Parameters:                                                                                                  */
/*   XCONN_RESULT * IN/OUT Pointer to XCONN_RESULT                                     */
/*   CORE_CONNECTION * IN Pointer to CORE_CONNECTION                                */
/*********************************************************************/
static void GetXConnResult(XCONN_RESULT *xconn_result_reason,CORE_CONNECTION *pcc)
{
    CADRM_AUTH_STATUS status;
    XCONN_STOP_RESULT stop_result_reason = XCONN_STOP_RESULT_WARN_CA;
    XCONN_RUN_RESULT run_result_reason = XCONN_RUN_RESULT_WARN_CA;

    CA_GetCaDrmAuthStatus(pcc->xconnection,&status);

    if(XC_RUNNING == pcc->state)
    {
        VGSSConvertDRMLicenseStatusToXconnStopWarn(status.drm_authstatus,&stop_result_reason);
    }
    else if (XC_WAITING_CA == pcc->state)
    {
        VGSSConvertDRMLicenseStatusToXconnRunWarn(status.drm_authstatus,&run_result_reason);
    }
    xconn_result_reason->stop_result_reason = stop_result_reason;
    xconn_result_reason->run_result_reason = run_result_reason;
}

#endif
#ifdef METADATA_NOT_INCLUDED

/*******************************************************************************
 *
 *  PMT Storage/retrieval functions in case we want to build Core4 to work
 *  without Metadata.
 *
 ******************************************************************************/
#define MAX_PMT_LENGTH  1000
extern HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData);

HDI_STATUS HDISavePmtDataXt (XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    CORE_CONNECTION *pcc;
    char *full_path;
    char file_pmt[40];
    HDI_STATUS status = NOT_OK;
    xtvfsFile file_handle;
    XTVFS_Trans trans_handle = 0xFF;
    XI64 pfilesize;
    XTVFSSTATUS xtvfs_status;

    /* Get directory to save the file */
    XCGetCoreConnection(xconnection, &pcc);
    full_path = (char *)((XC_FILE_CONSUMER *)pcc->pcons)->file_name;
    strcpy(file_pmt, full_path);
    strcat(file_pmt, "\\pmt.si");

    /* Save PMT in HDD */
    XI64SetLong(&pfilesize, 0, 0);
    xtvfs_status = XFS_Open(file_pmt,
        XFS_MODE_CREATE | XFS_MODE_WR_ONLY | XFS_MODE_DFS | XFS_MODE_TRUNCATE,
        &pfilesize, &file_handle);
    if (xtvfs_status == XTVFS_SUCCEED)
    {
        XTVFS_Write(file_handle, (char *)PmtData, (int)data_length, trans_handle);
        XTVFS_Close(file_handle);
        status = OK;
    }

    return(status);
}

HDI_STATUS ReadPmtFromDisk(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    char *full_path;
    char file_pmt[40];
    HDI_STATUS status = NOT_OK;
    xtvfsFile file_handle;
    UBYTE pmt_data[MAX_PMT_LENGTH];
    USHORT pmt_data_length;
    XI64 pfilesize;
    XTVFSSTATUS xtvfs_status;

    /* Get directory to read the file */
    XCGetCoreConnection(xconnection, &pcc);
    full_path = (char *)((XC_FILE_PRODUCER *)pcc->pprod)->file_name;
    strcpy(file_pmt, full_path);
    strcat(file_pmt, "\\pmt.si");

    /* Read file from HDD */
    XI64SetLong(&pfilesize, 0, 0);
    xtvfs_status = XFS_Open(file_pmt,
        XFS_MODE_READ | XFS_MODE_DFS,
        &pfilesize,
        &file_handle);
    if (xtvfs_status == XTVFS_SUCCEED)
    {
        pmt_data_length = XTVFS_Read(file_handle, (char *)pmt_data, (int)MAX_PMT_LENGTH);
        XTVFS_Close(file_handle);
        COREPmtTransferXt(xconnection, pmt_data_length, pmt_data);
        status = OK;
    }

    return(status);
}

void RemoveOldPmt(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    char *full_path;
    char file_pmt[40];

    /* Get directory to delete the file */
    XCGetCoreConnection(xconnection, &pcc);
    full_path = (char *)((XC_FILE_CONSUMER *)pcc->pcons)->file_name;
    strcpy(file_pmt, full_path);
    strcat(file_pmt, "\\pmt.si");

    /* Delete PMT file in HDD */
    XTVFS_Delete(file_pmt);
}
#endif /*METADATA_NOT_INCLUDED*/

/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor
*  File Name           :  fro_prod.c
*  Author              :  D.White
*  Originated          :
*
*  Description         :  Contains functions which implement front end init, config etc.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.40  $$Author:   prakashk  $$Date:   Jul 11 2007 18:34:40  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>        /* to use memcpy */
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
#include "hdievent.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_pvr.h"
#endif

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
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dvb.h"
#include "coretask.h"
#include "coredbg.h"
#include "nwplbsi.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "hdwrctrl.h"
#include "servctrl.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "svmevent.h"
#include "svmopctl.h"
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
#include "eitscan.h"
#include "null_cons_desc.h"
#include "svmconfigtable.h"

/*******************************************************************************
    LOCAL CONSTANTS & VARIABLES
*******************************************************************************/


/* To store the descriptor to be used to open the null consumer. It has to
be initialised by the application through APIManualTune given XCONNECTION_INVALID */

DELIVERY_DESC null_consumer_descriptor = {0}; /*initializing with all zero values*/
USHORT null_ts_id = 0;
USHORT null_network_id = 0;

/* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
extern USHORT DEFAULT_UPDATE_COMMON_TABLE[];
extern USHORT UPDATE_COMMON_TABLE_SIZE;
#endif
BOOLEAN g_null_tuned_before = FALSE;
BOOLEAN g_ip_null_tuned_before = FALSE;
#ifdef ENABLE_NWFILE_PLAYBACK
BOOLEAN g_nwf_null_tuned_before = FALSE;
#endif

void ResetNullTunedBeforeFlag(void);
void ResetIpNullTunedBeforeFlag(void);
void ResetNfwNullTunedBeforeFlag(void);
void SetNullTunedBeforeFlag(void);
void SetIpNullTunedBeforeFlag(void);
void SetNfwNullTunedBeforeFlag(void);
BOOLEAN GetNullTunedBeforeFlag(void);
BOOLEAN GetIpNullTunedBeforeFlag(void);
#ifdef ENABLE_NWFILE_PLAYBACK
BOOLEAN GetNfwNullTunedBeforeFlag(void);
#endif
void SetAllNullTunedBeforeFlag(void);

/*******************************************************************************
    PRIVATE FUNCTION PROTOTYPES
*******************************************************************************/

static STATUS XCFrontendConfig (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCFrontendAllocate (XC_PRODUCER *pprod);
static STATUS XCFrontendRun (XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCFrontendStopRun (XC_PRODUCER *pprod);
static void XCFrontendEnd (XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCFrontendLockPmt (XCONNECTION xconnection, UBYTE ** p_pmt,
        DB_ACCESS_CONTROL *pmt_access_control, USHORT service_id);
static void XCFrontendUnlockPmt (XCONNECTION xconnection,
        DB_ACCESS_CONTROL *pmt_access_control);
static STATUS XCFrontendTuneNewTS(XC_PRODUCER *pprod, UBYTE xconn_index);

static UBYTE MapDVBToAPIDescriptorTag(UBYTE tag);

/*******************************************************************************
 *
 *  Function Name : XCInitializeRFClassMethods
 *  Description   : Initialises Function pointers for RF FE
 *
 *  Parameters    :
 *        PRODUCER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeRFClassMethods(PRODUCER_CLASS * prod_class)
{
    /* Initialise internal producer methods */
    prod_class->allocate                    = XCFrontendAllocate;
    prod_class->xconn_run                   = XCFrontendRun;
    prod_class->xconn_stop                  = XCFrontendStopRun;
    prod_class->lock_pmt                    = XCFrontendLockPmt;
    prod_class->unlock_pmt                  = XCFrontendUnlockPmt;
}

/*******************************************************************************
 *
 *  Function Name : XCRFFrontendInitConstruct
 *  Description   : Initialises FRONTEND_PRODUCER structure members
 *                    and intialise front-end producer state machine.
 *
 *
 *  Parameters    :
 *        XC_FRONTEND_PRODUCER * : Pointer to the structure to be initialised
 *  Changes       :
 *        None
 *  Returns       :
 *        None
 *
 ******************************************************************************/
void XCRFFrontendInitConstruct(XC_FRONTEND_PRODUCER *pfp)
{
    UBYTE idx;

    XCGetLock();

    pfp->prod.config_before_demux_init = XCFrontendConfig;
    pfp->prod.config_after_demux_init = NULL;
    pfp->prod.end = XCFrontendEnd;

    if (pfp->prod_dev_state != PROD_DEV_INT)
    {
      pfp->prod_dev_state = PROD_DEV_NOT_USED;
    }

    /* Initialise state machine as UNALLOCATED */
    pfp->prod.prod_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise core_connection pointers */
    for (idx = 0; idx < MAX_XCONN_SHARING_PRODUCER; idx++)
    {
        pfp->prod.pcc[idx] = NULL;
        pfp->prod.prod_configure_state[idx] = PROD_NOT_CONFIGURED;
    }

    XCFreeLock();

    /* Initialise LNB hardware control - moved to XCInitresources */


}

/*******************************************************************************
 *
 *  Function Name : XCFrontendConfig
 *  Description   : Initialise front-end (LNB, 22KHz, etc) and internal
 *            fields of COREConnection related to service control. It also
 *            changes the front-end producer status machine from UNALLOCATED
 *            to ALLOCATED.
 *
 *
 *  Parameters    :
 *            XC_PRODUCER *: pointer to the producer to be initialised.
 *  Changes       :
 *            None
 *  Returns       :
 *            STATUS : status saying if the initialisation has been done properly.
 *
 ******************************************************************************/
static STATUS XCFrontendConfig (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    RF_FRONT_ENDS type;
    STATUS status = OK;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;
#ifndef CDI
    DBM_PL_NEW_TS_STATUS new_ts_status;
#endif
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)pprod;
    CORE_CONNECTION *pcc = pprod->pcc[xconn_index];
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT          sat_msg;

    SERVICE_REF service_ref = {0};
    DELIVERY_DESC delivery = {0};

    SERVICE_STATUS shared_service_status = SS_STARTUP;
    PL_SERVICE_STATUS payload;

#ifdef CORE_CONFIG_TABLE_ARRAY
    TABLE_PARAM table_param;
#endif /* CORE_CONFIG_TABLE_ARRAY */

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfig","XCONN_DBG - at[%u] XCFrontendConfig xconn_index %d", OSTimeGet(), xconn_index ));

    /* Translate producer type into frontend type */
    switch(pprod->selected_fe)
    {
        case PDT_SATFRONTEND:
            type = SATELLITE;
            break;
        case PDT_CABLEFRONTEND:
            type = CABLE;
            break;
        case PDT_DTTVFRONTEND:
            type = TERRESTRIAL;
            break;
        default:
            type = SATELLITE;    /* this should never occur! */
            break;
    }

    /* Check if resource has to be totally configured */
    /* CQ1503249: In a scenario where producer is in not allocated state but shared xconn
     *    is in configured state, perform activate of the frontend again. */
    if ((pprod->prod_device.dev_state == DEVICE_UNALLOCATED) || (FALSE == XCIsProducerConfigured(pprod)))
    {
        /*CQ771834: Changes in core for ATSC terrestrial (CJH)
          In CJH Case HDIActivateRfFrontEndXt() will return HARDWARE_RESTRICTION
          */
        status = HDIActivateRfFrontEndXt(pcc->xconnection, type, pprod->prod_device.dev_no);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfig","XCONN_DBG - at[%u] HDIActivateRfFrontEndXt returns %d",OSTimeGet(), status ));

/*CQ1291112*/
#ifdef CORE_CONFIG_TABLE_ARRAY
        memset(&table_param,0, sizeof(TABLE_PARAM));
        if(TRUE == StepScan_IsSearchStarted())
        {
            GetStepScanTableArray(&table_param);
            /* table_array_ptr contains table_set which shall be used in UpdateCommonTableXconnection */
            pcc->table_param.table_array_ptr = table_param.table_array_ptr;
            pcc->table_param.table_array_size = table_param.table_array_size;
            status = OK;
        }
        else
        {
            /* table_array_ptr contains table_set which shall be used in UpdateCommonTableXconnection */
            pcc->table_param.table_array_ptr = DEFAULT_UPDATE_COMMON_TABLE;
            pcc->table_param.table_array_size = UPDATE_COMMON_TABLE_SIZE;
        }
#endif /* CORE_CONFIG_TABLE_ARRAY */

        if (status == OK)
        {
            /* Initialise status */
            XCGetLock();
            pfp->current_service.hardware_state            = HS_STARTUP;
            pfp->current_service.tsref_valid            = FALSE;
            pfp->current_service.signal_quality_enabled    = FALSE;

            InitialiseServiceMain(pcc);
            pprod->prod_device.dev_state = DEVICE_CONFIGURED;
            pprod->prod_configure_state[xconn_index] = PROD_CONFIGURED;

            XCFreeLock();

             /* Tune the frontend */
            status = XCFrontendTuneNewTS(pprod, xconn_index);
        }
    }
    /* Check if resource in being shared and asign it to the new xconnection without
    initialising totally the frontend */
    else
    {
        if (pprod->prod_configure_state[xconn_index] == PROD_NOT_CONFIGURED)
        {
            /* CQ 972705: For shared X-Connections, in case of TS delivery descriptor unavailable in NIT
               X-TV should be notified in case of background recording and application should be notified
               in case of live */

            /* Get the status of Sharing X-Connection */
            XCGetLock();
            status = XCGetCurrentServiceStatus(pcc->existing_xconnection, &shared_service_status);
            XCFreeLock();

            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendConfig",
                              "XCONN_DBG - at[%u] Current Service Status : status [%d], shared_service_status [%d]",
                              OSTimeGet(), status, shared_service_status));

            if( (OK == status) && (SS_DELIVERY_NOT_FOUND_IN_NIT == shared_service_status) )
            {
                /*  In case of shared recording X-Connection notify X-TV to terminate it */
                if ( (pcc->notify_client) && (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type) )
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                            XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                        XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                    }
#endif
                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfig",
                                      "XCONN_DBG - Notify TS delivery descriptor unavailable in NIT"));
                }
                else if( XCONNTYPE_LIVE_VIEWING == pcc->conn_type )
                {
                    /*  In case of shared live X-Connection notify application to post the SM1 OSD */
                    XCGetLock();
                    pcc->service_state.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    XCFreeLock();

                    payload.service_ref.service_id          = XCGetServiceId(pcc);
                    payload.service_ref.transport_stream_id = ((XC_FRONTEND_PRODUCER *)pprod)->current_service.transport_stream_id;
                    payload.service_ref.original_network_id = ((XC_FRONTEND_PRODUCER *)pprod)->current_service.original_network_id;

                    payload.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    payload.xconnection = pcc->xconnection;

                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendConfig",
                                    "XCONN_DBG - at[%u] Payload Status : service_id [%u], transport_stream_id [%u], original_network_id [%u], payload status [%u], payload xconnection [%u]",
                                    OSTimeGet(), payload.service_ref.service_id, payload.service_ref.transport_stream_id, payload.service_ref.original_network_id, payload.status, payload.xconnection
                                    ));

                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfig",
                                    "XCONN_DBG - at[%u] Notify TS delivery descriptor unavailable in NIT",
                                    OSTimeGet()));

                    XCSendEventFromProducer( pcc->xconnection,
                                             &payload,
                                             sizeof(PL_SERVICE_STATUS),
                                             APP_EV_QUEUE,
                                             SVM_TASK,
                                             APP_TASK,
                                             EV_SERVICE_STATUS,
                                             SVM_API_WAIT_TICKS,
                                             SVM_API_TRY_TIMES
                                           );

                    /* Invalidate the service to avoid wrong tuning in case service with same id available in null ts */
                    NewServiceId(pcc, INVALID_SERVICE);
                }
            }
            else if((SS_NO_SIGNAL_LOCK == shared_service_status) && ( XCONNTYPE_LIVE_VIEWING == pcc->conn_type ))
            {
                GetCurrentServiceRef(pcc, &service_ref);

                delivery.tag = GetDeliveryDescTagFromProdType((ULONG)pprod->selected_fe);

                if (GetDeliveryDescriptor(&service_ref, &delivery) == OK)
                {
                    (void)ReAdjustLNB((XC_FRONTEND_PRODUCER*)pprod, &delivery, pcc->existing_xconnection);
                }
            }

            status = HDIActivateRfFrontEndXt(pcc->xconnection,
                type, pprod->prod_device.dev_no);

            if (status == OK)
            {
                /*We don't need to tune the frontend again here but we have to
                send the event DBM_PL_NEW_TRANSPORT_STREAM to the DB Manager
                and initialise the Service state-machines and PMT stuff*/

                XCGetLock();
                InitialiseServiceMain(pcc);
                pprod->prod_configure_state[xconn_index] = PROD_CONFIGURED;
                XCFreeLock();

                new_ts.transport.transport_stream_id =
                    ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.transport_stream_id;
                new_ts.transport.original_network_id =
                    ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.original_network_id;
                new_ts.transport.valid =
                    ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.tsref_valid;
                new_ts.xconnection = pcc->xconnection;


/*CQ1291112*/
#ifdef CORE_CONFIG_TABLE_ARRAY
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Since SCD can also share with NULL which does not request PAT according to
 *          config table array, we find SCD based config table array and use it */
                if (XCONNTYPE_LDAI_SCD == pcc->conn_type)
                {
                    (void)FindTableArrayOnSatelliteFrontend(pcc, &table_param);
                    new_ts.table_param.table_array_ptr = table_param.table_array_ptr;
                    new_ts.table_param.table_array_size = table_param.table_array_size;
                }
                else
                {
                    /* table_array_ptr contains table_set which shall be used in UpdateCommonTableXconnection */
                    pcc->table_param.table_array_ptr = DEFAULT_UPDATE_COMMON_TABLE;
                    pcc->table_param.table_array_size = UPDATE_COMMON_TABLE_SIZE;

                    /* Copy table_array_ptr from shared producer which shall be used in ProcessNewTransportStream */
                    new_ts.table_param.table_array_ptr = pprod->table_param.table_array_ptr;
                    new_ts.table_param.table_array_size = pprod->table_param.table_array_size;
                }
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                new_ts.deschedule_required = FALSE;

                if( (FALSE == new_ts.transport.valid) || (TRUE == EitscScan_IsRunning()))
                {
                    new_ts.deschedule_required = TRUE;
                }
#endif /* CORE_CONFIG_TABLE_ARRAY */

                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendConfig",
                                  "XCONN_DBG - Notifying DBM_EV_NEW_TRANSPORT_STREAM [onid %u, tsid %u]",
                                  pfp->current_service.original_network_id,
                                  pfp->current_service.transport_stream_id));

                XCSendEventFromProducer(pcc->xconnection,
                        &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                        DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                        DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);
                /* Notify DBM if tuner is already locked */
#ifndef CDI
/*In case of sharing xconnection, some HDI boxes do not notify HDI_EV_*_FRONT_END_LOCKED_XT for the shared xconnection.
Hence, notifying DBM with TS active for the shared xconnection, if the tuner is locked for the xconnection with which sharing happens
*/
                if (((XC_FRONTEND_PRODUCER *)(pprod))->current_service.hardware_state ==
                    HS_SIGNAL_LOCKED)
                {
                    new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
                    new_ts_status.xconnection = pcc->xconnection;

                    XCSendEventFromProducer(
                        pcc->xconnection,
                        &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                        DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                        DBM_EV_NEW_TS_STATUS, 1, 0);
                }
#endif
/* CQ:672237 Handling Tune Request failure of satellite. Since tune won't happen for sharing xconnection,
 *    check the tune request state and  if it is in failed state post HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT.
 *   Thereby we can make sure that proper notification will be gone for sharing xconnection
 */
                if((pprod->selected_fe == PDT_SATFRONTEND)
                    &&(pfp->current_service.tune_request_state == TUNE_REQUEST_FAILED))
                {
                    sat_msg.xconnection = pcc->xconnection;
                    sat_msg.xconn_handle = pcc->xconn_handle;
                    sat_msg.sat_lock_failure_reason = SAT_LNB_FAULT;
                    status = OSQEasyPost(
                                &sat_msg,
                                sizeof(sat_msg),
                                SVM_EV_QUEUE,
                                OSGetTaskID(),
                                SVM_TASK,
                                HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
                }
            }
        }
    }

    /*CQ771834: Changes in core for ATSC terrestrial (CJH)
    We will not notify PSC if HDIActivateRfFrontEndXt is returning NOT_OK or
    HARDWARE_RESTRICTION(This is in case of CJH) as we don't want to free XConn */
    if ((status != OK) && (status != HARDWARE_RESTRICTION) && (pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfig", "Notify (conn) error frontend %d", pcc->xconnection));
    }
    /* Return here status if xconn not totally initialised or some error */
    return(status);
}
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCFrontendConfigBeforeDemuxInit
 *  Description   : In case of external USB tuner, the frontend configuration
 *                       cannot be done entirely in one pass as in the case of internal
 *                      tuner(ref XCFrontendConfig) i.e the tune request to driver must
 *                      be done onlt after the demux is initialized. Therefore the
 *                      frontend config is split into two passes:
 *                      This is the first one which only activates the frontend before
 *                      demux init.
 *
 *  Parameters    : IN : XC_PRODUCER *pprod
 *                  IN : UBYTE xconn_index
 *  Changes       : None
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS XCFrontendConfigBeforeDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    RF_FRONT_ENDS type;
    STATUS status = OK;
    UBYTE i;
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)pprod;
    CORE_CONNECTION *pcc = pprod->pcc[xconn_index];
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    SERVICE_STATUS shared_service_status = SS_STARTUP;
    PL_SERVICE_STATUS payload;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigBeforeDemuxInit","XCONN_DBG - at[%u] XCFrontendConfig xconn_index %d", OSTimeGet(), xconn_index ));

    /* Translate producer type into frontend type */
    switch(pprod->selected_fe)
    {
        case PDT_SATFRONTEND:
            type = SATELLITE;
            break;
        case PDT_CABLEFRONTEND:
            type = CABLE;
            break;
        case PDT_DTTVFRONTEND:
            type = TERRESTRIAL;
            break;
        default:
            type = SATELLITE;    /* this should never occur! */
            break;
    }

    /* Check if resource has to be totally configured */
    if (pprod->prod_device.dev_state == DEVICE_UNALLOCATED)
    {
        /*CQ771834: Changes in core for ATSC terrestrial (CJH)
          In CJH Case HDIActivateRfFrontEndXt() will return HARDWARE_RESTRICTION
          */
        status = HDIActivateRfFrontEndXt(pcc->xconnection, type, pprod->prod_device.dev_no);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigBeforeDemuxInit","XCONN_DBG - at[%u] HDIActivateRfFrontEndXt returns %d",OSTimeGet(), status ));

        if (status == OK )
        {
            /* Initialise status */
            XCGetLock();
            pfp->current_service.hardware_state            = HS_STARTUP;
            pfp->current_service.tsref_valid            = FALSE;
            pfp->current_service.signal_quality_enabled    = FALSE;

            InitialiseServiceMain(pcc);
            pprod->prod_device.dev_state = DEVICE_CONFIGURED;
            XCFreeLock();
        }
    }
    /* Check if resource in being shared and asign it to the new xconnection without
    initialising totally the frontend */
    else if ( pprod->prod_device.dev_state == DEVICE_ALLOCATED)
    {
        /*We arrive here if for resuming a previously detached tuner or if it is sharing xconnection.*/
        status = HDIActivateRfFrontEndXt(pcc->xconnection,
                type, pprod->prod_device.dev_no);
                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCFrontendConfigBeforeDemuxInit - sharing/resume","XCONN_DBG - at[%u] HDIActivateRfFrontEndXt returns %d",OSTimeGet(), status ));

        for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
        {
            if ((pprod->pcc[i] != NULL) && (i != xconn_index))
            {
                break;
            }
        }
        if (i < MAX_XCONN_SHARING_PRODUCER)
        {
            /* CQ 972705: For shared X-Connections, in case of TS delivery descriptor unavailable in NIT
               X-TV should be notified in case of background recording and application should be notified
               in case of live */

            /* Get the status of Sharing X-Connection */
            XCGetLock();
            status = XCGetCurrentServiceStatus(pcc->existing_xconnection, &shared_service_status);
            XCFreeLock();

            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendConfigBeforeDemuxInit",
                              "XCONN_DBG - at[%u] Current Service Status : status [%d], shared_service_status [%d]",
                              OSTimeGet(), status, shared_service_status));

            if( (OK == status) && (SS_DELIVERY_NOT_FOUND_IN_NIT == shared_service_status) )
            {
                /*  In case of shared recording X-Connection notify X-TV to terminate it */
                if ( (pcc->notify_client) && (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type) )
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                            XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                        XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                    }
#endif
                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigBeforeDemuxInit",
                                      "XCONN_DBG - Notify TS delivery descriptor unavailable in NIT"));
                }
                else if( XCONNTYPE_LIVE_VIEWING == pcc->conn_type )
                {
                    /*  In case of shared live X-Connection notify application to post the SM1 OSD */
                    XCGetLock();
                    pcc->service_state.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    XCFreeLock();

                    payload.service_ref.service_id          = XCGetServiceId(pcc);
                    payload.service_ref.transport_stream_id = ((XC_FRONTEND_PRODUCER *)pprod)->current_service.transport_stream_id;
                    payload.service_ref.original_network_id = ((XC_FRONTEND_PRODUCER *)pprod)->current_service.original_network_id;

                    payload.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    payload.xconnection = pcc->xconnection;

                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendConfigBeforeDemuxInit",
                                    "XCONN_DBG - at[%u] Payload Status : service_id [%u], transport_stream_id [%u], original_network_id [%u], payload status [%u], payload xconnection [%u]",
                                    OSTimeGet(), payload.service_ref.service_id, payload.service_ref.transport_stream_id, payload.service_ref.original_network_id, payload.status, payload.xconnection
                                    ));

                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigBeforeDemuxInit",
                                    "XCONN_DBG - at[%u] Notify TS delivery descriptor unavailable in NIT",
                                    OSTimeGet()));

                    XCSendEventFromProducer( pcc->xconnection,
                                             &payload,
                                             sizeof(PL_SERVICE_STATUS),
                                             APP_EV_QUEUE,
                                             SVM_TASK,
                                             APP_TASK,
                                             EV_SERVICE_STATUS,
                                             SVM_API_WAIT_TICKS,
                                             SVM_API_TRY_TIMES
                                           );

                    /* Invalidate the service to avoid wrong tuning in case service with same id available in null ts */
                    NewServiceId(pcc, INVALID_SERVICE);
                }
            }
        }
    }

    /*CQ771834: Changes in core for ATSC terrestrial (CJH)
    We will not notify PSC if HDIActivateRfFrontEndXt is returning NOT_OK or
    HARDWARE_RESTRICTION(This is in case of CJH) as we don't want to free XConn */
    if ((status != OK) && (status != HARDWARE_RESTRICTION) && (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE) && (pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigBeforeDemuxInit", "Notify (conn) error frontend %d", pcc->xconnection));
    }
    /* Return here status if xconn not totally initialised or some error */
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCFrontendConfigAfterDemuxInit
 *  Description   : In case of external USB tuner, the frontend configuration
 *                      cannot be done entirely in one pass as in the case of internal
 *                      tuner(ref XCFrontendConfig) i.e the tune request to driver must
 *                      be done onlt after the demux is initialized. Therefore the
 *                      frontend config is split into two passes:
 *                      This is the second one which only initiates driver tuner request
 *                      after the demux init.
 *
 *  Parameters    : IN : XC_PRODUCER *pprod
 *                  IN : UBYTE xconn_index
 *  Changes       : None
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS XCFrontendConfigAfterDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index)
{

    STATUS status = OK;
    UBYTE i;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;
#ifndef CDI
    DBM_PL_NEW_TS_STATUS new_ts_status;
#endif
    CORE_CONNECTION *pcc = pprod->pcc[xconn_index];
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef CORE_HANDLE_INVALID_LNB_CONFIG
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)pprod;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT          sat_msg;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigAfterDemuxInit","XCONN_DBG - at[%u] XCFrontendConfig xconn_index %d", OSTimeGet(), xconn_index ));

    /* Check if resource has to be totally configured */
    if (pprod->prod_device.dev_state == DEVICE_CONFIGURED)
    {
             /* Tune the frontend */
            status = XCFrontendTuneNewTS(pprod, xconn_index);

    }
    /* Check if resource in being shared and asign it to the new xconnection without
    initialising totally the frontend */
    else
    {
        for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
        {
            if ((pprod->pcc[i] != NULL) && (i != xconn_index))
            {
                break;
            }
        }
        if (i < MAX_XCONN_SHARING_PRODUCER)
        {

            /*We don't need to tune the frontend again here but we have to
            send the event DBM_PL_NEW_TRANSPORT_STREAM to the DB Manager
            and initialise the Service state-machines and PMT stuff*/

            XCGetLock();
            InitialiseServiceMain(pcc);
            XCFreeLock();

            new_ts.transport.transport_stream_id =
                ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.transport_stream_id;
            new_ts.transport.original_network_id =
                ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.original_network_id;
            new_ts.transport.valid =
                ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.tsref_valid;

            new_ts.xconnection = pcc->xconnection;
            XCSendEventFromProducer(pcc->xconnection,
                    &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                    DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                    DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);
            /* Notify DBM if tuner is already locked */
#ifndef CDI
/*In case of sharing xconnection, some HDI boxes do not notify HDI_EV_*_FRONT_END_LOCKED_XT for the shared xconnection.
Hence, notifying DBM with TS active for the shared xconnection, if the tuner is locked for the xconnection with which sharing happens
*/
            if (((XC_FRONTEND_PRODUCER *)(pprod))->current_service.hardware_state ==
                HS_SIGNAL_LOCKED)
            {
                new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
                new_ts_status.xconnection = pcc->xconnection;

                XCSendEventFromProducer(
                    pcc->xconnection,
                    &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                    DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                    DBM_EV_NEW_TS_STATUS, 1, 0);
            }
#endif
/* CQ:672237 Handling Tune Request failure of satellite. Since tune won't happen for sharing xconnection,
*    check the tune request state and  if it is in failed state post HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT.
*   Thereby we can make sure that proper notification will be gone for sharing xconnection
*/
#ifdef CORE_HANDLE_INVALID_LNB_CONFIG
            if((pprod->selected_fe == PDT_SATFRONTEND)
                &&(pfp->current_service.tune_request_state == TUNE_REQUEST_FAILED))
            {
                sat_msg.xconnection = pcc->xconnection;
                sat_msg.xconn_handle = pcc->xconn_handle;
                sat_msg.sat_lock_failure_reason = SAT_LNB_FAULT;
                status = OSQEasyPost(
                            &sat_msg,
                            sizeof(sat_msg),
                            SVM_EV_QUEUE,
                            OSGetTaskID(),
                            SVM_TASK,
                            HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
            }
#endif

        }
    }

    /*CQ771834: Changes in core for ATSC terrestrial (CJH)
    We will not notify PSC if HDIActivateRfFrontEndXt is returning NOT_OK or
    HARDWARE_RESTRICTION(This is in case of CJH) as we don't want to free XConn */
    if ((status != OK) && (status != HARDWARE_RESTRICTION) && (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE) && (pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendConfigAfterDemuxInit", "Notify (conn) error frontend %d", pcc->xconnection));
    }
    /* Return here status if xconn not totally initialised or some error */
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCResumeFrontendConfigAfterDemuxInit
 *  Description   : This function configures the frontend after the demux init (i.e
 *                      request for tune lock from drivers) for an external tuner that
 *                      has been re-attached.
 *
 *
 *  Parameters    : IN :XC_PRODUCER *pprod, UBYTE xconn_index
 *                         IN  : BOOLEAN tune_frontend : TRUE if tune is required
 *                         FALSE: if tune is not required as in the case for a sharing
 *                         xconnection where the tune request has already been made by
 *                         a shared xconnection.
 *
 *
 *  Changes       : None
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS XCResumeFrontendConfigAfterDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index , BOOLEAN tune_frontend)
{

    STATUS status = OK;
    UBYTE i;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts;
#ifndef CDI
    DBM_PL_NEW_TS_STATUS new_ts_status;
#endif
    CORE_CONNECTION *pcc = pprod->pcc[xconn_index];
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef CORE_HANDLE_INVALID_LNB_CONFIG
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)pprod;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT          sat_msg;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCResumeFrontendConfigAfterDemuxInit","XCONN_DBG - at[%u] XCFrontendConfig xconn_index %d", OSTimeGet(), xconn_index ));


    /* Check if resource has to be totally configured */
    if (TRUE == tune_frontend)
    {
             /* Tune the frontend */
            status = XCFrontendTuneNewTS(pprod, xconn_index);

    }
    /* Check if resource in being shared and asign it to the new xconnection without
    initialising totally the frontend */

    for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
    {
        if ((pprod->pcc[i] != NULL) && (i != xconn_index))
        {
            break;
        }
    }
    if (i < MAX_XCONN_SHARING_PRODUCER)
    {

        /*We don't need to tune the frontend again here but we have to
        send the event DBM_PL_NEW_TRANSPORT_STREAM to the DB Manager
        and initialise the Service state-machines and PMT stuff*/

        XCGetLock();
        InitialiseServiceMain(pcc);
        XCFreeLock();

        new_ts.transport.transport_stream_id =
            ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.transport_stream_id;
        new_ts.transport.original_network_id =
            ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.original_network_id;
        new_ts.transport.valid =
            ((XC_FRONTEND_PRODUCER *)(pprod))->current_service.tsref_valid;

        new_ts.xconnection = pcc->xconnection;
        XCSendEventFromProducer(pcc->xconnection,
                &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);
        /* Notify DBM if tuner is already locked */
#ifndef CDI
/*In case of sharing xconnection, some HDI boxes do not notify HDI_EV_*_FRONT_END_LOCKED_XT for the shared xconnection.
Hence, notifying DBM with TS active for the shared xconnection, if the tuner is locked for the xconnection with which sharing happens
*/
        if (((XC_FRONTEND_PRODUCER *)(pprod))->current_service.hardware_state ==
            HS_SIGNAL_LOCKED)
        {
            new_ts_status.ts_status = TRANSPORT_STREAM_ACTIVE;
            new_ts_status.xconnection = pcc->xconnection;

            XCSendEventFromProducer(
                pcc->xconnection,
                &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                DBM_EV_NEW_TS_STATUS, 1, 0);
        }
#endif
/* CQ:672237 Handling Tune Request failure of satellite. Since tune won't happen for sharing xconnection,
*    check the tune request state and  if it is in failed state post HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT.
*   Thereby we can make sure that proper notification will be gone for sharing xconnection
*/
#ifdef CORE_HANDLE_INVALID_LNB_CONFIG
        if((pprod->selected_fe == PDT_SATFRONTEND)
            &&(pfp->current_service.tune_request_state == TUNE_REQUEST_FAILED))
        {
            sat_msg.xconnection = pcc->xconnection;
            sat_msg.xconn_handle = pcc->xconn_handle;
            sat_msg.sat_lock_failure_reason = SAT_LNB_FAULT;
            status = OSQEasyPost(
                        &sat_msg,
                        sizeof(sat_msg),
                        SVM_EV_QUEUE,
                        OSGetTaskID(),
                        SVM_TASK,
                        HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);
        }
#endif

    }


    /*CQ771834: Changes in core for ATSC terrestrial (CJH)
    We will not notify PSC if HDIActivateRfFrontEndXt is returning NOT_OK or
    HARDWARE_RESTRICTION(This is in case of CJH) as we don't want to free XConn */
    if ((status != OK) && (status != HARDWARE_RESTRICTION) && (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE) && (pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCResumeFrontendConfigAfterDemuxInit", "Notify (conn) error frontend %d", pcc->xconnection));
    }
    /* Return here status if xconn not totally initialised or some error */
    return(status);
}
#endif
/*******************************************************************************
 *
 *  Function Name : XCFrondendAllocate
 *  Description   : Change status of the frontend. Now it is assigned to an
 *                  active xconnection (not pending).
 *
 *  Parameters    : XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCFrontendAllocate (XC_PRODUCER *pprod)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendAllocate","XCONN_DBG - at[%u] XCFrontendAllocate", OSTimeGet() ));

    if (pprod->prod_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pprod->prod_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }

}


/*******************************************************************************
 *
 *  Function Name : XCFrontendRun
 *  Description   : It only check if the state machine is in the correct
 *                  state to be changed to RUNNING. The front-end is demodulating all
 *                  the time although the xconnection is stopped.
 *
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be started.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS XCFrontendRun (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendRun","XCONN_DBG - at[%u] XCFrontendRun xconn_index %d", OSTimeGet(), xconn_index ));

    if (pprod->pcc[xconn_index]->state > XC_CONFIGURED)
    {
        /* PMT has arrived, therefore front end is locked */
        status = OK;
    }
    else
    {
        /* Front end is not locked - we can't run it */
        if (pprod->pcc[xconn_index]->notify_client)
        {
            /* ULive01923254: We need to send run notification to XTV with warning of tune failed.
               No Need to send stop notification anymore, as tune failed notification will put XTV in proper state. */

            /* We have to notify that the connection is running with Warn TUNE fAILED which indicates a signal lock failure to XTV */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendRun", "Notify running with Tune failed warning(because front end is not locked) %d", pprod->pcc[xconn_index]->xconnection));
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pprod->pcc[xconn_index]->client_list.num_clients; client_index++)
            {
                if(NULL != (pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_WARN_TUNE_FAILED);
                }
            }
#else
            if(NULL != (pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running))
            {
                (void)(*pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running)(pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_WARN_TUNE_FAILED);
            }
#endif
        }
        status = ERROR;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendStopRun
 *  Description   : It only checks if the front-end state machine is in the
 *                  correct state to be stopped.The front-end is demodulating all
 *                  the time although the xconnection is stopped.
 *
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be stopped.
 *  Changes       : None.
 *  Returns       : STATUS: saying if the front-end has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCFrontendStopRun (XC_PRODUCER *pprod)
{
    pprod = pprod; /*Lint warning 715*/
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendStopRun","XCONN_DBG - at[%u] XCFrontendStopRun", OSTimeGet() ));
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendEnd
 *  Description   : Deactivate the front-end (it is not going to demodulate from
 *                  now on). Status machine is set to UNALLOCATED and front-end
 *                  resources is freed.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCFrontendEnd (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    RF_FRONT_ENDS type;
    UBYTE i;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendEnd","XCONN_DBG - at[%u] XCFrontendEnd xconn_index %d", OSTimeGet(), xconn_index ));

    /* Map producer type in front-end type */
    switch(pprod->selected_fe)
    {
        case PDT_SATFRONTEND:
            type = SATELLITE;
            break;
        case PDT_CABLEFRONTEND:
            type = CABLE;
            break;
        case PDT_DTTVFRONTEND:
            type = TERRESTRIAL;
            break;
         default:
            type = SATELLITE;    /* this should never occur! */
            break;
    }

    HDIDeactivateRfFrontEndXt(pprod->pcc[xconn_index]->xconnection,
        type, pprod->prod_device.dev_no);

    /* This function will inform CoreDiag of the tuner state change */
    NotifyTunerStateChanged (pprod->selected_fe, pprod->prod_device.dev_no,TUNER_NOT_USED);

    XCGetLock();

    pprod->pcc[xconn_index] = NULL;    /* clear CORE_CONNECTION pointer */
    pprod->prod_configure_state[xconn_index] = PROD_NOT_CONFIGURED;

    /* Set resource as UNALLOCATED only if it is not asigned to any xconnection */
    for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
    {
        if (pprod->pcc[i] != NULL) break;
    }
    if (i == MAX_XCONN_SHARING_PRODUCER)
    {
        pprod->prod_device.dev_state = DEVICE_UNALLOCATED;
    }

    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendLockPmt
 *  Description   : Call the function to lock the PMT of the current service
 *                  in the DB Manager.
 *
 *  Parameters    : XCONNECTION: xconnection where PMT should be locked.
 *                  UBYTE **: Pointer to a pointer where PMT will be placed.
 *                  DB_ACCESS_CONTROL *: Pointer to a structure to be used by the DBManager
 *                      to lock this PMT. It will be used later as a tag to unlock this table.
 *                  USHORT: service_id of the program whose PMT is going to be locked.
 *  Changes       : None
 *  Returns       : STATUS: directly the status returned by LockPmtSection notifing if the
 *                  PMT has been correctly locked.
 *
 ******************************************************************************/
static STATUS XCFrontendLockPmt (XCONNECTION xconnection, UBYTE **p_pmt,
        DB_ACCESS_CONTROL *pmt_access_control, USHORT service_id)
{
    return(LockPmtSection(xconnection, p_pmt, pmt_access_control, service_id));
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendUnlockPmt
 *  Description   : Call the function to unlock the PMT before locked with
 *            xc_frontend_lockpmt.
 *
 *  Parameters    :
 *            XCONNECTION : xconnection where PMT should be unlocked
 *            DB_ACCESS_CONTROL * : pointer to the tag to indicate the DBM the
 *            table which has to be unlocked.
 *  Changes       :
 *            None
 *  Returns       :
 *            None
 *
 ******************************************************************************/
static void XCFrontendUnlockPmt (XCONNECTION xconnection, DB_ACCESS_CONTROL *pmt_access_control)
{
    xconnection = xconnection; /*Lint warning 715*/
    UnlockPmtSection(pmt_access_control);
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendTuneNewTS
 *  Description   : Tune the frontend given as parameter and select the
 *        service stored in XC_FRONTEND_PRODUCER.
 *
 *  Parameters    :
 *            XC_PRODUCER * : pointer to XC_PRODUCER
 *  Changes       :
 *            Update structures because of tuning and service selection.
 *  Returns       :
 *            None
 *
 ******************************************************************************/
static STATUS XCFrontendTuneNewTS(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_FRONTEND_PRODUCER * pfp = (XC_FRONTEND_PRODUCER *)pprod;
    CORE_CONNECTION *pcc = pprod->pcc[xconn_index];
    DELIVERY_DESC delivery = {0};
    SERVICE_REF service_ref = {0};
    STATUS status = NOT_OK;
    PL_SERVICE_STATUS payload;
    /* GET - IP  CQ1134276 */
    IP_DELIVERY_DESC_EX this_delivery;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    UBYTE prod_delivary_tag;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendTuneNewTS","XCONN_DBG - at[%u] XCFrontendTuneNewTS xconn_index %d", OSTimeGet(), xconn_index ));

    delivery.tag = GetDeliveryDescTagFromProdType((ULONG)pprod->selected_fe);

    GetCurrentServiceRef(pcc, &service_ref);

    /* Get delivery descriptor of the service reference, otherwise, uses
    the null consumer delivery descriptor */
    /* GET - IP CQ1134276 */
    status = GetDeliveryDescriptor(&service_ref, &delivery);
    if (status == OK)
    {
        /* If we have delivery descriptor, TS ref is valid */
        (void)XCGetLock();
        pfp->current_service.tsref_valid = TRUE;
        (void)XCFreeLock();
    }
    else
    /* For Cable VOD, the delivery descriptor will be in f_ip_service_list_table */
    if( (status = GetNwfDeliveryParams(&service_ref,&this_delivery)) == OK )
    {
        memcpy(&delivery,&(this_delivery.delivery_prop.cable_plbk_property),sizeof( DELIVERY_DESC ) );
        /* If we have delivery descriptor, TS ref is valid */
        (void)XCGetLock();
        pfp->current_service.tsref_valid = TRUE;
        (void)XCFreeLock();
    }
    /* GET - IP CQ1134276 */
    else
    {
        delivery.tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
        if (GetDeliveryDescriptor(&service_ref, &delivery) == OK)
        {
            /* If we have delivery descriptor, TS ref is valid */
            (void)XCGetLock();
            pfp->current_service.tsref_valid = TRUE;
            (void)XCFreeLock();
        }
        else
        {

            /*CQ771834: Changes for ATSC terrestrial (CJH)*/
            delivery.tag = (UBYTE)DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor(&service_ref, &delivery);

            if(status == OK)
            {
                /* If we have delivery descriptor, TS ref is valid */
                (void)XCGetLock();
                pfp->current_service.tsref_valid = TRUE;
                (void)XCFreeLock();
            }
            else
            {
                /* If we set tsref_valid as FALSE, all the tables are
                reacquired in the DBM. We only want to do this with the
                first null consumer */
                (void)XCGetLock();
                pfp->current_service.tsref_valid = GetNullTunedBeforeFlag();
                pfp->current_service.transport_stream_id = null_ts_id;
                pfp->current_service.original_network_id = null_network_id;
                (void)XCFreeLock();
                GetNULLConsumerDescriptor(&delivery);
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                prod_delivary_tag = GetDeliveryDescTagFromProdType((ULONG)pprod->selected_fe);
                if(delivery.tag != prod_delivary_tag)
                {
                    delivery.tag = prod_delivary_tag;
                    GetNULLConsumerDescbyTag(&delivery);
                }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendTuneNewTS","Got null consumer descriptor delivery.tag 0x%x", delivery.tag));

                /* CQ687065: In case of TS delivery descriptor unavailable in NIT, Send error
                   notification to XTV to inform the reason of failure of the scheduled recording. */
                if ((pcc->notify_client) && (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type))
                {
        #ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                        }
                    }
        #else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                            XCONN_CONNECT_RESULT_ERROR_TS_NOT_FOUND);
                    }
        #endif
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendTuneNewTS", "Notify TS delivery descriptor unavailable in NIT"));
                }


                /* CQ780842: Tune to home TS with null descriptor in background for
                      PVR boxes, in case of delivery descriptor unavailable in NIT; for
                      monitoring of tables. Send this notification to application.
                      This should be avoided on boot up and on manual tune from
                      installation setup screen. */
                if((GetNullTunedBeforeFlag()) && ((XCONNTYPE_NULL_CONSUMER != pcc->conn_type)
                                           && (XCONNTYPE_TUNING_MONITORING != pcc->conn_type)))
                {
                    XCGetLock();
                    pcc->service_state.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    XCFreeLock();

                    payload.service_ref = service_ref;
                    payload.status = SS_DELIVERY_NOT_FOUND_IN_NIT;
                    payload.xconnection = pcc->xconnection;

                    /* We don't post directly the event using the OS function because the
                    frontend can be associated to a pending xconnection and the application
                    shouldn't receive this event until the xconn is active */
                    XCSendEventFromProducer(
                        pcc->xconnection,
                        &payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                        SVM_TASK, APP_TASK, EV_SERVICE_STATUS,
                        SVM_API_WAIT_TICKS, SVM_API_TRY_TIMES);

                    /* CQ780842: Invalidate the service to avoid wrong tuning in case service with same id available in null ts. */
                    NewServiceId(pcc, INVALID_SERVICE);
                }
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                SetAllNullTunedBeforeFlag();
#else
                SetNullTunedBeforeFlag();
#endif
            }
        }
    }

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */

    if(delivery.tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        SetDigitalTuneType(pcc, DIGITAL_TUNE_ALL);
    }


    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCFrontendTuneNewTS",
                      "XCONN_DBG - NewTransportStream with onid %u, tsid %u",
                      pfp->current_service.original_network_id,
                      pfp->current_service.transport_stream_id));

    status = NewTransportStream(pprod->pcc[xconn_index],
                            &delivery,
                            pfp->current_service.transport_stream_id,
                            pfp->current_service.original_network_id,
                            pfp->current_service.tsref_valid);

    if((status != OK) &&
       (pcc->notify_client != (UBYTE)FALSE))
    {
#ifdef ENABLE_MHC_SUPPORT
        /* Send notification to PSC in case of some problem tuning */
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
        /* Send notification to PSC in case of some problem tuning */
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                /* Notifying only when the xconn state is XC_CONFIGURED and above */
                if(pcc->state >= XC_CONFIGURED)
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                            XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);

                }
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            /* Notifying only when the xconn state is XC_CONFIGURED and above */
            if(pcc->state >= XC_CONFIGURED)
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection,
                XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
            }
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendTuneNewTS", "Notify (conn) tune failed %d", pcc->xconnection));
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : XCFrontendSelectService
 *  Description   : Select the service in an xconnection involving a frontend.
 *
 *  Parameters    :
 *            CORE_CONNECTION * : pointer to CORE_CONNECTION
 *  Changes       :
 *            Update structures because of tuning and service selection.
 *  Returns       :
 *            None
 *
 ******************************************************************************/
void XCFrontendSelectService(CORE_CONNECTION *pcc)
{
    SVM_PL_SELECT_AV_SERVICE payload_service;
    SERVICE_REF service_ref;

    GetCurrentServiceRef(pcc, &service_ref);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFrontendSelectService","XCONN_DBG - at[%u] XCFrontendSelectService xconn %d", OSTimeGet(), pcc->xconnection ));
    payload_service.xconnection = pcc->xconnection;
    payload_service.service_change_on_same_xconn = FALSE;
    memcpy(&payload_service.service_ref,&service_ref,sizeof(SERVICE_REF));

    /* We are using an "Action" function. This is supose to be obsolete
    so we should change this eventually to a normal function */
    ActionSelectAVService(&payload_service);
}

/*******************************************************************************
 *
 *  Function Name : ResetNullTunedBeforeFlag
 *  Description   : Resets g_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ResetNullTunedBeforeFlag(void)
{
    g_null_tuned_before = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : ResetIpNullTunedBeforeFlag
 *  Description   : Resets g_ip_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ResetIpNullTunedBeforeFlag(void)
{
    g_ip_null_tuned_before = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : ResetNfwNullTunedBeforeFlag
 *  Description   : Resets g_nwf_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ResetNfwNullTunedBeforeFlag(void)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    g_nwf_null_tuned_before = FALSE;
#endif
}


/*******************************************************************************
 *
 *  Function Name : SetNullTunedBeforeFlag
 *  Description   : Sets g_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetNullTunedBeforeFlag(void)
{
    g_null_tuned_before = TRUE;
}

/*******************************************************************************
 *
 *  Function Name : SetIpNullTunedBeforeFlag
 *  Description   : Sets g_ip_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetIpNullTunedBeforeFlag(void)
{
    g_ip_null_tuned_before = TRUE;
}

/*******************************************************************************
 *
 *  Function Name : SetNfwNullTunedBeforeFlag
 *  Description   : Sets g_nwf_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetNfwNullTunedBeforeFlag(void)
{
#ifdef ENABLE_NWFILE_PLAYBACK
    g_nwf_null_tuned_before = TRUE;
#endif
}

/*******************************************************************************
 *
 *  Function Name : GetNullTunedBeforeFlag
 *  Description   : Gets g_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN - g_null_tuned_before flag
 *
 ******************************************************************************/
BOOLEAN GetNullTunedBeforeFlag(void)
{
    return g_null_tuned_before;
}

/*******************************************************************************
 *
 *  Function Name : GetIpNullTunedBeforeFlag
 *  Description   : Gets g_ip_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN - g_ip_null_tuned_before flag
 *
 ******************************************************************************/
BOOLEAN GetIpNullTunedBeforeFlag(void)
{
    return g_ip_null_tuned_before;
}

#ifdef ENABLE_NWFILE_PLAYBACK
/*******************************************************************************
 *
 *  Function Name : GetNfwNullTunedBeforeFlag
 *  Description   : Gets g_nwf_null_tuned_before flag
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN - g_nwf_null_tuned_before flag
 *
 ******************************************************************************/
BOOLEAN GetNfwNullTunedBeforeFlag(void)
{
    return g_nwf_null_tuned_before;
}
#endif
/*******************************************************************************
 *
 *  Function Name : SetAllNullTunedBeforeFlag
 *  Description   : Sets all null_tuned_before flags
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SetAllNullTunedBeforeFlag(void)
{
    SetNullTunedBeforeFlag();
    SetIpNullTunedBeforeFlag();
    SetNfwNullTunedBeforeFlag();
}

/*******************************************************************************
 *
 *  Function Name : GetNULLConsDesTagInAPIDesTagFormat
 *  Description   : Get null consumer descriptor in API desc Tag format
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
UBYTE GetNULLConsDesTagInAPIDesTagFormat(void)
{
    UBYTE desc_tag = 0;

    desc_tag = MapDVBToAPIDescriptorTag(null_consumer_descriptor.tag);

    return desc_tag;
}

/*******************************************************************************
 *
 *  Function Name : GetNULLConsumerDescriptorTag
 *  Description   : Get null consumer descriptor
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc Tag
 *
 ******************************************************************************/
UBYTE GetNULLConsumerDescriptorTag(void)
{
    return null_consumer_descriptor.tag;
}

/*******************************************************************************
 *
 *  Function Name : ResetNULLConsumerDescriptorTag
 *  Description   : Reset null consumer desc.
 *                  used when API manual tune is called with new desc
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ResetNULLConsumerDescriptorTag(void)
{
    memset((void *)&null_consumer_descriptor,0,sizeof(DELIVERY_DESC));
    return;
}

/*******************************************************************************
 *
 *  Function Name : UpdateNULLConsumerDescriptor
 *  Description   : null consumer desc is updated with new value
 *  Parameters    : new desc
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void UpdateNULLConsumerDescriptor(DELIVERY_DESC *delivery_desc)
{
    (void)memcpy(&null_consumer_descriptor, delivery_desc, sizeof(DELIVERY_DESC));
    return;
}

/*******************************************************************************
 *
 *  Function Name : GetNULLConsumerDescriptor
 *  Description   : Get null consumer desc
 *  Parameters    : pointer to new desc
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void GetNULLConsumerDescriptor(DELIVERY_DESC *delivery_desc)
{
    (void)memcpy(delivery_desc, &null_consumer_descriptor, sizeof(DELIVERY_DESC));
    return;
}


/*******************************************************************************
 *
 *  Function Name : GetNULLConsumerDescriptorTagForTunerMon
 *  Description   : Get null consumer tag for tuner monitoring (non-IP front end)
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : desc tag
 *
 ******************************************************************************/
UBYTE GetNULLConsumerDescriptorTagForTunerMon(void)
{
    UBYTE desc_tag = 0x0;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    STATUS ret_status = NOT_OK;

    /* It is assumed that tuning monitoring shall happen on non-IP only if ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY is enabled.
     * If tuning monitoring needs to be happen on any other front end, that needs to be supported
     */
    ret_status = GetNULLConsumerDescTagOfNonIpFrontEnd(&desc_tag);
    if(OK!= ret_status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNULLConsumerDescriptorTagForTunerMon",
            "GetNULLConsumerDescTagOfNonIpFrontEnd is failed"));
    }
#else
    desc_tag = null_consumer_descriptor.tag;
#endif

    return desc_tag;
}

static UBYTE MapDVBToAPIDescriptorTag(UBYTE tag)
{
    UBYTE descp_tag = 0;

    switch(tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
            descp_tag = SATELLITE_DELIVERY_TAG;
            break;
        case DT_CABLE_DELIVERY_SYSTEM:
            descp_tag = CABLE_DELIVERY_TAG;
            break;
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
            descp_tag = TERRESTRIAL_DELIVERY_TAG;
            break;
        case DT_SC_SAT_DELIVERY_SYSTEM:
            descp_tag = SC_SATELLITE_DELIVERY_TAG;
            break;
        case DT_SC_CABLE_DELIVERY_SYSTEM:
            descp_tag = SC_CABLE_DELIVERY_TAG;
            break;
        case DT_IP_DELIVERY_SYSTEM:
            descp_tag = IP_DELIVERY_TAG;
            break;
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
            descp_tag = T2_TERRESTRIAL_DELIVERY_TAG;
            break;
        default :
            break;
    }
    return descp_tag;
}

UBYTE MapAPIToDVBDescriptorTag(UBYTE tag)
{
    UBYTE descp_tag = 0;

    switch(tag)
    {
        case SATELLITE_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_SAT_DELIVERY_SYSTEM;
                break;
            case CABLE_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
                break;
            case TERRESTRIAL_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM;
                break;
            /* DVB _SC extensions */
            case SC_SATELLITE_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_SC_SAT_DELIVERY_SYSTEM;
                break;
            case SC_CABLE_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_SC_CABLE_DELIVERY_SYSTEM;
                break;
            case IP_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
            break;
            case T2_TERRESTRIAL_DELIVERY_TAG:
                descp_tag = (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
                break;
        default:
         break;
    }
     return descp_tag;
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
 *  Function Name : ResetNullConsumerDescriptorKeepTag
 *  Description   : Clear the Null consumer descriptor
 *
 *  Parameters    :
 *  Changes       : null consumer descriptor
 *
 *  Returns       :
 *
 ******************************************************************************/
void ResetNullConsumerDescriptorKeepTag()
{
    UBYTE null_delivery_tag = 0;

    null_delivery_tag = null_consumer_descriptor.tag;
    memset((void *)&null_consumer_descriptor,0,sizeof(DELIVERY_DESC));
    null_consumer_descriptor.tag = null_delivery_tag;
}
#endif /* HOME_NETWORK_SCAN */


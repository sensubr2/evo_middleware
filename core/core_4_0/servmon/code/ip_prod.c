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
*  File Name           :  ip_prod.c
*  Author              :  Sajith Kumar
*  Originated          :
*
*  Description         :  Contains functions which implement front end init, config etc.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:11:20  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>        /* to use memcpy */

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#if ((defined(IP_VOD_PLAYER_USED) || defined (ENABLE_NWFILE_PLAYBACK)) && defined(CDI))
#include "shimip.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "svmevent.h"
#include "svmip.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dvb.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
/* GET - IP  CQ1134276 */
#include "nwplbsi.h"


/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "svmplayr.h"
#include "null_cons_desc.h"


/*******************************************************************************
    LOCAL CONSTANTS & VARIABLES
*******************************************************************************/

/*******************************************************************************
    PRIVATE FUNCTION PROTOTYPES
*******************************************************************************/

static STATUS XCIpFrontendConfig (XC_PRODUCER *pprod, UBYTE xconn_index);
static void XCIpFrontendAllocate (XC_PRODUCER *pprod);
static STATUS XCIpFrontendRun (XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCIpFrontendStopRun (XC_PRODUCER *pprod);
static void XCIpFrontendEnd (XC_PRODUCER *pprod, UBYTE xconn_index);
static STATUS XCIpFrontendLockPmt (XCONNECTION xconnection,
                                   UBYTE ** p_pmt,
                                   DB_ACCESS_CONTROL *pmt_access_control,
                                   USHORT service_id);
static void XCIpFrontendUnlockPmt (XCONNECTION xconnection,
        DB_ACCESS_CONTROL *pmt_access_control);
NWF_PLAYBACK_TYPE XCGetIpfeProdSubType(void *pprod);
static void SetTsReference(BOOLEAN state_variable,XC_IPFE_PRODUCER *pfp);








typedef STATUS (*IPfrontend_delegate_handler)(CORE_CONNECTION *pcc,DELIVERY_DESC *delivery);

IPfrontend_delegate_handler f_IPFrontend_delegatehandler[]={
                                                     NewTransportStreamIPFrontend_Dummy,
                                                     NewTransportStreamIPFrontend_Dummy,
                                                     NewTransportStreamIPFrontend_Dummy,
                                                     NewTransportStreamIPFrontend_Dummy,
                                                     NewTransportStreamIPFrontend_Multicast,
                                                     NewTransportStreamIPFrontend_UDP,
                                                     NewTransportStreamIPFrontend_Dummy,
                                                      };
extern BOOLEAN GetIpNullTunedBeforeFlag(void);
extern void SetIpNullTunedBeforeFlag(void);
extern void SetAllNullTunedBeforeFlag(void);
/*******************************************************************************
 *
 *  Function Name : XCInitializeNWFileClassMethods
 *  Description   : Initialises Function pointers for IP FE 
 *
 *  Parameters    :
 *        PRODUCER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeIPClassMethods(PRODUCER_CLASS * prod_class)
{
    /* Initialise internal producer methods */
    prod_class->allocate                    = XCIpFrontendAllocate;
    prod_class->xconn_run                   = XCIpFrontendRun;
    prod_class->xconn_stop                  = XCIpFrontendStopRun;
    prod_class->lock_pmt                    = XCIpFrontendLockPmt;
    prod_class->unlock_pmt                  = XCIpFrontendUnlockPmt;
    prod_class->GetProducerSubtype          = XCGetIpfeProdSubType;
}

/*******************************************************************************
 *
 *  Function Name : XCIpFrontendInitConstruct
 *  Description   : Initialises pointers to IpFrontend_PRODUCER structure member
 *                    functions and intialise front-end producer state machine.
 *
 *
 *  Parameters    :
 *        XC_MemProd_PRODUCER * : Pointer to the structure to be initialised
 *  Changes       :
 *        None
 *  Returns       :
 *        None
 *
 ******************************************************************************/
void XCIpFrontendInitConstruct(XC_IPFE_PRODUCER *pfp, DEVICE_NO indx)
{
    USHORT i = 0;

    XCGetLock();
    pfp->prod.config_before_demux_init = XCIpFrontendConfig;
    pfp->prod.config_after_demux_init = NULL;
    pfp->prod.end = XCIpFrontendEnd;

    /* Initialise state machine as UNALLOCATED */
    pfp->prod.prod_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise device number of this resource */
    pfp->prod.prod_device.dev_no = indx;  

     pfp->GetProducerSubtype = XCGetIpfeProdSubType;
     
    /* Initialise core_connection pointers */
    for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
    {
        pfp->prod.pcc[i] = NULL;
        pfp->prod.prod_configure_state[i] = PROD_NOT_CONFIGURED;
    }

    for(indx = 0; indx < MAX_IP_STREAM_INFO; indx++)
    {
        memset(&pfp->ip_stream_info[indx],0,sizeof(IP_STREAM_INFORMATION));
    }

    XCFreeLock();

    /* Initialise LNB hardware control */
}

/*******************************************************************************
 *
 *  Function Name : XCIpFrontendConfig
 *  Description   : Initialise front-end (LNB, 22KHz, etc) and internal
 *                  fields of COREConnection related to service control. It also
 *                  changes the front-end producer status machine from UNALLOCATED
 *                  to ALLOCATED.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be initialised.
 *  Changes       : None
 *  Returns       : STATUS : status saying if the initialisation has been done properly.
 *
 ******************************************************************************/
static STATUS XCIpFrontendConfig (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = OK;
    XC_IPFE_PRODUCER * pfp = NULL;
    CORE_CONNECTION *pcc = NULL;
    UBYTE path[10] = {0};
    XCONNID conn_id = E_XCONNID_UNDEF;
    DBM_PL_NEW_TRANSPORT_STREAM new_ts = {{0},0};
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if(NULL != pprod)
    {
        pfp = (XC_IPFE_PRODUCER *)pprod;
        pcc = pprod->pcc[xconn_index];

        /* Check if resource has to be totally configured */
        /* CQ1503249: In a scenario where producer is in not allocated state but shared xconn
         *    is in configured state, perform XCIpFrontendTuneNewStream() again. */
        if ( (pprod->prod_device.dev_state == DEVICE_UNALLOCATED) || (FALSE == XCIsProducerConfigured(pprod)))
        {
            /* Get the delivery to find the tag type, based on which the operation will be performed. */
            if(XCGetXconnId(pcc->xconnection, &conn_id) == NOT_OK)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "XCIpFrontendConfig", "XCGetXconnId function call failed = %d", pcc->xconnection));
                return status;
            }
            /* If it is of E_XCONNID_VOD_PLAY1 then perform VOD operation */
            if(conn_id == E_XCONNID_VOD_PLAY1)
            {
                status = HDIOpenPlayXt(pcc->xconnection, path, &(pfp->play_info.ipfe_play_tag));
                /* CDI IP VOD SVM Changes START*/
#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
                HDISHIM_RegisterIPEventCb(pcc->xconnection, VodServmonCallback);
#endif
            }
#ifdef CDI
            switch(conn_id)  /*CQ1459191*/
            {
                case E_XCONNID_T1_LIVE1:
                case E_XCONNID_T2_LIVE1:
                case E_XCONNID_T3_LIVE1:
                case E_XCONNID_T4_LIVE1:
                case E_XCONNID_T1_RECORD:
                case E_XCONNID_T2_RECORD:
                case E_XCONNID_T3_RECORD:
                case E_XCONNID_T4_RECORD:
                case E_XCONNID_LDAI_SCD:
                case E_XCONNID_UNDEF:           /* In case of NULL xconnection this will be unspecified so perform activate. */
                        /* In case of IP also it is reqired perform activate and deactivate of IP front End device, If Device is not allocated.
                        It is required to activate this front end device. */
                        /* GET - IP  CQ1134276, in accordance to HDI4 IP Frontend support specification */
                        status = HDIActivateRfFrontEndXt(pcc->xconnection, IP, pprod->prod_device.dev_no);
                        break;

                default:
                        break;
            }
#endif
            if (OK == status)
            {
                /* Initialise status */
                XCGetLock();

                 /*CQ1291112*/
                UpdateIPTVConfigTableArray(&pcc->table_param);

                pfp->current_service.hardware_state            = HS_STARTUP;
                pfp->current_service.tsref_valid               = FALSE;
                pfp->current_service.signal_quality_enabled    = FALSE;

                InitialiseServiceMain(pcc);

                pprod->prod_device.dev_state = DEVICE_CONFIGURED;

                pprod->prod_configure_state[xconn_index] = PROD_CONFIGURED;
                /* configure producer subtype */
                pfp->plbk_type = IP_MULTICAST_PLAYBACK;
                XCFreeLock();
#ifdef CDI
                /* Since it is a fresh request and resource was not in allocated state it is required tune to new TS. */
                switch(conn_id)
                {
                    case E_XCONNID_T1_LIVE1:
                    case E_XCONNID_T2_LIVE1:
                    case E_XCONNID_T3_LIVE1:
                    case E_XCONNID_T4_LIVE1:
                    case E_XCONNID_T1_RECORD:
                    case E_XCONNID_T2_RECORD:
                    case E_XCONNID_T3_RECORD:
                    case E_XCONNID_T4_RECORD:
                    case E_XCONNID_LDAI_SCD:
                    case E_XCONNID_UNDEF:           /* In case of NULL xconnection this will be unspecified so perform activate. */
                            status = XCIpFrontendTuneNewStream(pprod, xconn_index);
                            break;

                    default:
                            break;

                }
#endif
            }
            else
            {
                status = NOT_OK;    /* HDI initialisation problem */
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendConfig",
                                "HDIOpenPlayXt Status = %d Tag = %u",status,(pfp->play_info.ipfe_play_tag)));
            }
        }
        else
        {
#ifdef CDI
            if (pprod->prod_configure_state[xconn_index] == PROD_NOT_CONFIGURED)
            {
                 /* GET - IP  CQ1134276 */
                status = HDIActivateRfFrontEndXt(pcc->xconnection, IP, pprod->prod_device.dev_no);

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

                    /* ulive01465851, Hybrid TV support*/
                    UpdateIPTVConfigTableArray(&pcc->table_param);

                    /* Copy table_array_ptr from shared producer which shall be used in ProcessNewTransportStream */
                    UpdateNewTs(&new_ts,&pprod->table_param);

                    XCSendEventFromProducer(pcc->xconnection,
                            &new_ts, sizeof(DBM_PL_NEW_TRANSPORT_STREAM),
                            DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                            DBM_EV_NEW_TRANSPORT_STREAM, 1, 0);

                    /* Notify DBM if tuner is already locked */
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
                }
            }
#endif
        }   /* Check if resource in being shared and asign it to the new xconnection without
        initialising totally the frontend */

        if ((status != OK) && (pcc->notify_client))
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
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)
                       (pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_FRONTEND_CONFIG_FAIL);
            }
#endif
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendConfig",
                             "Notify (conn) error IPFE Producer %d", pcc->xconnection));
        }
    }
    /* Return here status if xconn not totally initialised or some error */
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendAllocate
 *  Description   : Change status of the frontend. Now it is assigned to an
 *                    active xconnection (not pending).
 *
 *  Parameters    : XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCIpFrontendAllocate (XC_PRODUCER *pprod)
{
    
    if(NULL != pprod)
    {
        if (pprod->prod_device.dev_state == DEVICE_CONFIGURED)
        {
            XCGetLock();
            pprod->prod_device.dev_state = DEVICE_ALLOCATED;
            XCFreeLock();

            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendAllocate",
                             "OK: Changed prod res status to RES_ALLOCATED"));
        }
        else
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendAllocate",
                             "NOT OK: res state is %d",pprod->prod_device.dev_state));
        }
    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : XCIpFrontendRun
 *  Description   :    It only check if the state machine is in the correct
 *                      state to be changed to RUNNING. The front-end is demodulating all
 *                      the time although the xconnection is stopped.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be started.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS XCIpFrontendRun (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if(NULL != pprod)
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendRun",
                          "index %d conn %d state %d", xconn_index,
                          pprod->pcc[xconn_index]->xconnection, pprod->pcc[xconn_index]->state));
        if (pprod->pcc[xconn_index]->state > XC_CONFIGURED)
        {
            /* PMT has arrived, therefore front end is locked */
            status = OK;
        }
        else
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendRun",
                             "notify_client = %d ",pprod->pcc[xconn_index]->notify_client));

            /* Front end is not locked - we can't run it */
            if(pprod->pcc[xconn_index]->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pprod->pcc[xconn_index]->client_list.num_clients; client_index++)
                {
                    if(NULL != (pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_running)
                                  (pprod->pcc[xconn_index]->xconnection, XCONN_RUN_RESULT_OKAY);
                }

#endif
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendRun",
                                      " Notify running (but front end not locked) %d",pprod->pcc[xconn_index]->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pprod->pcc[xconn_index]->client_list.num_clients; client_index++)
                {
                    if(NULL != (pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                    {
                        (void)(*pprod->pcc[xconn_index]->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(pprod->pcc[xconn_index]->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                    }
                }
#else
                if(NULL != (pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                {
                    (void)(*pprod->pcc[xconn_index]->notification_functions.xconn_notify_handler.xconn_notify_stopped)
                            (pprod->pcc[xconn_index]->xconnection, XCONN_STOP_RESULT_WARN_TUNE_FAILED);
                }
#endif
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendRun",
                                                 "Notify (stop) error tune failed (front end not locked) %d", pprod->pcc[xconn_index]->xconnection));

            }
            status = ERROR;
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendStopRun
 *  Description   : It only checks if the front-end state machine is in the
 *                  correct state to be stopped.The front-end is demodulating all
 *                  the time although the xconnection is stopped.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the producer to be stopped.
 *  Changes       : None.
 *  Returns       : STATUS: saying if the front-end has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCIpFrontendStopRun (XC_PRODUCER *pprod)
{
   STATUS status = OK;/* This is used for notifying the response. */

#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
    XCONNID conn_id;
    XC_IPFE_PRODUCER *ipfe_prod = NULL;

    if(NULL != pprod)
    {
        ipfe_prod = (XC_IPFE_PRODUCER *)pprod;

        if(XCGetXconnId((XCONNECTION)ipfe_prod->play_info.ipfe_play_tag, &conn_id) == NOT_OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendStopRun",
                             "XCGetXconnId function call failed = %d",
                              ipfe_prod->play_info.ipfe_play_tag));
        }
        if(conn_id == E_XCONNID_VOD_PLAY1)
        {
            if(OK == HDIStopPlayXt(ipfe_prod->play_info.ipfe_play_tag))
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendStopRun",
                                 " HDIStopPlayXt() SUCCESS"));
            }
            else
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendStopRun",
                                 "HDIStopPlayXt() FAILURE ...."));
                status = NOT_OK;
            }
        }
    }
#endif
    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendEnd
 *  Description   : Deactivate the front-end (it is not going to demodulate from
 *                    now on). Status machine is set to UNALLOCATED and front-end
 *                    resources is freed.
 *
 *  Parameters    : XC_PRODUCER *: pointer to the front-end to be freed.
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void XCIpFrontendEnd (XC_PRODUCER *pprod, UBYTE xconn_index)
{
    UBYTE prodCount = 0;
    CORE_CONNECTION *pcc = NULL;
    XCONNID conn_id = E_XCONNID_UNDEF;
    USHORT i = 0;
    /* GET - IP  CQ1134276 */
    RF_FRONT_ENDS type;

    do
    {
        if(NULL != pprod)
        {
            pcc = pprod->pcc[xconn_index];
            if(XCGetXconnId(pcc->xconnection, &conn_id) == NOT_OK)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"XCIpFrontendEnd",
                                 "XCGetXconnId call Failed xconnection = %d\n",pcc->xconnection));
            }

            /* If it is of DT_IP_STREAM then perform VOD operation */
            if((conn_id == E_XCONNID_VOD_PLAY1) || (conn_id == E_XCONNID_PLAY1))
            {
                if(OK == HDICloseFileXt(((XC_IPFE_PRODUCER *)pprod)->play_info.ipfe_play_tag))
                {
                    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendEnd",
                                     " SUCCESS !!! - HDICloseFileXt() OK...."));
                }
                else
                {
                    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      " XCIpFrontendEnd"," HDICloseFileXt FAILURE !!!"));
                    break;
                }

            }

            switch(conn_id)  /*CQ1459191*/
            {
                case E_XCONNID_T1_LIVE1:
                case E_XCONNID_T2_LIVE1:
                case E_XCONNID_T3_LIVE1:
                case E_XCONNID_T4_LIVE1:
                case E_XCONNID_T1_RECORD:
                case E_XCONNID_T2_RECORD:
                case E_XCONNID_T3_RECORD:
                case E_XCONNID_T4_RECORD:
                case E_XCONNID_LDAI_SCD:
                case E_XCONNID_UNDEF:           /* In case of NULL xconnection this will be unspecified so perform activate. */
            {
                for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
                {
                    if ((pprod->pcc[i] == NULL))
                    {
                        break;
                    }
                }
#ifdef CDI
                /* First we need to close all the sockets which are created. and free the socket descriptor.*/
                if( (i<=1) && (RemoveAllStreamFromXconnection(pcc) != OK))
                {
                    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendEnd",
                                     " - removeSocketDescList failed !!!"));
                    break;/* There is an error while removing sockets Which should not happen. */
                }
                if (conn_id != E_XCONNID_PLAY1)
                {
                    /* GET - IP  CQ1134276 */
                    type = IP;

                    /* Needs to be deactivated. */
                    if(HDIDeactivateRfFrontEndXt(pprod->pcc[xconn_index]->xconnection,
                                                 type,
                                                 pprod->prod_device.dev_no) != OK)
                    {
                        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," XCIpFrontendEnd",
                                     " Error in deactivating IP Frontend "));
                    }
                    /* GET - IP  CQ1134276 */

                }
#endif
            }
                    break;

                default:
                    break;
            }
            XCGetLock();

            pprod->pcc[xconn_index] = NULL;    /* clear CORE_CONNECTION pointer */

            pprod->prod_configure_state[xconn_index] = PROD_NOT_CONFIGURED;

            /* Set resource as UNALLOCATED only if it is not asigned to any xconnection */
            for(prodCount = 0; prodCount < MAX_XCONN_SHARING_PRODUCER; prodCount++)
            {
                if (pprod->pcc[prodCount] != NULL) break;
            }
            if (prodCount == MAX_XCONN_SHARING_PRODUCER)
            {
                pprod->prod_device.dev_state = DEVICE_UNALLOCATED;
            }
            XCFreeLock();
        }
    }while(FALSE);
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendLockPmt
 *  Description   : Call the function to lock the PMT of the current service
 *                  in the DB Manager.
 *
 *  Parameters    : XCONNECTION: xconnection where PMT should be locked.
 *                  UBYTE **: Pointer to a pointer where PMT will be placed.
 *                  DB_ACCESS_CONTROL *: Pointer to a structure to be used by the DBManager to lock this PMT.
 *                                       It will be used later as a tag to unlock this table.
 *                  USHORT: service_id of the program whose PMT is going to be locked.
 *
 *  Changes       : None
 *  Returns       : STATUS: directly the status returned by LockPmtSection notifing if the
 *                          PMT has been correctly locked.
 *
 ******************************************************************************/
static STATUS XCIpFrontendLockPmt (XCONNECTION xconnection, UBYTE **p_pmt,
        DB_ACCESS_CONTROL *pmt_access_control, USHORT service_id)
{
    return(LockPmtSection(xconnection, p_pmt, pmt_access_control, service_id));
}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendUnlockPmt
 *  Description   : Call the function to unlock the PMT before locked with
 *                  xc_IpFrontend_lockpmt.
 *
 *  Parameters    : XCONNECTION : xconnection where PMT should be unlocked
 *                  DB_ACCESS_CONTROL * : pointer to the tag to indicate the DBM the
 *                                        table which has to be unlocked.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void XCIpFrontendUnlockPmt (XCONNECTION xconnection, DB_ACCESS_CONTROL *pmt_access_control)
{
    xconnection = xconnection;  /*Lint warning 715*/
    UnlockPmtSection(pmt_access_control);
}

/*******************************************************************************
*  Function Name : GetIPProducerDeliveryParams
*  Description   :    Returns the delivery params of producer
*
*  Parameters    :  [IN]CORE_CONNECTION * : pointer to core connection structure
*                          [OUT]IP_DELIVERY_DESC_EX *  : pointer to the delivery params in URL format
*               [OUT] DELIVERY_DESC * : pointer to delivery descriptor
*  Changes       : None
*  Returns       : STATUS : OK/NOT_OK
* *****************************************************************************/

static STATUS GetIPProducerDeliveryParams(CORE_CONNECTION *pcc,
                                                IP_DELIVERY_DESC_EX *nw_delivery_params,
                                                DELIVERY_DESC *delivery)
{

    STATUS ret_status = NOT_OK;
    SERVICE_REF service_ref;

    GetCurrentServiceRef(pcc, &service_ref);
    ret_status = GetNwfDeliveryParams(&service_ref, nw_delivery_params);

    if( OK == ret_status )
    {
        ret_status = ConstructDeliveryDescriptor(nw_delivery_params,delivery);
    }
    else
    {
       delivery->tag = (UBYTE)DT_IP_DELIVERY_SYSTEM; /* Set the tag type to IP delivery tag. */
       ret_status = GetDeliveryDescriptor(&service_ref,delivery);
       if(OK == ret_status)
       {
           /* Set the del_type as IP_MULTICAST_PLAYBACK */
           nw_delivery_params->del_type = IP_MULTICAST_PLAYBACK;

       }
    }

    return ret_status;

}


/*******************************************************************************
 *
 *  Function Name : XCIpFrontendTuneNewTS
 *  Description   : Tune the IpFrontend given as parameter and select the
 *                  service stored in XC_IPFE_PRODUCER.
 *
 *  Parameters    : XC_PRODUCER * : pointer to XC_PRODUCER
 *  Changes       : Update structures because of tuning and service selection.
 *  Returns       : STATUS OK/NOT_OK
 *
 ******************************************************************************/
STATUS XCIpFrontendTuneNewStream(XC_PRODUCER *pprod, UBYTE xconn_index)
{
    XC_IPFE_PRODUCER *pfp = NULL;
    CORE_CONNECTION *pcc = NULL;
    DELIVERY_DESC delivery = {0};
    STATUS status = NOT_OK;
    BOOLEAN ts_ref_val = TRUE;
    /* GET - IP  CQ1134276 */
    IP_DELIVERY_DESC_EX this_delivery;

    pfp = (XC_IPFE_PRODUCER *)pprod;
    pcc = pprod->pcc[xconn_index];

    status = GetIPProducerDeliveryParams(pcc,&this_delivery, &delivery);

    /*For null consumer*/
    if( OK != status )
    {
        ts_ref_val = GetIpNullTunedBeforeFlag();
        GetNULLConsumerDescriptor(&delivery);
        pfp->plbk_type = IP_MULTICAST_PLAYBACK;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        SetAllNullTunedBeforeFlag();
#else
        SetIpNullTunedBeforeFlag();
#endif
    }
    else
    {
        pfp->plbk_type = this_delivery.del_type;
    }

    SetTsReference(ts_ref_val,pfp);

    /*ULive01727172*/

    memcpy(&pfp->current_service.delivery, &delivery, sizeof(DELIVERY_DESC));

    status = (*f_IPFrontend_delegatehandler[pfp->plbk_type])(pprod->pcc[xconn_index],&delivery);

    /* Try to tune the front-end with the delivery descriptor */
    /* Other bits of notify_client now used - do not test if == TRUE */
    if ((status != OK) && (pcc->notify_client != (UBYTE)FALSE))
    {
        NotifyXconnConnStatus(pcc, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
    }
    return status;
}

static void SetTsReference(BOOLEAN state_variable,XC_IPFE_PRODUCER *pfp)
{
    XCGetLock();
    pfp->current_service.tsref_valid = state_variable;
    XCFreeLock();
    }

/*******************************************************************************
 *
 *  Function Name : XCGetIpfeProdSubType
 *  Description   : Used to get frontend subtype
 *
 *  Parameters    : XC_PRODUCER * : pointer to XC_PRODUCER
 *  Changes       : None
 *  Returns       : NWF_PLAYBACK_TYPE: Frontend subtype
 *
 ******************************************************************************/
/* GET - IP  CQ1134276 */
NWF_PLAYBACK_TYPE XCGetIpfeProdSubType(void *pprod)
{
    return (((XC_IPFE_PRODUCER *)pprod)->plbk_type);
}


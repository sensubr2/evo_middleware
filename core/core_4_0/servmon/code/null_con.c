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
*  Task/Module Name    :  Service Monitor. NULL-consumer
*  File Name           :  null_con.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  05-11-2001
*
*  Description         :  Contain internal functions of NULL-consumer.
*		This consumer is used to keep SI tables updated when no xconnection
*		involving a front-end is being running from PSC. A file is being used
*		to tell the demultiplexer the consumer but we are not opening that file.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.19  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:52:58  $
*
******************************************************************************/
/*ANSI includes*/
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
#include "hdiscart.h"
#include "hdifront.h"
#include "hdivideo.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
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
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "hx_vcr.h"
#include "coretask.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "dec_cons.h"
#include "compctrl.h"
#include "svmvideo.h"
#include "svmopctl.h"
#include "svmsub.h"
#include "svmnvram.h"
#include "servctrl.h"
#include "null_con.h"


/*******************************************************************************
	LOCAL FUNCTIONS PROTOTYPES
*******************************************************************************/

static STATUS XCNullConsumerConfig (XC_CONSUMER *);
static void XCNullConsumerAllocate (XC_CONSUMER *);
static STATUS XCNullConsumerRun (XC_CONSUMER *);
static STATUS XCNullConsumerStopRun (XC_CONSUMER *);
static void XCNullConsumerEnd (XC_CONSUMER *);
static void XCNullConsumerNotifyNewPmt (XC_CONSUMER *);
static STATUS XCNullConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCNullConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCNullConsumerGetCompInfo(struct xc_consumer *, MW_XSTREAM_TYPE psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid);

/*******************************************************************************
 *
 *  Function Name : XCNullConsumerInitMethods
 *  Description   : Initialises Function pointers for NULL consumer 
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCNullConsumerInitMethods(CONSUMER_CLASS * cons_class)
{
    /* Initialise internal methods */
    cons_class->config = XCNullConsumerConfig;
    cons_class->allocate = XCNullConsumerAllocate;
    cons_class->xconn_run = XCNullConsumerRun;
    cons_class->xconn_stop = XCNullConsumerStopRun;
    cons_class->end = XCNullConsumerEnd;
    cons_class->cons_notify_new_pmt = XCNullConsumerNotifyNewPmt;
    cons_class->ca_run = XCNullConsumerCARun;
    cons_class->ca_stop = XCNullConsumerCAStop;
    cons_class->get_comp_info = XCNullConsumerGetCompInfo;
}

/*******************************************************************************
 *
 *  Function Name : XCNullConsumerInitConstruct
 *  Description   : Initialises pointers to XC_CONSUMER structure member
 *					functions and NULL-consumer status machine.
 *
 *  Parameters    :
 *		XC_NULL_CONSUMER *: pointer to the structure to be initialised.
 *  Changes       :
 *		None.
 *  Returns       :
 *		None.
 *
 ******************************************************************************/
void XCNullConsumerInitConstruct(XC_NULL_CONSUMER *pnc, DEVICE_NO index)
{
    XCGetLock();

    /* We use the same Core-CASM function than for live-viewing
    but the list of PIDs will be always empty */
    pnc->cons.ca_enable_service = CA_EnableLiveService;
    
    /* Set initial state of this consumer as UNALLOCATED */
    pnc->cons.cons_device.dev_state = DEVICE_UNALLOCATED;

    /* Consumer type initialisation */
    pnc->cons.cons_device.dev_type = DEVICE_TYPE_NULL_CONSUMER;

    /* need 2 files allocated -  null consumer/ tuner monitoring */
    pnc->cons.cons_device.dev_no = index;

    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerConfig
 *  Description   : Initialise the NULL-consumer status machine.
 *
 *  Parameters    :
 *			XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *			None
 *  Returns       :
 *			STATUS: indicate if consumer has been properly initialised.
 *
 ******************************************************************************/
static STATUS XCNullConsumerConfig (XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
    
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerConfig","XCONN_DBG - at[%u] XCNullConsumerConfig (change cons avaialbility to confgured)", OSTimeGet() ));

    if (pcons->cons_device.dev_state == DEVICE_UNALLOCATED)
    {
        /* Although we are using a file as null-consumer, we don't have to open any file
        because the demux can acquire the tables anyway without any file intialised. So,
        we are saving time here. */
        XCGetLock();
        pcons->cons_device.dev_state = DEVICE_CONFIGURED;
        XCFreeLock();
    }
    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED) /* if it was initialised or it had been initialised before */
    {
        status = OK;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerAllocate
 *  Description   : Change status of the null consumer.
 *
 *  Parameters    :
 *			XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *			None
 *  Returns       :
 *			None
 *
 ******************************************************************************/
static void XCNullConsumerAllocate (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerAllocate","XCONN_DBG - at[%u] XCNullConsumerAllocate (change cons avaialbility to allocated)", OSTimeGet() ));

    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pcons->cons_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerRun
 *  Description   : Update status machine.
 *
 *  Parameters    :
 *			XC_CONSUMER *: pointer to the consumer to be started.
 *  Changes       :
 *			None.
 *  Returns       :
 *			STATUS: notifying if null-consumer has been started properly.
 *
 ******************************************************************************/
static STATUS XCNullConsumerRun (XC_CONSUMER *pcons)
{
    SVM_PL_ENABLE_CA_SERVICE pld_enable_ca;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerRun","XCONN_DBG - at[%u] XCNullConsumerRun (posting SVM_EV_ENABLE_CA_SERVICE)", OSTimeGet() ));
    /*CQ01487205 : Tuning monitoring xconnection is only for getting signal quality events.
     So CA authorisation not required.*/
    if(XCONNTYPE_TUNING_MONITORING != pcons->pcc->conn_type)
    {
        /* Notify Verifier through CASM. Use an event to itself (SVM) because the
        xconn structures are locked at this point and the DBM accesses them */
        pld_enable_ca.xconnection = pcons->pcc->xconnection;
        OSQEasyPost (&pld_enable_ca, sizeof(pld_enable_ca), SVM_EV_QUEUE,
            SVM_TASK, SVM_TASK, SVM_EV_ENABLE_CA_SERVICE);
    }

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerStopRun
 *  Description   : Update status machine.
 *
 *  Parameters    :
 *		XC_CONSUMER *: null-consumer to be stopped.
 *  Changes       :
 *		None
 *  Returns       :
 *		STATUS: notifing if the null-consumer has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCNullConsumerStopRun (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerStopRun","XCONN_DBG - at[%u] XCNullConsumerStopRun xcon %d ", OSTimeGet(), pcons->pcc->xconnection));
    /*CQ01487205 : Tuning monitoring xconnection is only for getting signal quality events.
     So CA authorisation not required.*/
    if((XCONNTYPE_TUNING_MONITORING != pcons->pcc->conn_type)
/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD CA authorisation not required */
       && (XCONNTYPE_LDAI_SCD != pcons->pcc->conn_type))
/* END_IRIS_DATA */
    {
        (void)CA_DisableService((TAG)pcons->pcc->xconnection);
    }
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerEnd
 *  Description   : Update status machine and availability
 *
 *  Parameters    :
 *			XC_CONSUMER * : pointer to the consumer to be freed.
 *  Changes       :
 *			None.
 *  Returns       :
 *			None.
 *
 ******************************************************************************/
static void XCNullConsumerEnd (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerEnd","XCONN_DBG - at[%u] XCNullConsumerEnd xcon %d ", OSTimeGet(), pcons->pcc->xconnection));
    
    /*CQ01487205 : Tuning monitoring xconnection is only for getting signal quality events.
     So CA authorisation not required.*/
    if((XCONNTYPE_SERVICE_GROUP_DISCOVERY != pcons->pcc->conn_type) &&
        (XCONNTYPE_TUNING_MONITORING != pcons->pcc->conn_type)
/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD CA authorisation not required */
        && (XCONNTYPE_LDAI_SCD != pcons->pcc->conn_type))
/* END_IRIS_DATA */
    {
        /* inform verifier through CASM that current service has ceased */
        DisableCaSystem(pcons->pcc->xconnection);
    }

    /* We don't have to close any file. It was not opened */

    XCGetLock();
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerNotifyNewPmt
 *  Description   : It is called when a PMT arrives. Update status machine
 *			and notify the arrival also to the producer.
 *
 *  Parameters    :
 *			XC_CONSUMER * : pointer to the consumer to be initialised.
 *  Changes       :
 *			None.
 *  Returns       :
 *			None.
 *
 ******************************************************************************/
static void XCNullConsumerNotifyNewPmt(XC_CONSUMER *pcons)
{
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to notify new pmt notification */
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerNotifyNewPmt","XCONN_DBG - at[%u] XCNullConsumerNotifyNewPmt", OSTimeGet() ));
    if (pcons->pcc->state == XC_CONFIGURED)	/* First PMT in this xconnection */
    {
        XCGetLock();
        pcons->pcc->state = XC_ESTABLISHED;
        XCFreeLock();

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to notify that the xconnection has been established */
        if (pcons->pcc->notify_client)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XCNullConsumerNotifyNewPmt",
                              "Notify Connected for xconn %u", pcons->pcc->xconnection));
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
#ifdef ENABLE_MHC_SUPPORT
        else
        {
            /* ULive02243183 : Notification needs to be sent to MHC */
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerNotifyNewPmt", "Notify Connected %d to MHC", pcons->pcc->xconnection));
            (void)Client_MHC.xconn_notify_connected(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
        }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
    }
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerCARun
 *  Description   : Just to make the null consumer consistent with other consumers
 *					It never should be called.
 *
 *  Parameters    :
 *			XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *			None.
 *  Returns       :
 *			OK.
 *
 ******************************************************************************/
static STATUS XCNullConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerCARun","XCONN_DBG - at[%u] XCNullConsumerCARun (just return OK)", OSTimeGet() ));
	return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCNullConsumerCAStop
 *  Description   : Just to make the null consumer consistent with other consumers
 *					It never should be called.
 *
 *  Parameters    :
 *			XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *			None.
 *  Returns       :
 *			OK.
 *
 ******************************************************************************/
static STATUS XCNullConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerCAStop","XCONN_DBG - at[%u] XCNullConsumerCAStop (just return OK)", OSTimeGet() ));
	return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCNullConsumerGetCompInfo
 *  Description   : Just to make the null consumer consistent with other consumers
 *					It never should be called.
 *
 *  Parameters    :
 *			XC_CONSUMER * pcons * IN
 *          MW_XSTREAM_TYPE psc_stream_type IN
 *          COMPONENT_STATUS *comp_status OUT
 *          USHORT *pid OUT
 *  Changes       :
 *			None.
 *  Returns       :
 *			NOT_OK.
 *
 ******************************************************************************/
static STATUS XCNullConsumerGetCompInfo(XC_CONSUMER * pcons, MW_XSTREAM_TYPE psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNullConsumerGetCompInfo","XCONN_DBG - at[%u] XCNullConsumerGetCompInfo (just return OK)", OSTimeGet() ));
    return NOT_OK;
}


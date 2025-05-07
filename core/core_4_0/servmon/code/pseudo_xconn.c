/*****************************************************************************
*  Copyright (c) 2014  : Cisco Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  pseudo_xconn.c.
*  Author              :  Madhusudhan N
*
*  Description:        : This source file contains functions which implement Pseudo xconnection
*                        configure/destroy, resource allocation to make possible
*                        xconnection streaming, various manipulations of the sort
*                        get xconn if core connection is known, actions called from
*                        the service monitor task.
*
*
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_pvr.h"
#include "shimip.h"
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "rtc.h"
#include "svmevent.h"
#include "plbsvm.h"
#include "dvb.h"
#include "vodsupt.h"
#include "si_nq.h"
#include "trgsvm.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "coredbg.h"
#include "svmdvbsi.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "pes.h"


#include "private_data.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "pmt_rcpb.h"
#include "svmvideo.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "eitscan.h"
#include "nwf_prod.h"
#ifdef ENABLE_MHC_SUPPORT
#include "svmmhc.h"
#endif
#include "pseudo_xconn.h"
#include "context.h"
#include "svmdrm.h"

#ifdef ENABLE_SYNC_AND_GO

static STATUS XCAllocateFileProducer(CORE_CONNECTION *pcc);
static STATUS InitPseudoXConnResources (CORE_CONNECTION *pcc);
static STATUS XCInitPseudoXconnResources(CORE_CONNECTION *pcc);

extern STATUS XCGetSharedProducerIndex(CORE_CONNECTION *pcc, UBYTE *shared_index);
extern void XCAllocateResources(CORE_CONNECTION *pcc);
extern STATUS XCFreeXConnResources(CORE_CONNECTION *pcc);

/*******************************************************************************
 *
 *  Function Name : XCNotifyXconnConnected
 *  Description   : calls the x48 notify connected handler to notify the xconn result
 *
 *
 *  Parameters    : CORE_CONNECTION *pcc - pointer to the pcc structure
 *                  XCONN_CONNECT_RESULT result - Xconn result to be notified
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void XCNotifyXconnConnected(CORE_CONNECTION *pcc, XCONN_CONNECT_RESULT result)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index = 0;
#endif

#ifdef ENABLE_MHC_SUPPORT
    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
    {
        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, result);
        }
    }
#else
    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "XCNotifyXconnConnected", "X48_CONN_Notify_connected for xconn:[%d] Called with result [%u]",
                          pcc->xconnection, result));

        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, result);
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : XCAllocateFileProducer
 *  Description   : Allocates the File producer for the Pesudo xconnection
 *
 *
 *  Parameters    : CORE_CONNECTION *pcc - pointer to the pcc structure
 *  Changes       : Producer structure in pcc
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

static STATUS XCAllocateFileProducer(CORE_CONNECTION *pcc)
{
    PRODUCER_DEV_TYPE dev_type = PDT_FILE;
    DEVICE_NO no_of_producers = 0;
    DEVICE_NO indx = 0;
    BOOLEAN configured = FALSE;
    STATUS status = NO_RESOURCE_AVAILABLE;
    CORE_CONNECTION *pcc_old = NULL;

    no_of_producers = XCGetNumberOfPlayFiles();

    /* Get the Producer Availability */
    for (indx = 0; indx < no_of_producers; indx++)
    {
        if (XCGetProducerAvailability(&pcc->src_cfg,
                                      indx,
                                      dev_type) == DEVICE_UNALLOCATED)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              "XCAllocateFileProducer",
                              "Producer at indx %u available ",
                              indx));
            status = OK;
            break;
        }
    }

    if (status == OK)
    {
        XCGetProducer(&pcc->src_cfg,
                      indx,
                      dev_type, pcc, &configured,
                      &pcc_old);

        XCGetLock();

        pcc->pprod->pcc[NOT_SHARED_INDEX] = pcc;
        ((XC_PRODUCER *)pcc->pprod)->prod_device.dev_type = DEVICE_TYPE_FILE;
        ((XC_PRODUCER *)pcc->pprod)->selected_fe = dev_type;

        XCFreeLock();
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCInitPseudoXconnResources
 *  Description   : Initialises the Pesudo xconnection by configuring the Producer and
 *                  Consumer
 *
 *  Parameters    : CORE_CONNECTION *pcc - pointer to the pcc structure
 *  Changes       :
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

static STATUS XCInitPseudoXconnResources(CORE_CONNECTION *pcc)
{
    STATUS status_prod = OK;
    STATUS status_cons = OK;
    UBYTE producer_xconn_index = 0;
    STATUS ret_status = NOT_OK;
    CONSUMER_CLASS *cons_class = NULL;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCInitPseudoXconnResources",
                     "XCONN_DBG - at[%u] XCInitPseudoXconnResources xconn %d", OSTimeGet(), pcc->xconnection));

#ifdef VG_SESSION_SUPPORT
    VGSS_OpenVGSession(pcc, FALSE);
#endif /* VG_SESSION_SUPPORT */

    if(NULL != pcc->pprod)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            status_prod = (*(pcc->pprod->config_before_demux_init))(pcc->pprod, producer_xconn_index);

            if ((status_prod == OK) && (pcc->pprod->config_after_demux_init != NULL))
            {
                status_prod = (*(pcc->pprod->config_after_demux_init))(pcc->pprod, producer_xconn_index);
            }
        }
    }

    if (pcc->pcons != NULL)
    {
        RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class);
        status_cons = (*(cons_class->config))(pcc->pcons);
    }

    if ((status_prod == OK) && (status_cons == OK))
    {
        ret_status = OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : InitPseudoXConnResources
 *  Description   : Initialises the Pesudo xconnection by configuring the Producer and
 *                  Consumer
 *                  On success moves the xconn state to XC_CONFIGURED
 *
 *  Parameters    : CORE_CONNECTION *pcc - pointer to the pcc structure
 *  Changes       :
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

static STATUS InitPseudoXConnResources (CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;

    status = XCInitPseudoXconnResources(pcc);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "InitPseudoXConnResources",
                    "XCInitPseudoXconnResources status = %d",
                    status));

    if (status == OK)
    {
        XCAllocateResources(pcc);

        /* Set this as totally configured */
        XCGetLock();
        pcc->state = XC_CONFIGURED;
        XCFreeLock();
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionCreatePseudoXconn
 *  Description   : Handler function for SVM event SVM_EV_CREATE_PSEUDO_XCONN
 *                  This function creates a xconnection where we have only file producer
 *                  and no other devices involved
 *
 *  Parameters    : void *payload: containing only xconnection.
 *  Changes       :
 *  Returns       : OK - Success
 *                  NOT_OK - Failure
 *
 ******************************************************************************/

STATUS ActionCreatePseudoXconn(void *payload)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
    SVM_PL_CREATE_XCONNECTION *pld = (SVM_PL_CREATE_XCONNECTION *)payload;

    do
    {
        if (XCGetCoreConnection(pld->xconnection, &pcc) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"ActionCreatePseudoXconn",
                              "XCGetCoreConnection failed for xconn %u",
                              pld->xconnection));
            break;
        }

        /* Get The dummy consumer */
        XCGetDummyConsumer(pcc);

        /*Update xconnection in context store*/
        CONTEXT_SetXconnection(pcc->dest_cfg.type.context.context_id,
                               pld->xconnection);

        /* Allocate the File Producer */
        status = XCAllocateFileProducer(pcc);
        if (status != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"ActionCreatePseudoXconn",
                              "Failed to allocate file producer for xconn %u",
                              pld->xconnection));
            break;
        }

        /* Initialise the xconnection */
        status = InitPseudoXConnResources(pcc);
        if (status == OK)
        {
            /* If successfully initialised the XCONN notify connected to XTV and move the
               Xconn to ESTABLISHED as there is no PMT notification in this case */

            if (pcc->notify_client != (UBYTE)FALSE)
            {
                XCNotifyXconnConnected(pcc, XCONN_CONNECT_RESULT_OKAY);
            }

            XCGetLock();
            pcc->state = XC_ESTABLISHED;
            XCFreeLock();
        }

    }while(0);

    if ((NULL != pcc) && (status != OK))
    {
        /* In case of failure release the resources and notify error */
        XCFreeXConnResources(pcc);
        /* CQ 2323519 [SYNC AND GO] Content transfer stops working after a particular content transfer failure */
        XCHandleXconnDestroyed(pcc);
        XCNotifyXconnConnected(pcc, XCONN_CONNECT_RESULT_ERROR_UNKNOWN);

        XCGetLock();
        pcc->state = XC_AVAILABLE;
        XCFreeLock();
    }

    return status;
}

/*********************************************************************
 * Function: ActionRunPseudoXConn
 *
 * Description: Called from the SVM task to run xconn resources.
 *
 *
 * Parameters:  IN   *payload
 * Changes:  consumer and producer objects
 * Returns:
 *        OK: if resources running.
 *        ILLEGAL_PARAMETER: if xconnection not valid.
 *        NOT_OK: error running some resource.
 *
 *********************************************************************/
STATUS ActionRunPseudoXConn(void *payload)
{
    XCONNECTION xconnection = 0;
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index = 0;
#endif
    /* Extract xconnection from payload */
    xconnection = ((SVM_PL_RUN_XCONN*)payload)->xconnection;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunPseudoXConn","CCA conn %d", xconnection));

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunPseudoXConn","XCONN_DBG - at[%u] ActionRunXConnection xconn %d", OSTimeGet(), xconnection));


    /* Get CORE_CONNECTION structure */
    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        if (VGSS_IsDrmLicenseAcquired(xconnection) == TRUE)
        {
            status = ActionPseudoXconnCaRun(xconnection);
        }
        else
        {
            /* Wait for License for Transfer */
            XCGetLock();
            pcc->state = XC_WAITING_CA;
            XCFreeLock();
            PlbNewCAServiceStatus(xconnection, SERVICE_NOT_AUTHORISED);

            /* Notify the PSC that the xconnection is running */
            if (pcc->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);

                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPseudoXconnCaRun",
                                  "Notify running %d", pcc->xconnection));
            }
        }
    }

    /* Notifications of errors are done in consumer and producer handling software. */
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunPseudoXConn","CCA conn %d status 0x%X", xconnection, status));

    return(status);
}

/*********************************************************************
 * Function: ActionRunPseudoXConn
 *
 * Description: Called from the SVM task to notify License acqisition.
 *
 *
 * Parameters:  IN   Xconnection - xconnection
 * Changes:          consumer and producer objects
 * Returns:
 *        OK: if resources running.
 *        ILLEGAL_PARAMETER: if xconnection not valid.
 *        NOT_OK: error running some resource.
 *
 *********************************************************************/

STATUS ActionPseudoXconnCaRun(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status;
    UBYTE producer_xconn_index = 0;
    PRODUCER_CLASS *prod_class = NULL;
    CONSUMER_CLASS *cons_class = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index = 0;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionPseudoXconnCaRun",
                      "XCONN_DBG - xcon %u at[%u] ", xconnection, OSTimeGet() ));

    status = XCGetCoreConnection(xconnection, &pcc);
    if(status == OK)
    {
        /* Set the License Identifier with SHIM */
        VGSS_ConfigureDrmLicenseId(xconnection);

        RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class);

        status = (*(cons_class->xconn_run))(pcc->pcons);/* start consumer */

        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);

            status |= (*(prod_class->xconn_run))(pcc->pprod, producer_xconn_index);  /* start producer */
        }
        else
        {
            status = XSTATUS_ERROR;
        }

        if (status == OK)
        {
            XCGetLock();
            pcc->state = XC_RUNNING;
            XCFreeLock();

            XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionPseudoXconnCaRun",
                              "Sending SERVICE_AUTHORISED XCONN_DBG - xconn at[%u] ", xconnection, OSTimeGet()));

            PlbNewCAServiceStatus(xconnection, SERVICE_AUTHORISED);


            /* Notify the PSC that the xconnection is running */
            if (pcc->notify_client)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);

                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPseudoXconnCaRun",
                                  "Notify running %d", pcc->xconnection));
            }
        }
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ActionPseudoXconnCaRun",
                      "XCONN_DBG - at[%u] status = %d", OSTimeGet(), status));
    return status;
}
#endif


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
*  File Name           :  dummy_cons.c
*  Author              :  Madhusudhan Nagaraju
*  Originated          :
*
*  Description         :  Contain internal functions of a dummy-consumer.
*                         This consumer would just have stubs for all the consumer
*                         methods as there is no NULL check in many existing places
*                         where consumer devices is used
*
******************************************************************************/

/* General includes */
#include "stdint.h"
#include "stdbool.h"
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hdiscart.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apicagen.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "ca_core.h"
#include "hx_vcr.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "plbsvm.h"
#include "coredbg.h"
#include "xconn.h"


/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "dummy_cons.h"
#include "system_common.h"
#ifdef ENABLE_SUBTITLE_TRANSCODING
#include "svmcaptrans.h"
#endif

/*******************************************************************************
    LOCAL FUNCTIONS PROTOTYPES
*******************************************************************************/

static STATUS XCDummyConsumerConfig (XC_CONSUMER *pcons);
static void XCDummyConsumerAllocate (XC_CONSUMER *pcons);
static STATUS XCDummyConsumerRun (XC_CONSUMER *pcons);
static STATUS XCDummyConsumerStopRun (XC_CONSUMER *pcons);
static void XCDummyConsumerEnd (XC_CONSUMER *pcons);
static void XCDummyConsumerNotifyNewPmt (XC_CONSUMER *pcons);
static STATUS XCDummyConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCDummyConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCDummyConsumerGetCompInfo(struct xc_consumer *, MW_XSTREAM_TYPE psc_stream_type,
                                         COMPONENT_STATUS *comp_status, USHORT *pid);
static int XCDummyCAEnableService(TAG connection, TAG shared_xconnection,
                                  const SERVICE_REF *service_ref,
                                  USHORT elementary_pids[]);

/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerInitMethods
 *  Description   : Initialises Function pointers for Dummy consumer
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCDummyConsumerInitMethods(CONSUMER_CLASS * cons_class)
{
    /* Initialise internal methods */
    cons_class->config = XCDummyConsumerConfig;
    cons_class->allocate = XCDummyConsumerAllocate;
    cons_class->xconn_run = XCDummyConsumerRun;
    cons_class->xconn_stop = XCDummyConsumerStopRun;
    cons_class->end = XCDummyConsumerEnd;
    cons_class->cons_notify_new_pmt = XCDummyConsumerNotifyNewPmt;
    cons_class->ca_run = XCDummyConsumerCARun;
    cons_class->ca_stop = XCDummyConsumerCAStop;
    cons_class->get_comp_info = XCDummyConsumerGetCompInfo;
}
/*******************************************************************************
  *
  *  Function Name : XCDummyConsumerInitConstruct
  *  Description   : Initialises pointers to XC_CONSUMER structure member
  *                  functions and Dummy-consumer status machine.
  *
  *  Parameters    :  XC_CONSUMER *: pointer to the structure to be initialised.
  *  Changes       :
  *      None.
  *  Returns       :
  *      None.
  *
  ******************************************************************************/
void XCDummyConsumerInitConstruct(XC_CONSUMER *pcons,DEVICE_NO indx)
{
    XCGetLock();

    pcons->ca_enable_service = XCDummyCAEnableService;

    /* Set initial state of this consumer as UNALLOCATED */
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;

    /* Consumer type initialisation */
    pcons->cons_device.dev_type = DEVICE_TYPE_DUMMY_CONSUMER;

    /* Consumer device number */
    pcons->cons_device.dev_no = indx;
    XCFreeLock();
}

/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerConfig
 *  Description   : Initialise the NULL-consumer status machine.
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS: indicate if consumer has been properly initialised.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerConfig (XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerConfig",
                     "XCONN_DBG - at[%u] XCDummyConsumerConfig (change cons avaialbility to confgured)", OSTimeGet() ));

    if (pcons->cons_device.dev_state == DEVICE_UNALLOCATED)
    {
        XCGetLock();
 #ifdef ENABLE_SUBTITLE_TRANSCODING
         status = SVM_CAPTRANS_InitiateTransfer(pcons->pcc);
#endif
        pcons->cons_device.dev_state = DEVICE_CONFIGURED;
        XCFreeLock();
        status = OK;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerAllocate
 *  Description   : Change status of the null consumer.
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          None
 *
 ******************************************************************************/
static void XCDummyConsumerAllocate (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerAllocate",
                      "XCONN_DBG - at[%u] XCDummyConsumerAllocate (change cons avaialbility to allocated)", OSTimeGet() ));
    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        XCGetLock();
        pcons->cons_device.dev_state = DEVICE_ALLOCATED;
        XCFreeLock();
    }
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerRun
 *  Description   :
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be started.
 *  Changes       :
 *          None.
 *  Returns       :
 *          STATUS: notifying if null-consumer has been started properly.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerRun (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerRun",
                      "XCONN_DBG - at[%u] XCDummyConsumerRun", OSTimeGet() ));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerStopRun
 *  Description   : Update status machine.
 *
 *  Parameters    :
 *      XC_CONSUMER *: null-consumer to be stopped.
 *  Changes       :
 *      None
 *  Returns       :
 *      STATUS: notifing if the null-consumer has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerStopRun (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerStopRun","XCONN_DBG - at[%u] XCDummyConsumerStopRun xcon %d ", OSTimeGet(), pcons->pcc->xconnection));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerEnd
 *  Description   : Update status machine and availability
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer to be freed.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static void XCDummyConsumerEnd (XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerEnd","XCONN_DBG - at[%u] XCDummyConsumerEnd xcon %d ", OSTimeGet(), pcons->pcc->xconnection));

    XCGetLock();
#ifdef ENABLE_SUBTITLE_TRANSCODING
    SVM_CAPTRANS_TerminateTransfer(pcons->pcc);
#endif
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerNotifyNewPmt
 *  Description   : It is called when a PMT arrives.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer to be initialised.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static void XCDummyConsumerNotifyNewPmt(XC_CONSUMER *pcons)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerNotifyNewPmt",
                     "XCONN_DBG - at[%u] XCDummyConsumerNotifyNewPmt", OSTimeGet() ));
    if (pcons->pcc->state == XC_CONFIGURED)
    {
        XCGetLock();
        pcons->pcc->state = XC_ESTABLISHED;
        XCFreeLock();
    }
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerCARun
 *  Description   : Just to make the null consumer consistent with other consumers
 *                  It never should be called.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *          None.
 *  Returns       :
 *          OK.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerCARun (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerCARun","XCONN_DBG - at[%u] XCDummyConsumerCARun (just return OK)", OSTimeGet() ));
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerCAStop
 *  Description   : Just to make the null consumer consistent with other consumers
 *                  It never should be called.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons, USHORT elementary_pid
 *  Changes       :
 *          None.
 *  Returns       :
 *          OK.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerCAStop (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerCAStop","XCONN_DBG - at[%u] XCDummyConsumerCAStop (just return OK)", OSTimeGet() ));
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCDummyConsumerGetCompInfo
 *  Description   : Just to make the dummy consumer consistent with other consumers
 *                  It never should be called.
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons * IN
 *          MW_XSTREAM_TYPE psc_stream_type IN
 *          COMPONENT_STATUS *comp_status OUT
 *          USHORT *pid OUT
 *  Changes       :
 *          None.
 *  Returns       :
 *          NOT_OK.
 *
 ******************************************************************************/
static STATUS XCDummyConsumerGetCompInfo(XC_CONSUMER * pcons, MW_XSTREAM_TYPE psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid)
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDummyConsumerGetCompInfo",
                      "XCONN_DBG - at[%u] XCDummyConsumerGetCompInfo (just return NOT_OK)", OSTimeGet() ));
    return NOT_OK;
}

static int XCDummyCAEnableService(TAG connection, TAG shared_xconnection,
                                  const SERVICE_REF *service_ref,
                                  USHORT elementary_pids[])
{
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "XCDummyCAEnableService","XCONN_DBG - at[%u] XCDummyCAEnableService (just return OK)", OSTimeGet() ));
    return OK;
}


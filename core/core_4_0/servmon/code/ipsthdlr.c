/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Service Monitor
*  File Name           :  ipsthdlr.c
*  Author              :  Srinivasar
*  Originated          :  24/07/2008
*
*  Description         :  Handles the change in IP status
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdivideo.h"
#include "hdidemux.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "coretask.h"/*svm_task*/
#include "rtc.h"
#include "netutils.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "tv_core.h"
#include "xconn.h"
#include "sienq.h"
#include "diagerror.h"
#include "coredbg.h"
#include "svmevent.h"
#include "dbcnfdoc.h"
#include "strlib.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "provmgr.h"
#include "cmi_cmm.h"
#include "dvb.h"

/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"   /*hdwrctrl.h requires this*/
#include "res_mang.h"
#include "hdwrctrl.h"/*Functions for removing and joining multicast groups*/
#include "ipsthdlr.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "nwplbsi.h"
#include "svmopctl.h"
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif

typedef STATUS (*SVM_IP_STATUS_HANDLER)(void * data);

typedef struct svm_ip_status_handler_list{
    NU_IP_STATUS ip_status;
    SVM_IP_STATUS_HANDLER svm_ip_status_handler;
}SVM_IP_STATUS_HANDLER_LIST;

#define CMDC_ADDR_ARRAY_SIZE 1
/*Size used to query the cmdc server address from Provisional Manager*/

static STATUS svm_ip_status = IP_CARRIER_NOT_PRESENT;

extern OS_EVENT *svm_ip_status_sem;

#if defined (ENABLE_CONFIG_DOC_SUPPORT) || defined (DEFAULT_IP_STATUS_HANDLER_LIST)
/*Helper methods*/
static STATUS RemoveMulticastEntries(void);
static STATUS AddMulticastEntries(void);
#endif /* ENABLE_CONFIG_DOC_SUPPORT or DEFAULT_IP_STATUS_HANDLER_LIST */

#if defined (ENABLE_CONFIG_DOC_SUPPORT) || defined (IP_CMDC_SI_CLIENT)
static STATUS AddRemoveMulticastEntries(void);
#endif

#ifdef ENABLE_CONFIG_DOC_SUPPORT

/* Config document based IP Status handlers */
static STATUS ConfigDocIpStatusHandlerSameIPAddress(void *data);
static STATUS ConfigDocIpStatusHandlerDefault(void *data);
static STATUS ConfigDocIpStatusHandlerNewIPAddress(void* data);
static STATUS ConfigDocIpStatusHandlerCarrierLost(void *data);

#elif defined DEFAULT_IP_STATUS_HANDLER_LIST

static STATUS IpStatusHandlerNewIPAddress(void* data);
static STATUS IpStatusHandlerDefault(void *data);
static STATUS IpStatusHandlerCarrierLost(void *data);

#endif /* DEFAULT_IP_STATUS_HANDLER_LIST */

static STATUS SvmIpStatusHandlerNotifyCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status);

#if defined (ENABLE_CONFIG_DOC_SUPPORT) || defined (IP_CMDC_SI_CLIENT)
static STATUS SvmIpStatusUpdateHandler(SVM_IP_STATUS_HANDLER ip_status_handler, NU_IP_STATUS ip_status,
                            UBYTE stream_type);
#endif

static STATUS SvmIpStatusHandlerIpStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_if_status);

static SVM_IP_STATUS_HANDLER_LIST* GetSvmIpStatusHandler(UBYTE * size, UBYTE stream_type);

extern STATUS SvmGetManualTuneDeliveryDesc(DELIVERY_DESC *delivery_desc);

#ifdef IP_CMDC_SI_CLIENT
static STATUS CMDCIpStatusHandlerSameIPAddress(void *data);
static STATUS CMDCIpStatusHandlerNewIPAddress(void *data);
static STATUS CMDCIpStatusHandlerCarrierLost(void *data);
static STATUS CMDCIpStatusHandlerIPAddressChanged(void *data);
static STATUS CMDCIpStatusHandlerDefault(void *data);

static STATUS CMDCMulticastIpStatusHandlerSameIPAddress(void *data);
static STATUS CMDCMulticastIpStatusHandlerNewIPAddress(void *data);
static STATUS CMDCMulticastIpStatusHandlerDefault(void *data);
static STATUS CMDCMulticastIpStatusHandlerIPAddressChanged(void *data);
static STATUS CheckIPNULLConsumerCreation(void);
static STATUS CheckIPMulticastNULLConsumerCreation(void);
static void UpdateIpStatusHandler(void);
static STATUS  CMDCMemoryFENewIPAddress (void *data);
static STATUS CMDCMemoryFEHandlerDefault(void *data);
static STATUS CMDCMemoryFECarrierLost(void *data);
static STATUS CMDCMemoryFEHandlerIPAddressChanged(void *data);
static void UpdateIpHandler(void);
#endif /* IP_CMDC_SI_CLIENT */


#ifdef ENABLE_CONFIG_DOC_SUPPORT
static SVM_IP_STATUS_HANDLER_LIST configdoc_ipstatus_handler[] = {
    {NU_IP_EV_IPADDR_OK, ConfigDocIpStatusHandlerSameIPAddress},
    {NU_IP_EV_CARRIER_DETECTED, ConfigDocIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS, ConfigDocIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUIRED, ConfigDocIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_RENEWED, ConfigDocIpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_IP, ConfigDocIpStatusHandlerNewIPAddress},
    {NU_IP_EV_CARRIER_LOST, ConfigDocIpStatusHandlerCarrierLost},
    {NU_IP_EV_IPADDR_ACQ_TIMEOUT, ConfigDocIpStatusHandlerDefault},
    {NU_IP_STATUS_ERROR, ConfigDocIpStatusHandlerDefault},
    {NU_IP_STATUS_UNKNOWN, ConfigDocIpStatusHandlerDefault}
};

#elif defined DEFAULT_IP_STATUS_HANDLER_LIST

static SVM_IP_STATUS_HANDLER_LIST ipstatus_handler[] = {
    {NU_IP_EV_IPADDR_OK, IpStatusHandlerNewIPAddress},
    {NU_IP_EV_CARRIER_DETECTED, IpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS, IpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUIRED, IpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_RENEWED, IpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_IP, IpStatusHandlerNewIPAddress},
    {NU_IP_EV_CARRIER_LOST, IpStatusHandlerCarrierLost},
    {NU_IP_EV_IPADDR_ACQ_TIMEOUT, IpStatusHandlerDefault},
    {NU_IP_STATUS_ERROR, IpStatusHandlerDefault},
    {NU_IP_STATUS_UNKNOWN, IpStatusHandlerDefault}
};

#elif defined IP_CMDC_SI_CLIENT
DELIVERY_DESC cmdc_data_delivery = {.tag = 0};

static SVM_IP_STATUS_HANDLER_LIST cmdc_data_ip_status_handler[] = {
    {NU_IP_EV_IPADDR_OK, CMDCIpStatusHandlerSameIPAddress},
    {NU_IP_EV_CARRIER_DETECTED, CMDCIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS, CMDCIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUIRED, CMDCIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_RENEWED, CMDCIpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_IP, CMDCIpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, CMDCIpStatusHandlerNewIPAddress},
    {NU_IP_EV_CARRIER_LOST, CMDCIpStatusHandlerCarrierLost},
    {NU_IP_EV_IPADDR_ACQ_TIMEOUT, CMDCIpStatusHandlerDefault},
    {NU_IP_STATUS_ERROR, CMDCIpStatusHandlerDefault},
    {NU_IP_STATUS_UNKNOWN, CMDCIpStatusHandlerDefault}
};

static SVM_IP_STATUS_HANDLER_LIST cmdc_multicast_data_ip_status_handler[] = {
    {NU_IP_EV_IPADDR_OK, CMDCMulticastIpStatusHandlerSameIPAddress},
    {NU_IP_EV_CARRIER_DETECTED, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUIRED, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_RENEWED, CMDCMulticastIpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_IP, CMDCMulticastIpStatusHandlerNewIPAddress},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, CMDCMulticastIpStatusHandlerNewIPAddress},
    {NU_IP_EV_CARRIER_LOST, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_EV_IPADDR_ACQ_TIMEOUT, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_STATUS_ERROR, CMDCMulticastIpStatusHandlerDefault},
    {NU_IP_STATUS_UNKNOWN, CMDCMulticastIpStatusHandlerDefault}
};

/*1468360*/
static SVM_IP_STATUS_HANDLER_LIST cmdc_memory_frontend_status_handler[] = {
    {NU_IP_EV_IPADDR_OK, CMDCMemoryFENewIPAddress},
    {NU_IP_EV_CARRIER_DETECTED, CMDCMemoryFEHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS, CMDCMemoryFEHandlerDefault},
    {NU_IP_EV_IPADDR_ACQUIRED, CMDCMemoryFEHandlerDefault},
    {NU_IP_EV_IPADDR_RENEWED, CMDCMemoryFENewIPAddress},
    {NU_IP_EV_IPADDR_NEW_IP, CMDCMemoryFENewIPAddress},
    {NU_IP_EV_CARRIER_LOST, CMDCMemoryFECarrierLost},
    {NU_IP_EV_IPADDR_ACQ_TIMEOUT, CMDCMemoryFEHandlerDefault},
    {NU_IP_STATUS_ERROR, CMDCMemoryFEHandlerDefault},
    {NU_IP_STATUS_UNKNOWN, CMDCMemoryFEHandlerDefault}
};

STATUS SVMSetManualTuneDescriptor(DELIVERY_DESC* manual_tune_descriptor);

STATUS SVMGetManualTuneDescriptor(DELIVERY_DESC *manual_tune_descriptor);


#endif

/******************************************************************************
 *
 *  Function Name : ActionSVMIpStatusNotification
 *  Description   : This function is the handler for  the event SVM_EV_IPSTATUS_NOTIFICATION.
                    This function would call the handler corresponding to the IP status.
 *
 *  Input Params  : payload : contains the payload SVM_PL_IPSTATUS_NOTIFICATION
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ActionSVMIpStatusNotification(void *payload)
{
    DELIVERY_DESC delivery_desc;
    SVM_PL_IPSTATUS_NOTIFICATION *svm_pl_ipstatus_notif = (SVM_PL_IPSTATUS_NOTIFICATION*)payload;
    NU_IP_STATUS ip_status = (NU_IP_STATUS)svm_pl_ipstatus_notif->ip_status;
    SVM_IP_STATUS_HANDLER_LIST *svm_ipstatus_handler_list;
    STATUS status = NOT_OK;
    UBYTE iterator;
    UBYTE sizeof_handler_list;

    /* TO DO- check the behavior signal strength screen */
    SvmGetManualTuneDeliveryDesc(&delivery_desc);

    if(delivery_desc.tag == IP_DELIVERY_TAG)
    {
        svm_ipstatus_handler_list = GetSvmIpStatusHandler(&sizeof_handler_list, delivery_desc.network.ip.stream_type);

        if((svm_ipstatus_handler_list!= NULL) && (sizeof_handler_list > 0))
        {
            if(VALID_IP_STATUS(ip_status))
            {
                for(iterator = 0; iterator < sizeof_handler_list; iterator++)
                {
                    if(ip_status == svm_ipstatus_handler_list[iterator].ip_status)
                    {
                        if(NULL != svm_ipstatus_handler_list[iterator].svm_ip_status_handler)
                        {
                            svm_ipstatus_handler_list[iterator].svm_ip_status_handler(payload);

                            break;
                        }
                        else
                        {
                            SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSVMIpSatatusNotification",
                                                "Could not find a handler for this event\n"));

                        }
                    }
                }
            }
        }
        else
        {
            SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSVMIpSatatusNotification",
                                "Failed to get the handler list for the stream type = %d \n",delivery_desc.network.ip.stream_type));
        }
    }
    else
    {
        SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSVMIpSatatusNotification",
                            "This is not IP Delivery Tag\n"));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : GetSvmIpStatusHandler
 *  Description   : Gives the svm ipstatus handler list based on the stream type
 *
 *  Input Params  : stream_type - stream for which ip status needs to be serviced
 *  Output Params : sizeof_handler_list - Num of handlers inside the handler list
 *  Changes       :
 *  Returns       : Pointer to array of handlers
 *
 ******************************************************************************/
static SVM_IP_STATUS_HANDLER_LIST* GetSvmIpStatusHandler(UBYTE *sizeof_handler_list, UBYTE stream_type)
{
    SVM_IP_STATUS_HANDLER_LIST *svm_ipstatus_handler_list = (SVM_IP_STATUS_HANDLER_LIST*)NULL;

/*
    Right now this gives only handler for OIG based handlers
    todo :- Need to add the handlers as and when required
*/
    if(sizeof_handler_list == NULL)
    {
        SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ActionSVMIpSatatusNotification",
                            "sizeof_handler_list is NULL!!!\n"));
    }
    else
    {
        switch(stream_type)
        {
            case IP_STREAM_TYPE_INVALID:/*lint fall through intentional*/
            case IP_STREAM_TYPE_AV:
            case IP_STREAM_TYPE_CA_DATA:
            case IP_STREAM_TYPE_OCT_DATA:
            case IP_STREAM_TYPE_ECM:
            case IP_STREAM_TYPE_ALL:
            default:
            break;
            case IP_STREAM_TYPE_OIG_DATA:
            {
#ifdef ENABLE_CONFIG_DOC_SUPPORT
                svm_ipstatus_handler_list = configdoc_ipstatus_handler;

                *sizeof_handler_list = sizeof(configdoc_ipstatus_handler)/sizeof(SVM_IP_STATUS_HANDLER_LIST);
#endif /*ENABLE_CONFIG_DOC_SUPPORT*/
            }
            break;
            case IP_STREAM_TYPE_SI_DATA:
            {
#ifdef DEFAULT_IP_STATUS_HANDLER_LIST
                svm_ipstatus_handler_list = ipstatus_handler;

                *sizeof_handler_list = sizeof(ipstatus_handler)/sizeof(SVM_IP_STATUS_HANDLER_LIST);
#elif defined(IP_CMDC_SI_CLIENT) && defined (IPSERVICE_ON_MEMORY_FRONTEND)
               svm_ipstatus_handler_list = cmdc_memory_frontend_status_handler;

               *sizeof_handler_list = sizeof(cmdc_memory_frontend_status_handler)/sizeof(SVM_IP_STATUS_HANDLER_LIST);
#elif defined IP_CMDC_SI_CLIENT
                svm_ipstatus_handler_list = cmdc_multicast_data_ip_status_handler;

               *sizeof_handler_list = sizeof(cmdc_multicast_data_ip_status_handler)/sizeof(SVM_IP_STATUS_HANDLER_LIST);
#endif  /* DEFAULT_IP_STATUS_HANDLER_LIST */
            }
            break;

            case IP_STREAM_TYPE_CMDC_DATA:
            {
#ifdef IP_CMDC_SI_CLIENT
                svm_ipstatus_handler_list = cmdc_data_ip_status_handler;

                *sizeof_handler_list = sizeof(cmdc_data_ip_status_handler)/sizeof(SVM_IP_STATUS_HANDLER_LIST);
#endif /* IP_CMDC_SI_CLIENT */
            }
            break;
        }
    }
    return svm_ipstatus_handler_list;
}

/******************************************************************************
 *
 *  Function Name : SvmIpStatusHandlerRegisterDhcpNotification
 *  Description   : Registers with netutils for ip status notifications
 *
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : None
 *  Returns       : Pointer to array of handlers
 *
 ******************************************************************************/
STATUS SvmIpStatusHandlerRegisterDhcpNotification(void)
{
    STATUS status = NOT_OK;

#ifdef IP_STACK_USED
    static ULONG cb_handle = 0;

    if(0 != cb_handle)
    {
        status = NUUnregisterIPStatusNotification(cb_handle);
        cb_handle = 0;
    }

    status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, SvmIpStatusHandlerNotifyCB, &cb_handle);

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    status |= NUSetPreferenceForIPStatusNotification(cb_handle);  /*Receive callback only for Eth notifications in IPMC if co-existence enabled. See NotifyStatusCbImpl() */
#endif    

#endif

    return status;
}

/******************************************************************************
 *
 *  Function Name : SvmIpStatusHandlerNotifyCB
 *  Description   : This function is registered as ip status notifier. This asks
 *                  Service monitor to process the notification
 *
 *  Input Params  : interface_type - Type of interface
 *                  ip_status - ip status to be handled
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SvmIpStatusHandlerNotifyCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status)
{

    SVM_PL_IPSTATUS_NOTIFICATION svm_pl_ipstatus_notification;
    STATUS status = OK;
    OS_STATUS post_status;

    svm_pl_ipstatus_notification.ip_status = (ULONG)ip_status;
    svm_pl_ipstatus_notification.interface_type = (ULONG)interface_type;

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SvmIpStatusHandlerNotifyCB",
                        "interface_type = %d, new_status = %d\n",interface_type,
                                ip_status));

    post_status = OSQEasyPost(&svm_pl_ipstatus_notification,
                              sizeof(svm_pl_ipstatus_notification),
                              SVM_EV_QUEUE,
                              OSGetTaskID(),
                              SVM_TASK,
                              SVM_EV_IPSTATUS_NOTIFICATION);
    if(post_status != OK)
    {
        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : SvmIpStatusUpdateHandler
 *  Description   : This function updates an existing ip status handler to the given
 *                  new handler so that next time when the event occurs the new handler is
 *                  executed
 *
 *  Input Params  : ip_status_handler : new handler
                  : ip_status         : status corresponding to new handler
 *                : stream_type       : For which handler needs to be updated
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
 #if defined (ENABLE_CONFIG_DOC_SUPPORT) || defined (IP_CMDC_SI_CLIENT)
static STATUS SvmIpStatusUpdateHandler(SVM_IP_STATUS_HANDLER ip_status_handler, NU_IP_STATUS ip_status,
                            UBYTE stream_type)
{
    STATUS return_status = NOT_OK;
    UBYTE iterator = 0;
    UBYTE sizeof_handler_list = 0;
    SVM_IP_STATUS_HANDLER_LIST *svm_ipstatus_handler_list = NULL;


    if(VALID_IP_STATUS(ip_status))
    {
        if(NULL != ip_status_handler)
        {
            svm_ipstatus_handler_list = GetSvmIpStatusHandler(&sizeof_handler_list, stream_type);
            if((svm_ipstatus_handler_list != NULL) && (sizeof_handler_list > 0))
            {
                for(iterator = 0; iterator < sizeof_handler_list; iterator++)
                {
                    if(ip_status == svm_ipstatus_handler_list[iterator].ip_status)
                    {
                        svm_ipstatus_handler_list[iterator].svm_ip_status_handler = ip_status_handler;

                        return_status = OK;
                    }
                }
            }
            if(return_status != OK)
            {
                SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SvmIpStatusUpdateHandler",
                        "Unable to fidn the handler to update \n"));

            }
        }
        else
        {
            SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SvmIpStatusUpdateHandler",
                    "Bad input param, ip_status_handler is NULL!!!\n"));

            return_status = NOT_OK;
        }
    }
    else
    {
            SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SvmIpStatusUpdateHandler",
                    "Invalid IP STATUS!!!\n"));
    }

    return return_status;
}
#endif

/******************************************************************************
 *
 *  Function Name : SvmIpStatusHandlerGetIPStatus
 *  Description   : gets the current ip status from netutils. This is a
 *                  blocking call and needs to have a mechanism to have get the
 *                  interface status syncronously.
 *
 *  Parameters    : NONE
 *  Changes       : changed name from svmgetethernetstatus to GetIPStatus
 *  Returns       : current ip/ethernet status
 *
 ******************************************************************************/
STATUS SvmIpStatusHandlerGetIPStatus(void)
{
    STATUS status = NOT_OK;
#ifdef IP_STACK_USED
    ULONG cb_handle;
#endif
    UBYTE os_err;

    svm_ip_status = IP_CARRIER_NOT_PRESENT;

#ifdef IP_STACK_USED
    status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, SvmIpStatusHandlerIpStatusCB, &cb_handle);
#endif

    if(status == OK)
    {
        /*
            FIX Me :- This might create an problem if apimanualtune is called before
                      apiofsconfigreturnpath, or atleast before calling openethernet
            Drawback:- This might result in a deadlock situation if this is called by
                       application context(as it is done now) before calling
                       apiofsconfigreturnpath()/APIDHCPControlEnable()
            Workaround/ TODO :- We need to have a sync api/function to get ip status
        */
        OSSemPend(svm_ip_status_sem, 0, &os_err);
        /*
            This feature is valid scenario only if we have ip stack used.
            In boxes which doesnt use ip stack doesnt need to do this
        */
#ifdef IP_STACK_USED
        NUUnregisterIPStatusNotification(cb_handle);
#endif
        status = svm_ip_status;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : SVMIpIfStatusCB
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS SvmIpStatusHandlerIpStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_if_status)
{

    svm_ip_status = OK;

    if((interface_type == NU_IF_TYPE_ETHERNET_0) && ((ip_if_status == NU_IP_EV_CARRIER_LOST) ||
                                                     (NU_IP_STATUS_ERROR == ip_if_status)))
    {
        svm_ip_status = IP_CARRIER_NOT_PRESENT;
    }
    OSSemPost(svm_ip_status_sem);

    return OK;
}

#ifdef IP_CMDC_SI_CLIENT
/******************************************************************************
 *
 *  Function Name : CMDCMemoryFENewIPAddress
 *  Description   : This function is called only once to bootup to create to check creation of null
 *                       consumer and request service list
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS  CMDCMemoryFENewIPAddress (void *data)
{
    STATUS status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    status = CheckIPMulticastNULLConsumerCreation();

    if (OK == status)
    {
        ProcessNewIPAddress();
    }

    UpdateIpHandler();

    return status;
}

/******************************************************************************
 *
 *  Function Name : CMDCMemoryFEHandlerDefault
 *  Description   : This is the default function called
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMemoryFEHandlerDefault(void *data)
{
    data = data; /*Just to keep the compiler shut*/

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCMemoryFEHandlerDefault",
                                                    "CMDCMemoryFEHandlerDefault called"));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : CMDCMemoryFECarrierLost
 *  Description   : This function is called when we get the notification of carrier lost
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMemoryFECarrierLost(void *data)
{

    data = data; /*Just to keep the compiler shut*/

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCMemoryFECarrierLost",
                                                "CMDCMemoryFECarrierLost calling"));

    /* CR 1273069 - IP PVR - Demux Sharing support */
    SignalLossNwfPlayback();

    return (OK);
}

/******************************************************************************
 *
 *  Function Name : CMDCMemoryFEHandlerIPAddressChanged
 *  Description   : This function is called when ipaddress is acquired from 2nd time onwards
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMemoryFEHandlerIPAddressChanged(void *data)
{
    STATUS status = NOT_OK;

    /* CR 1273069 - IP PVR - Demux Sharing support */
    /* Stop the Playback */
    StopNwfPlayback();

    /* CQ780198: Whenever there is a change in IP Address, we need to */
    /* remove the older multicast and re-join (setsockopt needs to be called again) */
    status = IPFrontendRenewMulticastGroup();

    /* Start the Playback */
    StartNwfPlayback();

    status = CheckIPMulticastNULLConsumerCreation();
    if (OK ==  status)
    {
        ProcessNewIPAddress();
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : UpdateIpHandler
 *  Description   : Updates the Handler once we get the IP address the first time
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static void UpdateIpHandler(void)
{
    SvmIpStatusUpdateHandler(CMDCMemoryFEHandlerIPAddressChanged,
                            NU_IP_EV_IPADDR_NEW_IP,
                            IP_STREAM_TYPE_SI_DATA);
    SvmIpStatusUpdateHandler(CMDCMemoryFEHandlerIPAddressChanged,
                            NU_IP_EV_IPADDR_RENEWED,
                            IP_STREAM_TYPE_SI_DATA);
}

/******************************************************************************
 *
 *  Function Name : CMDCIpStatusHandlerSameIPAddress
 *  Description   :  This function is the handler for the event
 *                   SVM_EV_IPSTATUS_NOTIFICATION
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes to be done : This needs to be done only once. Some mechanism to
 *                     stop this once.
                      2) Call the CMDC init etc.
 *  Returns       : OK - If there is a Delivery descriptor corresponding to
 *                  CMDC Data and we are able to create NULL consumer using
 *                  the same
 *                  NOT_OK - If we are not able to do so.
 *
 *
 ******************************************************************************/
static STATUS CMDCIpStatusHandlerSameIPAddress(void *data)
{
    STATUS return_status = NOT_OK;

    data = data;

    return_status = CheckIPNULLConsumerCreation();

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "CMDCIpStatusHandlerSameIPAddress",
                               "Returning status = %d\n",
                               return_status));
    return return_status;
}


/******************************************************************************
 *
 *  Function Name : CMDCIpStatusHandlerNewIPAddress
 *  Description   : This function calls the helper method to acquire config
 *                  document, is executed only on bootup. Once config document
 *                  is acquired it registers for a different handler. We also
 *                  store the config document acquisition parameter in this
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCIpStatusHandlerNewIPAddress(void *data)
{
    STATUS return_status = OK;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif

    data = data; /* To keep the compiler shut for warnings */

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    return_status = APIGetInstallationMode(&installation_mode);

    if ( OK == return_status)
    {
        if ( IPMC_OTT_MODE != installation_mode )
        {
            return_status = CheckIPNULLConsumerCreation();
        }
    }
#elif !defined (CAL_CONFIG_DOC_SUPPORT)
      return_status = CheckIPNULLConsumerCreation();
#endif

    if(OK == return_status)
    {
        Cal_HandleNewIpAddress();
    }

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "CMDCIpStatusHandlerNewIPAddress",
                         "Returning status = %d\n",
                         return_status));

    return (return_status);
}

/******************************************************************************
 *
 *  Function Name : CMDCIpStatusHandlerCarrierLost
 *  Description   : This function calls the helper method to disjoin all the ip
 *                  front end group joined if CAL_CONFIG_DOC_SUPPORT is enabled.
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS CMDCIpStatusHandlerCarrierLost(void *data)
{
    STATUS return_status = OK;

    data = data; /* To keep the compiler shut for warnings */

#ifdef CAL_CONFIG_DOC_SUPPORT
    /* GET - IP  CQ1134276 */
    SignalLossNwfPlayback();
#else
    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCIpStatusHandlerCarrierLost",
                        "CMDCIpStatusHandlerCarrierLost called: No action\n"));

#endif

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCIpStatusHandlerCarrierLost",
                        "Returning status = %d\n",return_status));


    return return_status;
}

#ifdef CAL_CONFIG_DOC_SUPPORT
/******************************************************************************
 *
 *  Function Name : CMDCIpStatusHandlerIPAddressChanged
 *  Description   : This function calls the helper method to join all the ip
 *                  front end group joined earlier and schedules for config
 *                  document as well. This is not registered to handle the event
 *                  at bootup. Once config document is recieved successfully this
 *                  is registered
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS CMDCIpStatusHandlerIPAddressChanged(void *data)
{
    STATUS return_status = OK;

    data = data; /* To keep the compiler shut for warnings */

    /* GET - IP  CQ1134276 */
    /* Stop the Playback */
    StopNwfPlayback();

    /* CQ780198: Whenever there is a change in IP Address, we need to */
    /* remove the older multicast and re-join (setsockopt needs to be called again) */
    /* GET - IP CQ1134276: Remove and Add multicast IP addresses */
    return_status = AddRemoveMulticastEntries();

    /* GET - IP  CQ1134276 */
    /* Start the Playback */
    StartNwfPlayback();


    Cal_HandleNewIpAddress();

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCIpStatusHandlerIPAddressChanged",
                        "Returning status = %d\n",return_status));

    return return_status;
}
#endif

/******************************************************************************
 *
 *  Function Name : CMDCIpStatusHandlerDefault
 *  Description   : Handles all the unwanted events from ipStatus
 *                  callback.
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCIpStatusHandlerDefault(void *data)
{
    data = data; /*Just to keep the compiler shut*/

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCIpStatusHandlerDefault",
                        "CMDCIpStatusHandlerDefault called\n"));

    return OK;
    }


/******************************************************************************
 *
 *  Function Name : CheckIPNULLConsumerCreation
 *  Description   : Updates the descriptor tag and invokes the function which checks
 *                       for NULL consumer creation
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CheckIPNULLConsumerCreation(void)
{
    STATUS return_status = NOT_OK;
    DELIVERY_DESC new_descriptor = {0};

    return_status = SvmGetManualTuneDeliveryDesc(&new_descriptor);

    if ((OK == return_status) && (IP_DELIVERY_TAG == new_descriptor.tag))
    {
        new_descriptor.tag = MapAPIToDVBDescriptorTag(new_descriptor.tag);
        return_status = XCCheckFrontEndAndCreateNullConsumer(&new_descriptor);
    }

    return  return_status;
}


/******************************************************************************
 *
 *  Function Name : CMDCMulticastIpStatusHandlerSameIPAddress
 *  Description   : Called on event NU_IP_EV_IPADDR_OK
 *                        When ethernet cable is plugged out and plugged in we need to remove and
 *                        rejoin multicast address
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMulticastIpStatusHandlerSameIPAddress(void *data)
{
      data = data; /* To keep the compiler shut for warnings */

    /*When ethernet cable is plugged out and plugged in and if we get the same IP address
      * We need to remove and join the multicast address */
    (void)AddRemoveMulticastEntries();

    return OK;
}

/******************************************************************************
 *
 *  Function Name : CMDCMulticastIpStatusHandlerNewIPAddress
 *  Description   :  Called on getting Ip address for the first time
 *                        Checks for NULL consumer xconn creation and triggers the request
 *                        for service list
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMulticastIpStatusHandlerNewIPAddress(void *data)
{
    STATUS status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    status = CheckIPMulticastNULLConsumerCreation();

    if (OK == status)
    {
        ProcessNewIPAddress();
    }

    UpdateIpStatusHandler();

    return status;
}

/******************************************************************************
 *
 *  Function Name : CMDCMulticastIpStatusHandlerDefault
 *  Description   :  Handles all unwanted events from Netutils
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMulticastIpStatusHandlerDefault(void *data)
{
    data = data; /*Just to keep the compiler shut*/

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCMulticastIpStatusHandlerDefault",
                        "CMDCMulticastIpStatusHandlerDefault called\n"));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : CMDCMulticastIpStatusHandlerIPAddressChanged
 *  Description   :   Called on plug out and plug in of ethernet cable
 *                  Need to remove and add the multicast address
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CMDCMulticastIpStatusHandlerIPAddressChanged(void *data)
{
    STATUS return_status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    /* CQ780198: Whenever there is a change in IP Address, we need to */
    /* remove the older multicast and re-join (setsockopt needs to be called again) */
    return_status = AddRemoveMulticastEntries();

    /*  creating Null Consumer, since it is destroyed during API Manual Tune call */ 
    return_status = CheckIPMulticastNULLConsumerCreation();
    if (OK == return_status)
    {
        ProcessNewIPAddress();
    }

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CMDCMulticastIpStatusHandlerIPAddressChanged",
                        "Returning status = %d\n",return_status));
    return return_status;
}

/******************************************************************************
 *
 *  Function Name : CheckIPMulticastNULLConsumerCreation
 *  Description   :    Updates the descriptor tag and checks the NULL consumer xconn creation
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CheckIPMulticastNULLConsumerCreation(void)
{
    STATUS status = NOT_OK;
    DELIVERY_DESC new_descriptor;

    status = SvmGetManualTuneDeliveryDesc(&new_descriptor);

    if ((OK == status) && (IP_DELIVERY_TAG == new_descriptor.tag))
    {
        new_descriptor.tag = MapAPIToDVBDescriptorTag(new_descriptor.tag);
        status = XCCheckFrontEndAndCreateNullConsumerIPProd(&new_descriptor);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : ProcessNewIPAddress
 *  Description   :    Triggers the service list acquisition
 *
 *  Input Params  : void
 *  Output Params :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ProcessNewIPAddress(void)
{
        Cal_HandleNewIpAddress();
}

/******************************************************************************
 *
 *  Function Name : UpdateIpStatusHandler
 *  Description   :    Updates the handlers when the ip address is acquired for the first time
 *
 *  Input Params  : void
 *  Output Params :
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void UpdateIpStatusHandler(void)
{
    SvmIpStatusUpdateHandler(CMDCMulticastIpStatusHandlerIPAddressChanged,
                            NU_IP_EV_IPADDR_NEW_IP,
                            IP_STREAM_TYPE_SI_DATA);
    SvmIpStatusUpdateHandler(CMDCMulticastIpStatusHandlerIPAddressChanged,
                            NU_IP_EV_IPADDR_RENEWED,
                            IP_STREAM_TYPE_SI_DATA);
}

#ifdef CAL_CONFIG_DOC_SUPPORT
/*Config Doc implementation not required as of now*/
STATUS ActionSvmCMDCConfigDocAcquired(void *payload)
{
    STATUS  status = OK;

    payload = payload;   /*To remove lint warning 715*/

    SvmIpStatusUpdateHandler(CMDCIpStatusHandlerIPAddressChanged, NU_IP_EV_IPADDR_NEW_IP, IP_STREAM_TYPE_CMDC_DATA);
    SvmIpStatusUpdateHandler(CMDCIpStatusHandlerIPAddressChanged, NU_IP_EV_IPADDR_RENEWED, IP_STREAM_TYPE_CMDC_DATA);

    status = ActionNewCMDCConfigDocAcq();

    return status;
}
#endif

#endif /* IP_CMDC_SI_CLIENT */


#ifdef ENABLE_CONFIG_DOC_SUPPORT
/******************************************************************************
 *
 *  Function Name : ConfigDocIpStatusHandlerSameIPAddress
 *  Description   :  This function is the handler for the event SVM_EV_NEW_CONFIG_DOC_ACQ.
 *                   Sends event to service monitor to rejoin the multicast groups.
 *                   Executed when we plugout and pluggin the ethernet cable of box
 *                   and there is no change in ip address
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConfigDocIpStatusHandlerSameIPAddress(void *data)
{
    STATUS return_status = NOT_OK;

    /* CQ780198: Whenever there is a change in IP Address, we need to */
    /* remove the older multicast and re-join (setsockopt needs to be called again) */
    return_status = AddRemoveMulticastEntries();

    data = data;

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigDocIpStatusHandlerSameIPAddress",
                        "Returning status = %d\n",return_status));


    return return_status;
}

/******************************************************************************
 *
 *  Function Name : ConfigDocIpStatusHandlerNewIPAddress
 *  Description   : This function calls the helper method to acquire config
 *                  document, is executed only on bootup. Once config document
 *                  is acquired it registers for a different handler. We also
 *                  store the config document acquisition parameter in this
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConfigDocIpStatusHandlerNewIPAddress(void *data)
{
    STATUS return_status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    return_status = DBMANAcquireConfigDoc();

    return (return_status);
}

/******************************************************************************
 *
 *  Function Name : ConfigDocIpStatusHandlerCarrierLost
 *  Description   : This function calls the helper method to disjoin all the ip
 *                  front end group joined
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConfigDocIpStatusHandlerCarrierLost(void *data)
{
    STATUS return_status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    /* GET - IP  CQ1134276 */
    SignalLossNwfPlayback();

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigDocIpStatusHandlerCarrierLost",
                        "Returning status = %d\n",return_status));


    return return_status;
}

/******************************************************************************
 *
 *  Function Name : ConfigDocIpStatusHandlerIPAddressChanged
 *  Description   : This function calls the helper method to join all the ip
 *                  front end group joined earlier and schedules for config
 *                  document as well. This is not registered to handle the event
 *                  at bootup. Once config document is recieved successfully this
 *                  is registered
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConfigDocIpStatusHandlerIPAddressChanged(void *data)
{
    STATUS return_status = NOT_OK;

    data = data; /* To keep the compiler shut for warnings */

    /* GET - IP  CQ1134276 */
    /* Stop the Playback */
    StopNwfPlayback();

    /* CQ780198: Whenever there is a change in IP Address, we need to */
    /* remove the older multicast and re-join (setsockopt needs to be called again) */
    /* GET - IP CQ1134276: Remove and Add multicast IP addresses */
    return_status = AddRemoveMulticastEntries();

    /* GET - IP  CQ1134276 */
    /* Start the Playback */
    StartNwfPlayback();


    return_status = DBMANAcquireConfigDoc();

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigDocIpStatusHandlerIPAddressChanged",
                        "Returning status = %d\n",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : ConfigDocIpStatusHandlerDefault
 *  Description   : This function handles all the unwanted events from ipStatus
 *                  callback.
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ConfigDocIpStatusHandlerDefault(void *data)
{
    data = data; /*Just to keep the compiler shut*/

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigDocIpStatusHandlerDefault",
                        "ConfigDocIpStatusHandlerDefault called\n"));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : ActionSvmConfigDocAcquired
 *  Description   : This function is called by servicectrl.c upon receving config
 *                  receving config document acquired event. This would update
 *                  the internal handlers for performing a new set of action upon
 *                  ethenet plug, unplug notification
 *
 *  Input Params  : void * payload
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ActionSvmConfigDocAcquired(void *payload)
{
    STATUS return_status = NOT_OK;

    SvmIpStatusUpdateHandler(ConfigDocIpStatusHandlerIPAddressChanged, NU_IP_EV_IPADDR_NEW_IP, IP_STREAM_TYPE_OIG_DATA);
    SvmIpStatusUpdateHandler(ConfigDocIpStatusHandlerIPAddressChanged, NU_IP_EV_IPADDR_RENEWED, IP_STREAM_TYPE_OIG_DATA);

    ActionNewConfigDocAcq(payload);

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSvmConfigDocAcquired",
                                                    "Returning status = %d\n",return_status));

    return return_status;
}
#endif /*CONFIG_DOC_USED*/

#ifdef DEFAULT_IP_STATUS_HANDLER_LIST

/******************************************************************************
 *
 *  Function Name : IpStatusHandlerNewIPAddress
 *  Description   : This handler on acquisition of new IP address calls IP Manual
 *                  Tune directly for IP boxes where configuration document
 *                  support is not there
 *
 *  Input Params  : void * data
 *  Output Params : None
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS IpStatusHandlerNewIPAddress(void *data)
{
     data = data; /*Just to keep the compiler shut*/

#ifdef CDI
    /* IPDTH-18296 Fix: Should not reset global variable g_ip_null_xconnection_created
     * by calling ResetIpNullXconnCreateFlag(), because xconnection for NULL Consumer
     * is already in set and in IPMAnualTune(), need to initiate IPFrontEndLock for all
     * xconnections including already failed xconnection after reconnecting ethernet
     * for the below scenario:
     * Tune to Live -> Switch to VOD -> disconnect ethernet -> On disconnect popup
     * select "Watch Live" -> NCNA Popup -> reconnect ethernet. Also will not affect bootup
     * case becuase g_ip_null_xconnection_created is initialized as FALSE by default. */
    IPManualTune();
#endif
    return (OK);
}

/******************************************************************************
 *
 *  Function Name : IpStatusHandlerCarrierLost
 *  Description   : This function calls the helper method to disjoin all the ip
 *                  front end group joined
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS IpStatusHandlerCarrierLost(void *data)
{
    SVM_PL_IPSTATUS_NOTIFICATION *svm_pl_ipstatus_notification = (SVM_PL_IPSTATUS_NOTIFICATION *)data;

    data = data; /*Just to keep the compiler shut*/

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    XCCheckCommonXconnOnIpStatus(svm_pl_ipstatus_notification->ip_status);
#endif

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IpStatusHandlerCarrierLost",
                                                "SignalLossNwfPlayback calling"));

    ResetIpNullXconnCreateFlag();
    IPManualTune();



    return (OK);
}

/******************************************************************************
 *
 *  Function Name : IpStatusHandlerDefault
 *  Description   : This function handles all the unwanted events from ipStatus
 *                  callback.
 *
 *  Input Params  : void * data
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS IpStatusHandlerDefault(void *data)
{
    SVM_PL_IPSTATUS_NOTIFICATION *svm_pl_ipstatus_notification = (SVM_PL_IPSTATUS_NOTIFICATION *)data;

    data = data; /*Just to keep the compiler shut*/

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    XCCheckCommonXconnOnIpStatus(svm_pl_ipstatus_notification->ip_status);
#endif
    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IpStatusHandlerDefault",
                                                    "IpStatusHandlerDefault called\n"));

    return OK;
}

#endif /* DEFAULT_IP_STATUS_HANDLER_LIST */

/******************************************************************************
 *
 *  Function Name : AddRemoveMulticastEntries
 *  Description   : Function used to renew the multicast membership request.
 *
 *  Input Params  : void
 *  Output Params :
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
#if defined (ENABLE_CONFIG_DOC_SUPPORT) || defined (IP_CMDC_SI_CLIENT)
static STATUS AddRemoveMulticastEntries(void)
{
   STATUS return_status = NOT_OK;

    return_status = IPFrontendRenewMulticastGroup();

    SVM_IPSTATUS_HDLR_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddRemoveMulticastEntries",
                                                    "Returning status = %d\n",return_status));

   return return_status;
}
#endif

/****************************************************************************
 *
 *  Function Name : DHCPErrorCodeCB
 *  Description   : This is a callback registered with the netutils module to
 *                  keep track of the errors related to the network interface
 *
 *  Arguments In  : delivery descriptor - DELIVERY_DESC
 *
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : hdi status
 *
 ******************************************************************************/
STATUS DHCPErrorCodeCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    DIAG_ERROR_INFO error_info = {0};

    switch(new_status)
    {
        case NU_IP_EV_CARRIER_LOST:
            error_info.error_code = NETWORK_COMM_NETWORK_LINK_DOWN;
            break;
        case NU_IP_EV_IPADDR_OK : /*lint fall through intentional*/
        case NU_IP_EV_IPADDR_NEW_IP:
            error_info.error_code = DIAG_NO_ERROR;
            break;
        case NU_IP_EV_IPADDR_ACQ_TIMEOUT:
            error_info.error_code = NETWORK_COMM_DHCP_NO_RESPONSE;
            break;
        case NU_IP_EV_IPADDR_NO_DNS:
            error_info.error_code = NETWORK_COMM_DNS_ERROR;
            break;
        case NU_IP_EV_IPADDR_NO_GATEWAY:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
        case NU_IP_EV_NO_LOCAL_ID:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
        case NU_IP_EV_NO_OIG:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
        case NU_IP_STATUS_ERROR:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
        case NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
        default:
            error_info.error_code = NETWORK_COMM_UNSPECIFIED;
            break;
    }
    StoreDiagErrorInfo(NETWORK_COMM,&error_info,1);

    return(OK);
}




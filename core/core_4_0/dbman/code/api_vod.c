/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Dbman
*  File Name           : api_vod.c
*  Author              : Dominic Holden
*  Creation Date       : Aug 25 2004
*
*  Description         : This is to facilitate the SERVICE_GROUP_ID discovery.
*                        As of now, this is used for the GET VOD project.
*
*                        An asynchronous call from the application.
*                        The acquisition itself can happen in two different ways.
*                        a. Forced Acquire = TRUE (need to tune to Vod Barker Ts)
*                        b. Forced Acquire = FALSE(supply the previously cached Group Id)
*
* {Important NOTE}     : For Service group Discovery, the tuning parameters are determined/given
*                        by the private_cable_delivery_system_descriptor in the
*                        Vod Barker Ts loop based on the "Region Id". This "Region Id", if not
*                        avaialble in the NVRAM, has to be set by the user throgh EPG. If set to
*                        an invalid value, we may not be able to get the appropriate
*                        private_cable_delivery_system_descriptor and the whole of the
*                        Service Group Discovery will fail. Different regions have different
*                        tuning parameters for the Vod Barker Ts, distinguishable based on this
*                        "Region Id". The Ts Id of the Vod Barker Ts itself is got form the
*                        Linkage descriptor. The tag used to identify this is
*                        (LT_VOD_BARKER = 0xA2).
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   holdend  $$Date:   Aug 25 2004 16:58:44  $
*
******************************************************************************/
/* Service Group Discovery */

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apierror.h"

/* Intermodule includes */
#include "tv_core.h"
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
#include "coredbg.h"
#include "svmevent.h"
#include "diagerror.h"
#include "apividod.h"
#ifdef SERVICE_GRP_DISCOVERY
#include "servgrp.h"
#endif /* SERVICE_GRP_DISCOVERY */

/* This is defined for third argument of StoreDiagErrorInfo()
   which is not used in that function */
#define ONE_BYTE_ERROR_CODE_SIZE        (0x01)

#define INVALID_SERVICE_GROUP_ID        (0xFFFF)


/* Data structure for Service Group Discovery */
typedef struct srv_grp_discovery_data_structure
{
    ULONG grp_id;
    STATUS status;
    BOOLEAN acq_in_progress;
    XCONNECTION xconnection;
    SERVICE_REF grp_id_serv_ref;
}SRV_GRP_DISCOVERY_DATA_STRUCTURE;

static SRV_GRP_DISCOVERY_DATA_STRUCTURE srv_grp_dscvry =
{
    INVALID_SERVICE_GROUP_ID,       /* Group Id is initially set to INVALID_SERVICE_GROUP_ID*/
    NOT_OK,                         /* state, initially set to NOT_OK */
    FALSE,                          /* Initially no acquisition is in progress */
    0,                               /* xconnection is set to 0 */
    { 0 }                            /* grp_id_serv_ref is set to 0 */
};

#ifdef SERVICE_GRP_DISCOVERY

static SERVICE_REF cached_service_grp_serv_ref = {0};

#endif /* SERVICE_GRP_DISCOVERY */

typedef struct current_linkage_desc_info
{
  USHORT linkage_desc_index;
  BOOLEAN next_desc_available;
}CURRENT_LINKAGE_DESC_INFO;

static CURRENT_LINKAGE_DESC_INFO f_current_linkage_info;

/*******************************************************************************
                        Function Prototypes.
*******************************************************************************/
static XSTATUS Service_Group_Discovery_Notify_Disconnected(ULONG xconn,
                                                           XCONN_DISCONNECT_RESULT reason);
static XSTATUS Service_Group_Discovery_Notify_Connected(ULONG xconn,
                                                        XCONN_CONNECT_RESULT reason);
static XSTATUS Service_Group_Discovery_Notify_Stopped(ULONG xconn,
                                                      XCONN_STOP_RESULT reason);

static STATUS  ServiceGroupDiscoveryConnConfigure(void);

/*ULive01292475 [Onsite 3.0 ] STB Doesn’t acquire  Service group Discovery on Autoscan .*/
STATUS FreeSGDConnection(void);
BOOLEAN IsSGDConnectionActive(void);

/* CQ 897288*/
#ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY
static STATUS UpdateSrvGrpXconnXlocator(XLOCATOR *src_cfg);
#else
static STATUS UpdateSrvGrpXconnXlocatorEx(XLOCATOR *src_cfg);
#endif /* #ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */


/* Service Group Discovery */
extern XSTATUS CORE_LOCATOR_EVENT_Make( XBOOL valid_event_id,
                                        MW_EVENT_REF mw_event_ref,
                                        XLOCATOR_EVENT *dvb_event_ref);
extern STATUS GetNITLinkageDescriptor(USHORT       network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service);

extern STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *service_ref);

/*******************************************************************************
 *
 *  Function Name : APIGetVodNodeGroupIdEx
 *  Description   : This is called by the app querying for the Service Group Id.
 *                  It is recommended that a Tuner Conflict at the time of call, if
 *                  present, be resolved. If not done so, the required XConnection
 *                  will pend on some resource and to obviate this situation as well
 *                  as to remove dependency on the upper layers to resolve the Tuner
 *                  conflicts, the XConnection will not be established and NOT_OK
 *                  will be posted asynchronousy.
 *  Parameters    : ULONG *group_id,
 *                  GROUP_ID_ACQ_SOURCE source,
 *                  BOOLEAN forced_acquire
 *  Changes       : group_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetVodNodeGroupIdEx(ULONG *group_id,
                              GROUP_ID_ACQ_SOURCE source,
                              BOOLEAN forced_acquire)
{
    STATUS status = NOT_OK;

    if(NULL != group_id)
    {
        switch(source)
        {
            case VOD_BARKER_TS:
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdEx",
                                        "VOD_BARKER_TS = Source : [OK] "));

                status = AcquireGroupIDFromVODBarkerTS(group_id,forced_acquire);
                break;
            case DHCP_PRIVATE_PARAMETER:
                status = ILLEGAL_FEATURE;

                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdEx",
                                        "ERROR !!! DHCP_PRIVATE_PARAMETER Source Not implemented"));

                break;
            default:
                status = ILLEGAL_PARAMETER;
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdEx",
                                        "ERROR !!! ILLEGAL Source"));
                break;
        }
    }
    /* App has passed a NULL pointer */
    else
    {
        CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdEx",
                                "ERROR !!! NULL Group ID parameter"));

        status = ILLEGAL_PARAMETER;
    }

    return status;

}
/*******************************************************************************
 *
 *  Function Name : AcquireGroupIDFromVODBarkerTS
 *  Description   : This function does the service group discovery from the VOD
 *                  Barker TS, generally used in Cable VOD systems.
 *  Parameters    : ULONG *group_id,
 *                  BOOLEAN forced_acquire
 *  Changes       : group_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS AcquireGroupIDFromVODBarkerTS(ULONG *group_id, BOOLEAN forced_acquire)
{
    STATUS status = NOT_OK;

    /*If an acquisition is already in progress, do not allow untill it completes*/
    if(TRUE == srv_grp_dscvry.acq_in_progress)
    {
        status = STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS;
    }
    /* Asking for a cached value */
    else if(FALSE == forced_acquire)
    {
        /* Grp Id not yet acquired and is being asked for a cached value*/
        if(INVALID_SERVICE_GROUP_ID == srv_grp_dscvry.grp_id)
        {
            status = STATUS_GROUP_ID_NOT_ACQUIRED;
        }
        /* There is a cached value, so return it*/
        else
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcquireGroupIDFromVODBarkerTS",
                                    "Service_Group_Discovery[forced_acquire = FALSE] >> service_group_id = %d",
                                    srv_grp_dscvry.grp_id));
            *group_id = srv_grp_dscvry.grp_id;
            status = OK;
        }
    }
    /* Asking to re-acquire by tuning to Vod Barker Ts */
    else
    {
        srv_grp_dscvry.acq_in_progress = TRUE;

        /* Failed to configure an XConnection */
        if(NOT_OK == ServiceGroupDiscoveryConnConfigure())
        {
            srv_grp_dscvry.acq_in_progress = FALSE;
            status = NOT_OK;
        }
        /* Successfully configured the XConnection.*/
        /* The app will be notified asynchronously once Grp Id is acquired*/
        else
        {
            status = STATUS_ASYNCHRONOUS;
        }
    }

    return status;
}

/*********************************************************************************************
 *
 *  Function Name : Service_Group_Discovery_Notify_Disconnected
 *  Description   : This function will be  called as soon as the XCONN is freed.
 *                  If Grp Id succesfully acquired, we post to app from here.
 *  Parameters    : ULONG xconn,XCONN_DISCONNECT_RESULT reason
 *  Changes       : none
 *  Returns       : XSTATUS
 *
 *********************************************************************************************/
static XSTATUS Service_Group_Discovery_Notify_Disconnected(ULONG xconn,
                                                           XCONN_DISCONNECT_RESULT reason)
{
#ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY
    PL_VOD_GROUP_ID_ACQ_STATUS pl_acq_status = {0};
#else
    PL_VOD_GROUP_ID_REF_ACQ_STATUS pl_group_id_ref_acq_status = {0};
#endif /* MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */

    if(TRUE == srv_grp_dscvry.acq_in_progress)
    {
        CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Disconnected",
                                "Service Group Discovery XConnection ---> [DISCONNECTED]"));

#ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY

        /* form the payload */
        if(OK == srv_grp_dscvry.status)
        {
            pl_acq_status.group_id = srv_grp_dscvry.grp_id;
        }
        else
        {
            pl_acq_status.group_id = INVALID_SERVICE_GROUP_ID;
        }
        pl_acq_status.acq_status = srv_grp_dscvry.status;

        /* Make the asynchronous post to application, giving it the so acquired Group Id*/
        OSQEasyPost(&pl_acq_status,
                    sizeof(PL_VOD_GROUP_ID_ACQ_STATUS),
                    APP_EV_QUEUE,
                    OSGetTaskID(),
                    APP_TASK,
                    EV_VOD_NODE_GROUP_ID_ACQ_STATUS);
#else
        /* form the payload */
        if(OK == srv_grp_dscvry.status)
        {
            pl_group_id_ref_acq_status.group_id_ref.group_id = srv_grp_dscvry.grp_id;
        }
        else
        {
            pl_group_id_ref_acq_status.group_id_ref.group_id = INVALID_SERVICE_GROUP_ID;
        }

        memcpy(&pl_group_id_ref_acq_status.group_id_ref.linkage_service,
                  &srv_grp_dscvry.grp_id_serv_ref, sizeof(SERVICE_REF));

        pl_group_id_ref_acq_status.acq_status = srv_grp_dscvry.status;

        OSQEasyPost(&pl_group_id_ref_acq_status,
                        sizeof(PL_VOD_GROUP_ID_REF_ACQ_STATUS),
                        APP_EV_QUEUE,
                        OSGetTaskID(),
                        APP_TASK,
                        EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS);

#endif /* MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */

    }

    /* Resetting SGD status */
    srv_grp_dscvry.status = NOT_OK;
    srv_grp_dscvry.acq_in_progress = FALSE;

    return XSTATUS_OK;
}

/*********************************************************************************************
 *
 *  Function Name : Service_Group_Discovery_Notify_Stopped
 *  Description   : This is called when the Xconnection is stopped, so update the flag
 *                  We also check for any failures, indicated by 'reason'. If so , we free the
 *                  XConnection and post NOT_OK to the application.
 *
 *  Parameters    : ULONG xconn,XCONN_STOP_RESULT reason
 *  Changes       : none
 *  Returns       : XSTATUS
 *
 *********************************************************************************************/
static XSTATUS Service_Group_Discovery_Notify_Stopped(ULONG xconn, XCONN_STOP_RESULT reason)
{
    DIAG_ERROR_INFO error_info = {0};

    error_info.error_code = VOD_SERVICE_GROUP_ID_ACQUISITION_BASE;

    CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Stopped",
                            "Service Group Discovery reason  [%d]", reason));

    if(TRUE == srv_grp_dscvry.acq_in_progress)
    {
        switch(reason)
        {
            /*Everything is okay*/
            case XCONN_STOP_RESULT_OKAY:
            {
                error_info.error_code = DIAG_NO_ERROR;
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Stopped",
                                        "Service Group Discovery XConnection stopped successfully  [%d]", reason));
            }
            break;

            case XCONN_STOP_RESULT_WARN_TUNE_FAILED:
            {
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Stopped",
                                        "XConnection ---> [ERROR]  [%d] ", reason));

                srv_grp_dscvry.status = NOT_OK;
                error_info.error_code = VOD_SERVICE_GROUP_BARKER_TUNE_FAIL;
                /* Now go ahead and free the XConn, the payload will be posted to app by the */
                /* XConnection Disconnection Handler */
                CORE_CONN_Free(srv_grp_dscvry.xconnection);
            }
            break;

            /* Here XCONN_STOP_RESULT_ERROR_UNKNOWN denotes that the xconnection was stopped
               due to the unavailability of resources or they were forcibly released */
            case XCONN_STOP_RESULT_ERROR_UNKNOWN:
            {
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Stopped",
                                                        "XConnection ---> [ERROR]  [%d] ", reason));

                srv_grp_dscvry.status = NOT_OK;
                error_info.error_code = VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE;
                /* Here we don't call CORE_CONN_Free because the xconnection is destroyed later in XCCheckServiceGrpDiscovery() */
            }
            break;

            default :
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Stopped",
                                        "Service Group Discovery reason  [%d]", reason));
            break;
        }
    }

    if(error_info.error_code != VOD_SERVICE_GROUP_ID_ACQUISITION_BASE)
    {
        StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, ONE_BYTE_ERROR_CODE_SIZE);
    }

    return XSTATUS_OK;
}

/*********************************************************************************************
 *
 *  Function Name : Service_Group_Discovery_Notify_Connected
 *  Description   : This is called when the Xconnection is established, so update the flag
 *                  We also check for any failures, indicated by 'reason'. If so , we free the
 *                  XConnection and post NOT_OK to the application.
 *
 *  Parameters    : ULONG xconn,XCONN_DISCONNECT_RESULT reason
 *  Changes       : none
 *  Returns       : XSTATUS
 *
 *********************************************************************************************/
static XSTATUS Service_Group_Discovery_Notify_Connected(ULONG xconn, XCONN_CONNECT_RESULT reason)
{

    STATUS status = NOT_OK;
    ULONG vod_barker_ts_id = 0;
    DIAG_ERROR_INFO error_info = {0};
    SERVICE_REF vod_service_ref;

    error_info.error_code = VOD_SERVICE_GROUP_ID_ACQUISITION_BASE;

    switch(reason)
    {
        /*Everything is okay*/
        case XCONN_CONNECT_RESULT_OKAY:
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                    "Service Group Discovery XConnection ---> [SUCCESS]  [%d]", reason));

            if((status = GetTsIdFromXconnection(srv_grp_dscvry.xconnection, &vod_barker_ts_id)) == OK)
            {
                if((status = XCGetCurrentServiceRef(srv_grp_dscvry.xconnection,&vod_service_ref)) == OK)
                {
                    srv_grp_dscvry.grp_id = vod_barker_ts_id;

                    memcpy(&srv_grp_dscvry.grp_id_serv_ref,
                             &vod_service_ref, sizeof(SERVICE_REF));

                    srv_grp_dscvry.status = OK;
                    error_info.error_code = DIAG_NO_ERROR;

                    CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                                "Vod_Barker_ts_id = %d, Service_id = %d,TS id %d network id %d",
                                                vod_barker_ts_id, vod_service_ref.service_id, vod_service_ref.transport_stream_id,
                                                vod_service_ref.original_network_id));
                }
            }

            if(status != OK)
            {
                srv_grp_dscvry.status = NOT_OK;
                error_info.error_code = VOD_SERVICE_GROUP_ID_UNSPECIFIED;
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                        "XConnection -InitTableAccess()--> [ERROR]"));
            }

            /* Now go ahead and free the XConn, the payload will be posted to app by the */
            /* XConnection Disconnection Handler */
            CORE_CONN_Free(srv_grp_dscvry.xconnection);
            break;
        }
        /* The 'reason' indicates the cause for failing*/
        /* When a failure actually occurs, we dont set the Group Id to any value, */
        /* it still holds the previous value which was successfully acquired.*/
        /* We just set the status to NOT_OK*/
        case XCONN_CONNECT_RESULT_WARN_TUNE_FAILED:
        case XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED:
        {
#ifdef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY

            status = TuneNextLinkageDesc(srv_grp_dscvry.xconnection);

#endif /* MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */

            if(status != OK)
            {
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                        "XConnection ---> [ERROR]  [%d] ", reason));

                srv_grp_dscvry.status = NOT_OK;
                error_info.error_code = VOD_SERVICE_GROUP_BARKER_TUNE_FAIL;
                /* Now go ahead and free the XConn, the payload will be posted to app by the */
                /* XConnection Disconnection Handler */
                CORE_CONN_Free(srv_grp_dscvry.xconnection);
            }
            break;
        }
        case XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE:
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                    "XConnection ---> [ERROR]  [%d] ", reason));

            srv_grp_dscvry.status = NOT_OK;
            error_info.error_code = VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE;
            /* Now go ahead and free the XConn, the payload will be posted to app by the */
            /* XConnection Disconnection Handler */
            CORE_CONN_Free(srv_grp_dscvry.xconnection);
            break;
        }
        case XCONN_CONNECT_RESULT_OKAY_CONFIGURED:
        case XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED:
        {
            /* Nothing to be done for this. We just need to duck when this happens */
            /* For Service Group Discovery, this should not be a problem */
            break;
        }
        /* The Service Group Xconnection is pending => Tuner Conflict was not handled*/
        /* Let us not pend for this, so destroying the XConnection */
        case XCONN_CONNECT_RESULT_WARN_PENDING:
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                    "---> ERROR !!! Xconnection in [PENDING] state "));

            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                    "So Destroying the xconnection "));

            srv_grp_dscvry.status = NOT_OK;
            error_info.error_code = VOD_SERVICE_GROUP_ID_UNSPECIFIED;

            /* For Zapper, when LIVE is destroyed in order to free
               resources for service group discovery, NULL consumer is created
               When service group discovery xconnection is configured,
               it would be put into pending state and then resources
               allocated after NULL consumer is free. So, need not free the
               xconnection in this case */
            /* CORE_CONN_Free(srv_grp_dscvry.xconnection); */
            break;
        }
        /* For these cases, the Xconnection may not have been established at all*/
        /* So the normal flow of disconnecting an XConnection in case of an error*/
        /* and then thru the disconnection handler notifying the app will not work.*/
        /* This is because the XConnection is not established in the first place and */
        /* hence the notification for the disconnection is not received and further, the */
        /* application cannot be notified */
        case XCONN_CONNECT_RESULT_ERROR_UNKNOWN:
        default :
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Service_Group_Discovery_Notify_Connected",
                                    "---> [ERROR] Default - [%d]", reason));

            srv_grp_dscvry.status = NOT_OK;
            error_info.error_code = VOD_SERVICE_GROUP_ID_UNSPECIFIED;
            /* Here we are first calling the Disconnection handler and then freeing the xconn*/
            /* This is because, XMW_CONN_FreeConn may fail as the Xconnection may already */
            /* have been destroyed and subsequently, the Disconnection handler will not be called*/
            /* from XMW_CONN_FreeConn.*/

            Service_Group_Discovery_Notify_Disconnected(srv_grp_dscvry.xconnection,
                                                         XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN);
            CORE_CONN_Free(srv_grp_dscvry.xconnection);

            /* Note :- here we could have checked if the XConnection is present ot nor before */
            /* attempting to free it, but the state of the XConnection may be changed */
            /* ascynchronously. Also, an attempt to free an xconn which has already been freed*/
            /* doesnot have any side-effects except for the one mentioned above(Disconnection Handler)*/

            break;
        }
    }

    if(error_info.error_code != VOD_SERVICE_GROUP_ID_ACQUISITION_BASE)
    {
        StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, ONE_BYTE_ERROR_CODE_SIZE);
    }
    return XSTATUS_OK;
}

/*********************************************************************************************
 *
 *  Function Name : ServiceGroupDiscoveryConnConfigure
 *  Description   : This creates a Null Consumer Xconnection, but with the
 *                  XCONN_TYPE = XCONNTYPE_SERVICE_GROUP_DISCOVERY.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : XSTATUS
 *
 *********************************************************************************************/
static STATUS ServiceGroupDiscoveryConnConfigure(void)
{
    STATUS status = NOT_OK;

    XLOCATOR service_group_src_cfg = {{{0}}};
    XLOCATOR service_group_dest_cfg =
    {
        {{XLOCATOR_TYPE_UNSPECIFIED}}
    };

    /* Call-backs that will be used to notify us of the state of the XConnection*/
    CLIENT_HANDLER_LIST client_service_group_discovery =
    {
        Service_Group_Discovery_Notify_Connected,
        NULL,
        Service_Group_Discovery_Notify_Stopped,
        Service_Group_Discovery_Notify_Disconnected,
        NULL,
        NULL,
        NULL,
    };

#ifdef ENABLE_MHC_SUPPORT
        NOTIFICATION_CLIENT_LIST   clientHandlerList = {0};
        NOTIFICATION_HANDLER_LIST  mhcHandlerList =  {CLIENT_MHC,{0}};
        NOTIFICATION_HANDLER_LIST  service_group_discovery_handler_list =
                    {CLIENT_SERVICE_GROUP_DISCOVERY, {0}};
#else
        NOTIFICATION_HANDLER_LIST  service_group_discovery_handler_list =
                    {CLIENT_SERVICE_GROUP_DISCOVERY, {0}};
#endif
#ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY
    if(OK == UpdateSrvGrpXconnXlocator(&service_group_src_cfg))
#else
    if(OK == UpdateSrvGrpXconnXlocatorEx(&service_group_src_cfg))
#endif /* MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */
    {

#ifdef ENABLE_MHC_SUPPORT

        clientHandlerList.num_clients = NUM_DEFAULT_CLIENTS;

        /* Handlers to be used to notify for XConn status */
        service_group_discovery_handler_list.tag =
                                    CLIENT_SERVICE_GROUP_DISCOVERY;
        service_group_discovery_handler_list.xconn_notify_handler =
                                    client_service_group_discovery;
        clientHandlerList.hndlr_list[0] = service_group_discovery_handler_list;

        mhcHandlerList.tag = CLIENT_MHC;
        mhcHandlerList.xconn_notify_handler = Client_MHC;
        clientHandlerList.hndlr_list[1] = mhcHandlerList;

        if(XSTATUS_ASYNCHRONOUS == CORE_CONN_Configure(E_XCONNID_UNDEF,
                                                       &service_group_src_cfg,
                                                       &service_group_dest_cfg,
                                                       &srv_grp_dscvry.xconnection,
                                                       0,
                                                       0,
                                                       &clientHandlerList) )
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ServiceGroupDiscoveryConnConfigure",
                         "Service Group CORE_CONN_Configure() = XSTATUS_ASYNCHRONOUS"));

            status = OK;
        }
#else
        service_group_discovery_handler_list.xconn_notify_handler = client_service_group_discovery;

        /* Now go ahead and create the XConnection*/
        if(XSTATUS_ASYNCHRONOUS == CORE_CONN_Configure(E_XCONNID_UNDEF,
                                                       &service_group_src_cfg,
                                                       &service_group_dest_cfg,
                                                       &srv_grp_dscvry.xconnection,
                                                       0,
                                                       0,
                                                       &service_group_discovery_handler_list) )
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ServiceGroupDiscoveryConnConfigure",
                            "Service Group CORE_CONN_Configure() = XSTATUS_ASYNCHRONOUS"));

            status = OK;
        }
#endif
    }
    return status;
}
/* CQ 897288*/
#ifndef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY

/*********************************************************************************************
 *
 *  Function Name : UpdateSrvGrpXconnXlocator
 *  Description   : This is used to update the XLOCATOR with the values obtained from the NIT.
 *
 *
 *  Parameters    : XLOCATOR *
 *  Changes       : update the XLOCATOR for source in the the CORE_CONECTION
 *                  structure.
 *  Returns       : STATUS( OK or NOT_OK)
 *
 *********************************************************************************************/
static STATUS UpdateSrvGrpXconnXlocator(XLOCATOR *src_cfg)
{

    STATUS status = NOT_OK;
    USHORT network_id = 0;
    SERVICE_REF  vod_barker_service = {0};
    MW_EVENT_REF vod_barker_event_ref = {0};
    DIAG_ERROR_INFO error_info = {0};

    /* First obtain the network Id*/
    network_id = ExtractNetworkIdFromNitTable();

    /*From the linkage descriptor, get the SERVICE_REF of Vod_Barker_Ts*/
    if(OK == GetNITLinkageDescriptor( network_id,
                                      LT_VOD_BARKER,
                                      NULL,
                                      NULL,
                                      &vod_barker_service) )
    {
        CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSrvGrpXconnXlocator",
                                "APIGetNITLinkageDescriptor() = OK"));

        vod_barker_event_ref.service_id             = vod_barker_service.service_id;
        vod_barker_event_ref.transport_stream_id    = vod_barker_service.transport_stream_id;
        vod_barker_event_ref.original_network_id    = vod_barker_service.original_network_id;
        vod_barker_event_ref.event_id               = 0;

       /* XLOCATOR required to call CORE_CONN_Configure */
        if(XSTATUS_OK == CORE_LOCATOR_EVENT_Make((XBOOL)TRUE,
                                                 vod_barker_event_ref,
                                                (XLOCATOR_EVENT *)&(src_cfg->type.event)) )
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSrvGrpXconnXlocator",
                                    "XMW_LOCATOR_EVENT_Make() = XSTATUS_OK"));

            status = OK;
        }
        else
        {
            error_info.error_code = VOD_SERVICE_GROUP_ID_UNSPECIFIED;
        }
    }
    else
    {
       error_info.error_code = VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT;
    }

    if(error_info.error_code != VOD_SERVICE_GROUP_ID_ACQUISITION_BASE)
    {
        StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, ONE_BYTE_ERROR_CODE_SIZE);
    }

    return status;
}
#endif
/****************************************************************************
 *
 *  Function Name : APIGetVodNodeGroupId
 *  Description   : Stub for linking with the browser (i-engine)
 *
 ******************************************************************************/

STATUS APIGetVodNodeGroupId(UBYTE *p_node_group_id, UBYTE node_group_id_length)
{
    STATUS status = ILLEGAL_FEATURE;

    return status;
}

#ifdef SERVICE_GRP_DISCOVERY

/*********************************************************************************************
 *
 *  Function Name : UpdateServiceGroupServiceReference
 *  Description   : This is used to update the Service Group service reference (Internal to CORE
 *                  for future comparisions) with the values obtained from the NIT.
 *
 *  Parameters    : SERVICE_REF *
 *  Changes       : update the SERVICE_REF for future comparisions
 *  Returns       : STATUS( OK or NOT_OK)
 *
 *********************************************************************************************/
STATUS UpdateServiceGroupServiceReference(SERVICE_REF *serv_ref)
{
    STATUS ret_status = NOT_OK;

    if(NULL != serv_ref)
    {
        memcpy((void *)&cached_service_grp_serv_ref,(void *)serv_ref,sizeof(SERVICE_REF));
        ret_status = OK;
    }

    return ret_status;
}

/*********************************************************************************************
 *
 *  Function Name : CheckIfSerRefereciIsVODRef
 *  Description   : This function will check whether passed service reference is vod service
 *                  group service reference or not.
 *
 *  Parameters    : SERVICE_REF * , BOOLEAN *
 *  Changes       : Checks whether passed service reference is vod service grp id
 *                  reference
 *  Returns       : STATUS( OK or NOT_OK)
 *
 *********************************************************************************************/
STATUS CheckIfSerRefereciIsVODRef(SERVICE_REF *serv_ref,BOOLEAN *ret_value)
{
    STATUS ret_status = NOT_OK;

    if((NULL != serv_ref)&&(ret_value != NULL))
    {
        *ret_value = FALSE;
        if(cached_service_grp_serv_ref.original_network_id == serv_ref->original_network_id &&
           cached_service_grp_serv_ref.transport_stream_id == serv_ref->transport_stream_id)
        {
            ret_status = OK;
            *ret_value = TRUE;
        }
        else
        {
            ret_status = NOT_OK;
        }
    }
    return ret_status;
}

/*********************************************************************************************
 *
 *  Function Name : UpdateServiceGroupID
 *  Description   : This is used to update the local Service Group ID with ts id obtained from
 *                  the PAT.
 *
 *  Parameters    : pat_status , XCONNECTION,vod_barker_ts_id
 *  Changes       : Updates the service group discovery to local variable so that next call to
 *                  apivodnodegroupidex returns the same
 *  Returns       : Nothing
 *
 *********************************************************************************************/

void UpdateServiceGroupID(USHORT pat_status, XCONNECTION xconn,ULONG vod_barker_ts_id )
{

    DIAG_ERROR_INFO error_info = {0};
    PL_VOD_GROUP_ID_ACQ_STATUS pl_acq_status = {0};

    error_info.error_code = VOD_SERVICE_GROUP_ID_ACQUISITION_BASE;
    switch(pat_status)
    {
        case PAT_ACQUIRED:
        {
                srv_grp_dscvry.grp_id = vod_barker_ts_id;
                srv_grp_dscvry.status = OK;
                error_info.error_code = DIAG_NO_ERROR;
        }
        break;
        case PAT_TIMED_OUT: /*@lint fall through intentional*/
        default:
                srv_grp_dscvry.grp_id = INVALID_SERVICE_GROUP_ID;
                srv_grp_dscvry.status = NOT_OK;
                error_info.error_code =VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT;
        break;

    }

    /* form the payload */
    pl_acq_status.group_id = srv_grp_dscvry.grp_id;
    pl_acq_status.acq_status = srv_grp_dscvry.status;

    if(error_info.error_code != VOD_SERVICE_GROUP_ID_ACQUISITION_BASE)
    {
        StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, 1);
    }

    OSQEasyPost(&pl_acq_status,
                    sizeof(PL_VOD_GROUP_ID_ACQ_STATUS),
                    APP_EV_QUEUE,
                    DBM_TASK,
                    APP_TASK,
                    EV_VOD_NODE_GROUP_ID_ACQ_STATUS);

    /* Resetting SGD status */
    srv_grp_dscvry.status = NOT_OK;
}

/*********************************************************************************************
 *
 *  Function Name : ServiceGroupDiscvryTuneFailed
 *  Description   : If tuning to VOD barker TS fails, we will post to app NOT_OK status
 *                  for Service Group Discovery.
 *
 *  Parameters    :
 *  Changes       : Local Service Group Discovery status is set to NOT_OK.
 *  Returns       : None
 *
 *********************************************************************************************/
void ServiceGroupDiscvryTuneFailed(void)
{
    DIAG_ERROR_INFO error_info = {0};
    PL_VOD_GROUP_ID_ACQ_STATUS pl_acq_status = {0};
    STATUS status;

    srv_grp_dscvry.status = NOT_OK;
    srv_grp_dscvry.grp_id = INVALID_SERVICE_GROUP_ID;

    /* form the payload */
    pl_acq_status.group_id = srv_grp_dscvry.grp_id;
    pl_acq_status.acq_status = srv_grp_dscvry.status;

    status = OSQEasyPost(&pl_acq_status,
                        sizeof(PL_VOD_GROUP_ID_ACQ_STATUS),
                        APP_EV_QUEUE,
                        DBM_TASK,
                        APP_TASK,
                        EV_VOD_NODE_GROUP_ID_ACQ_STATUS);

    error_info.error_code = VOD_SERVICE_GROUP_BARKER_TUNE_FAIL;
    (void)StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, ONE_BYTE_ERROR_CODE_SIZE);

    if(OK != status)
    {
         CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ServiceGroupDiscvryTuneFailed", " SGD - posting to App failed status %d", status));
    }
}
#endif /* SERVICE_GRP_DISCOVERY */

/*ULive01292475 [Onsite 3.0 ] STB Doesn’t acquire  Service group Discovery on Autoscan .*/
/****************************************************************************
 *
 *  Function Name 	: FreeSGDConnection
 *  Description   	: Frees the Service Group Discovery Xconnection
 *
 *  Arguments In  	: None
 *
 *  Modifies      	: Nothing.
 *
 *  Returns       	: OK or NOT_OK
 *
 *
 ******************************************************************************/

STATUS FreeSGDConnection(void)
{
	STATUS status = NOT_OK;
	
	status = CORE_CONN_Free(srv_grp_dscvry.xconnection);
	if(status == XSTATUS_OK || status == XSTATUS_ASYNCHRONOUS)
	{
		status = OK;
		srv_grp_dscvry.acq_in_progress = FALSE;
	}

	return status;
}

/****************************************************************************
 *
 *  Function Name 	: IsSGDConnectionActive
 *  Description   	: Checks if the Service Group Discovery Xconnection is active or not
 *
 *  Arguments In  	: None
 *
 *  Modifies      	: Nothing.
 *
 *  Returns       	: TRUE or FALSE
 *
 *
 ******************************************************************************/
BOOLEAN IsSGDConnectionActive(void)
{
	BOOLEAN active_state = FALSE;
	
	if(srv_grp_dscvry.acq_in_progress == TRUE && srv_grp_dscvry.xconnection != 0)
	{
		active_state = TRUE;
	}

	return active_state;
}

/*******************************************************************************
 *
 *  Function Name : APIGetVodNodeGroupIdReference
 *  Description   : This is called by the app querying for the Group Id reference
 *                  i.e the group id acquired from PAT and the corresponding linkage
 *                  service reference. It is recommended that a Tuner Conflict at
 *                  the time of call,if present, be resolved. If not done so,
 *                   the required XConnection
 *                  will pend on some resource and to obviate this situation as well
 *                  as to remove dependency on the upper layers to resolve the Tuner
 *                  conflicts, the XConnection will not be established and NOT_OK
 *                  will be posted asynchronousy.
 *  Parameters    : GROUP_ID_REF *group_id_ref,
 *                  GROUP_ID_ACQ_SOURCE source,
 *                  BOOLEAN forced_acquire
 *  Changes       : group_id_ref
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIGetVodNodeGroupIdReference (GROUP_ID_REF *group_id_ref,
                                  GROUP_ID_ACQ_SOURCE source,
                                BOOLEAN forced_acquire)
{
    STATUS status = NOT_OK;

    if(NULL != group_id_ref)
    {
        switch(source)
        {
            case VOD_BARKER_TS:
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdReference",
                                        "VOD_BARKER_TS = Source : [OK] "));

                status = AcquireGroupIDRefFromVODBarkerTS(group_id_ref, forced_acquire);
                break;
            case DHCP_PRIVATE_PARAMETER:
                status = ILLEGAL_FEATURE;

                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdReference",
                                        "ERROR !!! DHCP_PRIVATE_PARAMETER Source Not Supported "));

                break;
            default:
                status = ILLEGAL_PARAMETER;
                CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdReference",
                                        "ERROR !!! ILLEGAL Source"));
                break;
        }
    }
    /* App has passed a NULL pointer */
    else
    {
        CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetVodNodeGroupIdReference",
                                "ERROR !!! NULL Group ID parameter"));

        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AcquireGroupIDRefFromVODBarkerTS
 *  Description   : This function does the service group discovery from the VOD
 *                  Barker TS, generally used in Cable VOD systems.
 *  Parameters    : GROUP_ID_REF *group_id_ref,
 *                  BOOLEAN forced_acquire
 *  Changes       : group_id_ref
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS AcquireGroupIDRefFromVODBarkerTS(GROUP_ID_REF *group_id_ref, BOOLEAN forced_acquire)
{
    STATUS status = NOT_OK;

    /*If an acquisition is already in progress, do not allow until it completes*/
    if(TRUE == srv_grp_dscvry.acq_in_progress)
    {
        status = STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS;
    }
    /* Asking for a cached value */
    else if(FALSE == forced_acquire)
    {
        /* Grp Id not yet acquired and is being asked for a cached value*/
        if(INVALID_SERVICE_GROUP_ID == srv_grp_dscvry.grp_id)
        {
            status = STATUS_GROUP_ID_NOT_ACQUIRED;
        }
        /* There is a cached value, so return it*/
        else
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcquireGroupIDRefFromVODBarkerTS",
                                    "Service_Group_Discovery[forced_acquire = FALSE] >> service_group_id = %d, \
                                    Service ID %d TS ID %d Network ID %d",
                                    srv_grp_dscvry.grp_id,
                                    srv_grp_dscvry.grp_id_serv_ref.service_id,
                                    srv_grp_dscvry.grp_id_serv_ref.transport_stream_id,
                                    srv_grp_dscvry.grp_id_serv_ref.original_network_id));

            group_id_ref->group_id = srv_grp_dscvry.grp_id;

            memcpy(&group_id_ref->linkage_service,
                   &srv_grp_dscvry.grp_id_serv_ref, sizeof(SERVICE_REF));

            status = OK;
        }
    }
    /* Asking to re-acquire by tuning to Vod Barker Ts */
    else
    {
        srv_grp_dscvry.acq_in_progress = TRUE;

        /* Failed to configure an XConnection */
        if(NOT_OK == ServiceGroupDiscoveryConnConfigure())
        {
            srv_grp_dscvry.acq_in_progress = FALSE;
            status = NOT_OK;
        }
        /* Successfully configured the XConnection.*/
        /* The app will be notified asynchronously once Grp Id is acquired*/
        else
        {
            status = STATUS_ASYNCHRONOUS;
        }
    }
    return status;
}

#ifdef MULTI_LINKAGE_SERVICE_GRP_DISCOVERY
/*********************************************************************************************
 *
 *  Function Name : UpdateSrvGrpXconnXlocatorEx
 *  Description   : This is used to update the XLOCATOR with the values from the  first
 *                   linkage service reference obtained from the NIT.
 *
 *  Parameters    : XLOCATOR *
 *  Changes       : update the XLOCATOR for source in the the CORE_CONECTION
 *                  structure.
 *  Returns       : STATUS( OK or NOT_OK)
 *
 *********************************************************************************************/

static STATUS UpdateSrvGrpXconnXlocatorEx(XLOCATOR *src_cfg)
{
    MW_EVENT_REF vod_barker_event_ref = {0};
    DIAG_ERROR_INFO error_info = {0};
    LINKAGE_DESC_INFO linkage_desc_info = {0};
    STATUS status = NOT_OK;
    USHORT network_id;
    USHORT num_linkage_desc_info = 1;

    /* First obtain the network Id*/
    network_id = ExtractNetworkIdFromNitTable();

    /*From the linkage descriptor, get the SERVICE_REF of Vod_Barker_Ts*/

    status = GetLinkageDescriptorEx(NIT, network_id,
                               LT_VOD_BARKER, /*linkage_type */
                               0, /*start_index */
                               &num_linkage_desc_info,
                               &linkage_desc_info);

    if(OK == status || STATUS_MORE_DATA_AVAILABLE == status)
    {
        CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSrvGrpXconnXlocatorEx",
                                "GetLinkageDescriptorEx() = OK"));

        f_current_linkage_info.linkage_desc_index = 0;

        if(STATUS_MORE_DATA_AVAILABLE == status)
        {
            f_current_linkage_info.next_desc_available = TRUE;
        }

        vod_barker_event_ref.event_id   = 0;
        vod_barker_event_ref.service_id = linkage_desc_info.linkage_service.service_id;
        vod_barker_event_ref.transport_stream_id    = linkage_desc_info.linkage_service.transport_stream_id;
        vod_barker_event_ref.original_network_id    = linkage_desc_info.linkage_service.original_network_id;

       /* XLOCATOR required to call CORE_CONN_Configure */
        if(XSTATUS_OK == CORE_LOCATOR_EVENT_Make((XBOOL)TRUE,
                                                 vod_barker_event_ref,
                                                (XLOCATOR_EVENT *)&(src_cfg->type.event)) )
        {
            CORE_SERVICE_GROUP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateSrvGrpXconnXlocatorEx",
                                    "XMW_LOCATOR_EVENT_Make() = XSTATUS_OK"));
            status = OK;
        }
        else
        {
            status = NOT_OK;
            error_info.error_code = VOD_SERVICE_GROUP_ID_UNSPECIFIED;
        }
    }
    else
    {
       error_info.error_code = VOD_SERVICE_GROUP_ID_BARKER_DESC_ABSENT;
    }

    if(error_info.error_code != VOD_SERVICE_GROUP_ID_ACQUISITION_BASE)
    {
        StoreDiagErrorInfo(SERVICE_GROUP_ID_ACQUISITION, &error_info, 1);
    }

    return status;
}
#endif /* MULTI_LINKAGE_SERVICE_GRP_DISCOVERY */


/*********************************************************************************************
 *
 *  Function Name : GetNextLinkageDeliveryDesc
 *  Description   : This is used to get the next from the last unsuccessful tuned linkage
 *                   delivery descriptor, from the NIT if available
 *
 *  Parameters    : DELIVERY_DESC *delivery
 *                  SERVICE_REF *service_ref
 *  Changes       : update the service_ref and the corresponding delivery
 *                  structure.
 *  Returns       : STATUS( OK or NOT_OK)
 *
 *********************************************************************************************/

STATUS GetNextLinkageDeliveryDesc(DELIVERY_DESC *delivery, SERVICE_REF *service_ref)
{
    LINKAGE_DESC_INFO linkage_desc_info = {0};
    USHORT num_linkage_desc_info = 1;
    USHORT network_id;
    STATUS status = NOT_OK;
    STATUS linkage_status = NOT_OK;

    /* First obtain the network Id*/
    network_id = ExtractNetworkIdFromNitTable();

    /*From the linkage descriptor, get the SERVICE_REF of Vod_Barker_Ts*/

    while (f_current_linkage_info.next_desc_available == TRUE)
    {
        f_current_linkage_info.linkage_desc_index++;

        linkage_status = GetLinkageDescriptorEx(NIT, network_id,
                                   LT_VOD_BARKER, /*linkage_type */
                                   f_current_linkage_info.linkage_desc_index, /*start_index */
                                   &num_linkage_desc_info,
                                   &linkage_desc_info);

        if(linkage_status != STATUS_MORE_DATA_AVAILABLE)
        {
            f_current_linkage_info.next_desc_available = FALSE;
        }

        if((OK == linkage_status) || (STATUS_MORE_DATA_AVAILABLE == linkage_status))
        {
            if (GetDeliveryDescriptor(&linkage_desc_info.linkage_service, delivery) == OK)
            {
                memcpy(service_ref,
                       &linkage_desc_info.linkage_service, sizeof(SERVICE_REF));

                status = OK;
                break;
            }
        }

    } /* End of While Loop */

    return status;
}


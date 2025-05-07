/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : [DAI][DTH][DAI-SDK]
*  File Name        : svm_xcon_resmon.c
*
*  Description      : See header file for detailed description.
*
*****************************************************************************/


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* Ansi includes */
#include <string.h> /* for memset */

/* module interface include */
#include "svm_xcon_resmon.h"

/* General includes */
#include "ucos.h" /* for OS_EVENT in svmxconn.h */

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdidemux.h" /* for PRODUCER_DEV_TYPE */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h" /* for res_mang.h */
#include "apisienq.h"   /* for sienq.h */

/* CORE includes */
#include "database.h"   /* for xconn.h */
#include "xconn.h"
#include "coredbg.h"
#include "ca_core.h"    /* for svmxconn.h */
#include "mhcmwif.h"    /* for dbmevent.h */
#include "dbmevent.h"   /* for svmxconn.h */
#include "sienq.h"      /* for svmcmpnt.h */
#include "svmcmpnt.h"   /* for res_mang.h */
#include "intevent.h"   /* for svmxconn.h */

/* SERVMON Intermodule includes */
#include "svmxconn.h"
#include "context.h"    /* for res_mang.h */
#include "res_mang.h"
#include "svmldai.h"

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* Below is the logging strategy followed in this module,
 * => All logs with MILESTONE/WARNING/CRITICAL/FATAL severity are logged under XCONN_LEVEL1_DBG
 * => important low frequency logs with other severity are also logged under XCONN_LEVEL1_DBG
 * => Rest of the logs are under XCON_RESMON_DBG which can be enabled when investigating issues
 * => very frequent detailed verbose debugs are profiled under below define ENABLE_VERBOSE_DEBUG_LOGS
 */
/* Enable below define to get more detailed verbose logging */
/* #define ENABLE_VERBOSE_DEBUG_LOGS */


#define SVM_XCON_RESMON_MAX_MONITORS    (1)
#define SVM_XCON_RESMON_MAX_XCONNS      (MAX_XCONNECTIONS)


#define RESMON_HANDLE_COUNTER_MIN_VALUE (0x1)
#define RESMON_HANDLE_COUNTER_MAX_VALUE (0xFFFFFF)

/* first 24 bits for unique handle counter and last 8 bits for entry array index */
#define RESMON_CREATE_HANDLE(array_index, handle_counter) \
            (((handle_counter & RESMON_HANDLE_COUNTER_MAX_VALUE) << 8) | (array_index))


/*
 * \brief This enum defines the possible states for resource monitor session.
 */
typedef enum _E_RESMON_STATE {
    E_RESMON_STATE_NOT_IN_USE = 0,
    E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY,
    E_RESMON_STATE_HOLDING_RESOURCES,
    E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE,
    E_RESMON_STATE_LAST
} E_RESMON_STATE;

/*
 * \brief This struct holds each resource monitor session specific information.
 */
typedef struct _SVM_XCON_RESMON_ENTRY {
    E_RESMON_STATE monitor_state;
    SVM_XCON_RESMON_HANDLE resmon_handle;

    XCONNTYPE xcon_type;
    SERVICE_REF service_ref;
    SVM_XCON_RESMON_ALLOC_STRATEGY strategy; /* bitmask */
    SVM_XCON_RESMON_EVENT_CB event_listener;

    XCONNECTION xconnection;
} SVM_XCON_RESMON_ENTRY;


/*
 * \brief This struct is used to hold copy of resources allocated for each
 *        xconnection. This is then used to simulate and test if releasing
 *        resources from an monitored xcon allows pending xcon.
 */
typedef struct _SVM_RESMON_RESALLOC_ENTRY {
    CORE_CONNECTION         *pcc;

    XC_PRODUCER             *pprod;     /* pointer to producer device data */
    XC_DEMUX                *pdemux;    /* pointer to demux used to connect prod and cons */
} SVM_RESMON_RESALLOC_ENTRY;


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static SVM_XCON_RESMON_ENTRY f_resmon_entries[SVM_XCON_RESMON_MAX_MONITORS];

/* f_resmon_alloc_entry is used to simulate and test if releasing any monitored
   xconnection will allow non-monitored pending xconnection */
static SVM_RESMON_RESALLOC_ENTRY f_resmon_alloc_entry[SVM_XCON_RESMON_MAX_XCONNS];
static USHORT f_used_alloc_entries;

/* Note: All the above RESMON data is protected using the XCONNECTION lock
 * provided by XCGetLock and XCFreeLock. Since we also access the XCON data
 * mostly, we need XCON lock and using another separate lock in RESMON could
 * lead to deadlock if they acquired in incorrect order. RESMON operations
 * are expected to be short so should not impact performance.
 * XCGetLock is recursive so we can lock multiple times from same thread.
 */


extern USHORT null_network_id;
extern USHORT null_ts_id;
static BOOLEAN f_is_suspended = FALSE;
static OS_EVENT* f_p_suspend_sync_sem = NULL;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static SVM_XCON_RESMON_ENTRY* ResmonGetEntryByMonitorHandle(SVM_XCON_RESMON_HANDLE resmon_handle);
static BOOLEAN ResmonIsMonitorSupportedForXconType(XCONNTYPE xcon_type);
static BOOLEAN ResmonIsPseudoXconType(XCONNTYPE xcon_type);
static void ResmonMonitorFsmSetState(SVM_XCON_RESMON_ENTRY *p_resmon_entry,
                                     E_RESMON_STATE new_state);
static char* ResmonMonitorStateToString(E_RESMON_STATE monitor_state);
static BOOLEAN ResmonIsAnyTsMonitor(SERVICE_REF *p_service_ref);
static BOOLEAN ResmonIsDemuxShareSupportedForXconTypes(XCONNTYPE xcon1_type,
                                                       XCONNTYPE xcon2_type);
static BOOLEAN ResmonIsResourceSharingAllowed(SVM_XCON_RESMON_ENTRY *p_resmon_entry,
                                              CORE_CONNECTION *pcc);
static void ResmonReCheckResourceAvailability(void);
static void ResmonCheckIfResAvailForMonitorEntry(SVM_XCON_RESMON_ENTRY *p_resmon_entry);
static void ResmonMarkExpectedReleaseXcons(CORE_CONNECTION *new_pcc);
static void ResmonCheckShareOfNewXconAndMonitorXcon(CORE_CONNECTION *new_pcc,
                                                    SVM_XCON_RESMON_ENTRY *p_resmon_entry);
static void ResmonCheckResourcesForPendingXcons(void);
static SVM_RESMON_RESALLOC_ENTRY* ResmonBuildCurrentXconResAllocList(CORE_CONNECTION *new_pcc);
static void ResmonCheckIfMonitorXconNeedRelease(CORE_CONNECTION *new_pcc);

#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
static BOOLEAN ResmonRemuxDeviceNeedToRelease (CORE_CONNECTION *new_pcc);
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_Init
 ****************************************************************************/
STATUS SVM_XCON_RESMON_Init(void)
{
    USHORT slot;

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        f_resmon_entries[slot].monitor_state = E_RESMON_STATE_NOT_IN_USE;
        f_resmon_entries[slot].resmon_handle = SVM_XCON_RESMON_HANDLE_INVALID;
        f_resmon_entries[slot].xconnection   = XCONNECTION_INVALID;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Init",
                      "Initialized Successfully!"));

    return OK;
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_AddMonitor
 ****************************************************************************/
STATUS SVM_XCON_RESMON_AddMonitor(SVM_XCON_RESMON_MONITOR_PARAMS *p_monitor_params,
                                  SVM_XCON_RESMON_EVENT_CB event_listener,
                                  SVM_XCON_RESMON_HANDLE *p_resmon_handle)
{
    STATUS status = NOT_OK;
    static ULONG handle_counter = RESMON_HANDLE_COUNTER_MIN_VALUE;
    USHORT slot;

    /* We only support shared resource opportunities currently */
    if (p_monitor_params->strategy != SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_AddMonitor",
                          "strategy 0x%X not supported !!!", p_monitor_params->strategy));
    }
    else if (FALSE == ResmonIsMonitorSupportedForXconType(p_monitor_params->xcon_type))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_AddMonitor",
                          "Monitoring not supported for xcon_type %d",
                          p_monitor_params->xcon_type));
    }
    else
    {
        (void)XCGetLock();

        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_NOT_IN_USE)
            {
                f_resmon_entries[slot].xcon_type = p_monitor_params->xcon_type;
                f_resmon_entries[slot].service_ref = p_monitor_params->service_ref;
                f_resmon_entries[slot].strategy = p_monitor_params->strategy;
                f_resmon_entries[slot].event_listener = event_listener;
                f_resmon_entries[slot].resmon_handle = RESMON_CREATE_HANDLE(slot, handle_counter);
                *p_resmon_handle = f_resmon_entries[slot].resmon_handle;

                handle_counter += 1;
                if (handle_counter == RESMON_HANDLE_COUNTER_MAX_VALUE)
                {
                    handle_counter = RESMON_HANDLE_COUNTER_MIN_VALUE;
                }

                f_resmon_entries[slot].xconnection = XCONNECTION_INVALID;

                ResmonMonitorFsmSetState(&f_resmon_entries[slot],
                                         E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY);

                status = OK;

                break;
            }
        }

        if (OK == status)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_AddMonitor",
                              "xcon_type %u, service_ref [%u %u %u], strategy %d, resmon_handle 0x%X",
                              p_monitor_params->xcon_type,
                              p_monitor_params->service_ref.original_network_id,
                              p_monitor_params->service_ref.transport_stream_id,
                              p_monitor_params->service_ref.service_id,
                              p_monitor_params->strategy, *p_resmon_handle));

            /* Check if resources are already available to start monitored xcon */
            ResmonCheckIfResAvailForMonitorEntry(&f_resmon_entries[slot]);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_AddMonitor",
                              "free resmon entry not found !!!"));
        }

        (void)XCFreeLock();
    }

    return status;
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_RemoveMonitor
 ****************************************************************************/
STATUS SVM_XCON_RESMON_RemoveMonitor(SVM_XCON_RESMON_HANDLE resmon_handle)
{
    SVM_XCON_RESMON_ENTRY *p_resmon_entry;
    STATUS status = OK;

    (void)XCGetLock();

    p_resmon_entry = ResmonGetEntryByMonitorHandle(resmon_handle);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_RemoveMonitor",
                      "RESMON_HANDLE 0x%X: p_resmon_entry %p",
                      resmon_handle, p_resmon_entry));

    if (p_resmon_entry)
    {
        ResmonMonitorFsmSetState(p_resmon_entry, E_RESMON_STATE_NOT_IN_USE);
        p_resmon_entry->resmon_handle = SVM_XCON_RESMON_HANDLE_INVALID;
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_RemoveMonitor",
                          "RESMON_HANDLE 0x%X: resmon entry not found !!!",
                          resmon_handle));
        status = NOT_OK;
    }

    (void)XCFreeLock();
    return status;
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_GetOpportunities
 ****************************************************************************/
STATUS SVM_XCON_RESMON_GetOpportunities(SVM_XCON_RESMON_HANDLE resmon_handle,
                                        ULONG max_entries,
                                        SVM_XCON_RESMON_OPPORTUNITY *p_xcon_opportunities,
                                        ULONG *p_actual_entries)
{
    STATUS status = OK;
    SVM_XCON_RESMON_ENTRY *p_resmon_entry;
    MW_EVENT_REF mw_event_ref;
    XBOOL is_eventid_valid;
    SVM_XCON_LIST_ITERATOR xcon_iter;
    CORE_CONNECTION *pcc;

    /* By default, return 0 opportunities */
    *p_actual_entries = 0u;

    /*If MW decided to go to passive standby then opportunities should be returned to 0 so that SCD connection wont use any demux*/
    if(f_is_suspended == FALSE )
    {
        (void)XCGetLock();

        p_resmon_entry = ResmonGetEntryByMonitorHandle(resmon_handle);
        if (p_resmon_entry == NULL)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                          "RESMON_HANDLE 0x%X: p_resmon_entry not found by handle", resmon_handle));
            status = NOT_OK;
        }
        else if (p_resmon_entry->monitor_state != E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                          "monitor_state %d is not MONITORING_RESOURCE_AVAILABILITY",
                          p_resmon_entry->monitor_state));
            /* We return OK with 0 opportunities */
        }
        else
        {
            XCListGetIterator(&xcon_iter);

            pcc = XCListIteratorGetNext(&xcon_iter);
            while (pcc != NULL)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                              "RESMON_HANDLE 0x%X: checking sharing with xcon %u",
                              p_resmon_entry->resmon_handle, pcc->xconnection));

                if ((FALSE == pcc->expected_to_release) &&
                ResmonIsResourceSharingAllowed(p_resmon_entry, pcc))
                {
                    if (*p_actual_entries >= max_entries)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                                      "max_entries %u, *p_actual_entries %u",
                                      max_entries, *p_actual_entries));
                        break;
                    }

                    p_xcon_opportunities[*p_actual_entries].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;

                    p_xcon_opportunities[*p_actual_entries].sharing_xconnection = pcc->xconnection;
                    p_xcon_opportunities[*p_actual_entries].sharing_xcon_type = pcc->conn_type;

                    if (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
                    {
                        p_xcon_opportunities[*p_actual_entries].service_ref.original_network_id =
                                                                    null_network_id;
                        p_xcon_opportunities[*p_actual_entries].service_ref.transport_stream_id =
                                                                    null_ts_id;
                        p_xcon_opportunities[*p_actual_entries].service_ref.service_id = 0u;
                    }
                    else
                    {
                        if (XSTATUS_OK != XMW_LOCATOR_ReadEvent(&pcc->src_cfg,
                                                            &is_eventid_valid,
                                                            &mw_event_ref))
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                                          "XMW_LOCATOR_ReadEvent() failed"));
                        }

                        p_xcon_opportunities[*p_actual_entries].service_ref.original_network_id =
                                                                    mw_event_ref.original_network_id;
                        p_xcon_opportunities[*p_actual_entries].service_ref.transport_stream_id =
                                                                    mw_event_ref.transport_stream_id;
                        p_xcon_opportunities[*p_actual_entries].service_ref.service_id =
                                                                    mw_event_ref.service_id;
                    }

                    (*p_actual_entries)++;
                }

                pcc = XCListIteratorGetNext(&xcon_iter);
            }
        }

        (void)XCFreeLock();
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_XCON_RESMON_GetOpportunities",
                          "SCD connection is in suspended state so skip fetching opportunities"));
    }
    return status;
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_CheckResources
 ****************************************************************************/
void SVM_XCON_RESMON_CheckResources(XCONNECTION new_xcon)
{
    USHORT slot;
    CORE_CONNECTION *new_pcc;

    if (OK != XCGetCoreConnection(new_xcon, &new_pcc))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_CheckResources",
                          "XCGetCoreConnection(%u) failed", new_xcon));
        return;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SVM_XCON_RESMON_CheckResources",
                      "XCON %u: type %d Checking for Resources",
                      new_pcc->xconnection, new_pcc->conn_type));

    (void)XCGetLock();

    /* Pseudo xconnections (see pseudo_xconn.c and dummy_cons.c) do not use DEMUX or
       FRONTEND PRODUCER resources so no need to check further */
    if (FALSE == ResmonIsPseudoXconType(new_pcc->conn_type))
    {
        ResmonMarkExpectedReleaseXcons(new_pcc);

        /* If new XCON is on same transport stream as RUNNING SCD, then try to share
           TUNER and DEMUX devices with existing monitored SCD */
        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
            {
                ResmonCheckShareOfNewXconAndMonitorXcon(new_pcc, &f_resmon_entries[slot]);
            }
        }

        ResmonCheckIfMonitorXconNeedRelease(new_pcc);

        /* If new xcon is monitored xcon type, set state to HOLDING_RESOURCES.
         * CheckResources is called just before allocating resources. But since
         * we only support fully shared (both tuner and demux) monitor xcons,
         * the resource allocation will be successful immediately. So we mark
         * as soon as xcon created so that it is considered as candidate for
         * release even if Connected not yet received due to delayed PMT. */
        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if ((f_resmon_entries[slot].monitor_state != E_RESMON_STATE_NOT_IN_USE) &&
                (new_pcc->conn_type == f_resmon_entries[slot].xcon_type))
            {
                if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY)
                {
                    ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_HOLDING_RESOURCES);
                    f_resmon_entries[slot].xconnection = new_xcon;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_XCON_RESMON_CheckResources",
                                      "RESMON_HANDLE 0x%X: XCON %u CheckResources not expected at state %s",
                                      f_resmon_entries[slot].resmon_handle, new_xcon,
                                      ResmonMonitorStateToString(f_resmon_entries[slot].monitor_state)));
                }
            }
        }
    }

    (void)XCFreeLock();
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_AnyMonitorXconReleasing
 ****************************************************************************/
BOOLEAN SVM_XCON_RESMON_AnyMonitorXconReleasing(void)
{
    USHORT slot;
    BOOLEAN monitor_xcon_releasing = FALSE;

    (void)XCGetLock();

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE)
        {
            XCON_RESMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                             "SVM_XCON_RESMON_AnyMonitorXconReleasing",
                             "RESMON_HANDLE 0x%X: monitor xcon %u is in releasing state",
                             f_resmon_entries[slot].resmon_handle,
                             f_resmon_entries[slot].xconnection));
            monitor_xcon_releasing = TRUE;
            break;
        }
    }

    (void)XCFreeLock();

    return monitor_xcon_releasing;
}

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_Connected
 *  Description     : Notification of new xconnection configured
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS SVM_XCON_RESMON_Notify_Connected(XCONNECTION          connection,
                                        XCONN_CONNECT_RESULT reason)
{
    STATUS status = OK;
    CORE_CONNECTION* pcc = NULL;
    USHORT slot = 0u;

    /* If it is a resource failure error reason - XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE,
       then reset the fsm state to E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY */
    if (reason == XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE)
    {
        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (connection == f_resmon_entries[slot].xconnection)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Connected",
                                  "XCONN %u with type %d connected with result %d, hence resetting the resmon state to Resource Available",
                                  connection, f_resmon_entries[slot].xcon_type, reason));
                ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY);
            }
        }
        return OK;
    }

    if (XCGetCoreConnection(connection, &pcc) != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Connected",
                          "XCGetCoreConnection(%u) failed", connection));
        return NOT_OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Connected",
                      "XCONN %u with type %d connected with result %d",
                      connection, pcc->conn_type, reason));

    (void)XCGetLock();

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        /* Pseudo xconnections (see pseudo_xconn.c and dummy_cons.c) do not use DEMUX or
           FRONTEND PRODUCER resources so no need to check for resources */

        /* If expected_to_release is FALSE, no need to release monitor xcon */
        if ((FALSE == ResmonIsPseudoXconType(pcc->conn_type)) &&
            (reason == XCONN_CONNECT_RESULT_WARN_PENDING) &&
            (FALSE == pcc->expected_to_release))
        {
            ResmonCheckIfMonitorXconNeedRelease(pcc);
        }

        /* If the monitored xcon type is configured, resources are acquired */
        if ((f_resmon_entries[slot].monitor_state != E_RESMON_STATE_NOT_IN_USE) &&
            (pcc->conn_type == f_resmon_entries[slot].xcon_type))
        {
            if ((f_resmon_entries[slot].monitor_state == E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY) ||
                (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES))
            {
                ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_HOLDING_RESOURCES);
                f_resmon_entries[slot].xconnection = connection;
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Connected",
                                  "RESMON_HANDLE 0x%X: XCON %u connected notification not expected at state %s",
                                  f_resmon_entries[slot].resmon_handle, connection,
                                  ResmonMonitorStateToString(f_resmon_entries[slot].monitor_state)));
            }
        }
    }

    (void)XCFreeLock();

    /* NULL CONSUMER does not have RUNNING state so check once CONNECTED */
    if ((pcc->conn_type == XCONNTYPE_NULL_CONSUMER) && (reason == XCONN_CONNECT_RESULT_OKAY))
    {
        ResmonReCheckResourceAvailability();
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_Running
 *  Description     : Notification of xconnection enters into running state
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS SVM_XCON_RESMON_Notify_Running(XCONNECTION      connection,
                                      XCONN_RUN_RESULT reason)
{
    STATUS status = OK;
    CORE_CONNECTION* pcc;

    if (XCGetCoreConnection(connection, &pcc) != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Running",
                          "XCGetCoreConnection(%u) failed", connection));
        return NOT_OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Running",
                      "XCONN %u with type %d running with result %d",
                      connection, pcc->conn_type, reason));

    if (reason == XCONN_RUN_RESULT_OKAY)
    {
        ResmonReCheckResourceAvailability();
    }

#ifdef FEATURE_DAI_SDK
    /*Notify about scd xconnection state to svmldai*/
    if(pcc->conn_type == XCONNTYPE_LDAI_SCD)
    {
        SVM_LDAI_UpdateSCDConnectionState(connection,SVM_LDAI_SCD_CONNECTION_RUNNING);
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_Stopped
 *  Description     : Notification of xconnection stopped
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS SVM_XCON_RESMON_Notify_Stopped(XCONNECTION       connection,
                                      XCONN_STOP_RESULT reason)
{
    STATUS status;
    XCONNTYPE conn_type;

    status = XCGetXconnType(connection, &conn_type);
    if (OK != status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Stopped",
                          "XCGetXconnType(%u) failed", connection));
    }

#ifdef FEATURE_DAI_SDK
    /*Notify about scd xconnection state to svmldai*/
    else if(conn_type == XCONNTYPE_LDAI_SCD)
    {
        SVM_LDAI_UpdateSCDConnectionState(connection,SVM_LDAI_SCD_CONNECTION_STOPPED);
    }
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Stopped",
                      "XCONN %u with type %d stopped with result %d",
                      connection, conn_type, reason));
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_Disconnected
 *  Description     : Notification of xconnection disconnected
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS SVM_XCON_RESMON_Notify_Disconnected(XCONNECTION             connection,
                                           XCONN_DISCONNECT_RESULT reason)
{
    USHORT slot;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Disconnected",
                      "XCONN %u disconnected with result %d",
                      connection, reason));

    (void)XCGetLock();

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
#ifdef FEATURE_DAI_SDK
        if((f_resmon_entries[slot].xconnection == connection) && (f_resmon_entries[slot].xcon_type == XCONNTYPE_LDAI_SCD))
        {
            SVM_LDAI_UpdateSCDConnectionState(connection,SVM_LDAI_SCD_CONNECTION_DESTROYED);
        }
#endif

        /* It is the responsibility of client to remove monitor before releasing the
         * resources if it is not releasing resources due to release instruction */
        if ((f_resmon_entries[slot].monitor_state == E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE) &&
            (f_resmon_entries[slot].xconnection == connection))
        {
            ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY);
            f_resmon_entries[slot].xconnection = XCONNECTION_INVALID;

#ifndef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
            ResmonCheckIfResAvailForMonitorEntry (&f_resmon_entries[slot]);
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */

            /* If f_p_suspend_sync_sem is valid, then SVM_XCON_RESMON_Suspend()
             * waiting on semaphore until monitored xconn destroyed. So post the semaphore*/
            if( NULL != f_p_suspend_sync_sem )
            {
                OSSemPost(f_p_suspend_sync_sem);
            }
        }

        /* If SCD disconnected without our instruction, then go back to wait for resources
         * but we deliberately avoid checking for resources immediately to avoid repeated
         * create/destroy cycle in case something goes wrong. Ideally if something goes wrong,
         * client should RemoveMonitor, then destroy the xconnection, backoff for some time
         *  and AddMonitor to retry after that */
        if ((f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES) &&
            (f_resmon_entries[slot].xconnection == connection))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_Disconnected",
                              "Monitored XCONN %u disconnected with result %d without release instruction",
                              connection, reason));
            ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY);
            f_resmon_entries[slot].xconnection = XCONNECTION_INVALID;
        }
    }

    /* Check if releasing any monitored xcon allows pending xcons */
    ResmonCheckResourcesForPendingXcons();

    (void)XCFreeLock();

    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_ServiceChange
 *  Description     : For Zapper STB, When channel zap happens, psclite invokes
 *                    CORE_SelectAVService on the existing LIVE xconnection.
 *                    So we use this notification to release any monitored xcon
 *                    sharing frontend with the LIVE xcon.
 *
 *  Parameters[in]  : connection - xconnection on which service is changed
 *  Parameters[in]  : service_change_status - destroyed or created
 *  Parameters[in]  : conn_type - xconn type
 *
 ******************************************************************************/
void SVM_XCON_RESMON_Notify_ServiceChange(XCONNECTION connection,
                                          UBYTE       service_change_status,
                                          XCONNTYPE   conn_type)
{
    USHORT slot;
    CORE_CONNECTION *resmon_pcc;
    CORE_CONNECTION *new_pcc;
    XBOOL is_same_ts;
    SVM_XCON_RESMON_EVENT resmon_event;

    XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_ServiceChange",
                     "XCONN %u: type %d, service_change_status %u",
                     connection, conn_type, service_change_status));

    if (XCGetCoreConnection(connection, &new_pcc) != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "SVM_XCON_RESMON_Notify_ServiceChange",
                          "XCGetCoreConnection(%u) failed",
                          connection));
        return;
    }

    /* If LIVE service and any monitored xcon on the same frontend are on different transport
       stream after service change, then we need to release the monitored xconnection */
    if ((conn_type == XCONNTYPE_LIVE_VIEWING) && (service_change_status == OK))
    {
        (void)XCGetLock();

        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
            {
                if (XCGetCoreConnection(f_resmon_entries[slot].xconnection, &resmon_pcc) != OK)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                      "SVM_XCON_RESMON_Notify_ServiceChange",
                                      "XCGetCoreConnection(%u) failed",
                                      f_resmon_entries[slot].xconnection));
                    continue;
                }

                if ((new_pcc->pprod != NULL) &&
                    (resmon_pcc->pprod != NULL) &&
                    (new_pcc->pprod == resmon_pcc->pprod))
                {
                    if ((XMW_LOCATOR_IsSameTransportStream(&resmon_pcc->src_cfg.type.event,
                                                           &new_pcc->src_cfg.type.event,
                                                           &is_same_ts) == XSTATUS_OK) &&
                        (is_same_ts == XTRUE))
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                          "SVM_XCON_RESMON_Notify_ServiceChange",
                                          "RESMON_HANDLE 0x%X: shared xcon %u changing to same TS service",
                                          f_resmon_entries[slot].resmon_handle, connection));
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                          "SVM_XCON_RESMON_Notify_ServiceChange",
                                          "RESMON_HANDLE 0x%X: shared xcon %u switching TS so releasing monitored xcon %u",
                                          f_resmon_entries[slot].resmon_handle, connection,
                                          f_resmon_entries[slot].xconnection));

                        ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE);

                        resmon_pcc->expected_to_release = TRUE;

                        resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;
                        resmon_event.payload.xconnection = f_resmon_entries[slot].xconnection;
                        f_resmon_entries[slot].event_listener(f_resmon_entries[slot].resmon_handle,
                                                              &resmon_event);
                    }
                }
            }
        }

        (void)XCFreeLock();
    }
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_Notify_NullConsumerTsIdSet
 ****************************************************************************/
void SVM_XCON_RESMON_Notify_NullConsumerTsIdSet(void)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_NullConsumerTsIdSet",
                      "NULL_CONSUMER updated re-check resource sharing opportunities"));
    ResmonReCheckResourceAvailability();
}

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_Notify_ReTune
 ****************************************************************************/
void SVM_XCON_RESMON_Notify_ReTune(XCONNECTION retuned_xcon)
{
    USHORT slot = 0u;
    CORE_CONNECTION *resmon_pcc = NULL;
    CORE_CONNECTION *retuned_pcc = NULL;
    SVM_XCON_RESMON_EVENT resmon_event = {0};

    if (XCGetCoreConnection(retuned_xcon, &retuned_pcc) != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_ReTune",
                          "XCGetCoreConnection(%u) failed",
                          retuned_xcon));
        return;
    }

    XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SVM_XCON_RESMON_Notify_ReTune",
                     "XCONN %u: type %d",
                     retuned_xcon, retuned_pcc->conn_type));

    /* If retuned xcon and any monitored xcon are sharing the same frontend,
       then we need to release the monitored xconnection */
    (void)XCGetLock();

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
        {
            if (XCGetCoreConnection(f_resmon_entries[slot].xconnection, &resmon_pcc) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "SVM_XCON_RESMON_Notify_ReTune",
                                  "XCGetCoreConnection(%u) failed",
                                  f_resmon_entries[slot].xconnection));
                continue;
            }

            if ((retuned_pcc->pprod != NULL) &&
                (resmon_pcc->pprod != NULL) &&
                (retuned_pcc->pprod == resmon_pcc->pprod))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "SVM_XCON_RESMON_Notify_ReTune",
                                  "RESMON_HANDLE 0x%X: shared XCON %u retuning so releasing monitored XCON %u",
                                  f_resmon_entries[slot].resmon_handle, retuned_xcon,
                                  f_resmon_entries[slot].xconnection));

                ResmonMonitorFsmSetState(&f_resmon_entries[slot],
                                         E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE);

                resmon_pcc->expected_to_release = TRUE;

                resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;
                resmon_event.payload.xconnection = f_resmon_entries[slot].xconnection;
                f_resmon_entries[slot].event_listener(f_resmon_entries[slot].resmon_handle,
                                                      &resmon_event);
            }
        }
    }

    (void)XCFreeLock();
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */
static SVM_XCON_RESMON_ENTRY* ResmonGetEntryByMonitorHandle(SVM_XCON_RESMON_HANDLE resmon_handle)
{
    SVM_XCON_RESMON_ENTRY *p_entry = NULL;
    USHORT slot;

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        if (f_resmon_entries[slot].resmon_handle == resmon_handle)
        {
            p_entry = &(f_resmon_entries[slot]);
            break;
        }
    }

    return p_entry;
}

static BOOLEAN ResmonIsMonitorSupportedForXconType(XCONNTYPE xcon_type)
{
    switch (xcon_type)
    {
        case XCONNTYPE_LDAI_SCD:
            return TRUE;

        default:
            return FALSE;
    }
}

static BOOLEAN ResmonIsDisplayXconType(XCONNTYPE xcon_type)
{
    switch (xcon_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_PLAYBACK:
        case XCONNTYPE_VOD_PLAYBACK:
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            return TRUE;

        default:
            return FALSE;
    }
}

static BOOLEAN ResmonIsPseudoXconType(XCONNTYPE xcon_type)
{
    switch (xcon_type)
    {
        case XCONNTYPE_TRANSFER_TO_NETWORK:
            return TRUE;

        default:
            return FALSE;
    }
}

static BOOLEAN ResmonIsAnyTsMonitor(SERVICE_REF *p_service_ref)
{
    if ((p_service_ref->original_network_id == SVM_XCON_RESMON_ONID_ANY) &&
        (p_service_ref->transport_stream_id == SVM_XCON_RESMON_TSID_ANY))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static void ResmonGetConsCoreDevType(XCONNTYPE xcon_type,
                                     CORE_DEVICE_TYPE *p_cons_core_type)
{
    switch (xcon_type)
    {
        case XCONNTYPE_LDAI_SCD:
            *p_cons_core_type = DEVICE_TYPE_PESFILTER_CONSUMER;
            break;

        case XCONNTYPE_LIVE_VIEWING:
#ifdef FEATURE_SWTSP /* CORE needs to allocate RECORD DEMUX for SWTSP LIVE */
            *p_cons_core_type = DEVICE_TYPE_FILE;
#else
            *p_cons_core_type = DEVICE_TYPE_DECODER;
#endif
            break;

        case XCONNTYPE_PLAYBACK:
        case XCONNTYPE_VOD_PLAYBACK:
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            *p_cons_core_type = DEVICE_TYPE_DECODER;
            break;

        /* For transcoding also, we need a DEMUX which can connect to DECODER */
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            *p_cons_core_type = DEVICE_TYPE_DECODER;
            break;

        case XCONNTYPE_LIVE_PAUSE_RECORD:
        case XCONNTYPE_SCHEDULED_RECORD:
            *p_cons_core_type = DEVICE_TYPE_FILE;
            break;

        case XCONNTYPE_NULL_CONSUMER:
        case XCONNTYPE_TUNING_MONITORING:
        case XCONNTYPE_SERVICE_GROUP_DISCOVERY:
            *p_cons_core_type = DEVICE_TYPE_NULL_CONSUMER;
            break;

        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            *p_cons_core_type = DEVICE_TYPE_NETWORK_CONSUMER;
            break;

        case XCONNTYPE_TRANSFER_TO_NETWORK:
            *p_cons_core_type = DEVICE_TYPE_NETWORK_CONSUMER;
            break;

        default:
            XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ResmonGetConsCoreDevType",
                              "consumer type mapping not done for xcon type %d !!!", xcon_type));
            *p_cons_core_type = DEVICE_TYPE_INVALID;
            break;
    }
}

static void ResmonGetProdCoreDevType(XCONNTYPE xcon_type,
                                     CORE_DEVICE_TYPE *p_prod_core_devtype,
                                     ULONG *p_prod_sub_type,
                                     PRODUCER_DEV_TYPE *p_prod_hdi_type)
{
    switch (xcon_type)
    {
        case XCONNTYPE_LDAI_SCD:
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_LIVE_PAUSE_RECORD:
        case XCONNTYPE_SCHEDULED_RECORD:
        case XCONNTYPE_NULL_CONSUMER:
        case XCONNTYPE_TUNING_MONITORING:
        case XCONNTYPE_SERVICE_GROUP_DISCOVERY:
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            /* RESMON currently only support satellite frontend projects */
            *p_prod_core_devtype = DEVICE_TYPE_TUNER;
            *p_prod_sub_type = (ULONG)DEVICE_TUNER_SAT;
            *p_prod_hdi_type = PDT_SATFRONTEND;
            break;

        case XCONNTYPE_PLAYBACK:
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        case XCONNTYPE_TRANSFER_TO_NETWORK:
        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            *p_prod_core_devtype = DEVICE_TYPE_FILE;
            *p_prod_sub_type = (ULONG)DEVICE_FILE_PLAYBACK;
            *p_prod_hdi_type = PDT_FILE;
            break;

        /* source locator is XLOCATOR_TYPE_IP_PROGRAM_URI */
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            *p_prod_core_devtype = DEVICE_TYPE_NW_PRODUCER;
            *p_prod_sub_type = (ULONG)DEVICE_NW_PROD_MEMORY;
            *p_prod_hdi_type = PDT_MEMORYFRONTEND;
            break;

        case XCONNTYPE_VOD_PLAYBACK:
            *p_prod_core_devtype = DEVICE_TYPE_NW_PRODUCER;
            *p_prod_sub_type = (ULONG)DEVICE_NW_PROD_IP;
            *p_prod_hdi_type = PDT_IPFRONTEND;
            break;

        default:
            XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ResmonGetProdCoreDevType",
                              "producer type mapping not done for xcon type %d !!!", xcon_type));
            *p_prod_core_devtype = DEVICE_TYPE_INVALID;
            *p_prod_hdi_type = PDT_UNSPECIFIED;
            break;
    }
}

static BOOLEAN ResmonCanDemuxConnectToCoreConsType(XC_DEMUX *p_demux,
                                                   CORE_DEVICE_TYPE core_cons_type)
{
    USHORT cons_no;
    BOOLEAN can_connect = FALSE;

    if (NULL != p_demux)
    {
        /* Check if the DEMUX can connect to given consumer type */
        for(cons_no = 0; cons_no < MAX_CONSUMERS; cons_no++)
        {
            if(p_demux->demux_link.cons_devices[cons_no] != NULL)
            {
#ifdef ENABLE_VERBOSE_DEBUG_LOGS
                XCON_RESMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                 "ResmonCanDemuxConnectToCoreConsType",
                                 "DEMUX %p: demux_link CONSUMER %p has type %d, required_type %d",
                                 p_demux, p_demux->demux_link.cons_devices[cons_no],
                                 p_demux->demux_link.cons_devices[cons_no]->dev_type,
                                 core_cons_type));
#endif

                if (p_demux->demux_link.cons_devices[cons_no]->dev_type == core_cons_type)
                {
                    can_connect = TRUE;
                    break;
                }
            }
        }
    }

    return can_connect;
}

static BOOLEAN ResmonIsResourceSharingAllowed(SVM_XCON_RESMON_ENTRY *p_resmon_entry,
                                              CORE_CONNECTION *pcc)
{
    XUCHAR src_loc_type;
    MW_EVENT_REF mw_event_ref;
    XBOOL is_eventid_valid;
    BOOLEAN is_sharing_allowed = FALSE;
    CORE_DEVICE_TYPE cons_core_devtype;
    CORE_DEVICE_TYPE prod_core_devtype;
    ULONG prod_sub_type;
    PRODUCER_DEV_TYPE prod_hdi_type;
    PRODUCER_DEV_TYPE dev_type = PDT_UNSPECIFIED;

    XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonIsResourceSharingAllowed",
                     "XCON %u: type %d, state %d, service_status %d",
                     pcc->xconnection, pcc->conn_type, pcc->state,
                     pcc->service_state.status));

    if (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
    {
        /* NULL_CONSUMER in established state with known ONID and TSID can be used
           as opportunity to start SCD xconnection by sharing */
        if ((pcc->state >= XC_ESTABLISHED) &&
            (null_ts_id != 0u) && (null_network_id != 0u))
        {
            if ((TRUE == ResmonIsAnyTsMonitor(&(p_resmon_entry->service_ref))) ||
                ((p_resmon_entry->service_ref.original_network_id == null_network_id)
                  && (p_resmon_entry->service_ref.transport_stream_id == null_ts_id)))
            {
                is_sharing_allowed = TRUE;
            }
        }
    }
    else
    {
        /* For other xcon types, we only support sharing with RUNNING connections to avoid
            xconnections in signal lost state and record xconnections in pre tune time */
        if ((pcc->state > XC_ESTABLISHED) &&
            (ResmonIsDemuxShareSupportedForXconTypes(pcc->conn_type, p_resmon_entry->xcon_type)))
        {
            XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &dev_type);

            /* Resource sharing allowed only for Satellite frontend connection */
            if (dev_type == PDT_SATFRONTEND)
            {
                if (XSTATUS_OK != XMW_LOCATOR_GetType(&pcc->src_cfg, &src_loc_type))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonIsResourceSharingAllowed",
                                      "XMW_LOCATOR_GetType() failed"));
                }
                else if (src_loc_type != XLOCATOR_TYPE_EVENT_DVB_SI)
                {
                    XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonIsResourceSharingAllowed",
                                     "src_loc_type 0x%X is not suitable", src_loc_type));
                }
                else if (XSTATUS_OK != XMW_LOCATOR_ReadEvent(&pcc->src_cfg,
                                                             &is_eventid_valid,
                                                             &mw_event_ref))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonIsResourceSharingAllowed",
                                      "XMW_LOCATOR_ReadEvent() failed"));
                }
                else
                {
                    if ((TRUE == ResmonIsAnyTsMonitor(&(p_resmon_entry->service_ref))) ||
                        ((p_resmon_entry->service_ref.original_network_id == mw_event_ref.original_network_id)
                          && (p_resmon_entry->service_ref.transport_stream_id == mw_event_ref.transport_stream_id)))
                    {
                        is_sharing_allowed = TRUE;
                    }
                }
            }
        }
    }

    if (is_sharing_allowed == TRUE)
    {
        ResmonGetConsCoreDevType(p_resmon_entry->xcon_type, &cons_core_devtype);
        ResmonGetProdCoreDevType(p_resmon_entry->xcon_type, &prod_core_devtype, &prod_sub_type, &prod_hdi_type);

        /* Check if PRODUCER and DEMUX are suitable */
        if ((pcc->pprod->prod_device.dev_type != prod_core_devtype) ||
            (pcc->pprod->prod_device.dev_sub_type != prod_sub_type) ||
            (ResmonCanDemuxConnectToCoreConsType(pcc->pdemux, cons_core_devtype) == FALSE))
        {
            is_sharing_allowed = FALSE;
        }
    }

    return is_sharing_allowed;
}

static void ResmonReCheckResourceAvailability(void)
{
    USHORT slot;

    (void)XCGetLock();

    for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
    {
        if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY)
        {
            ResmonCheckIfResAvailForMonitorEntry(&f_resmon_entries[slot]);
        }
    }

    (void)XCFreeLock();
}

static void ResmonCheckIfResAvailForMonitorEntry(SVM_XCON_RESMON_ENTRY *p_resmon_entry)
{
    SVM_XCON_LIST_ITERATOR xcon_iter;
    CORE_CONNECTION *pcc;
    SVM_XCON_RESMON_EVENT resmon_event;
    BOOLEAN resources_available = FALSE;

    /* If client has requested for shared resources, try to share with existing xcons */
    if ((p_resmon_entry->strategy & SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED) != 0u)
    {
        (void)XCGetLock();

        XCListGetIterator(&xcon_iter);

        pcc = XCListIteratorGetNext(&xcon_iter);
        while (pcc != NULL)
        {
            if (FALSE == pcc->expected_to_release)
            {
                XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonCheckIfResAvailForMonitorEntry",
                                 "RESMON_HANDLE 0x%X: checking sharing with xcon %u",
                                 p_resmon_entry->resmon_handle, pcc->xconnection));

                if (ResmonIsResourceSharingAllowed(p_resmon_entry, pcc))
                {
                    resources_available = TRUE;
                    break;
                }
            }

            pcc = XCListIteratorGetNext(&xcon_iter);
        }

        (void)XCFreeLock();
    }

    /* If resources are available, notify client to try */
    if ((TRUE == resources_available) && (f_is_suspended == FALSE))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ResmonCheckIfResAvailForMonitorEntry",
                          "RESMON_HANDLE 0x%X: Notify OPPORTUNITIES_UPDATED event to client",
                          p_resmon_entry->resmon_handle));

        resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED;
        p_resmon_entry->event_listener(p_resmon_entry->resmon_handle,
                                       &resmon_event);
    }
}

static BOOLEAN ResmonIsGlobalSiTblXconType(CORE_CONNECTION *new_pcc)
{
    switch (new_pcc->conn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_SCHEDULED_RECORD:
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            return TRUE;

        default:
            return FALSE;
    }
}

static SVM_RESMON_RESALLOC_ENTRY* ResmonBuildCurrentXconResAllocList(CORE_CONNECTION *new_pcc)
{
    CORE_CONNECTION *pcc;
    SVM_XCON_LIST_ITERATOR xcon_iter;
    SVM_RESMON_RESALLOC_ENTRY* p_new_entry = NULL;

    (void)XCGetLock();

    XCListGetIterator(&xcon_iter);

    pcc = XCListIteratorGetNext(&xcon_iter);
    while (pcc != NULL)
    {
        XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonBuildCurrentXconResAllocList",
                         "XCON %u: type %d, pprod %p, pdemux %p, pcons %p, expect_release %d",
                         pcc->xconnection, pcc->conn_type,
                         pcc->pprod, pcc->pdemux, pcc->pcons,
                         pcc->expected_to_release));

        if (FALSE == pcc->expected_to_release)
        {
#ifndef COMMON_XCONNECTION_ENHANCEMENT
            /* If the new xcon being configured can act as global/common SI tables xcon,
             * then xconn.c will release the NULL_CONSUMER to allow new xcon if required.
             * So we do not consider NULL_CONSUMER when checking if monitored xcon needs
             * to be released to allow the new xcon.
             * In enhanced NULL_CONSUMER projects (COMMON_XCONNECTION_ENHANCEMENT defined),
             * NULL_CONSUMER will only yield if there is no resource so we must yield the
             * monitored xconnection first if it will allow new xcon. */
            if ((XCONNTYPE_NULL_CONSUMER == pcc->conn_type) &&
                (TRUE == ResmonIsGlobalSiTblXconType(new_pcc)))
            {
                XCON_RESMON_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ResmonBuildCurrentXconResAllocList",
                                 "Skipping NULL_CONSUMER xcon %u since new xcon %u can be used for global/common SI tables",
                                 pcc->xconnection, pcc->conn_type,
                                 pcc->pprod, pcc->pdemux, pcc->pcons,
                                 pcc->expected_to_release));
            }
            else
#endif /* !COMMON_XCONNECTION_ENHANCEMENT */
            {
                f_resmon_alloc_entry[f_used_alloc_entries].pcc = pcc;
                f_resmon_alloc_entry[f_used_alloc_entries].pprod = pcc->pprod;
                f_resmon_alloc_entry[f_used_alloc_entries].pdemux = pcc->pdemux;

                if (new_pcc == pcc)
                {
                    p_new_entry = &(f_resmon_alloc_entry[f_used_alloc_entries]);
                }

                f_used_alloc_entries++;
            }
        }

        pcc = XCListIteratorGetNext(&xcon_iter);
    }

    (void)XCFreeLock();

    return p_new_entry;
}

static BOOLEAN ResmonIsDemuxInUse(XC_DEMUX* pdemux)
{
    USHORT idx;
    BOOLEAN in_use = FALSE;

    for (idx = 0u; idx < f_used_alloc_entries; idx++)
    {
        if ((f_resmon_alloc_entry[idx].pcc != NULL) &&
            (f_resmon_alloc_entry[idx].pdemux == pdemux))
        {
            in_use = TRUE;
            break;
        }
    }

    return in_use;
}

static BOOLEAN ResmonIsProdInUse(XC_PRODUCER* pprod)
{
    USHORT idx;
    BOOLEAN in_use = FALSE;

    for (idx = 0u; idx < f_used_alloc_entries; idx++)
    {
        if ((f_resmon_alloc_entry[idx].pcc != NULL) &&
            (f_resmon_alloc_entry[idx].pprod == pprod))
        {
            in_use = TRUE;
            break;
        }
    }

    return in_use;
}

static BOOLEAN ResmonIsDemuxShareSupportedForXconTypes(XCONNTYPE xcon1_type,
                                                       XCONNTYPE xcon2_type)
{
    BOOLEAN can_share = FALSE;

    switch (xcon1_type)
    {
        /* SCD can share demux with any user TUNER connection with no restrictions */
        case XCONNTYPE_LDAI_SCD:
            if ((xcon2_type == XCONNTYPE_LIVE_VIEWING) ||
                (xcon2_type == XCONNTYPE_SCHEDULED_RECORD) ||
                (xcon2_type == XCONNTYPE_NULL_CONSUMER) ||
                (xcon2_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
                (xcon2_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))
            {
                can_share = TRUE;
            }
            break;

        /* LIVE and RECORD donot share a DEMUX since we cannot attach video
           and audio tpidfilter to both REMUX and ELEMENTARYFILTER */
        case XCONNTYPE_LIVE_VIEWING:
            if (xcon2_type == XCONNTYPE_LDAI_SCD)
            {
                can_share = TRUE;
            }
            break;

        /* SCD is allowed to share DEMUX with NULL CONSUMER */
        case XCONNTYPE_NULL_CONSUMER:
            if (xcon2_type == XCONNTYPE_LDAI_SCD)
            {
                can_share = TRUE;
            }
            break;

        /* On MediaGateway platforms, LIVE_TO_VERTICAL can share DEMUX with RECORD */
        case XCONNTYPE_SCHEDULED_RECORD:
            if ((xcon2_type == XCONNTYPE_LDAI_SCD) ||
                (xcon2_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE))
            {
                can_share = TRUE;
            }
            break;

        default:
            break;
    }

    return can_share;
}

static STATUS ResmonAllocResourceForEntry(SVM_RESMON_RESALLOC_ENTRY *p_entry)
{
    STATUS              ret_status = NOT_OK;
    USHORT              demux_idx;
    USHORT              prod_idx;
    CORE_DEVICE_TYPE    cons_core_type;
    CORE_DEVICE_TYPE    prod_core_type;
    ULONG               prod_sub_type;
    PRODUCER_DEV_TYPE   prod_hdi_type;
    CORE_CONNECTION*    share_pcc;
    XC_PRODUCER*        pprod;
    XC_DEMUX*           p_demux;
    DEVICE_NO           num_demuxes;

    ResmonGetConsCoreDevType(p_entry->pcc->conn_type, &cons_core_type);
    ResmonGetProdCoreDevType(p_entry->pcc->conn_type, &prod_core_type, &prod_sub_type, &prod_hdi_type);

    /* If there is PROD and DEMUX sharing with existing xconnection, copy shared prod and demux. */
    if (XCONNECTION_INVALID != p_entry->pcc->existing_xconnection)
    {
        if (XCGetCoreConnection(p_entry->pcc->existing_xconnection, &share_pcc) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonAllocResourceForEntry",
                              "XCGetCoreConnection(%u) failed",
                              p_entry->pcc->existing_xconnection));
            return ret_status;
        }

        if (p_entry->pprod == NULL)
        {
            p_entry->pprod = share_pcc->pprod;
        }

        if ((p_entry->pdemux == NULL)
           && (ResmonIsDemuxShareSupportedForXconTypes(p_entry->pcc->conn_type, share_pcc->conn_type))
#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
            && (share_pcc->conn_type != XCONNTYPE_SCHEDULED_RECORD)
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */
            )
        {
            p_entry->pdemux = share_pcc->pdemux;
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonAllocResourceForEntry",
                          "XCON %u: sharing pprod %p, pdemux %p with existing xcon %u",
                          p_entry->pcc->xconnection, p_entry->pprod, p_entry->pdemux,
                          p_entry->pcc->existing_xconnection));
    }

    RESGetDemuxList(&p_demux, &num_demuxes);

    for(demux_idx = 0u; (demux_idx < num_demuxes) && (ret_status != OK); demux_idx++)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonAllocResourceForEntry",
                         "DEMUX %p: in_use %d, cons_core_type %d, prod_core_type %d, prod_hdi_type %d",
                         &p_demux[demux_idx], ResmonIsDemuxInUse(&p_demux[demux_idx]),
                         cons_core_type, prod_core_type, prod_hdi_type));

        /* If DEMUX already allocated select that else select a free DEMUX */
        if (((NULL != p_entry->pdemux) && (p_entry->pdemux == &p_demux[demux_idx])) ||
            ((NULL == p_entry->pdemux) && (FALSE == ResmonIsDemuxInUse(&p_demux[demux_idx]))))
        {
            if (TRUE == ResmonCanDemuxConnectToCoreConsType(&p_demux[demux_idx], cons_core_type))
            {
                /* Get all the producers of the requested type from the demux link of the given demux */
                for(prod_idx = 0u; prod_idx < MAX_PRODUCERS; prod_idx++)
                {
#ifdef ENABLE_VERBOSE_DEBUG_LOGS
                    XCON_RESMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResmonAllocResourceForEntry",
                                     "Checking PRODUCER %p",
                                     p_demux[demux_idx].demux_link.prod_devices[prod_idx]));
#endif

                    if((p_demux[demux_idx].demux_link.prod_devices[prod_idx] != NULL) &&
                       (p_demux[demux_idx].demux_link.prod_devices[prod_idx]->dev_type == prod_core_type) &&
                       (p_demux[demux_idx].demux_link.prod_devices[prod_idx]->dev_sub_type == prod_sub_type))
                    {
                        pprod = XCGetProdBySrcTypeAndProdNo(&p_entry->pcc->src_cfg, prod_hdi_type,
                                    p_demux[demux_idx].demux_link.prod_devices[prod_idx]->dev_no);

                        XCON_RESMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResmonAllocResourceForEntry",
                                         "PRODUCER %p: in_use %d",
                                         pprod, ResmonIsProdInUse(pprod)));

                        /* If PRODUCER already allocated, select that else select a free PRODUCER */
                        if (((NULL != p_entry->pprod) && (p_entry->pprod == pprod)) ||
                            ((NULL == p_entry->pprod) && (FALSE == ResmonIsProdInUse(pprod))))
                        {
                            p_entry->pprod = pprod;
                            p_entry->pdemux = &p_demux[demux_idx];
                            ret_status = OK;
                            break;
                        }
                    }
                }
            }
        }
    }

    return ret_status;
}

static STATUS ResmonRemoveMonitoredXcon(SVM_XCON_RESMON_ENTRY *p_resmon_entry)
{
    STATUS status = NOT_OK;
    USHORT idx;

    for (idx = 0u; idx < f_used_alloc_entries; idx++)
    {
        if (f_resmon_alloc_entry[idx].pcc->xconnection == p_resmon_entry->xconnection)
        {
            memset(&(f_resmon_alloc_entry[idx]), 0, sizeof(SVM_RESMON_RESALLOC_ENTRY));
            f_resmon_alloc_entry[idx].pcc = NULL;
            f_resmon_alloc_entry[idx].pprod = NULL;
            f_resmon_alloc_entry[idx].pdemux = NULL;
            status = OK;
            break;
        }
    }

    return status;
}

static void ResmonCheckResourcesForPendingXcons(void)
{
    CORE_CONNECTION *pcc;
    SVM_XCON_LIST_ITERATOR xcon_iter;

    (void)XCGetLock();

    XCListGetIterator(&xcon_iter);

    pcc = XCListIteratorGetNext(&xcon_iter);
    while (pcc != NULL)
    {
        /* Pseudo xconnections (see pseudo_xconn.c and dummy_cons.c) do not use DEMUX or
           FRONTEND PRODUCER resources so no need to check for resources */
        if ((FALSE == ResmonIsPseudoXconType(pcc->conn_type)) &&
            (FALSE == pcc->expected_to_release) &&
            (pcc->state == XC_PENDING))
        {
            ResmonCheckIfMonitorXconNeedRelease(pcc);
        }

        pcc = XCListIteratorGetNext(&xcon_iter);
    }

    (void)XCFreeLock();
}

static CORE_CONNECTION* ResmonFindOtherProdSharedPcc(CORE_CONNECTION *pcc)
{
    ULONG idx;
    CORE_CONNECTION *prod_shared_pcc = NULL;

    for (idx = 0; idx < MAX_XCONN_SHARING_PRODUCER; idx++)
    {
        if ((pcc->pprod != NULL)
            && (pcc->pprod->pcc[idx] != NULL)
            && (pcc->pprod->pcc[idx] != pcc)
            && (pcc->pprod->pcc[idx]->expected_to_release == FALSE))
        {
            XCON_RESMON_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResmonFindOtherProdSharedPcc",
                             "XCON %u sharing prod with given xcon %u",
                             pcc->pprod->pcc[idx]->xconnection, pcc->xconnection));

            prod_shared_pcc = pcc->pprod->pcc[idx];

            break;
        }
    }

    return prod_shared_pcc;
}

/*******************************************************************************
 *
 *  Function Name   : ResmonCheckIfMonitorXconNeedRelease
 *  Description     : This function checks if there are enough resources available
 *                    for the given xconnection new_pcc.
 *                    If not available, then it simulates removal of monitored
 *                    xconnection and checks if removal of monitored xconnection
 *                    makes enough resources available for new xcon. If yes, then
 *                    we send NEEDS_RELEASE event to monitor client.
 *
 *                    Note: Caller must acquire XCGetLock before calling this to
 *                    ensure that only one client performs this simulated resource
 *                    check at a time.
 *
 *  Parameters[in]  : CORE_CONNECTION
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
static void ResmonCheckIfMonitorXconNeedRelease(CORE_CONNECTION *new_pcc)
{
    SVM_RESMON_RESALLOC_ENTRY *p_new_entry;
    USHORT slot;
    SVM_XCON_RESMON_EVENT resmon_event;
    CORE_CONNECTION *resmon_pcc;

    memset(f_resmon_alloc_entry, 0, sizeof(f_resmon_alloc_entry));
    f_used_alloc_entries = 0u;

    /* Build list of currently allocated xconnection and its resources */
    p_new_entry = ResmonBuildCurrentXconResAllocList(new_pcc);

    if( NULL == p_new_entry )
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "ResmonCheckIfMonitorXconNeedRelease",
                          "p_new_entry is NULL Ignoring MonitorXconNeedRelease"));
    }
#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
    else if ( ResmonRemuxDeviceNeedToRelease(new_pcc) == TRUE )
    {
        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
            {
                ResmonRemoveMonitoredXcon(&f_resmon_entries[slot]);

                if (OK == ResmonAllocResourceForEntry(p_new_entry))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                      "ResmonCheckIfMonitorXconNeedRelease",
                                      "RESMON_HANDLE 0x%X: releasing monitored XCON %u allows new XCON %u",
                                      f_resmon_entries[slot].resmon_handle,
                                      f_resmon_entries[slot].xconnection,
                                      new_pcc->xconnection));

                    ResmonMonitorFsmSetState(&f_resmon_entries[slot],
                                             E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE);

                    if (XCGetCoreConnection(f_resmon_entries[slot].xconnection, &resmon_pcc) != OK)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                          "ResmonCheckIfMonitorXconNeedRelease",
                                          "XCGetCoreConnection(%u) failed",
                                          f_resmon_entries[slot].xconnection));
                    }
                    else
                    {
                        resmon_pcc->expected_to_release = TRUE;
                    }

                    resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;
                    resmon_event.payload.xconnection = f_resmon_entries[slot].xconnection;
                    f_resmon_entries[slot].event_listener(f_resmon_entries[slot].resmon_handle,
                                                          &resmon_event);
                    break;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                      "ResmonCheckIfMonitorXconNeedRelease",
                                      "RESMON_HANDLE 0x%X: releasing monitored XCON %u does NOT allow new XCON %u",
                                      f_resmon_entries[slot].resmon_handle,
                                      f_resmon_entries[slot].xconnection,
                                      new_pcc->xconnection));
                }
            }
        }
    }
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */
    /* check if resources are available. If not, check if removing any monitored
     * xconnection makes enough resources available */
    else if (OK != ResmonAllocResourceForEntry(p_new_entry))
    {
        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
            {
                ResmonRemoveMonitoredXcon(&f_resmon_entries[slot]);

                /* If SCD xconnection resource allocation fails,
                 * than it removes scd entry and try to allocate resouce for same pcc which is NULL
                 */
                if ((p_new_entry->pcc != NULL) && (OK == ResmonAllocResourceForEntry(p_new_entry)))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                      "ResmonCheckIfMonitorXconNeedRelease",
                                      "RESMON_HANDLE 0x%X: releasing monitored XCON %u allows new XCON %u",
                                      f_resmon_entries[slot].resmon_handle,
                                      f_resmon_entries[slot].xconnection,
                                      new_pcc->xconnection));

                    ResmonMonitorFsmSetState(&f_resmon_entries[slot],
                                             E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE);

                    if (XCGetCoreConnection(f_resmon_entries[slot].xconnection, &resmon_pcc) != OK)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                          "ResmonCheckIfMonitorXconNeedRelease",
                                          "XCGetCoreConnection(%u) failed",
                                          f_resmon_entries[slot].xconnection));
                    }
                    else
                    {
                        resmon_pcc->expected_to_release = TRUE;
                    }

                    resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;
                    resmon_event.payload.xconnection = f_resmon_entries[slot].xconnection;
                    f_resmon_entries[slot].event_listener(f_resmon_entries[slot].resmon_handle,
                                                          &resmon_event);

                    break;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                      "ResmonCheckIfMonitorXconNeedRelease",
                                      "RESMON_HANDLE 0x%X: releasing monitored XCON %u does NOT allow new XCON %u",
                                      f_resmon_entries[slot].resmon_handle,
                                      f_resmon_entries[slot].xconnection,
                                      new_pcc->xconnection));
                }
            }
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                          "ResmonCheckIfMonitorXconNeedRelease",
                          "XCON %u: type %d has Resources available - pprod %p, pdemux %p",
                          new_pcc->xconnection, new_pcc->conn_type,
                          p_new_entry->pprod, p_new_entry->pdemux));
    }
}

static void ResmonMarkExpectedReleaseXcons(CORE_CONNECTION *new_pcc)
{
    CORE_CONNECTION *pcc;
    SVM_XCON_LIST_ITERATOR xcon_iter;
    XSTATUS xstat;
    XBOOL is_same_dest;

    /* Display xcons can be started before previous xcon to the same display
       destination is freed. So mark old xcons as expected to release */
    if (ResmonIsDisplayXconType(new_pcc->conn_type))
    {
        (void)XCGetLock();

        XCListGetIterator(&xcon_iter);

        pcc = XCListIteratorGetNext(&xcon_iter);
        while (pcc != NULL)
        {
            XCON_RESMON_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonMarkExpectedReleaseXcons",
                             "XCON %u: type %d, pprod %p, pdemux %p, pcons %p",
                             pcc->xconnection, pcc->conn_type,
                             pcc->pprod, pcc->pdemux, pcc->pcons));

            if (ResmonIsDisplayXconType(pcc->conn_type))
            {
                if (new_pcc != pcc)
                {
                    xstat = XMW_LOCATOR_IsSame(&pcc->dest_cfg, &new_pcc->dest_cfg,
                                               &is_same_dest);
                    if (XSTATUS_OK != xstat)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonMarkExpectedReleaseXcons",
                                          "XMW_LOCATOR_IsSame() failed for xcon %u and new xcon %u",
                                          pcc->xconnection, new_pcc->xconnection));
                    }
                    else
                    {
                        if (is_same_dest)
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                              "ResmonMarkExpectedReleaseXcons",
                                              "existing XCON %u expected to release since new XCON %u same destination",
                                              pcc->xconnection, new_pcc->xconnection));

                            pcc->expected_to_release = TRUE;
                        }
                    }
                }
            }

            pcc = XCListIteratorGetNext(&xcon_iter);
        }

        (void)XCFreeLock();
    }
}

static BOOLEAN ResmonCanShareDemux(CORE_CONNECTION *new_pcc, XC_DEMUX *p_demux)
{
    ULONG idx;
    /* Assume we can share unless there is a restriction */
    BOOLEAN can_share = TRUE;

    /* new XCON can share the DEMUX only if all the existing XCONs using
       the DEMUX can perform DEMUX sharing with new XCON */
    for (idx = 0; idx < MAX_XCONN_SHARING_DEMUX; idx++)
    {
        if ((p_demux->pcc[idx] != NULL) &&
            (FALSE == ResmonIsDemuxShareSupportedForXconTypes(p_demux->pcc[idx]->conn_type,
                                                              new_pcc->conn_type)))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ResmonCanShareDemux",
                              "XCON %u: type %d cannot share pdemux %p since demux used by xcon %u of type %d",
                              new_pcc->xconnection, new_pcc->conn_type, p_demux,
                              p_demux->pcc[idx]->xconnection, p_demux->pcc[idx]->conn_type));
            can_share = FALSE;
            break;
        }
    }

    return can_share;
}

static void ResmonCheckShareOfNewXconAndMonitorXcon(CORE_CONNECTION *new_pcc,
                                                    SVM_XCON_RESMON_ENTRY *p_resmon_entry)
{
    CORE_CONNECTION *resmon_pcc;
    CORE_CONNECTION *tuner_sharing_pcc;
    XBOOL is_same_ts;
    CORE_CONNECTION *prod_shared_pcc;
    CORE_DEVICE_TYPE cons_core_devtype;
    PRODUCER_DEV_TYPE dev_type = PDT_UNSPECIFIED;

#ifdef AVOID_LIVE_SHARING_OF_SCD_DEMUX
    /* If tuner demux has to switch between DAI and non DAI service,
     * We cannot share the new Live with existing jobs. Live always need to re-create
     * in order to select the demux device between DAI and nonDAI service
     */
    return;
#endif

    /* Monitor XCON can only share if DEMUX sharing supported for xcon types */
    if (FALSE == ResmonIsDemuxShareSupportedForXconTypes(new_pcc->conn_type,
                                                         p_resmon_entry->xcon_type))
    {
        return;
    }

    if (XCGetCoreConnection(p_resmon_entry->xconnection, &resmon_pcc) != OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonCheckShareOfNewXconAndMonitorXcon",
                          "XCGetCoreConnection(%u) failed",
                          p_resmon_entry->xconnection));
        return;
    }

    ResmonGetConsCoreDevType(new_pcc->conn_type, &cons_core_devtype);

    XCGetDeviceTypeFromXLocator(&new_pcc->src_cfg, &dev_type);

    /* Since src_cfg is not set to valid values for NULL xcon, below check will result in
       not same TS flow. This is intentional to ensure that NULL CONSUMER xcon starts with
       a dedicated TUNER and DEMUX resource and not affected by sharing.
       NOTE: Once NULL xcon is established, we do support starting of SCD by sharing with
       the existing NULL CONSUMER xconnection. See ResmonIsResourceSharingAllowed */
    if ((XMW_LOCATOR_IsSameTransportStream(&resmon_pcc->src_cfg.type.event,
                                           &new_pcc->src_cfg.type.event,
                                           &is_same_ts) == XSTATUS_OK) &&
        (is_same_ts == XTRUE) && (dev_type == PDT_SATFRONTEND))
    {
        if (XCONNECTION_INVALID == new_pcc->existing_xconnection)
        {
            /* find if any other xconnection sharing the monitored xcon producer */
            prod_shared_pcc = ResmonFindOtherProdSharedPcc(resmon_pcc);

            /* If another xconnection is using the producer/tuner used by SCD and XTV has
             * not requested to share with that xconnection, then we should not try to
             * share that tuner to ensure XTV allocation is not being broken */
            if (NULL != prod_shared_pcc)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "ResmonCheckShareOfNewXconAndMonitorXcon",
                                  "RESMON_HANDLE 0x%X: another XCON %u sharing prod with resmon "
                                  "xcon %u so new XCON %u cannot share this TUNER",
                                  p_resmon_entry->resmon_handle, prod_shared_pcc->xconnection,
                                  resmon_pcc->xconnection, new_pcc->xconnection));
            }
            /* PRODUCER and DEMUX can be shared, now check if DEMUX is suitable */
            else if (FALSE == ResmonCanDemuxConnectToCoreConsType(resmon_pcc->pdemux,cons_core_devtype))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "ResmonCheckShareOfNewXconAndMonitorXcon",
                                  "RESMON_HANDLE 0x%X: resmon XCON %u demux %p cannot connect "
                                  "to new XCON %u constype %d",
                                  p_resmon_entry->resmon_handle, resmon_pcc->xconnection,
                                  resmon_pcc->pdemux, new_pcc->xconnection, cons_core_devtype));
            }
            else
            {
                /* new LIVE can share tuner with running SCD */
                new_pcc->existing_xconnection = resmon_pcc->xconnection;

                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "ResmonCheckShareOfNewXconAndMonitorXcon",
                                  "Performing internal sharing between existing SCD %u and new LIVE %u",
                                  resmon_pcc->xconnection, new_pcc->xconnection));
            }
        }
        else
        {
            if (XCGetCoreConnection(new_pcc->existing_xconnection, &tuner_sharing_pcc) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ResmonCheckShareOfNewXconAndMonitorXcon",
                                  "XCGetCoreConnection() failed"));
                return;
            }

            /* If the other sharing xconnection signalled by XTV RCM and XPVR is on the same
               DEMUX as SCD and other XCONs already sharing the DEMUX allow new XCON to share,
               then we can allow new XCON to share TUNER and DEMUX with SCD */
            if ((tuner_sharing_pcc->pprod != NULL) &&
                (resmon_pcc->pprod != NULL) &&
                (tuner_sharing_pcc->pprod == resmon_pcc->pprod) &&
                (ResmonCanDemuxConnectToCoreConsType(resmon_pcc->pdemux, cons_core_devtype)) &&
                (ResmonCanShareDemux(new_pcc, resmon_pcc->pdemux)))
            {
                new_pcc->existing_xconnection = resmon_pcc->xconnection;

                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ResmonCheckShareOfNewXconAndMonitorXcon",
                                  "Performing internal sharing between existing SCD %u and new XCON %u",
                                  resmon_pcc->xconnection, new_pcc->xconnection));
            }
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ResmonCheckShareOfNewXconAndMonitorXcon",
                          "RESMON_HANDLE 0x%X: New XCON %u not SameTS as existing SCD %u, so cannot share",
                          p_resmon_entry->resmon_handle,
                          new_pcc->xconnection,
                          resmon_pcc->xconnection));
    }
}

#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
static BOOLEAN ResmonRemuxDeviceNeedToRelease(CORE_CONNECTION *new_pcc)
{
    STATUS                 status = OK;
    CORE_CONNECTION        *pcc;
    SVM_XCON_LIST_ITERATOR xcon_iter;
    BOOLEAN                release_needed = FALSE;
    XCONNTYPE              shared_conn_type = XCONNTYPE_INVALID;

    /* When playback xconnection initiated from DAI Live service, SCD is share
     * live remux, so there is no physical device attached.  SCD job which is
     * shared with live won't stop, so we need to stop and destroy scd
     * xconnection when previous SCD shared with Live
     */
    if (XCONNTYPE_PLAYBACK == new_pcc->conn_type)
    {
        (void)XCGetLock();

        XCListGetIterator(&xcon_iter);

        pcc = XCListIteratorGetNext(&xcon_iter);
        while (pcc != NULL)
        {
            if (XCONNTYPE_LDAI_SCD == pcc->conn_type)
            {
               status = XCGetXconnType (pcc->existing_xconnection, &shared_conn_type);
               if (OK == status)
               {
                    if (XCONNTYPE_LIVE_VIEWING == shared_conn_type)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                          "ResmonRemuxDeviceNeedToRelease",
                                          "existing XCON %u expected to release since new XCON %u uses remux commonly",
                                          pcc->xconnection, new_pcc->xconnection));

                        release_needed = TRUE;
                    }
                }
                else
                {
                    /* when scd alone running without its sharing xconn, it
                     * might be the previous live shared, so we need to release
                     * it before playback
                     */
                    release_needed = TRUE;
                }
            }

            pcc = XCListIteratorGetNext(&xcon_iter);
        }

        (void)XCFreeLock();
    }

    return release_needed;
}
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */

static void ResmonMonitorFsmSetState(SVM_XCON_RESMON_ENTRY *p_resmon_entry,
                                     E_RESMON_STATE new_state)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ResmonMonitorFsmSetState",
                      "RESMON_HANDLE 0x%X: Changing monitor state from %s to %s",
                      p_resmon_entry->resmon_handle,
                      ResmonMonitorStateToString(p_resmon_entry->monitor_state),
                      ResmonMonitorStateToString(new_state)));

    p_resmon_entry->monitor_state = new_state;
}

static char* ResmonMonitorStateToString(E_RESMON_STATE monitor_state)
{
    switch (monitor_state)
    {
        case E_RESMON_STATE_NOT_IN_USE:
            return "NOT_IN_USE";
        case E_RESMON_STATE_MONITORING_RESOURCE_AVAILABILITY:
            return "MONITORING_RESOURCE_AVAILABILITY";
        case E_RESMON_STATE_HOLDING_RESOURCES:
            return "HOLDING_RESOURCES";
        case E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE:
            return "WAIT_FOR_RES_RELEASE";
        case E_RESMON_STATE_LAST:
            return "LAST";
        default:
            return "UNKNOWN";
    }
}

/*******************************************************************************
 *
 * Function Name   : SVM_XCON_RESMON_Suspend
 * Description     : While going to passive standby NULL connection
 *                   gets terminated but scd didnt get stop
 *                   So we use this notification to release any monitored xcon
 *                   sharing frontend with the NULL xcon.
 *
 *******************************************************************************/
void SVM_XCON_RESMON_Suspend (void)
{
    USHORT slot;
    SVM_XCON_RESMON_EVENT resmon_event;
    CORE_CONNECTION *resmon_pcc;
    UBYTE os_err;

    f_p_suspend_sync_sem = OSSemCreate(0);

    if(NULL == f_p_suspend_sync_sem)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "SVM_XCON_RESMON_Suspend",
                                  "OSSemCreate Failed"));
    }
    else
    {
        f_is_suspended = TRUE;

        for (slot = 0u; slot < SVM_XCON_RESMON_MAX_MONITORS; slot++)
        {
            (void)XCGetLock();
            if (f_resmon_entries[slot].monitor_state == E_RESMON_STATE_HOLDING_RESOURCES)
            {
                if (XCGetCoreConnection(f_resmon_entries[slot].xconnection, &resmon_pcc) != OK)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                      "SVM_XCON_RESMON_Suspend",
                                      "XCGetCoreConnection(%u) failed",
                                      f_resmon_entries[slot].xconnection));
                    (void)XCFreeLock();
                    continue;
                }

                ResmonMonitorFsmSetState(&f_resmon_entries[slot], E_RESMON_STATE_WAITING_FOR_RESOURCE_RELEASE);

                resmon_pcc->expected_to_release = TRUE;

                resmon_event.event_type = E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE;

                resmon_event.payload.xconnection = f_resmon_entries[slot].xconnection;

                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                  "SVM_XCON_RESMON_Suspend",
                                  "RESMON_HANDLE 0x%X: releasing monitored XCON %u",
                                  f_resmon_entries[slot].resmon_handle,
                                  f_resmon_entries[slot].xconnection));

                f_resmon_entries[slot].event_listener(f_resmon_entries[slot].resmon_handle,&resmon_event);

                (void)XCFreeLock();

                /*Wait for the SCD connection to destroy fully*/
                OSSemPend(f_p_suspend_sync_sem, OS_NO_TIMEOUT, &os_err);
                if (os_err != OS_NO_ERR)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "SVM_XCON_RESMON_Suspend",
                                  "OSSemPend Failed"));

                }
            }
            else
            {
                (void)XCFreeLock();
            }
        }

        if(NULL != f_p_suspend_sync_sem)
        {
            if (OS_NO_ERR != OSSemDestroy(f_p_suspend_sync_sem))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SVM_XCON_RESMON_Suspend",
                                  "Sem Destroy Failed"));
            }

            f_p_suspend_sync_sem = NULL;
        }

    }

}
/*******************************************************************************
 *   Function Name   : SVM_XCON_RESMON_Resume
 *   Description     : This API resets suspended state
 *******************************************************************************/
void SVM_XCON_RESMON_Resume(void)
{
    f_is_suspended = FALSE;
}

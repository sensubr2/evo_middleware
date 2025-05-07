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
*  Project Name : [DAI][DTH][DAI-SDK]
*  File Name    : svm_xcon_resmon.h
*
*  Description  : SERVMON XCONnection RESource MONitor provides client with an
*                 interface to monitor resource availability for starting an
*                 xconnection managed by system in background and also to detect
*                 when resources used by such monitored xconnection is required
*                 by other high priority jobs.
*                 RESMON currently only monitors PRODUCER and DEMUX resources.
*
*                 Note that this interface is only intented to be used for
*                 system managed xconnections.
*
*                 Currently only XCONNTYPE_LDAI_SCD monitoring is supported.
*                 LDAI_SCD is considered lower priority than all xconnections
*                 serving user request and NULL_CONSUMER (SCD cannot act as SI
*                 tables global/common xcon so NULL is higher priority).
*
*                 xconnections serving user requests must be managed by XTV RCM.
*
*                 Below are reasons for not using XTV RCM for XCONNTYPE_LDAI_SCD,
*                  * XCONNTYPE_NULL_CONSUMER is not managed via RCM and it is
*                    expected that SCD will be shared with NULL_CONSUMER in
*                    further phases to support SCD data acquisition in standby
*                    on single tuner platforms.
*                  * some existing xconnections such as XCONNTYPE_PLAYBACK and
*                    XCONNTYPE_NETWORK_FILE_PLAYBACK which only use a DEMUX
*                    are currently not managed by RCM. RCM does not manage
*                    DEMUX resources. However we have seen platforms such as
*                    TataSky NOVA where only one DEMUX supports esfilters
*                    needed for both SCD and PLAYBACK.
*                  * XCONNTYPE_LDAI_SCD can be used even on zapper platforms
*                    compiled with only psclite and not XTV.
*
*                 Below is the intended usage sequence by clients of this API
*                 and brief description of what RESMON does in each phase,
*                 1) When client wants to start a monitored xconnection, it
*                    adds monitor for the corresponding xconnection type using
*                    SVM_XCON_RESMON_AddMonitor.
*                 2) When RESMON detects that there are enough resources to
*                    start the monitored xcon_type, it notifies client by event
*                    E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED.
*                 3) Client then needs to call SVM_XCON_RESMON_GetOpportunities
*                    to query the available opportunities to start xconnection.
*                    There can be multiple opportunities in case of sharing with
*                    existing xconnections. Currently only shared resource
*                    allocation strategy is supported by RESMON.
*                 4) Then client invokes CORE_CONN_Configure to configure the
*                    xconnection. Once configured, RESMON will start monitoring
*                    if the resources held by monitored xconnection is needed
*                    by any higher priority jobs.
*                    RESMON detects this by checking if xconnection in PENDING
*                    state which is waiting for resources such as LIVE/RECORD/
*                    NULL_CONSUMER will have enough resources if a monitored
*                    xconnection such as SCD is released. This is a simplified
*                    model of the approach used by RCM but checks both TUNER
*                    and DEMUX resource requirement.
*                 5) E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE event
*                    is notified to client if monitored xcon needs to be released.
*                 6) Client must stop and free the xconnection resources. Once
*                    xconnection is freed, RESMON starts monitoring for resource
*                    availability again from step 2.
*                 7) Client can disable the resource monitoring by calling the
*                    API SVM_XCON_RESMON_RemoveMonitor. It is recommended that
*                    client remove monitor before destroying xconnection when
*                    there is no need to run the xconnection. Otherwise RESMON
*                    will notify OPPORTUNITIES_UPDATED if there are resources
*                    available when the xconnection is destroyed.
*
*                 SERVMON xconn.c modules calls SVM_XCON_RESMON_CheckResources
*                 before allocating resources for any xconnection. This allows
*                 RESMON to perform 2 things,
*                   * If the new XCONNECTION can perform sharing with any of
*                     existing monitored xconnection, then it updates the
*                     existing_xconnection field in CORE_CONNECTION.
*                   * checks if new xconnection can only be started if any of
*                     existing monitored xcon releases its resources.
*
*                 In order to detect other xconnection state changes, RESMON
*                 acts as an observer for all xcon notifications.
*                 This is achieved by registering SVM_XCON_RESMON_Notify_*
*                 functions as listener during Configure for all xcons.
*
*                 https://confluence01.engit.synamedia.com/display/IP/SERVMON+XCON+RESource+MONitor
*
*****************************************************************************/

#ifndef SVM_XCON_RESMON_H
#define SVM_XCON_RESMON_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* HDI includes */
#include "type.h"
#include "device.h" /* needed by apisvm.h */

/* XTV includes */
#include "xtvtypes.h" /* for XCONNECTION */
#include "xt_t048.h" /* for XCONN_CONNECT_RESULT, XCONN_RUN_RESULT etc. */

/* API includes */
#include "apitype.h" /* needed by locator.h included by apisvm.h */
#include "apisvm.h" /* for XCONNTYPE */


/**
 * @SVM_XCON_RESMON Interface
 *
 *
 * @{
 */

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/*
 * \brief Defines to use when client wants to monitor for resource availability
 *        regardless of source. This is usually used when a client wants to
 *        select the source based on the available resource opportunities.
 */
#define SVM_XCON_RESMON_ONID_ANY    (0xFFFF)
#define SVM_XCON_RESMON_TSID_ANY    (0xFFFF)
#define SVM_XCON_RESMON_SVCID_ANY   (0xFFFF)


/*
 * \brief Type to specify the resource allocation strategy to use.
 */
typedef ULONG SVM_XCON_RESMON_ALLOC_STRATEGY;

#define SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED       (0x00000001)
#define SVM_XCON_RESMON_ALLOC_STRATEGY_NOT_SHARED   (0x00000002)


/*
 * \brief Type for handle to identify resource monitoring session.
 */
typedef ULONG SVM_XCON_RESMON_HANDLE;

#define SVM_XCON_RESMON_HANDLE_INVALID     (0xFFFFFFFF)


/*
 * \brief This enum defines event types notified to client event_listener.
 */
typedef enum _E_SVM_XCON_RESMON_EVENT_TYPE {
    E_SVM_XCON_RESMON_EVENT_TYPE_UNDEF = 0,
    E_SVM_XCON_RESMON_EVENT_TYPE_OPPORTUNITIES_UPDATED,
    E_SVM_XCON_RESMON_EVENT_TYPE_RESOURCES_NEEDS_RELEASE
} E_SVM_XCON_RESMON_EVENT_TYPE;

typedef struct _SVM_XCON_RESMON_EVENT_PAYLOAD {
    XCONNECTION xconnection;
} SVM_XCON_RESMON_EVENT_PAYLOAD;

/*
 * \brief This struct defines RESMON event notified to client event_listener.
 */
typedef struct _SVM_XCON_RESMON_EVENT {
    E_SVM_XCON_RESMON_EVENT_TYPE event_type;
    SVM_XCON_RESMON_EVENT_PAYLOAD payload;
} SVM_XCON_RESMON_EVENT;


/*
 * \brief This struct groups parameters passed to AddMonitor API.
 */
typedef struct _SVM_XCON_RESMON_MONITOR_PARAMS {
    XCONNTYPE xcon_type;        /* xconnection type to monitor */

    /* required source service locator. To specify that any network/ts/service, use
       SVM_XCON_RESMON_ONID_ANY/SVM_XCON_RESMON_TSID_ANY/SVM_XCON_RESMON_SVCID_ANY */
    SERVICE_REF service_ref;

    /* specifies if opportunities returned by SVM_XCON_RESMON_GetOpportunities
       are shared/not-shared/both */
    SVM_XCON_RESMON_ALLOC_STRATEGY strategy;
} SVM_XCON_RESMON_MONITOR_PARAMS;

/*
 * \brief This struct defines information about available opportunity returned
 *         by SVM_XCON_RESMON_GetOpportunities API.
 */
typedef struct _SVM_XCON_RESMON_OPPORTUNITY {
    SVM_XCON_RESMON_ALLOC_STRATEGY strategy; /* opportunity is shared or not shared */
    SERVICE_REF service_ref;         /* source service if opportunity shared */
    XCONNECTION sharing_xconnection; /* XCONNECTION_INVALID if not shared */
    XCONNTYPE sharing_xcon_type;     /* type of sharing_xconnection if shared */
} SVM_XCON_RESMON_OPPORTUNITY;


/******************************************************************************
 *  Function Name : SVM_XCON_RESMON_EVENT_CB
 *****************************************************************************/
 /*!
 *  \brief      Function pointer to the client event listener.
 *
 *  \param[in]  resmon_handle   - Resource Monitor handle.
 *  \param[in]  p_event         - pointer RESMON event structure.
 *.
 *  \return     None
 *
 *****************************************************************************/
typedef void (* SVM_XCON_RESMON_EVENT_CB) (SVM_XCON_RESMON_HANDLE resmon_handle,
                                           SVM_XCON_RESMON_EVENT *p_event);


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_Init
 ****************************************************************************/
 /*!
 *  \brief      Resource Monitor initialization function.
 *              Must be called only once during bootup before other APIs.
 *
 *  \return     OK      - Initialised successfully.
 *              NOT_OK  - Failed to init
 *
 *****************************************************************************/
STATUS SVM_XCON_RESMON_Init(void);


/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_CheckResources
 ****************************************************************************/
 /*!
 *  \brief      API to be called by SERVMON XCONN module before allocating
 *              resources for any new xconnection including NULL_CONSUMER.
 *              RESMON does below things here,
 *               * If the new XCONNECTION can perform sharing with any of
 *                 existing monitored xconnection, then it updates the
 *                 existing_xconnection field in CORE_CONNECTION.
 *               * checks if new xconnection can only be started if any of
 *                 existing monitored xcon releases its resources.
 *              Note: This API and RESMON module only checks if enough resources
 *              are available. The actual resource allocation is still done by
 *              xconn.c and res_mang.c modules as per existing flow.
 *
 *  \param[in]  new_xcon - new xconnection to check resources for
 *
 *  \return     None
 *
 *****************************************************************************/
void SVM_XCON_RESMON_CheckResources(XCONNECTION new_xcon);


/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_AnyMonitorXconReleasing
 ****************************************************************************/
 /*!
 *  \brief      API to be called by rest of SERVMON to query if any monitored
 *              xconnection is expected to release shortly.
 *
 *  \return     TRUE    - if any monitored xconnection about to release
 *              FALSE   - if no monitored xconnection about to release
 *
 *****************************************************************************/
BOOLEAN SVM_XCON_RESMON_AnyMonitorXconReleasing(void);


/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_AddMonitor
 ****************************************************************************/
 /*!
 *  \brief      Called by client to add a resource monitoring session.
 *
 *  \param[in]  p_monitor_params - monitor parameters
 *  \param[in]  event_listener   - filer by UPID or VERSION
 *  \param[out] p_resmon_handle  - pointer to created resource monitor handle
 *
 *  \return     OK      - resource monitor added successfully.
 *              NOT_OK  - failure.
 *
 *  \pre        SVM_XCON_RESMON_Init called at SYSTEM bootup.
 *
 *****************************************************************************/
STATUS SVM_XCON_RESMON_AddMonitor(SVM_XCON_RESMON_MONITOR_PARAMS *p_monitor_params,
                                  SVM_XCON_RESMON_EVENT_CB event_listener,
                                  SVM_XCON_RESMON_HANDLE *p_resmon_handle);


/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_RemoveMonitor
 ****************************************************************************/
 /*!
 *  \brief      Called by client to disable and remove a resource monitor.
 *
 *  \param[in]  resmon_handle  - resource monitor handle
 *
 *  \return     OK      - resource monitor removed successfully.
 *              NOT_OK  - failure.
 *
 *  \pre        SVM_XCON_RESMON_AddMonitor was previously called.
 *
 *****************************************************************************/
STATUS SVM_XCON_RESMON_RemoveMonitor(SVM_XCON_RESMON_HANDLE resmon_handle);


/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_GetOpportunities
 ****************************************************************************/
 /*!
 *  \brief      Called by client to get the list available opportunities to
 *              start a xconnection of the monitored xcon type.
 *
 *  \param[in]  resmon_handle        - resource monitor handle
 *  \param[in]  max_entries          - maximum entries in p_xcon_opportunities
 *  \param[out] p_xcon_opportunities - pointer to array of opportunities
 *  \param[out] p_actual_entries     - actual num entries returned
 *
 *  \return     OK      - if successfully retrieved.
 *              NOT_OK  - failure.
 *
 *  \pre        SVM_XCON_RESMON_AddMonitor was previously called.
 *
 *****************************************************************************/
STATUS SVM_XCON_RESMON_GetOpportunities(SVM_XCON_RESMON_HANDLE resmon_handle,
                                        ULONG max_entries,
                                        SVM_XCON_RESMON_OPPORTUNITY *p_xcon_opportunities,
                                        ULONG *p_actual_entries);


/*****************************************************************************
 *    Function Name : SVM_XCON_RESMON_Suspend
 *****************************************************************************/
 /*!  \brief    This function suspends and terminates active scd Xconnection
 *
 *
 *
 *****************************************************************************/
void SVM_XCON_RESMON_Suspend (void);

/*****************************************************************************
 *    Function Name : SVM_XCON_RESMON_Resume
 *
 *****************************************************************************/
/*!  \brief    This function just resets suspended state and allow future SCD Xcon to run
 *
 *
 *****************************************************************************/
void SVM_XCON_RESMON_Resume (void);

/*****************************************************************************
 *  Function Name : SVM_XCON_RESMON_Notify_NullConsumerTsIdSet
 ****************************************************************************/
 /*!
 *  \brief      Notified by other modules of SERVMON when ONID and TSID of NULL
 *              CONSUMER are found from SDT-A.
 *              RESMON uses this to evaluate whether existing NULL_CONSUMER xcon
 *              can be used as opportunity for starting monitored xconnection.
 *
 *  \param[in]  None
 *
 *  \return     None
 *
 *****************************************************************************/
void SVM_XCON_RESMON_Notify_NullConsumerTsIdSet(void);

/*******************************************************************************
 *
 *  Function Name   : SVM_XCON_RESMON_Notify_ReTune
 *  Description     : Used by other modules of SERVMON to notify when a XCON is
 *                    about to be retuned without destroy and recreate. Currently
 *                    used for NULL_CONSUMER xconnection which can be retuned if
 *                    AppEngine calls APIManualTune and no change in FrontEnd type.
 *
 *  Parameters[in]  : retuned_xcon - xconnection which is about to be retuned
 *
 *  \return     None
 *
 ******************************************************************************/
void SVM_XCON_RESMON_Notify_ReTune(XCONNECTION retuned_xcon);

/** @brief Observer functions used internally to notify xcon state changes to RESMON */
STATUS SVM_XCON_RESMON_Notify_Connected(XCONNECTION          connection,
                                        XCONN_CONNECT_RESULT reason);
STATUS SVM_XCON_RESMON_Notify_Running(XCONNECTION      connection,
                                      XCONN_RUN_RESULT reason);
STATUS SVM_XCON_RESMON_Notify_Stopped(XCONNECTION       connection,
                                      XCONN_STOP_RESULT reason);
STATUS SVM_XCON_RESMON_Notify_Disconnected(XCONNECTION             connection,
                                           XCONN_DISCONNECT_RESULT reason);
void SVM_XCON_RESMON_Notify_ServiceChange(XCONNECTION connection,
                                          UBYTE       service_change_status,
                                          XCONNTYPE   conn_type);

/** @} SVM_XCON_RESMON */

#ifdef __cplusplus
}
#endif

#endif /* SVM_XCON_RESMON_H */


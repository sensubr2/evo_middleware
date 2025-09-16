/*
 * Copyright (c) Cisco Systems Inc 2014
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in Cisco
 * Systems Inc and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco Systems Inc.  Use of
 * this material without an express licence from Cisco Systems Inc shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef SYSINIT_API_H
#define SYSINIT_API_H

#include "system_common.h"
#include "system_exception.h"
#include "sysinit_common.h"
#include "systemstring.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
@if STANDALONE_ICD
@mainpage SYSINIT_API ICD Main Page
@par Darwin Platform Components
- @ref SYSINIT_API
@endif
*/


/**
  * @defgroup SYSINIT_API SYSINIT_API : The SYSINIT interface.
  * @{
  *
  * An Engineer's Guide to System Initialisation:
  *
  * The purpose of the SYSINIT process is to launch all components and processes
  * expediently and with no synchronisation issues (IPC deadlocks, e.t.c). This section
  * explains further how this is achieved, and the responsibilities both of
  * SYSINIT and of individual component owners.
  *
  * The Process:
  *
  * At initialisation the kernel shall be required to launch the process that
  * contains the SYSINIT server component. The main() function of this process
  * shall launch the SYSINIT server component. SYSINIT shall then read the
  * processes configuration file; this file shall list the name and paths of all
  * processes to be launched on the set top box. SYSINIT shall then launch each
  * of these processes in the order they are listed in the config file.
  *
  * The main() function of each of these processes shall launch the SYSINIT
  * client (with a call to #SYSINIT_ClientInit) and then register with SYSINIT
  * all components that are to run under that process (with a call to
  * #SYSINIT_StartComponents). The SYSINIT client shall pass the name of each of
  * these components back to the SYSINIT server component. The SYSINIT server
  * component shall then compare each component name with the component names in
  * it's component configuration file, and reports failure if it is not able to
  * identify a component from its list of components (from config file). It then
  * launches each component (via the client libraries running in each process)
  * in ring level order (as explained in the next section). A sample configuration
  * file is given below:
  *
  * Example configuration file:
  * @code
  *
  * PNAME SCD
  *
  * PROCESS /NDS/bin/MW_Process
  * PNAME Middleware_Process
  *
  * COMPONENT  MDM 3
  * COMPONENT  SFM 4
  * COMPONENT  SSM 1
  * ...
  *
  * PROCESS /NDS/bin/TST_Process
  * PNAME Graphics_Test
  * COMPONENT  GFX 8
  * COMPONENT  WIN 9
  * ...
  *
  * PROCESS /NDS/bin/cakernel
  * PNAME CAKernel
  * COMPONENT NDS_CA_KERNEL 11
  * ...
  *
  * @endcode
  *
  * The main() function of each process shall belong to SYSINIT, all changes to
  * the main() function should be reviewed by the SYSINIT component owner.
  *
  * The Components:
  *
  * The SYSINIT component shall control the lifecycle of each process. During
  * initialisation the SYSINIT component shall group components into ring levels,
  * as described in the component configuration file. Every component in a given
  * ring level shall be launched in order for the below run levels.
  *
  * SYSINIT shall, via the callback function registered with #SYSINIT_ClientInit,
  * request each component move through a series of run levels. The run levels
  * are described below:
  *
  *    UNDEFINED   - The run level entered into when the component is first started.
  *                  The component should just wait for a request to move to the
  *                  next level.
  *
  *    INITIALISED - This run level indicates that the server side of the component
  *                  has set up its external interfaces and begun listening on
  *                  these interfaces, this includes launching any listener
  *                  threads and preparing any data required. This run level ensures
  *                  that all components using messaging mechanisms such as IPC
  *                  are ready to respond from messages from their client libraries.
  *
  *    PREPARED    - This indicates that the component is ready to enter the
  *                  active run level, all data and threads required to run should
  *                  have been initialised. All client interfaces should have been
  *                  initialised with a call to the COMP_IF_Init. No client library
  *                  functions other than the SYSINIT_API functions and the
  *                  COMP_IF_Init functions should be called in this run level. This
  *                  run level ensures that the component and its client library are
  *                  ready to enter active use, and that all client libraries
  *                  being used by the component are similarly ready for use.
  *
  *    ACTIVE      - This run level indicates that the component is operating normally.
  *                  The component may start using external interfaces and client
  *                  libraries in this run level. Any PVR related functionality shall
  *                  not be carried out by the components at this run level.
  *
  *    PVR         - Reaching this run level indicates that a component can perform
  *                  activities that need directly or indirecly the PCAT database
  *                  and/or content files held on disk. While transitioning to this level,
  *                  every component that maintains persistent data has to check
  *                  if the last shutdown was clean, and if not has to verify
  *                  and clean up the persistent data.
  *
  *    STANDBY     - This run level indicates that the component should enter the
  *                  standby state, exactly what is required from a component in
  *                  standby state is not covered by this document at the current
  *                  time. The component may use external interfaces and client
  *                  libraries fully in this run level. This run level is
  *                  currently not used by SYSINIT.
  *
  *    SHUTDOWN    - This run level indicates that the component is ready to be
  *                  shutdown, the component should have terminated all of its
  *                  threads, freed all of it's dynamic memory, and terminated
  *                  all client library interfaces it has been using before
  *                  entering this run level. Every component that maintains persistent
  *                  data has to leave the data in a consistent state in order to
  *                  find it in a consistent state on the following start up.
  *
  * An activity state is the system wide activity state maintained by SYSINIT
  * component. During the startup, SYSINIT takes the system through initial
  * activity states by requesting all components to move through run levels.
  * SYSINIT then accepts requests from external components to change the system
  * wide activity state.
  *
  * SYSINIT shall continue runlevel transition even if one or more components
  * fail at any ringlevel for the runlevel transitions, with the exception that
  * transition to PVR runlevel will stop immediately.
  *
  * Transition to a new state is a two part process; first SYSINIT shall request
  * that the component move into a new state, then the component acknowledges
  * (via a call to #SYSINIT_API_NotifyRunLevelChanged) that it has successfully
  * entered the new state or that it was not successful in entering the new state
  * (via a call to #SYSINIT_API_NotifyRunLevelChangeFailure). The component MUST
  * not acknowledge entry into the new state until the requirements for that state
  * (as described above) have been met. The component MUST endeavour to enter the
  * new state as quickly as possible. No component shall move into a new state
  * without first being requested to do so by SYSINIT. The transitions that
  * SYSINIT may request are detailed in the following diagram.
  *
  * @image html state_diagram.jpg
  *
  * The following code snippet illustrates SYSINIT taking all the components to
  * active run level.
  *
  * @code
  * for (each of the ring levels)
  * {
  *     for (each of the run levels "i" in (initialised, prepared, active))
  *     {
  *         for (every component within the ring level)
  *         {
  *             bring component to the  run level "i";
  *         }
  *     }
  * }
  * @endcode
  *
  * NOTE:
  * There is a direct linkage between activity state and run level state.
  * A successful request for an activity state change shall cause a request for
  * run level state change to be sent to all components. Until all components have
  * successfully changed run level state the activity state shall be pending.
  * Given below is the relation ship between the activity states and run levels.
  *
  *
  * #SYSINIT_API_ActivityStateUndef activity state mapped to
  * #SYSINIT_RunLevelRequestUndef, #SYSINIT_RunLevelRequestInitialise and
  * #SYSINIT_RunLevelRequestPrepare run levels.
  *
  * #SYSINIT_API_ActivityStateActivePending and #SYSINIT_API_ActivityStateActive
  * activity states mapped to #SYSINIT_RunLevelRequestActive run level.
  *
  * #SYSINIT_API_ActivityStatePVRPending and #SYSINIT_API_ActivityStatePVR
  * activity states mapped to #SYSINIT_RunLevelRequestPVR run level.
  *
  * #SYSINIT_API_ActivityStateStandbyPending and #SYSINIT_API_ActivityStateStandby
  * activity states mapped to #SYSINIT_RunLevelRequestStandby run level.
  *
  * #SYSINIT_API_ActivityStateRestartPending, #SYSINIT_API_ActivityStateRestart,
  * #SYSINIT_API_ActivityStateRestartWithCleanupPending,
  * #SYSINIT_API_ActivityStateRestartWithCleanup and
  * #SYSINIT_API_ActivityStateShutdownPending mapped to
  * #SYSINIT_RunLevelRequestShutdown run level.
  *
  */

/** @cond PUBLIC_API */

/** @brief Initialisers to be used for initialising partition properties.
  */
#define SYSINIT_PROP_INITIALISER                  (0xFFFFFFFFU)
#define SYSINIT_PARTITION_APP_ID_INITIALISER      SYSINIT_PROP_INITIALISER
#define SYSINIT_PARTITION_PRODUCER_ID_INITIALISER SYSINIT_PROP_INITIALISER
#define SYSINIT_PARTITION_VERSION_INITIALISER     SYSINIT_PROP_INITIALISER
#define SYSINIT_PARTITION_SUB_VERSION_INITIALISER SYSINIT_PROP_INITIALISER

 /*!< @brief A null value for the action event listener. */
#define SYSINIT_API_ACTION_EVENT_LISTENER_NULL    (NULL)


/* Deferred Power State device bitmask */
/*1st bit position is set to 1 if SATA device is ON otherwise set to 0*/
#define SYSINIT_ANCILLARY_SATA     (0x00000001U)
/*2nd bit position is set to 1 if USB device is ON otherwise set to 0*/
#define SYSINIT_ANCILLARY_USB     (0x00000002U)
/*3nd bit position is set to 1 if CM device is ON otherwise set to 0*/
#define SYSINIT_ANCILLARY_CM      (0x00000004U)

/* Power states */
#define SYSINIT_API_POWERSTATE_ACTIVE                     (0x00000001U)
#define SYSINIT_API_POWERSTATE_PASSIVE_STANDBY_SUSPEND    (0x00000002U)
#define SYSINIT_API_POWERSTATE_PASSIVE_STANDBY_OFF        (0x00000004U)
#define SYSINIT_API_POWERSTATE_ACTIVE_STANDBY             (0x00000008U)

/** @brief Bitfield containing power states */
typedef uint32_t SYSINIT_API_PowerStates;

/** @brief This enum describes the various system wide activity levels available.
  */
typedef enum SYSINIT_API_ActivityState_Tag
{
    SYSINIT_API_ActivityStateUndef=0,
    SYSINIT_API_ActivityStateActive,                    /*!< @brief The system is in normal active state.*/
    SYSINIT_API_ActivityStateActivePending,             /*!< @brief Components have been requested to enter active, but not all have yet.*/
    SYSINIT_API_ActivityStatePVR,                       /*!< @brief The system is in PVR state. */
    SYSINIT_API_ActivityStatePVRPending,                /*!< @brief Components have been requested to enter PVR, but not all have yet. */
    SYSINIT_API_ActivityStateShutdownPending,           /*!< @brief The system is in the process of shutting down.*/
    SYSINIT_API_ActivityStateStandby,                   /*!< @brief The system is in standby mode. This state is not implemented yet. */
    SYSINIT_API_ActivityStateStandbyPending,            /*!< @brief Components have been requested to enter the standby state, but not all have yet. This is not implemented. */
    SYSINIT_API_ActivityStateRestart,                   /*!< @brief The system is in restart state. */
    SYSINIT_API_ActivityStateRestartPending,            /*!< @brief Components have been requested to enter the restart state, but not all have yet.*/
    SYSINIT_API_ActivityStateRestartWithCleanup,        /*!< @brief The system is in restart with cleanup state. */
    SYSINIT_API_ActivityStateRestartWithCleanupPending, /*!< @brief Components have been requested to enter the restart with cleanup state, but not all have yet.*/
    SYSINIT_API_ActivityStatePassiveStandbyPending,  /*!< @brief The component is in process to enter passive standby */
    SYSINIT_API_ActivityStateLastValue
}   SYSINIT_API_ActivityState;

/** @brief This enum is used to request that system init transition to a new system wide activity level.
  */
typedef enum SYSINIT_API_ActivityStateRequest_Tag
{
    SYSINIT_API_ActivityStateRequestUndef=0,
    SYSINIT_API_ActivityStateRequestActive,                 /*!< @brief The system should enter the active state.*/
    SYSINIT_API_ActivityStateRequestPVR,                    /*!< @brief The system should enter the PVR state. */
    SYSINIT_API_ActivityStateRequestStandby,                /*!< @brief The system should enter the standby state. This is not implemented yet. */
    SYSINIT_API_ActivityStateRequestShutdown,               /*!< @brief The system should shut down.*/
    SYSINIT_API_ActivityStateRequestRestart,                /*!< @brief The system should restart. */
    SYSINIT_API_ActivityStateRequestRestartWithCleanup,     /*!< @brief The system should restart with cleanup. */
    SYSINIT_API_ActivityStateRequestPassiveStandbyOff,      /*!< @brief The system should enter passive standby (off) */
    SYSINIT_API_ActivityStateRequestPassiveStandbySuspend,  /*!< @brief The system should enter passive standby (suspend) */
    SYSINIT_API_ActivityStateRequestLastValue
}   SYSINIT_API_ActivityStateRequest;

/** @brief This enum is used by a client to confirm that it has transitioned run level state successfully.
*/
typedef enum SYSINIT_API_RunLevelNotification_Tag
{
    SYSINIT_API_RunLevelNotificationUndef = 0,
    SYSINIT_API_RunLevelNotificationInitialised,    /*!< @brief This state indicates that the server side of the
                                                         component has its external interfaces and begun listening on these interfaces,
                                                         this includes launching any listener threads and preparing any data required.*/
    SYSINIT_API_RunLevelNotificationPrepared,       /*!< @brief This indicates that the component is ready to enter the running state,
                                                         all data and threads required to run should have been initialised,
                                                         all client interfaces should have been initialised with a call the COMP_IF_Init.
                                                         No client library functions other than the SYSINIT_API functions
                                                         and the COMP_IF_Init functions should be called in this state.*/
    SYSINIT_API_RunLevelNotificationActive,         /*!< @brief This state indicates that the component is operating
                                                         normally, the component may use external interfaces and client libraries fully
                                                         in this state.*/
    SYSINIT_API_RunLevelNotificationPVR,            /*!< @brief This state indicates that the disk partitions are ready and that
                                                         PVR activities can start. */
    SYSINIT_API_RunLevelNotificationStandby,        /*!< @brief This state indicates that the component should enter the standby state,
                                                         exactly what is required from a component in standby state is not covered by
                                                         this document at the current time. This is currently not implemented.
                                                         The component may use external interfaces and client libraries fully in this state.*/
    SYSINIT_API_RunLevelNotificationShutdown,       /*!< @brief This state indicates that the component is ready to be shut down, the
                                                         component should have terminated all of its threads, freed all of its dynamic memory,
                                                         and terminated all client library interfaces it has been using before entering this state.*/
    SYSINIT_API_RunLevelNotificationLastValue
}   SYSINIT_API_RunLevelNotification;


/** @brief This enum is used to return the wake cause of the STB
*/
typedef enum SYSINIT_API_WakeUpCause_Tag
{
    SYSINIT_API_WakeUpCauseUndef = 0,
    SYSINIT_API_WakeUpCausePowerOn,                 /*!< @brief Wake up cause was initial power On */
    SYSINIT_API_WakeUpCauseFrontPanel,              /*!< @brief Wake up cause was a front panel activity */
    SYSINIT_API_WakeUpCauseRemoteControl,           /*!< @brief Wake up cause was a remote control activity */
    SYSINIT_API_WakeUpCauseAlarm,                   /*!< @brief Wake up cause was an alarm timer expiry */
    SYSINIT_API_WakeUpCauseWatchDog,                /*!< @brief Wake up cause was watchdog */
    SYSINIT_API_WakeUpCauseAuthFailure,             /*!< @brief Wake up cause was authentication failure */
    SYSINIT_API_WakeUpCauseClientReset,             /*!< @brief Wake up cause was client reset */
    SYSINIT_API_WakeUpCauseWakeOnLan,               /*!< @brief Wake up cause was LAN activity */
    SYSINIT_API_WakeUpCauseWakeOnMoCA,              /*!< @brief Wake up cause was MoCA activity */
    SYSINIT_API_WakeUpCauseDriverInternal,          /*!< @brief Wake up cause was Driver Internal */
    SYSINIT_API_WakeUpCauseLastValue
}   SYSINIT_API_WakeUpCause;

/** @brief A handle uniquely identifying a notification request.
  * This definition should not be used now. Instead of this, SYSINIT_ComponentHandle
  * should be used. This definition will be deprecated soon.
  */
typedef uint32_t SYSINIT_API_NotifyHandle;

/**  @brief Prototype of call-back for notification of completion of activity.
  *
  *  The callback is called when all ring levels have reached a new activity state.
  *  @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  *  @param[in] state The new completed activity state.
  *  @param[in] activity_failed true if the activity transition failed and false otherwise.
  */
typedef void (* SYSINIT_API_ActivityCompletionCallback)( SYSINIT_ComponentHandle componentHandle,
                                                         SYSINIT_API_ActivityState state,
                                                         bool activity_failed);

/** @brief This enum is used to return the partition type
*/
typedef enum
{
    SYSINIT_PARTITION_TYPE_UNDEF                = 0U,

    SYSINIT_PARTITION_TYPE_UNUSED               = 1U, /*!< @brief An used partition */
    SYSINIT_PARTITION_TYPE_RUNTIME              = 2U, /*!< @brief A runtime active partition */
    SYSINIT_PARTITION_TYPE_DISASTER_RECOVERY    = 3U, /*!< @brief Partition marked for disaster recovery */

    SYSINIT_PARTITION_TYPE_LAST_VALUE           = 4U

} SYSINIT_PARTITION_TYPE;

/** @brief This enum is used to return if a partition is active / inactive
*/
typedef enum
{
    SYSINIT_PARTITION_UNDEF                     = 0U,

    SYSINIT_PARTITION_INACTIVE                  = 1U, /*!< @brief The Inactive partition */
    SYSINIT_PARTITION_ACTIVE                    = 2U, /*!< @brief The Active partition */

    SYSINIT_PARTITION_LAST_VALUE                = 3U

} SYSINIT_PARTITION;

/** @brief This enum is used to denote different properties that can be queried on a partition
*/
typedef enum
{
    SYSINIT_PARTITION_PROP_UNDEF                = 0U,

    SYSINIT_PARTITION_PROP_TYPE                 = 1U, /*!< @brief Partition type, see #SYSINIT_PARTITION_TYPE */
    SYSINIT_PARTITION_PROP_APPLICATION_ID       = 2U, /*!< @brief Application id of the software stored in the partition */
    SYSINIT_PARTITION_PROP_PRODUCER_ID          = 3U, /*!< @brief Producer id of the software stored in the partition */
    SYSINIT_PARTITION_PROP_VERSION              = 4U, /*!< @brief Version of the software stored in the partition */
    SYSINIT_PARTITION_PROP_SUB_VERSION          = 5U, /*!< @brief sub-version of the software stored in the partition */
    SYSINIT_PARTITION_PROP_STATUS               = 6U, /*!< @brief Status of the partition see #SYSINIT_PARTITION_STATUS */

    SYSINIT_PARTITION_PROP_LAST_VALUE           = 7U

} SYSINIT_PARTITION_PROP_ID;

/** @brief This enum is used to return the wake cause of the STB
*/
typedef enum
{
    SYSINIT_PARTITION_STATUS_UNDEF              = 0U,

    SYSINIT_PARTITION_STATUS_CORRUPTED          = 1U,   /*!< @brief Partition is corrupted */
    SYSINIT_PARTITION_STATUS_NOT_VALIDATED      = 2U,   /*!< @brief Partition is not corrupted and not validated */
    SYSINIT_PARTITION_STATUS_VALIDATED          = 3U,   /*!< @brief Partition is not corrupted and has been validated */

    SYSINIT_PARTITION_STATUS_LAST_VALUE         = 4U

} SYSINIT_PARTITION_STATUS;

/** @brief This enum defines supported multistack modes.
*/
typedef enum
{
    SYSINIT_MULTISTACK_MODE_UNDEF      = 0u,
    SYSINIT_MULTISTACK_MODE_IP_CLIENT  = 1u,
    SYSINIT_MULTISTACK_MODE_ZAPPER     = 2u,
    SYSINIT_MULTISTACK_MODE_LAST_VALUE = 3u
} SYSINIT_MULTISTACK_MODE;

/** @brief An action event notification data. */
typedef struct SYSINIT_API_ACTION_EVENT_DATA_TAG
{
    SYSINIT_API_ACTION_EVENT event;         /*!< @brief The event type. */
    SYSTEM_EXCEPTION_Type sysException;     /*!< @brief Exception that occured during the action (or SYSTEM_EXCEPTION_TYPE_UNDEF if none). */
} SYSINIT_API_ACTION_EVENT_DATA;

/** @brief The action event listener function.
  *
  * @param[in] requestHandle   Request handle that was returned when the action was requested
  * @param[in] eventData       Notification event data
  *
  * @note The listener function should be non- blocking.
  * @note The client should only copy the essential information and process it in its own context.
  */
typedef void (* SYSINIT_API_ACTION_EVENT_LISTENER)(SYSINIT_API_ACTION_REQUEST_HANDLE requestHandle,
                                                   SYSINIT_API_ACTION_EVENT_DATA * eventData);

/** @brief The action request function.
  *
  * @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] actionType  The type of action in the action sequence.
  * @param[in] actionRound The action round type of action sequence.
  * @param[in] paramHandle The param handle containing the parameters for the
  * action, that will be passed to the participating components.
  * @param[in] requestHandle The pointer to the returned request handle, to be
  * used in action notifications
  *
  * @note The listener function should be non- blocking.
  * @note The client should only copy the essential information and process it in its own context.
  */
typedef SYSTEM_STATUS (*SYSINIT_API_ACTION_REQUEST)( SYSINIT_ComponentHandle componentHandle,
                                                     SYSINIT_API_ACTION_TYPE actionType,
                                                     SYSINIT_API_ACTION_ROUND actionRound,
                                                     SYSINIT_API_ACTION_PARAM_HANDLE paramHandle,
                                                     SYSINIT_API_ACTION_REQUEST_HANDLE requestHandle);


/** @brief Used by a component to inform SYSINIT that it has entered a new run level state.
  *
  * If a request is received by a component from SYSINIT for that component to change run level state that process must
  * perform all steps required to change state and then acknowledge that state change with a call to this function. The
  * meaning of the run level states may be found in the documentation of the #SYSINIT_RunLevelRequest and
  * #SYSINIT_API_RunLevelNotification structures.
  *
  * @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] newRunLevel A value indicating the run level state the component has entered.
  * @pre A valid component handle is provided.
  * @pre The state change has been requested by SYSINIT (components may not arbitrarily change run level state).
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  *
  */
SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel); /*formerly notify run level.*/


/** @brief Used by a component to inform SYSINIT that it has failed to entered a
  * new run level state.
  *
  * If a request is received by a component from SYSINIT for that component to
  * change run level state and if it fails while doing so, then it is required
  * to report the state change failure with a call to this function. The client
  * also needs to fill up the failure reason via exception code. The meaning
  * of the run level states may be found in the documentation of the
  * #SYSINIT_RunLevelRequest and #SYSINIT_API_RunLevelNotification structures.
  *
  * @param[in]  componentHandle An identifier unique to this component, as passed
  * to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in]  attemptedRunLevel A value indicating the run level state the
  * component has entered.
  * @param[in] reason The exception type which is the reason for which the
  * component failed the runlevel transition. If there are no exceptions, then
  * this should be set to SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION.
  * @pre A valid component handle is provided.
  * @pre The state change has been requested by SYSINIT (components may not
  * arbitrarily change run level state).
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  *
  */
SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChangeFailure( SYSINIT_ComponentHandle componentHandle,
                                                        SYSINIT_API_RunLevelNotification attemptedRunLevel,
                                                        SYSTEM_EXCEPTION_Type reason);

/** @brief Used by a component to request that the set top box enter a new activity state.
  *
  * A component may request a change in the set top box wide activity state via this function. The meaning of the
  * various activity states are described in the documentation to the #SYSINIT_API_ActivityState structure.
  * Note there is a direct linkage between the activity state and the run level state. A successful request for
  * a change in activity state will be reflected by a change in run level state in all components (i.e. run level
  * state moving to Active, Standby or Shutdown). Until all components have successfully changed to the relevant
  * run level state the activity state shall stay pending, see @ref #SYSINIT_API_ActivityState.
  *
  * @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] newstate New system wide activity state, as passed by the requesting component
  * @pre A valid component handle is provided.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_SetActivityState( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_ActivityStateRequest newstate); /*Request activity state change*/

/** @brief Used by a component to request that the set top box enter a new shutdown state forcibly (within given time period)
  *
  * A component may request a change in the set top box wide activity state via this function by providing a timeout.
  * activity state transaction shall be completed after the timeout even if all the registered components have NOT successfully
  * change to the relevant run level state.
  *
  * @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] newstate New system wide activity state, as passed by the requesting component
  * @param[in] timeout timeout period in second after which the state shall be forcibly transitioned.
  * @pre A valid component handle is provided.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_SetActivityStateForced( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_ActivityStateRequest newstate, uint32_t timeout);

/** @brief Used by a component to request the current Activity state.
  *
  * A component may request the current set top box wide activity state via this function. The meaning of the
  * various activity states are described in the documentation to the #SYSINIT_API_ActivityState structure.
  *
  * @param[in] componentHandle An identifier unique to this component, as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[out] state A value indicating the current activity state.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_GetActivityState( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_ActivityState *state); /*Request activity state.*/

/** @brief Used by a component to request the previous activity state.
  * The method retuns the activity state as it was at the time #SYSINIT_API_SetActivityState
  * was last called.
  * @param[in] componentHandle The identifier assigned by SYSINIT to the calling component.
  * @param[out] state A value indicating the previous activity state.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_GetPreviousActivityState(SYSINIT_ComponentHandle componentHandle,
                                                    SYSINIT_API_ActivityState *state);

/** @brief Enquire if any component has failed during the current activity.
  *
  * A component can enquire if any componetn has failed during transition to current activity.
  *
  * @param[in] componentHandle The identifier assigned by SYSINIT to the calling component.
  * @param[out] failed - boolean value. True if any component has failed a run
  * level transition during the current activity.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_GetFailedActivityFlag(SYSINIT_ComponentHandle componentHandle, bool *failed);

/** @brief Used by a component to request the wake up cause.
  *
  * A component may request the wake up cause via this function.
  *
  * @param[out] wakeUpCause A value indicating the wake up cause.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_GetWakeUpCause(SYSINIT_API_WakeUpCause *wakeUpCause);

/** @brief Used by a component to request the supported power states
  *
  * A component may request the supported power states via this function.
  *
  * @param[out] powerStates A bitfield with all the supported power states.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_GetSupportedPowerStates(SYSINIT_API_PowerStates *powerStates);

/** @brief Used by a component to request a wake up alarm.
  *
  * A component may request a wakeup alarm setting the time in seconds. When the
  * STB is put into standby mode and the timer alarm in enabled the timer will
  * be activated.
  *
  * @param[in] timeInSeconds the duration in seconds of the alarm timer. Setting this value to 0 will
  * disable the alarm.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_SetWakeUpAlarm( uint32_t timeInSeconds);

/** @brief Used by a component to retrieve the time in seconds of the wake up alarm.
  *
  * A component may request current wake up alarm, time in seconds.
  *
  * @param[out] timeInSeconds duration before the alarm expires in seconds.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_GetWakeUpAlarm( uint32_t *timeInSeconds);

/** @brief Used by a component to read the version information device.
  *
  * This performs read operation on the version information device attempting to read up to 2052 bytes,
  * so returned string may contain up to 2053 bytes (including NULL terminator).
  *
  * @param[out] *outputHandle string containing returned value (the caller must release the string
  * after usage by making a call to #SYSTEMSTRING_Destroy).
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_ReadVersionInformationDevice(SYSTEMSTRING_Handle *outputHandle);

/** @brief Used by a component to retrieve a property from the version information device.
  *
  * This performs ioctl operation on the version information device to retrieve a value
  * of requested property.
  * 
  * Note that the list of supported properties is subject to customization process.
  * Therefore different projects may support different sets of properties. For more
  * information refer to the CDI specification (FOS-OS-039).
  *
  * @param[in] *inputRequest string containing the name of the property (this can contain
  * up to 64 characters including NULL terminator).
  * @param[out] *outputHandle string containing retrieved value (the caller must release the string
  * after usage by making a call to #SYSTEMSTRING_Destroy).
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  */
SYSINIT_STATUS SYSINIT_API_GetVersionInformationString( const char *inputRequest,
                                                        SYSTEMSTRING_Handle *outputHandle);

/** @brief Set an exception code that explains the reason for a SYSINIT activity.
  * The initiator of a SYSINIT activity should call this method just prior to
  * asking SYSINIT to perform an activity, in order to inform the rest of the
  * system about the reason for the activity.
  * An example of use is to note that a recording is interrupted by
  * a shutdown requested by the EPG.
  * @param[in] componentHandle The identifier assigned by SYSINIT to the calling component.
  * @param[in] systemException The new exception code.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_SetException( SYSINIT_ComponentHandle componentHandle,
                                         SYSTEM_EXCEPTION_Type systemException);

/** @brief Get the last set exception.
  * @param[in] componentHandle The identifier assigned by SYSINIT to the calling component.
  * @param[out] systemException The last exception set by SYSINIT_API_SetException.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_GetException( SYSINIT_ComponentHandle componentHandle,
                                         SYSTEM_EXCEPTION_Type *systemException);

/**  @brief Registers an activity completion listener.
  *  @param[in] componentHandle An identifier unique to this component,
  *   as passed to the callback SYSINIT_RequestRunLevelChange().
  *  @param[in] listener The client method called on completion of activity.
  *  @retval #SYSINIT_STATUS_OK
  *  @retval #SYSINIT_STATUS_NOT_OK
  *  @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSTEM_STATUS SYSINIT_API_RegisterStateListener( SYSINIT_ComponentHandle componentHandle,
                                                 SYSINIT_API_ActivityCompletionCallback listener );

/**  @brief Un-registers an activity completion listener.
  * @param[in] componentHandle The sysinit component handle which has registered
  * for callbacks.
  *  @retval #SYSINIT_STATUS_OK
  *  @retval #SYSINIT_STATUS_NOT_OK
  *  @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSTEM_STATUS SYSINIT_API_UnregisterStateListener( SYSINIT_ComponentHandle componentHandle );

/**
 * @brief Gets partition properties.
 * @param[in] partition Partition to be queried. It takes values as specified in
 * the values for enum #SYSINIT_PARTITION
 * @param[in] prop_id Property to retrieve, see #SYSINIT_PARTITION_PROP_ID.
 * @param[out] value Pointer, where the retrieved value will be placed.
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 */
SYSINIT_STATUS SYSINIT_API_GetPartitionProp( SYSINIT_PARTITION partition,
                                             SYSINIT_PARTITION_PROP_ID prop_id,
                                             uint32_t *value );

/**
 * @brief Sets partition properties.
 * @param[in] partition Partition for which a property needs to be set. It takes
 * values from enum #SYSINIT_PARTITION
 * @param[in] prop_id Property to be set, see #SYSINIT_PARTITION_PROP_ID.
 * @param[out] value, which is to be set for the requested property id. The
 * values for #SYSINIT_PARTITION_PROP_TYPE and #SYSINIT_PARTITION_PROP_STATUS
 * need to be set from the values available in #SYSINIT_PARTITION_TYPE and
 * #SYSINIT_PARTITION_STATUS respectively.
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 */
SYSINIT_STATUS SYSINIT_API_SetPartitionProp( SYSINIT_PARTITION partition,
                                             SYSINIT_PARTITION_PROP_ID prop_id,
                                             uint32_t value);

/** @brief Set stack mode.
 *
 * Note that this doesn't switch currently running mode. It just writes given
 * stack mode to NVRAM. To perform the switch a client has to restart to box.
 * New settings will be loaded during next boot-up procedure.
 *
 * @param[in] mode Mode to load during next boot-up procedure.
 *
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_INVALID_PARAMETER
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
 */
SYSINIT_STATUS SYSINIT_API_SetStackMode(SYSINIT_MULTISTACK_MODE mode);

/** @brief Get stack mode.
 *
 * @param[out] mode Currently running mode. #SYSINIT_MULTISTACK_MODE_UNDEF indicates
 * that multistack support is disabled in config.
 *
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_INVALID_PARAMETER
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
 */
SYSINIT_STATUS SYSINIT_API_GetStackMode(SYSINIT_MULTISTACK_MODE *mode);

/**
 * @brief Polls the shutdown semaphore.
 *
 * @param[out] gotSem Flag which indicates whether the semaphore was obtained
 * or not. A return of #SYSINIT_STATUS_OK with gotSem set to false indicates a
 * non-error timeout condition.
 * @param[in] seconds Wait time for the poll.
 *
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 */
SYSINIT_STATUS SYSINIT_API_PollShutdownSem(bool *gotSem, uint32_t seconds);

/**
 * @brief Waits on the shutdown semaphore.
 *
 * @param[out] gotSem Flag which indicates whether the semaphore was obtained
 * or not.
 *
 * @retval #SYSINIT_STATUS_OK
 * @retval #SYSINIT_STATUS_NOT_OK
 * @retval #SYSINIT_STATUS_IPC_PROBLEM
 */
SYSINIT_STATUS SYSINIT_API_WaitShutdownSem(bool *gotSem);

/** @brief Request SYSINIT to add an action interface. This interface will be
  * called by SYSINIT to request the component for executing an action sequence.
  *
  * @param[in] componentHandle An identifier unique to this component,
  * as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] actionInterface Pointer to the action interface function.
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_AddInterface( SYSINIT_ComponentHandle componentHandle,
                                                SYSINIT_API_ACTION_REQUEST actionInterface );

/** @brief Request SYSINIT to delete an action interface for a component.
  *
  * @param[in] componentHandle An identifier unique to this component,
  * as passed to the callback #SYSINIT_RequestRunLevelChange().
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_RemoveInterface( SYSINIT_ComponentHandle componentHandle );

/** @brief Request SYSINIT to perform an action sequence.
  *
  * This operation is asynchronous - the registered listener will be called when
  * the operation completes.
  *
  * @param[in] actionType The type of action in the action sequence.
  * @param[in] paramHandle The param handle containing the parameters for the
  * action, that will be passed to the participating components.
  * @param[out] pRequestHandle The pointer to the returned request handle, to be
  * used in action notifications
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_ExecuteSequence( SYSINIT_API_ACTION_TYPE actionType,
                                                   SYSINIT_API_ACTION_PARAM_HANDLE paramHandle,
                                                   SYSINIT_API_ACTION_REQUEST_HANDLE * pRequestHandle );

/** @brief Create action parameters data.
  *
  * @param[out] pParamHandle - returned param handle
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_Param_Create( SYSINIT_API_ACTION_PARAM_HANDLE *pParamHandle );

/** @brief Destroy parameters data
  *
  * @param[in] paramHandle - The param handle
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_Param_Destroy( SYSINIT_API_ACTION_PARAM_HANDLE paramHandle );

/** @brief Set the device handle parameter in parameters data
  *
  * @param[in] paramHandle - The param handle
  * @param[in] deviceHandle - The device handle
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_Param_SetDeviceHandle( SYSINIT_API_ACTION_PARAM_HANDLE paramHandle,
                                                         SYSTEMCOMMON_DEVICE_HANDLE deviceHandle );

/** @brief Get the device handle parameter in parameters data
  *
  * @param[in] paramHandle    The param handle
  * @param[out] pDeviceHandle The pointer to the returned device handle
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_Param_GetDeviceHandle( SYSINIT_API_ACTION_PARAM_HANDLE paramHandle,
                                                         SYSTEMCOMMON_DEVICE_HANDLE * pDeviceHandle );

/** @brief Add an event listener for actions events.
  *
  * @param[in] componentHandle An identifier unique to this component,
  * as passed to the callback #SYSINIT_RequestRunLevelChange().
  * @param[in] event_listener Pointer to an event listener function.
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_AddEventListener( SYSINIT_ComponentHandle componentHandle,
                                                    SYSINIT_API_ACTION_EVENT_LISTENER event_listener );

/** @brief Remove an action event listener.
  *
  * @param[in] componentHandle An identifier unique to this component,
  * as passed to the callback #SYSINIT_RequestRunLevelChange().
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_RemoveEventListener( SYSINIT_ComponentHandle componentHandle );

/** @brief Report a component completion of a requested action.
  *
  * @param[in] componentHandle  An identifier unique to this component,
  * as passed to the callback SYSINIT_RequestRunLevelChange().
  * @param[in] requestHandle    The request handle
  * @param[in] sysException     Exception that occured during the execution of the request, or SYSTEM_EXCEPTION_TYPE_UNDEF if the action completed successfully.
  *
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_ACTION_RequestCompleted( SYSINIT_ComponentHandle componentHandle,
                                                    SYSINIT_API_ACTION_REQUEST_HANDLE requestHandle,
                                                    SYSTEM_EXCEPTION_Type sysException );

/** @brief Used by SPM component to notify SYSINIT of changes between
  * "Active" and "Active Standby" states. These are stand alone states and
  * unrelated to the SYSINIT run level state.
  * @param[in] activeStandby true if system is entering "Active Standby" state, false otherwise.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_SetActiveStandby(bool activeStandby);

/** @brief Used by SPM component to set the xpower_set_deferred_state
  * @param[in] activityState the activity state associated with the power state
  * @param[in] deviceStateMask bitfield containing one or more devices to be controlled
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  */
SYSINIT_STATUS SYSINIT_API_SetDevicesDeferredStandbyState(SYSINIT_API_ActivityStateRequest activityState, uint32_t deviceStateMask);

/** @endcond */
/** @} */
#ifdef __cplusplus
};
#endif


#endif /* SYSINIT_API_H_INCLUDED */



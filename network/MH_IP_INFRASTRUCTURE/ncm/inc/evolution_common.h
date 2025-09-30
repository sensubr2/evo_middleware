
#ifndef __EVOLUTION_COMMON_H__
#define __EVOLUTION_COMMON_H__


typedef enum EVOLUTION_RunLevelRequest_Tag{
  EVOLUTION_RunLevelRequestUndef=0, /*!< @brief Undefined value.*/
  EVOLUTION_RunLevelRequestInitialise, /*!< @brief This is a request for the server side of the component to intialise IPC (if used) and begin listening on its IPC interfaces.*/
  EVOLUTION_RunLevelRequestPrepare, /*!< @brief This is a request for the component to enter Initialised state.*/
  EVOLUTION_RunLevelRequestActive, /*!< @brief This is a request for the component to enter Active state.*/
  EVOLUTION_RunLevelRequestPVR,
  EVOLUTION_RunLevelRequestStandby, /*!< @brief This is a request for the component to enter Standby state.*/
  EVOLUTION_RunLevelRequestShutdown, /*!< @brief This is a request for the component to enter Shutdown state.*/
  EVOLUTION_RunLevelRequestLastValue /*!< @brief LastValue*/
} EVOLUTION_RunLevelRequest;

typedef enum EVOLUTION_API_RunLevelNotification_Tag
{
    EVOLUTION_API_RunLevelNotificationUndef = 0,
    EVOLUTION_API_RunLevelNotificationInitialised,    /*!< @brief This state indicates that the server side of the
                                                         component has its external interfaces and begun listening on these interfaces,
                                                         this includes launching any listener threads and preparing any data required.*/
    EVOLUTION_API_RunLevelNotificationPrepared,       /*!< @brief This indicates that the component is ready to enter the running state,
                                                         all data and threads required to run should have been initialised,
                                                         all client interfaces should have been initialised with a call the COMP_IF_Init.
                                                         No client library functions other than the EVOLUTION_API functions
                                                         and the COMP_IF_Init functions should be called in this state.*/
    EVOLUTION_API_RunLevelNotificationActive,         /*!< @brief This state indicates that the component is operating
                                                         normally, the component may use external interfaces and client libraries fully
                                                         in this state.*/
    EVOLUTION_API_RunLevelNotificationPVR,            /*!< @brief This state indicates that the disk partitions are ready and that
                                                         PVR activities can start. */
    EVOLUTION_API_RunLevelNotificationStandby,        /*!< @brief This state indicates that the component should enter the standby state,
                                                         exactly what is required from a component in standby state is not covered by
                                                         this document at the current time. This is currently not implemented.
                                                         The component may use external interfaces and client libraries fully in this state.*/
    EVOLUTION_API_RunLevelNotificationShutdown,       /*!< @brief This state indicates that the component is ready to be shut down, the
                                                         component should have terminated all of its threads, freed all of its dynamic memory,
                                                         and terminated all client library interfaces it has been using before entering this state.*/
    EVOLUTION_API_RunLevelNotificationLastValue
}   EVOLUTION_API_RunLevelNotification;

#ifndef SYSINIT_STATUS_OK

#define SYSINIT_COMP_ID      ((uint32_t)(41)) /**< System Init */
#define SYSINIT_COMMON_ID (0)                           /*!< @brief ID of SYSINIT COMMON */
#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< No severity return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< Severe return status - for use with SYSTEM_MAKE_COMPONENT_STATUS */


#define SYSINIT_STATUS_OK                 (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_NONE, 0))   /*!< @brief success return code.*/
#define SYSINIT_STATUS_NOT_OK             (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE, 1)) /*!< @brief generic failure return code.*/
#define SYSINIT_STATUS_IPC_PROBLEM        (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE, 2)) /*!< @brief return code indicating an IPC error has occurred.*/
#define SYSINIT_STATUS_ACTION_NOT_ALLOWED (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE, 3)) /*!< @brief A component has attempted to perform an illegal action (e.g. Enter state without prior request, attempt to change activity state without correct permissions).*/
#define SYSINIT_STATUS_NOT_IMPLEMENTED    (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE, 4)) /*!< @brief The API is not implemented.*/


/* cHECK AND ASSIGN PROPER VALUE LATER */
/*
#define SYSINIT_STATUS_OK    						(0)             
#define SYSINIT_STATUS_NOT_OK             			(1)
#define SYSINIT_STATUS_IPC_PROBLEM        			(2)
#define SYSINIT_STATUS_ACTION_NOT_ALLOWED 			(3)
#define SYSINIT_STATUS_NOT_IMPLEMENTED    			(4)
*/
typedef uint32_t SYSINIT_STATUS;
#endif

typedef uint32_t EVOLUTION_ComponentHandle;   /*!< @brief Handle used to identify a specific component. */


#define EVOLUTION_API_RunLevelNotification int

SYSTEM_STATUS NCM_EvolutionInit(EVOLUTION_RunLevelRequest newstate,
					   			EVOLUTION_ComponentHandle handle);


#endif /* __EVOLUTION_COMMON_H__ */


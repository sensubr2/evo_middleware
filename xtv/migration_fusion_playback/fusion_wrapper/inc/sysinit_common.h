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

#ifndef _SYSINIT_COMMON_H_
#define _SYSINIT_COMMON_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "system_common.h"

/** @addtogroup SYSINIT_API
  * @{
  */

#define SYSINIT_STATUS_OK                 (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_NONE,    0))   /*!< @brief success return code.*/
#define SYSINIT_STATUS_NOT_OK             (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE,  1)) /*!< @brief generic failure return code.*/
#define SYSINIT_STATUS_IPC_PROBLEM        (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE,  2)) /*!< @brief return code indicating an IPC error has occurred.*/
#define SYSINIT_STATUS_ACTION_NOT_ALLOWED (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE,  3)) /*!< @brief A component has attempted to perform an illegal action (e.g. Enter state without prior request, attempt to change activity state without correct permissions).*/
#define SYSINIT_STATUS_NOT_IMPLEMENTED    (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE,  4)) /*!< @brief The API is not implemented.*/
#define SYSINIT_STATUS_INVALID_PARAMETER  (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_SEVERE,  5)) /*!< @brief Invalid input parameter passed into API. */
#define SYSINIT_STATUS_DISABLED           (SYSTEM_MAKE_COMPONENT_STATUS (SYSINIT_COMP_ID, SYSINIT_COMMON_ID, SEVERITY_WARNING, 6)) /*!< @brief Client is trying to use a feature that is disabled in configuration file. */

#define SYSINIT_COMMON_ID (0)                           /*!< @brief ID of SYSINIT COMMON */
#define SYSINIT_API_ID (1)                              /*!< @brief ID of SYSINIT API */
#define SYSINIT_INVALID_COMPONENT_HANDLE 0xFFFFFFFF     /*!< @brief Invalid SYSINIT component handle. */
#define MAX_COMPONENT_NAME_SIZE 32U                     /*!< @brief Maximum length of component name */

#define SYSINIT_API_ACTION_PARAM_HANDLE_ILLEGAL   (0U) /*!< @brief An illegal value for a param handle of type #SYSINIT_API_ACTION_PARAM_HANDLE */
#define SYSINIT_API_ACTION_REQUEST_HANDLE_ILLEGAL (0U) /*!< @brief An illegal value for a request handle of type #SYSINIT_API_ACTION_REQUEST_HANDLE */

/** @brief The set of status codes used by SYSINIT.
  * @see #SYSINIT_STATUS_OK
  * @see #SYSINIT_STATUS_NOT_OK
  * @see #SYSINIT_STATUS_IPC_PROBLEM
  * @see #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  * @see #SYSINIT_STATUS_NOT_IMPLEMENTED
  */
typedef uint32_t SYSINIT_STATUS;

/** @brief This enum is used to inform the client component that it should change run level state. A component should only ever enter
    a new state when requested to by SYSINIT. The component shall be requested to change state via the callback registered in the
    function #SYSINIT_StartComponents().
 */
typedef enum SYSINIT_RunLevelRequest_Tag{
  SYSINIT_RunLevelRequestUndef=0,
  SYSINIT_RunLevelRequestInitialise, /*!< @brief This is a request for the server side of the component to intialise IPC (if used) and begin listening on its IPC interfaces.*/
  SYSINIT_RunLevelRequestPrepare, /*!< @brief This is a request for the component to enter Initialised state.*/
  SYSINIT_RunLevelRequestActive, /*!< @brief This is a request for the component to enter Active state.*/
  SYSINIT_RunLevelRequestPVR,    /*!< @brief This is a request for the component to enter PVR state */
  SYSINIT_RunLevelRequestStandby, /*!< @brief This is a request for the component to enter Standby state.*/
  SYSINIT_RunLevelRequestShutdown, /*!< @brief This is a request for the component to enter Shutdown state.*/
  SYSINIT_RunLevelRequestLastValue
} SYSINIT_RunLevelRequest;

/** @brief Action types */
typedef enum SYSINIT_API_ACTION_TYPE_TAG
{
    SYSINIT_API_ACTION_TYPE_UNDEF = 0,

    SYSINIT_API_ACTION_TYPE_ActivateDisk,   /*!< @brief The "ActivateDisk" action type. */
    SYSINIT_API_ACTION_TYPE_DeactivateDisk, /*!< @brief The "DeactivateDisk" action type. */

    SYSINIT_API_ACTION_TYPE_LAST
} SYSINIT_API_ACTION_TYPE;


/** @brief Action execution rounds */
typedef enum SYSINIT_API_ACTION_ROUND_TAG
{
    SYSINIT_API_ACTION_ROUND_UNDEF = 0,

    SYSINIT_API_ACTION_ROUND_START,     /*!< @brief The "start action" round. */
    SYSINIT_API_ACTION_ROUND_FINISH,    /*!< @brief The "finish action" round. */

    SYSINIT_API_ACTION_ROUND_LAST
} SYSINIT_API_ACTION_ROUND;

/** @brief Action event types */
typedef enum SYSINIT_API_ACTION_EVENT_TAG
{
    SYSINIT_API_ACTION_EVENT_UNDEF = 0,
    SYSINIT_API_ACTION_EVENT_COMPLETED,             /*!< @brief This event indicates that the action has completed. */
    SYSINIT_API_ACTION_EVENT_LAST
} SYSINIT_API_ACTION_EVENT;

typedef uint32_t SYSINIT_ComponentHandle;   /*!< @brief Handle used to identify a specific component. */


/** @brief Function pointer type used by SYSINIT to request the component change run level state.
  * @param[in]  newstate The run level state that the client should change to.
  * @param[in]  handle An identifier unique to the component being addressed.
  */
typedef SYSINIT_STATUS (* SYSINIT_RequestRunLevelChange) ( SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle );

/** @brief SYSINIT_ComponentRunLevelStruct Holds details of component's name and initialisation function
 */
typedef struct SYSINIT_ComponentRunLevelStruct_Tag
{
    uint8_t *componentName;                             /*!< @brief Name of the component to which the following initialisation function is related. This name must exist in the component start up config file. This field shall consist of a null terminated byte array. This text shall not exceed #MAX_COMPONENT_NAME_SIZE bytes.*/
    SYSINIT_RequestRunLevelChange initFunctions;/*!< @brief The initialisation function of the component described above.*/
} SYSINIT_ComponentRunLevelStruct;

/** @brief SYSINIT action parameters bag handle. */
typedef uint32_t SYSINIT_API_ACTION_PARAM_HANDLE;

/** @brief Unique action request handle - for requests to SYSINIT to execute an
  * action sequence, and also for SYSINIT requests to components to execute a
  * component action.
  */
typedef uint32_t SYSINIT_API_ACTION_REQUEST_HANDLE;

/**@brief Initialises SYSINIT's client library
  * @param[in] argc Number of arguments as passed into the process main().
  * @param[in] argv[] Array of character pointers as passed into the process main().{HANDLE}
  * @pre #SYSINIT_ClientInit should only be called from the main() function of each process, it should not
  *  be called by individual components within a process.
  * @post The SYSINIT component client library shall be available for use.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_IPC_PROBLEM
  *
  * Initialises SYSINIT's client library, this MUST be called by the main() function of each process.
  */
SYSINIT_STATUS SYSINIT_ClientInit(int argc, char *argv[]);

/** @cond PRIVATE_API */

/**@brief Initialises the SYSINIT server.
  * @param[in] argc Number of arguments as passed into the process main().
  * @param[in] argv[] Array of character pointers as as passed into the process main().{HANDLE}
  * @retval #SYSINIT_STATUS_NOT_OK
  * @retval #SYSINIT_STATUS_OK
  *
  * Initialises SYSINIT server, must be called by the main() function of the process containing the SYSINIT server.
  */
SYSINIT_STATUS SYSINIT_SERVER_Init(int argc, char *argv[]);

/** @brief Returns the SYSINIT version string.
  * @param[out] pStaticVersionString null terminated version string.
  * @retval #SYSINIT_STATUS_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
SYSINIT_STATUS SYSINIT_GetVersionString(char *pStaticVersionString);

/** @endcond */

/** @brief Shall launch the initialisation functions of each component.
  * @param[in] numberOfComponents The number of component initialisation functions to be called.
  * @param[in] initialisationList List of initialisation functions to be called.
  * @pre #SYSINIT_ClientInit() has been called.
  * @pre None of the component names in the #SYSINIT_ComponentRunLevelStruct instance shall be null.
  * @post One start components message per component shall be sent to the server.
  * @post A SYSINIT handle shall be created per component.
  * @post The component callbacks and associated SYSINIT handles shall be stored in an internal structure.
  * @retval #SYSINIT_STATUS_OK
  * @retval #SYSINIT_STATUS_ACTION_NOT_ALLOWED
  * @retval #SYSINIT_STATUS_NOT_OK
  *
  * Shall register the run level callbacks for all components within a process. This function must be
  * called from the main() function of all processes in the system. This function allows SYSINIT to control and
  * synchronise the initialisation of all components.
  */
SYSINIT_STATUS SYSINIT_StartComponents(uint32_t numberOfComponents, SYSINIT_ComponentRunLevelStruct *initialisationList);

/* @} */

#ifdef __cplusplus
};
#endif


#endif /* SYSINIT_COMMON_H_INCLUDED */


/*
    Copyright (c) NDS Limited 2006
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef PPPD_COMMON_H_
#define PPPD_COMMON_H_

/** 
@if STANDALONE_ICD
@mainpage PPPD_COMMON ICD Main Page
@par common services
- @ref PPPD_COMMON
@endif
*/


/** 
 * @defgroup PPPD_COMMON   PPPD_COMMON: PPPD Common API Functions
 */

/** @addtogroup PPPD_COMMON
  * @par Overview
	 Library to handle client connection to PPP server.
  *  @{
  */

#include "system_common.h"

#ifdef SYSINIT
#include "sysinit_common.h"
#endif

#include <evolution_common.h>


/* Note - this should normally be defined in system_common.h but this is a special test header */
/* Interface ID for PPPD */
#define PPPD_API         (1)   /* The interface Id */


/* Success or failure values for exit status of API methods.
   Indicates if a method has executed successfully or gives a reason for the failure.
   Further more specific failure reason codes will be added as they are identified.
*/
#define PPPD_STATUS_OK                       (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_NONE,  0))
        /*!< @brief Success. */
#define PPPD_STATUS_NO_MEMORY                (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  1))
        /*!< @brief There was not enough memory to properly initiate the connection.
         * This happens usually after the CONNECTION ESTABLISHED report from the appropriate callback. */  
#define PPPD_STATUS_BUSY_TONE                (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  2))
        /*!< @brief The server could not be called (the modem reported a BUSY error condition).
         * This may only happen when using a modem (not a straight serial line). */  
#define PPPD_STATUS_LINE_ERROR               (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  3))
        /*!< @brief The phone line is not plugged in or if the line is already in use.
         * This may only happen when using a modem (not a straight serial line). */  
#define PPPD_STATUS_NO_DIAL_TONE             (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  4))
        /*!< @brief The telephone line used doesn’t present a dial tone. */  
#define PPPD_STATUS_NO_ANSWER                (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  5))
        /*!< @brief The connection failed caused by the remote system failing to answer the incoming call. */  
#define PPPD_STATUS_PHONE_HUNG_UP            (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  6))
        /*!< @brief The connection failed caused by the remote system hanging up the call after answering. */  
#define PPPD_STATUS_NO_CART_INSERTED         (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  7))
        /*!< @brief The connection failed because bi-lateral authentication could not proceed since the smart card wasn’t inserted. */  
#define PPPD_STATUS_AUTHENTICATION_ERROR     (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  8))
        /*!< @brief The physical connection has been established, but the CHAP/PAP/whatever authentication phase has failed. */  
#define PPPD_STATUS_NCP_ERROR                (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE,  9))
        /*!< @brief The connection failed because the PPP connection couldn’t be established whereas the authentication successed. */  
#define PPPD_STATUS_MODEM_UNINITIALIZED      (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 10))
        /*!< @brief The connection failed because the modem was uninitialized.
         * This normally occurs when the session is quickly disconnected and reconnected. */  
#define PPPD_STATUS_INVALID_OPTIONS          (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 11))
        /*!< @brief At least one of PPP options is not well given or not supported. */  
#define PPPD_STATUS_INVALID_INTERFACE_NAME   (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 12))
        /*!< @brief The interface name parameter is not valid. */  
#define PPPD_STATUS_TTY_LOCKED               (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 13))
        /*!< @brief The TTY peripheral is already used. */  
#define PPPD_STATUS_TIMEOUT 				 (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 14)) 
		/*!< @brief Timeout reached while trying to establish PPP connection. */
#define PPPD_STATUS_NOT_SUPPORTED 			 (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 15)) 
		/*!< @brief Indicates that a requested feature is not supported. */
#define PPPD_STATUS_FAILURE                  (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 16))
        /*!< @brief The operation failed Due to some internal errors. */  

#define PPPD_STATUS_OPEN_ABORTED                  (SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, PPPD_API, SEVERITY_SEVERE, 17))
        /*!< @brief The operation was aborted in the middle*/  





/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string 
  *  @retval #PPPD_STATUS_OK if success. 
  *  @retval #PPPD_STATUS_NOT_SUPPORTED if this functionality is not supported.
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  *
  */

SYSTEM_STATUS PPPD_GetVersionString(char *pStaticVersionString);

/**  @brief Initialises the component client's library
  *  @retval #PPPD_STATUS_OK if success.
  *	 @retval #PPPD_STATUS_FAILURE in case of failure.
  *
  *  Initializes the component's client library
  */

SYSTEM_STATUS PPPD_Init(void);

/**  @brief Terminates the component client's library
  *	 @retval #PPPD_STATUS_OK if success.
  *	 @retval #PPPD_STATUS_FAILURE in case of failure.
  *
  *  Terminates the component's client library and free all resources
  */
SYSTEM_STATUS PPPD_Term(void);

/** @brief Function to change the state of the PPPD server
  * @param[in] newstate The run level state that the client should change to
  * @param[in] handle An identifier unique to the component being addressed
  */
SYSINIT_STATUS PPPD_RunLevelRequest(EVOLUTION_RunLevelRequest newstate,
                                    EVOLUTION_ComponentHandle handle);


/** @} End of group belonging PPPD_COMMON*/
#endif /* PPPD_COMMON_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */


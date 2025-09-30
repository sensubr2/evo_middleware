/*
  ===========================================================================
  Copyright (c) NDS Limited 2006
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

/** 
 * @addtogroup SD_SESSION_DESCRIPTION
 * The following is the description of SD Connection.
 *  @{
 *    This API defines the SD Session module.  
 *    The SD Session is handling ams session info
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
 * @brief handle session 
 *
*/
/** @}
 * End of group belonging
 */

#ifndef SD_CONN_SESSION_H
#define SD_CONN_SESSION_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "asmlib_sd.h"
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_parser.h"
#include "asm_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_INTERNAL_DATATYPES
 * The following typedefs and definitions belong to group SD internal datatypes
 *  @{
 */

/**
 * @brief Session object
 */
typedef struct _SD_CONN_SESSION
{  
	ASM_COMMON_SESSION_HANDLE asm_session_handle; /*!< @brief session number */  
	ASM_TYPES_SESSION_TYPE   session_type; /*!< @brief session type, currently: live or record */
    bool            is_active;     /*!< @brief whether signals recieved on this session should be raised to client */
	ASMLIB_SD_ASM_SESSION_STATE session_state; /*!< @brief whether corresponding mcm connection is running or suspended */

    SD_SHARED_SESSION      *p_session;     /*!< @brief pointer to shared session that holds this session */

    /* parsing info */
    SD_PARSER       *p_parser;      /*!< @brief pointer to parser */
} SD_CONN_SESSION;

/** @}
 * End of group belonging
 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @addtogroup SD_INTERNAL_API
 * The following typedefs and definitions belong to group SD_INTERNAL_API
 *  @{
 */

/*===========================================================================*/
/** @brief Init the session module.
  
    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_Init(void);

/*===========================================================================*/
/** @brief Terminate the session module.
  
    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_Term(void);

/*===========================================================================*/
/** @brief Opens a signaling session.
  
    Open a new session for gathering signaling info.


    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_Open(
    SD_CONN_SESSION *p_this,
    SD_SHARED_SESSION    *p_session,
    ASM_COMMON_SESSION_HANDLE    conn_session,
    ASM_TYPES_SESSION_TYPE   session_type);

/*===========================================================================*/
/** @brief Close a signaling session.
  
    @param[in]  session_id           The session id to close.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_Close(
    SD_CONN_SESSION *p_this);

/*===========================================================================*/
/** @brief Activate the connection. 

    An activated connection raises signaling events.
    Since all connections are opened on the same src locator, the same 
    signaling info is being raised from all connections in the same session. 
    To save the buffers/parsing time, read and raise the signaling info only 
    from one of the connections in the same session each time. 
    This function sets a specific connection to be "active", i.e. read the 
    device's buffer, parse it and raise the info to session (if needed).

    @note Is this activation mechanism really helps anything ? 
    1. It doesn't save the buffers that are in any case being alocated by the 
    drivers layer.
    2. The parsing is not being done in any case for event id's that were 
    raised already.
    - What is being saved:
    1. parsing time to get the event id from the device's buffer.
    2. comparison of this id to the session "last reported ids". 
    - Known bug:
    ---- only if working with CDI devices directly
    ---- if active connection is the live connection
    ---- the splicing part disconnects the demux from live and move it to 
    playback. From this point we stop getting any signaling info from the live
    ---- if record connection is opened, need to make sure that only the record
    is the "activated" connection.
    ---- if record is not opened, cannot support "in-point" splice point. 
    Bug: we will never get back from ads, after splicing, if the splice event 
    included only the "out-point" PTS.
    @note end.

    @return #ASM_COMMON_STATUS_OK 	   -- The operation succeeded.
    @return #XSTATUS_ALREADY_EXIST -- The connection number already 
                                      exist in this session.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_Activate(
    SD_CONN_SESSION *p_this);

/*===========================================================================*/
/** @brief De-Activate the connection.

    Stop raising events for this connection.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return #XSTATUS_NOT_EXIST  -- The session doesn't exist in this shared session.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_DeActivate(
    SD_CONN_SESSION *p_this);

/*===========================================================================*/
/** @brief query connection activation
    
    check if connection is activated or not.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return #XSTATUS_NOT_EXIST  -- The session doesn't exist in this shared session.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_IsActive(
      const SD_CONN_SESSION *p_this,
     bool         *p_is_valid,
     bool         *p_is_active);

/*===========================================================================*/
/** @brief Sets the session state (if mcm connection is running or suspended).

	We know about change of status from notifications from mpl.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_SetState(
     SD_CONN_SESSION *p_this,
	 ASMLIB_SD_ASM_SESSION_STATE session_state);
/*===========================================================================*/
/** @brief Returns session state (if mcm connection is running or suspended).

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_CONN_SESSION_IsStateRunning(
     const SD_CONN_SESSION *p_this,
	 bool *isStateRunning);

/** 
 * @brief Returns the asm session handle
 * @pre SD_CONN_SESSION_Open
 * 
 * @param p_this pointer to connection object
 * @param ph_curr_asm_session returned asm session handle
 * 
 * @return ASM_COMMON_STATUS_OK upon success
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
SYSTEM_STATUS SD_CONN_SESSION_GetASMSessionHandle(
														  const SD_CONN_SESSION *p_this,
														  ASM_COMMON_SESSION_HANDLE   *ph_curr_asm_session);

/** 
 * @brief check if conneciton is valid 
 * @pre SD_CONN_SESSION_Open
 * 
 * @param p_this pointer to conneciton object
 * 
 * @return ASM_COMMON_STATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
bool SD_CONN_SESSION_IsValidConn(
     const SD_CONN_SESSION *p_this);

/** @}
 * End of group belonging
 */

#endif /* SD_CONN_SESSION_H */

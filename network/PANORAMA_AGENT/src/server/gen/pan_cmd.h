/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*
	Command execution API
*/

#ifndef _PAN_CMD_H_
#define _PAN_CMD_H_

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "pan_common.h"
#include "panmw.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define PAN_CMD_MAX_RESULT_LENGTH	(50U)		/* max result length, returned from PANMW_M2P_Cmd_Response */

/** @brief Callback to notify command execution result.
	@param[in] cmd_key - the cmd key that has finished
	TODO: is stat really needed ??
*/
typedef void (*PAN_CMD_CB)(char * cmd_key, uint32_t stat);

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initializer for PAN_CMD module
	@retval PAN_STATUS_OK on success
	@retval other on error
*/
SYSTEM_STATUS PAN_CMD_Init(void);

/*===========================================================================*/
/** @brief Terminator for PAN_CMD module. Corrently, empty function.
	@retval PAN_STATUS_OK on success
	@retval other on error
*/
void PAN_CMD_Term(void);

/*===========================================================================*/
/** @brief Executes a command, recieved from ACS
	@param[in] cmd - the command to execute
	@param[in] cmd_data - command parameters
	@param[in] cmd_key - unique key to indentify command by ACS
	@param[in] notify_complete - whether to notify ACS about command execution completion
	@param[in] noify_cb - cb to notify to ACS about command execution completion.
						This callback will be called only if notify_complete = true.

	@retval PAN_STATUS_OK on success
	@retval PAN_STATUS_INVALID_ARGUMENTS, if MW reported PANMW_STAT_INVALID_ARGUMENTS
	@retval PAN_STATUS_FAILURE on other error
*/
SYSTEM_STATUS PAN_CMD_Exec(const char * cmd, 
						   const char * cmd_data, 
						   const char* cmd_key, 
						   bool notify_complete, 
						   PAN_CMD_CB noify_cb);

/*===========================================================================*/
/**  @brief function for reporting PAN_CMD request has failed
  *  
  *  @param[in] reqH: the request handle
  *  @param[in] reason: the failure reason
  */
void PAN_CMD_Failure_Response (PANMW_REQ_H reqH, PANMW_STAT status);


/*===========================================================================*/


#endif


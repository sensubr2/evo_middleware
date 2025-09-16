/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_COMMON_H
#define XPVT_TEST_COMMON_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvtypes_new_xi64.h"		
#include "xtvser_common.h"
#include "CUnit.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define MAX_NUM_XCONN 100
#define XPVR_TEST_NULL	0


/* all possible simulation scenarios */
typedef enum _SCENARIO_CODE
{
	E_LIVE_FIRST =														0,
	E_LIVE_CONN_SYNC_RUN_SYNC =											1,
	E_LIVE_CONN_ASYNC_RUN_SYNC =										2,
	
	E_LIVE_CONN_SYNC_RUN_SYNC_STOP_WAIT_PANEL_CONFIG_SYNC_FREE_SYNC =	3,
	E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED = 					4,		
	E_LIVE_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED = 				5,
	E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED =				6,
	E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC =					7,
	E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_SYNC = 						8,
	E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ASYNC = 						9,
	E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ERR_SYNC = 					10,
	E_LIVE_LAST	=														11,

	E_PLAY_FIRST =														12,
	E_PLAY_CONN_SYNC_RUN_SYNC =											13,
	E_PLAY_CONN_ASYNC_RUN_SYNC =										14,
	E_PLAY_CONN_SYNC_RUN_ASYNC =										15,
	E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC =						16,
	E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC =					17,
	E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC =					18,
	E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP =								19,
	E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED = 						20,
	E_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED = 					21,
	E_PLAY_LAST		=													22,
	
	E_TRANSCODE_CONN_ALL_ASYNC					  =                     23,
	E_TRANSCODE_CONN_ALL_SYNC					  = 					24,
	E_SCENARIO_CODE_NULL
} SCENARIO_CODE;

typedef enum _RCM_SCENARIO_CODE
{
	E_LIVE_CONN_SYNC_TUNER_ASSIGNED=									0,
	E_LIVE_CONN_SYNC_TUNER_PENDING=										1,
	E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_ASSIGNED=					2,
	E_RECORD_CONN_SYNC_TUNER_CONFLICT= 					3,
	E_RECORD_CONN_SYNC_TUNER_ASSIGNED_DISK_FULL=				4,
	E_LIVE_TUNER_LAST		=					5,
	E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED = 6,
	E_TRANSCODE_DECODER_PENDING = 7,
	E_TRANSCODE_DISK_PENDING = 8,
	E_RCM_SCENARIO_CODE_NULL
} RCM_SCENARIO_CODE;

/* per connection request - a flag designating the return value */
typedef enum _RETURN_FLAG
{
	E_RETURN_UNDEFINED    = 0,
	E_RETURN_OK_SYNC      = 1,
	E_RETURN_OK_ASYNC     = 2,
	E_RETURN_PENDING_ASYNC= 3,
	E_RETURN_IN_USE_SYNC =  4,
	E_RETURN_IP_ERR_ASYNC = 5,
	E_RETURN_ERR_SYNC	  = 6,
	E_RETURN_FLAG_NULL
} RETURN_FLAG;

/* The complete set of scenario flags */
typedef struct _SCENARIO_FLAGS 
{
	RETURN_FLAG conn_config_res;
	RETURN_FLAG conn_run_res;
	RETURN_FLAG conn_stop_res;
	RETURN_FLAG conn_free_res;
	RETURN_FLAG conn_set_speed;
	RETURN_FLAG conn_set_pos;
	RETURN_FLAG conn_sel_av;
	
} SCENARIO_FLAGS;
typedef struct _RCM_SCENARIO_FLAGS 
{
	RETURN_FLAG	rcm_tuner_assigned;
	XBOOL 		rcm_tuner_isPending;
	XBOOL rcm_tuner_isConflict;
	XBOOL rcm_disk_isAssigned;
	XBOOL rcm_decoder_isAssigned;
	XBOOL rcm_disk_isReserved;
} RCM_SCENARIO_FLAGS;

/* The log kept per xconnection request */
typedef struct _XCONN_TEST_LOG
{
	SCENARIO_CODE scenario;
	XULONG xclient_msgs[8];
	XUSHORT num_msgs;
	XBOOL active;
} XCONN_TEST_LOG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/		
/** @brief retrieve from the scenario_ctlg the scenario_flags of current_scenario
    @param[in]		sFlags		pointer to SCENARIO_FLAGS
    @param[out]		sFlags		pointer to SCENARIO_FLAGS
	@return XSTATUS_OK			if current_scenario is legal
	@return XSTATUS_ERROR		else
*/
PUBFUNC XSTATUS PVR_TESTS_GetCurrentScenarioFlags(SCENARIO_FLAGS *sFlags);
/*===========================================================================*/					
PUBFUNC XSTATUS PVR_TESTS_GetRCMCurrentScenarioFlags(RCM_SCENARIO_FLAGS * sFlags);

/*===========================================================================*/	
/** @brief retrieve the current_scenario in the main testing component
	@return SCENARIO_CODE		The code of the current running scenario

*/
PUBFUNC SCENARIO_CODE PVR_TESTS_GetCurrentScenario(void);
/*===========================================================================*/
//PUBFUNC SCENARIO_CODE PVR_TESTS_GetRCMCurrentScenario(void); 

/*===========================================================================*/		
/** @brief retrieve from the scenario_ctlg the scenario_flags of current_scenario
    @param[in]		scenario_index		index of scenario in scenario_ctlg
	@param[out]		sFlags				pointer to SCENARIO_FLAGS of scenario entry
	@return XSTATUS_OK					if scenario_index is legal
	@return XSTATUS_ERROR				else
*/		
PUBFUNC XSTATUS PVR_TESTS_GetScenarioFlags(SCENARIO_FLAGS *sFlags,SCENARIO_CODE scenario_index);
/*===========================================================================*/
PUBFUNC XSTATUS PVR_TESTS_GetRCMScenarioFlags(RCM_SCENARIO_FLAGS * sFlags,RCM_SCENARIO_CODE scenario_index);




#endif

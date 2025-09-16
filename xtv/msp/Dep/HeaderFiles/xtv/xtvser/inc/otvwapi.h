/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: OTV Wrapper API 

  ===========================================================================
  
\*****************************************************************************/
#ifndef _OTVWAPI_H_
#define _OTVWAPI_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum otvw_state{
	OTVW_STATE_UNDEF = 0,				/* Should not be returned. helps to catch bugs */
    OTVW_STATE_WORKING,					/* OTVW is working properly */
    OTVW_STATE_INIT_NOT_INITIALISED,	/* OTVW was not initialized yet */
    OTVW_STATE_INIT_IN_PROCESS,         /* OTVW init process is in progress */
    OTVW_STATE_INIT_FAILED,             /* OTVW init failed (data corruption or disk errors) */
    OTVW_STATE_INIT_TIMED_OUT,          /* OTVW init failed because of expiration of OTVW's internal init timeout */
	OTVW_STATE_SHUTDOWN_IN_PROCESS,	    /* OTVW is in the process of shutting down */
	OTVW_STATE_FATAL_ERROR,			    /* Fatal error discovered during run time (currently not used) */
	OTVW_STATE_MAX_COUNT
} OTVW_STATE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
int OTVW_GetState(int file_id, OTVW_STATE *pstate);
/*!<
  \Description: Gets OTV Wrapper status. Could be called at any time
  \Parameters:
		\- file_id : in, OTV's File identifiyer (currently not used)
		\- pstate  : out, The state of OTV Wrapper.
  \Returns:  0 on success
  		    -1 on error
\*===========================================================================*/
const char * OTVW_GetStateName (OTVW_STATE state);
/*!<
  \Description: Returns pointer to meaningful text describing the OTV Wrapper state.
  \Parameters:
		\- state : in, OTV Wrapper's state (from OTVW_GetState)
  \Returns:  pointer to meaningful text describing the OTV Wrapper state
\*===========================================================================*/
unsigned long OTVW_GetOtvwInitDuration (int file_id);
/*!<
  \Description: Returns the duration of the last OTVW init process (per file_id) in mSec
  \Parameters:
		\- file_id : in, OTV's File identifiyer (currently not used)
  \Returns:  The duration of the last OTVW init process (mSec)
\*===========================================================================*/
int OTVW_TryRecover (int file_id);
/*!<
  \Description: Try to recover OTV Wrapper's database (per file_id).
				Should only be called if OTV Wrapper state is OTVW_STATE_INIT_TIMED_OUT.
  \Parameters:
		\- file_id : in, OTV's File identifiyer (currently not used)
  \Returns:  0 on success of recovery
  		    -1 on any error
\*===========================================================================*/


#endif  /* _OTVWAPI_H_ */





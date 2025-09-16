/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: A watcher allows registering for receiving notifications X seconds
  before Points Of Interest (POIs) occur, where X is a parameter of the Watcher.
  Jobs are responsible for returning their POIs, which are project specific.

  The Watcher's client is notified via its registered callback.
  A Watcher has at most one client.
 
  Watchers are invalid whilst system time is unavailable.
  
\*****************************************************************************/

#ifndef _WATCHER_H_
#define _WATCHER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "rcm.h"
#include "observed_container.h"
#include "alarm.h" /* For timers */
#include "job.h"
#include "views_manager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef RCM_PATCHES
/* Maximum number of Watchers in the system. Move to a project specific file !!*/
#define MAX_WATCHERS						(1)
#endif /* RCM_PATCHES */

typedef	struct _WATCHER_VIEW_DATA
{
	int				type;
	XULONG			time;
}WATCHER_VIEW_DATA;
/*===========================================================================*/
typedef XSTATUS (*WATCHER_CLIENT_CALLBACK) (
								_in_	XRCM_JOB_HANDLE		job_handle);
/*!<
  \Description: Callback that WATCHER's client has to supply in order to be 
  notified on timer expiration.
  \Parameters: 
      \- job_handle : Handle to the job that its timer was expired.
  \Returns: void.
\*===========================================================================*/
typedef	unsigned short	WATCHER_ID;
typedef struct _WATCHER
{
	/* The job to be watched. */
	XRCM_JOB_HANDLE					job_handle;
	/* pre start-time duration. */ 
	int								x_seconds_before;


	VIEW_REFERENCE					*p_view_ref;
	/* Array of clients' functions to be called on timer expiration. */
	WATCHER_CLIENT_CALLBACK			client_callback;

	/* use for Set_ABS function. */
	/* Timer that that the watcher is using. */
	ALARM_ABS						timer;
	
	/* Used for debug purposes only. 
	indicates that we assume timer is currently set. 
	It may have both false positive and negative. */
	XBOOL							is_timer_set;

	/* watcher id */
	WATCHER_ID						id;

}WATCHER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void WATCHER_MW_Tuned(void);
/*!<
	\Description: Notifies the watcher that the MW is tuned and time is 
	available.
	\Parameters:
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	WATCHER_Create(
					_in_	int							x_seconds_before,
					_out_	WATCHER_ID					*p_watcher_id);
/*!<
  \Description: Creates a new WATCHER. The new WATCHER will notify its clients
  X seconds before the next event.
  The value for X is set only once, on creation of the WATCHER.
  \Parameters:
	  \- x_seconds_before : The value of 'X seconds before'.
	  \- p_wathcer_id : An identifier for the created Watcher.
  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS WATCHER_RegisterClient(
					_in_	WATCHER_ID						watcher_id,
					_in_	WATCHER_CLIENT_CALLBACK		client_callback);
/*!<
  \Description: Set a Watcher client for handling event notifications 
  regarding the watched job. 
  A Watcher can have at most 1 registered client. If the Watcher already
  has a client set it is overridden.
  \Parameters: 
      \- watcher_id : The watcher for which a client is registered
      \- client_callback : The client to register
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	void WATCHER_UnRegisterClient(
					_in_	WATCHER_ID						watcher_id);
/*!<
  \Description: Resets the Watcher's registered client.
  \Parameters: 
      \- watcher_id : The Watcher whose client is removed
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
#endif /* _WATCHER_H_ */




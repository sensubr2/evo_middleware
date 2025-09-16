/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Definition of a Reminder Booking Conflict.
  
\*****************************************************************************/


#ifndef _REMINDER_BOOK_CONF_H_
#define _REMINDER_BOOK_CONF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"
#include "conflict_private.h"
#include "conflict_policy.h"
#include "views_manager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Resolution buffer provided to conflict sessions.
 * The resolution buffer is the session's "drawing board" where jobs can be
 * canceled as part of a conflict resolution */
typedef struct _REMINDER_BOOK_RESOLUTION_BUFFER {

	/* Denote whether this resolution buffer is currently in use */
	XBOOL							is_occupied;
	/* Buffer for canceled jobs */
    SESSION_RESOLUTION_INSTRUCTION   buffer[MAX_JOBS_IN_REMINDER_CONFLICT]; 

} REMINDER_BOOK_RESOLUTION_BUFFER;

/* The reminder booking conflict object */
struct _REMINDER_BOOK_CONFLICT {

	/* Interface */
    CONFLICT                        abstract_conflict;

	/* Private data */
    REMINDER_BOOK_RESOLUTION_BUFFER    resolutions_buffer[MAX_CONF_SESSIONS]; /* resolutions buffer */

	/* strategy applying to conflict */
	XRCM_STRATEGY_VAL		conflict_strategy;
	
    BOOK_CONF_TIME_SCALE	time_scale;		/* The conflict time scale */
    OBC						obc_ref;		/* reference to OBC */
	VIEW_REFERENCE			*p_rbc_view_ref;/* reminder booking view */

	/* Conflict Information - initiating job*/
	XRCM_JOB_HANDLE			initiating_job;

	/* XCLIENT_ID of initiating EPG */
	XCLIENT_ID				resolver;

    /* for current support for getInitiatingJob query */
    XRCM_QUERY_HANDLE       initiating_query_id;
	
	/* The job which triggered the conflict */
	XBOOL					  is_temp_job_created; 			

};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void REMINDER_BOOK_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt);
/*!<
	\Description: Sets reminder booking conflicts virtual functions into given table.
	\Parameters: 
		\- p_vt : Initialized
	\Returns: void
\*===========================================================================*/

#endif /* _REMINDER_BOOK_CONF_H_ */


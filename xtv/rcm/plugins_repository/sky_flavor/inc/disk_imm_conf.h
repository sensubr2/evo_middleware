/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Defines an immediate disk conflict, and builds its Virtual Table.
  Defines the disk conflict's resolution buffer later used by the conflict's
  sessions.
  Defines the information relevant to this conflict.
  
\*****************************************************************************/


#ifndef _DISK_IMM_CONF_H_
#define _DISK_IMM_CONF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"
#include "conflict_private.h"
#include "xtv1_037.h"
#include "conflict_query.h"
#include "views_manager.h"
#include "job_private.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_DISK_IMM_QUERY_SETS		(1)
#define MAX_DISK_IMM_INITIATING_JOBS (4)


/* The resolution buffer this conflcit supplies it's sessions. 
This is the session's "drawing board" where jobs can be cancelled and restored 
as part of a conflict resolution.*/
typedef struct _DISK_IMM_RESOLUTION_BUFFER
{
	XBOOL							is_occupied;
	SESSION_RESOLUTION_INSTRUCTION	buffer[MAX_DISK_IMM_QUERY_SIZE];
} DISK_IMM_RESOLUTION_BUFFER;

typedef enum _E_DIC_CREATION_CAUSE
{
	E_DIC_CREATION_CAUSE_UNDEF = 0,
	E_DIC_CREATION_CAUSE_RESOURCE_UPDATE,
	E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT,
	E_DIC_CREATION_CAUSE_LAST
} E_DIC_CREATION_CAUSE;

typedef enum _E_DISK_IMM_RESOLUTION_STRATEGY
{
	E_DISK_IMM_RESOLUTION_STRATEGY_UNDEF,
	
	/* Check that enough disk space was freed / recording stopped such that
	free quota space > quota limit */
	E_DISK_IMM_RESOLUTION_STRATEGY_ABOVE_LIMIT,
	/*  Check that enough disk space was freed / recording stopped such that
    free quota space - estimated size required for initiating job > limit */ 
	E_DISK_IMM_RESOLUTION_STRATEGY_CONSIDER_COMPLETENESS,

	E_DISK_IMM_RESOLUTION_STRATEGY_LAST
} E_DISK_IMM_RESOLUTION_STRATEGY;

/* Disk immediate conflict info. See EXTENDED_CONFLICT_INFO for details */
typedef struct _DISK_IMM_CONF_INFO
{
	E_DIC_CREATION_CAUSE				creation_cause;
	E_DIC_CREATION_CAUSE				prev_creation_cause;
	RCM_HOST_ID							host_id;
	RCM_RESOURCE_INSTANCE_ID			instance_id;
    XQUOTA_ID                           quota_id;
	union
	{
		/* Relevant if creation_cause == E_DIC_CREATION_CAUSE_RESOURCE_UPDATE */
		RCM_DISK_UPDATE_INFO			resource_update_info;

		/* Relevant if creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT*/
		XRCM_JOB_HANDLE					assigning_job;

	} specific;
} DISK_IMM_CONF_INFO;


/* Disk Immediate Conflict Asynchronous Resolution Timers */
typedef struct _DIC_ASYNC_RESOLUTION_CONTEXT_TIMERS {

	/* timer for opening a session */
	ALARM_REL session_timeout;

	/* timer for releasing all conflict handles. */
	ALARM_REL cleanup_timeout;
} DIC_ASYNC_RESOLUTION_CONTEXT_TIMERS;

/* Jobs that failed to assign disk and initiated a disk conflict */
typedef struct _DIC_ASSIGNMENT_TRIGGERS {
	/* Job that failed to assign disk */
	XRCM_JOB_HANDLE		job;
	/* ID of client notified of conflict caused by this job */
	XCLIENT_ID			notified_client_id;
} DIC_ASSIGNMENT_TRIGGERS;

/* Asynchronous resolution session context */
typedef struct _DIC_ASYNC_RESOLUTION_CONTEXT {

	/* Context timers */
	DIC_ASYNC_RESOLUTION_CONTEXT_TIMERS	timers;

	/* Client id of notified application */
	XCLIENT_ID					client_id;

	/* Client destination */
	XULONG						client_dest;
	
	/* Reference of view containing job to delete */
	VIEW_REFERENCE				*p_job_to_delete_view_ref;
	/* Job handle of job offered for deletion */
	XRCM_JOB_HANDLE				job_to_delete_arr[MAX_DISK_IMM_QUERY_SIZE];
	int							num_jobs_to_delete;
	RCM_JOB_HANDLE_SET			lowest_priority_deletion_offer;

	/* Reference of view containing job to stop */
	VIEW_REFERENCE				*p_job_to_stop_view_ref;
	/* Job handle of job offered to stop */
	XRCM_JOB_HANDLE				job_to_stop_arr[LP_ACTIVE_RECORDINGS_VIEW_SIZE];
	int							num_jobs_to_stop;

	/* Sufficient set offer, and actual size of the array */
	XRCM_JOB_HANDLE				sufficient_set_to_delete_arr[MAX_DISK_IMM_QUERY_SIZE];
	RCM_JOB_HANDLE_SET			sufficient_set_to_delete;

	XRCM_JOB_HANDLE				sufficient_job_to_stop_arr[MAX_DISK_IMM_INITIATING_JOBS];
	RCM_JOB_HANDLE_SET			sufficient_job_to_stop;

	/* Flag denoting whether this context session has already been used
	in the conflict. */
	XBOOL						is_used_context;

	/* Flag denoting whether context's resolver has released
	its conflict handle */
	XBOOL						released_by_client;	
	
	/* Effective disk mode */
	E_XRCM_DISK_CONF_MODE		effective_disk_conf_mode;

} DIC_ASYNC_RESOLUTION_CONTEXT;

typedef XULONG DIC_SIMULATION_ID;	/*!< @brief Id of simulation within a conflict */
#define DIC_SIMULATION_ID_ILLEGAL	(0xFFFFFFFF) /*!< @brief Illegal simulation id */

typedef struct _DIC_SIMULATION_CONTEXT
{
	DIC_SIMULATION_ID			simulation_id;
	/* array of gathered releasing jobs (stopped/deleted) - for IsConflictExist query */
	XRCM_JOB_HANDLE			canceled_jobs_arr[MAX_DISK_IMM_QUERY_SIZE];
	int						canceled_jobs_num;
	/* corresponds to the above canceled_jobs_arr - to denote for each job if it should be deleted or stopped */
	XBOOL					for_delete_arr[MAX_DISK_IMM_QUERY_SIZE];

} DIC_SIMULATION_CONTEXT;

struct _DISK_IMM_CONFLICT
{
	/* Interface */
	CONFLICT					abstract_conflict;

	/* Private data */

	/* Buffer disk immediate resolutions to use */
	DISK_IMM_RESOLUTION_BUFFER	resolutions_buffer[MAX_CONF_SESSIONS]; 
	
	/* Conflict info */
	DISK_IMM_CONF_INFO			conf_info;

	/* Reference of view containing job to delete */
	VIEW_REFERENCE				*p_job_to_delete_view_ref;
	/* Job handle of job offered for deletion */
	XRCM_JOB_HANDLE				job_to_delete;

	/* Reference of view containing job to stop */
	VIEW_REFERENCE				*p_job_to_stop_view_ref;
	/* Job handle of job offered to stop */
	XRCM_JOB_HANDLE				job_to_stop_arr[LP_ACTIVE_RECORDINGS_VIEW_SIZE];
	int							num_jobs_to_stop;

	/* Job handles of jobs that failed to assign disk and caused a disk
	conflict. Jobs are removed from this array once the handle of
	the conflict they caused is released */
	DIC_ASSIGNMENT_TRIGGERS		conflict_triggers[MAX_CLIENT_INSTANCES];
	int							num_conflict_triggers;			
	
	/* Disk mode when conflict occured */
	XDEL_MODE					disk_mode;

	/* Reference count - how many conflict handles were issued.
	Conflict is destroyed only when all of it's dispersed handles
	were released */
	int							handles_issued;

	/* This conflict's external resolution sessions */
	DIC_ASYNC_RESOLUTION_CONTEXT resolvers[MAX_CLIENT_INSTANCES];

	DIC_SIMULATION_CONTEXT		simulation;

	XBOOL						override_resolution;
#ifdef RCM_PATCHES
    /* temp until isRelevant API is implemented */
    XBOOL                       is_relevant;

	/* Until we get an XCLIENT_ID in XRCM_GetConflictInfo()
	or this information is retrieved by a query.
	This should be part of an async resolution context. */
	E_XRCM_DISK_CONF_MODE		effective_disk_conf_mode;
#endif /* RCM_PATCHES */

};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DISK_IMM_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt);
/*!<
  \Description: Sets the conflict virtual functions
  \Parameters: 
 \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void DISK_IMM_Init(void);
/*!<
  \Description: Class initializations: init static, register to messages etc.
  \Parameters: None
  \Returns:    None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISK_IMM_IsRelevantForInstance(
                                _in_   CONFLICT                *p_conflict,
                                _in_   EXTENDED_CONFLICT_INFO  *p_info,
                                _out_  XBOOL                    *is_relevant);
/*!<
  \Description: Class initializations: init static, register to messages etc.
  \Parameters: None
  \Returns:    None
\*===========================================================================*/



#endif /* _DISK_IMM_CONF_H_ */

/*****************************************************************************\
   Copyright (C) 2005  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Purpose: Defines an Immediate Tuner Conflict, and builds and supplies API
   for it's construction.
   In addition, the relevant conflict information for Tuner Immediate Conflicts
   is defined here.

\*****************************************************************************/

#ifndef _TUNER_IMM_CONF_H_
#define _TUNER_IMM_CONF_H_


/*****************************************************************************\
   \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"
#include "rcm_proj_defs.h"
#include "conflict_private.h"
#include "xtv1_037.h"
#include "views_manager.h"

/*****************************************************************************\
   \Definitions
\*****************************************************************************/

/* The resolution buffer this conflict supplies it's sessions.
   This is the session's "drawing board" where jobs can be cancelled and restored
   as part of a conflict resolution.*/
typedef struct _TUNER_IMM_RESOLUTION_BUFFER
{
	XBOOL							is_occupied;
	SESSION_RESOLUTION_INSTRUCTION	buffer[MAX_JOBS_IN_TUNER_IMM_RESOLUTION];
} TUNER_IMM_RESOLUTION_BUFFER;


typedef enum F_OPEN_VIEWS
{
	F_OPEN_VIEWS_NONE				= 0x0,
	F_OPEN_VIEW_AFFECTING_JOBS		= 0x1,
	F_OPEN_VIEW_DEPENDENT_JOBS		= 0x2,
	F_OPEN_VIEW_ACTIVE_RECORDINGS	= 0x4,
	F_OPEN_VIEW_LAST
}F_OPEN_VIEWS;
typedef XULONG   OPEN_VIEWS;

/* The conflict information a Tuner Immediate Conflict holds */
typedef struct _TUNER_IMM_CONF_INFO
{
	/* True if viewer pressed backup in order to resolve the conflict.*/
	XBOOL	is_monitored_job_cancelled;
	/* indicates that the conflict started as result of assign request for tuner that failed.
	   (It will not be set if the reason for the failure is pre assign hooks) */
	XBOOL	tuner_denied;

	/* indicates that the conflict started as result of assign request that failed
	   due to conflict policy rule that forbids two recordings on same service with live */
	XBOOL	same_service_with_live;

	/* indicates that the conflict started as result of GetConflictHandle call */
	XBOOL	is_get_conflict_handle;

	/* indicates that there is a conflict because of tbr and rb/rec on the live viewing channel */
	XBOOL    tbr_rb;

	/* If the conflict was created as result of AssignJobResources action,
	   the next field holds the handle of the job in the assignment process */
	XRCM_JOB_HANDLE job_in_assign;

	/* If an assign request for live failed due to channel change policy rule,
	   then this is the old live that caused the conflict. Otherwise it should be illegal */
	XRCM_JOB_HANDLE prev_live_in_channel_change;

	/* in case job_in_assigned is defined, this is its type */
	RCM_JOB_TYPE	job_in_assign_type;

	/* This handle defines what is the section for this conflict in
	   E_REC_PROP_TUNER_CONF_DATA property. In update context the conflict checks
	   if there is still conflict using the other use handle. The conflict has to
	   compare the information from the two views (each of the views is enabled using
	   a different use_handle.*/
	PROP_USE_HANDLE		rec_job_prop_handle[2];
	int					current_use_handle;
	OBC					obc;
	VIEW_REFERENCE		*p_affecting_jobs_view_ref;
	VIEW_REFERENCE		*p_dependent_jobs_view_ref;
	VIEW_REFERENCE		*p_active_recordings_view_ref;

	MONITORED_JOB_SET	conf_info_monitored_job_set;
	XLOCATOR			dummy_job_decoder_id_locator;
	/* Bit mask that indicates which view is opened.*/
	OPEN_VIEWS			open_views;
	RCM_JOB_HANDLE_SET	tune_option_jobs;
	XRCM_JOB_HANDLE		tune_option_buff[XRCM_MAX_TUNE_OPTIONS];
} TUNER_IMM_CONF_INFO;

typedef enum _E_TUNER_CONF_STATE
{
	E_TUNER_CONF_STATE_UNDEF = 0,

	/* The conflict can be referenced by external resolver, and the conflict
	   situation still exists */
	E_TUNER_CONF_STATE_REFERENCED_EXISTS,

	/* The conflict can be referenced by external resolver, the conflict
	   situation still exists and the monitored job is not protected anymore. */
	E_TUNER_CONF_STATE_REFERENCED_MONITORED,

	/* The conflict can NOT be referenced by external resolver, the conflict
	   is still monitored by RCM in case the conflict situation will end.
	   The conflict situation still exists and the monitored job is not protected anymore. */
	E_TUNER_CONF_STATE_MONITORED,

	/* The conflcit can be referenced by external resolver, the user cancelled the live
	   so it is not protected by RCM any more.*/
	E_TUNER_CONF_STATE_REFERENCED_RESOLVED,

	/* The conflict is not valid anymore */
	E_TUNER_CONF_STATE_TERMINATED,

	E_CONFLICT_STATE_LAST
}E_TUNER_CONF_STATE;

/* A Tuner Immediate Conflict Object */
typedef struct _TUNER_IMM_CONFLICT
{
	/* Base class */
	CONFLICT					abstract_conflict;
	/* Private data */
	TUNER_IMM_CONF_INFO			conf_info;
	/* EPG information */
	CONFLICT_INFO				external_info;
	/* Resolutions array */
	TUNER_IMM_RESOLUTION_BUFFER resolutions_buffer[MAX_CONF_SESSIONS];

	/*field for caching initiating job's query */
	XRCM_QUERY_HANDLE			monitored_query_id;

	E_TUNER_CONF_STATE			state;
} TUNER_IMM_CONFLICT;

typedef enum _F_TUNER_IMM_CONF_QUERY_DATA
{
	F_TUNER_IMM_CONF_QUERY_DATA_UNDEF	= 0x0,
	F_REC_TUNER_IMM_CONF_AFFECTING		= 0x1,
	F_REC_TUNER_IMM_CONF_DEPENDENT		= 0x2
}F_TUNER_IM_CONF_QUERY_DATA;

typedef struct _TUNER_IMM_CONF_VIEW_DATA
{
	/* the correct section of property for a specific conflict. */
	PROP_USE_HANDLE prop_handle;
	/* the info_flag is wither F_TUNER_IMM_CONF_QUERY_DATA_AFFECTING or
	   F_TUNER_IMM_CONF_QUERY_DATA_DEPENDENT.*/
	XUCHAR			info_flag;
}TUNER_IMM_CONF_VIEW_DATA;

/* Data for FF view. Indicates whether to include the dummy -monitored job or
   the current monitored job.*/
typedef struct  _FF_VIEW_DATA
{
	XBOOL				is_dummy_exists;
	XBOOL				tbr_rb;
	XBOOL				consider_eit;
	MONITORED_JOB_SET	ff_view_data_monitored_job_set;
	XULONG				time_of_ff;
	XULONG				start_time;
	XLOCATOR			decoder_id;
}FF_VIEW_DATA;
/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void TICF_Init(
	_out_ CONFLICT_VIRTUAL_TABLE  *p_tuner_imm_vt);
/*!<
   \Description: Initialize the static Virtual Table used by all Tuner Immediate
   Conflicts. Register the tuner_conflict as a client of the RCM, in order to
   enable the tuner_conflict to create a dummy job in XRCM_GetconflictHandle
   context.
   This function is called by the tuner immediate factory.
   \Parameters:
   \- p_tuner_imm_vt : The virtual table to be initialized.
   \Returns:
 \*===========================================================================*/

/* TBD find a better place to this function */
PUBFUNC void FF_Init(void);

PUBFUNC XSTATUS FF_RunFastForward(
	_in_ OBC_READ_ITERATOR itr,
	_in_ MONITORED_JOB_SET*    monitored_job_set,
	_in_ int monitoredPeriod,
	_in_ PROP_USE_HANDLE use_handle,
	_in_ XBOOL consider_eit,
	_out_ XBOOL                           *p_isConflictExist);

PUBFUNC XBOOL FF_IsFastForwardActive(void);


#endif /* _TUNER_IMM_CONF_H_ */

/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RCM common data structures.


\*****************************************************************************/


#ifndef _RCM_COMMON_H_
#define _RCM_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "string.h"  /* for usage of memcpy in various files */

/* project include files */
#include "rcm.h"
#include "rcm_proj_defs.h"
#include "rcm_db_provider.h"
#include "rcm_internal_db.h"
#include "xt_t048.h"  /* for usage of xlocator API */
#include "xquota.h"   /* for usage of xquota API */
#include "xtv1_037.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ENTER_NON_ENTRANT	static int _num_entries = 0; \
							XDEBUG_ASSERT(_num_entries == 0); \
							_num_entries++

#define EXIT_NON_ENTRANT	_num_entries--

/* casts a boolean expression to XTRUE or XFALSE according to its result */
#define CAST2BOOL(exp)	((exp) ? XTRUE : XFALSE)

#if !(XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/* Assigns 'stat' into a global variable in order to avoid a warning 
that the variable is unreferenced. This is intended to use in non-debug versions
where a status is used to check return value of function which is expected to
succeed and value is not propagated up but rather being asserted */

extern XSTATUS nondebug_status;
/* NOTE: this macro is intended to be used without ; at the end !!! */
#define USE_STAT(stat) nondebug_status = stat;
#else
#define USE_STAT(stat)
#endif

#if !(XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/* Assigns 'ptr' into a global variable in order to avoid a warning 
that the variable is unreferenced. This is intended to use in non-debug versions
where the pointer is only used for debug. */

extern void* nondebug_ptr;
/* NOTE: this macro is intended to be used without ; at the end !!! */
#define USE_PTR(ptr) nondebug_ptr = (void*)ptr;
#else
#define USE_PTR(ptr)
#endif

/** @brief For internal RCM use. When cloning jobs we dont pass valid param handle. 
In order to avoid "XERR_RAISE" in the log we use this unique handle */
#define RCM_JOB_PARAMS_CLONE_HANDLE		0xFFFFFFF

/******************************** XDEBUG RELATED *****************************/
/* Debug definitions */
#define _RCM_MODULE	25

/* defines files in the RCM for the use of XDEBUG. This common file defines
only the files that are part of the framework. The other files are included
from a separate file (rcm_non_fw_files.h).
NOTE: for any change (e.g. in name of the enum, etc.) review also
'rcm_non_fw_files.h' to validate correctness and that it still complies to
coding standard */
typedef enum _RCM_FILE_ID {

    E_RCM_FILE_ID_UNDEF = 0,

	E_RCM_FILE_ID_ASSIGNER,
	E_RCM_FILE_ID_CM_API,
	E_RCM_FILE_ID_CONFLICT,
	E_RCM_FILE_ID_CONFLICT_FACTORY,
	E_RCM_FILE_ID_CONFLICT_PRIVATE,
	E_RCM_FILE_ID_CONFLICT_QUERY,
	E_RCM_FILE_ID_CONFLICT_SESSION,
	E_RCM_FILE_ID_COORDINATOR,
	E_RCM_FILE_ID_JOB,
	E_RCM_FILE_ID_JOB_FACTORY,
    E_RCM_FILE_ID_JOB_PRIVATE,
	E_RCM_FILE_ID_JOB_RESOURCES,
	E_RCM_FILE_ID_JOBS_API,
	E_RCM_FILE_ID_RCM_CFG,
	E_RCM_FILE_ID_RESOURCE_FATORY,
	E_RCM_FILE_ID_RESOURCE_INSTANCE,
	E_RCM_FILE_ID_RM_API,
	E_RCM_FILE_ID_ARRAY_LIST,
	E_RCM_FILE_ID_OBSERVED_CONTAINER,
	E_RCM_FILE_ID_ALLOCATION_BUFFER,
	E_RCM_FILE_ID_VIEWS_MANAGER,
	E_RCM_FILE_ID_RCM_DESCRIPTOR,
	E_RCM_FILE_ID_RESOURCE_USES,
	E_RCM_FILE_ID_FW_OBC_VIEWS,
	E_RCM_FILE_ID_CONTEXTS_MANAGER,
	E_RCM_FILE_ID_WATCHER,
	E_RCM_FILE_ID_RCM_MEM_ALLOCATOR,
	
#include "rcm_non_fw_files.h"
    E_RCM_FILE_ID_LAST_FW_FILE = 100
} RCM_FILE_ID;

/****************************** END OF XDEBUG RELATED ************************/

/*****************************************************************************\
	\Jobs Update Sessions Data Structures
\*****************************************************************************/

#define RCM_MAX_UPDATES_PER_SESSION  (60)

/* Types of effect on the job priority */
typedef enum _JOB_PRIORITY_CHANGE{

	E_JOB_PRIORTY_EFFECT_UNDEF = 0,
	E_JOB_PRIORTY_EFFECT_UPGRADE,
	E_JOB_PRIORTY_EFFECT_DOWNGRADE,
	E_JOB_PRIORTY_EFFECT_MAY_CHANGED,
	E_JOB_PRIORTY_EFFECT_UNCHANGED,
	E_JOB_PRIORTY_EFFECT_UNKNOWN,
	E_JOB_PRIORTY_EFFECT_LAST

} JOB_PRIORITY_CHANGE;

/* Update job cached data */
typedef struct _RCM_UPDATE_CACHE
{

	XRCM_JOB_HANDLE			job;
	RCM_JOB_UPDATE_INFO		update_info;
	JOB_PRIORITY_CHANGE		effect;
} RCM_UPDATE_CACHE;


/* Update session data */
typedef struct _RCM_UPDATE_SESSION
{
	RCM_UPDATE_CACHE  update[RCM_MAX_UPDATES_PER_SESSION];
	int				  actual_size;
} RCM_UPDATE_SESSION;

/*****************************************************************************\
	\Job Resources Definitions
\*****************************************************************************/

/* Enumeration for requirements IDs (servicing also non-framework) */
typedef enum _JR_REQUIREMENT_ID{
	/* dummy */
	E_JR_REQUIREMENT_ID_UNDEF = 0,
	E_JR_REQUIREMENT_ID_EMPTY,

	/* ID for requirement that reflects the current assignment. Job stating this
	requirement means it requires resources it holds in dedicated modes. */
	E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT,

	/* defines config with tuner */
	E_JR_REQUIREMENT_ID_TUNER,

	/* defines config with tuner and disk with fix+OC uses */
	E_JR_REQUIREMENT_ID_TUNER_DISK_OC,

	/* defines config with disk in fix only use */
	E_JR_REQUIREMENT_ID_DISK_FIX,

	/* defines a requirement for resered disk only. */
	E_JR_REQUIREMENT_ID_DISK_RESERVATION,

	/* defines a requirement for ip and resered disk only. */
	E_JR_REQUIREMENT_ID_IP_DISK_RESERVATION,

	/* defines a requirement for decoder only*/	
	E_JR_REQUIREMENT_ID_DECODER,


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	/* defines a requirement for decoder and disk with reserve+OC uses */
	E_JR_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC,
#endif

	E_JR_REQUIREMENT_ID_TUNER_DECODER,
	/* dummy. project requirements enumeration start with this value */
	E_JR_REQUIREMENT_ID_LAST
}JR_REQUIREMENT_ID;

/* Enumeration for configuration requirements (servicing also non-framework) */
typedef enum _JR_CONFIG_REQUIREMENT_ID{
	/* dummy */
	E_JR_CONFIG_REQUIREMENT_ID_UNDEF = 0,
	E_JR_CONFIG_REQUIREMENT_ID_CURRENT_ASSIGNMENT,

	/* defines config with tuner */
	E_JR_CONFIG_REQUIREMENT_ID_TUNER,

	/* defines config with tuner and disk with fix+OC uses */
	E_JR_CONFIG_REQUIREMENT_ID_TUNER_DISK_OC,

	/* defines config with disk in fix only use */
	E_JR_CONFIG_REQUIREMENT_ID_DISK_FIX,

	/* defines config with reserved disk only. */
	E_JR_CONFIG_REQUIREMENT_ID_DISK_RESERVATION,
	
	/* defines config with IP and reserved disk. */
	E_JR_CONFIG_REQUIREMENT_ID_IP_DISK_RESERVATION,
	
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	/* defines config with decoder*/
	E_JR_CONFIG_REQUIREMENT_ID_DECODER,
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	/* defines config with decoder and disk with reserve+OC uses */
	E_JR_CONFIG_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC,
#endif
	E_JR_CONFIG_REQUIREMENT_ID_TUNER_DECODER,

	/* dummy */
	E_JR_CONFIG_REQUIREMENT_ID_LAST
}JR_CONFIG_REQUIREMENT_ID;

/**** Resource Configuration ***/
/* Set of resource requests which only together can satisfy the job */
typedef struct _JOB_CONFIGURATION_REQUIREMENT
{
	/* Set of resource requests */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	resources;
	/* The ID of this configuration */
	JR_CONFIG_REQUIREMENT_ID			config_id;
} JOB_CONFIGURATION_REQUIREMENT;
/*********************************************/

/********  Resources requirement **************/
/*  Set of resource configurations, one of them should be assigned in order to
satisfy the job. */

typedef struct _JOB_REQUIREMENT
{
	/* set of resource configuartions */
	JOB_CONFIGURATION_REQUIREMENT	configs[MAX_CONFIGS_IN_JOB_REQUEST];
	/* actual amount of configurations in the array */
	int								num_configs;
} JOB_REQUIREMENT;
/*********************************************/

/*****************************************************************************\
\Conflicts Related Definitions
\*****************************************************************************/

/*****************************************************************************\
	Extended Conflict Info

	This Structure is arranged by coordinator. It holds information gathered by
	all parts of FW and transfered to the CM at the end of operations, so the
	CM will 'know' how to handle the situation.

	The Coordinator provides information regarding the context of current
	operation:
		- What is the current operation (job creation, assignment etc.)?
		- What is the job that is subject for this operation?

	The RM provides information regarding assignment difficulties and can point
	out that changes in resources allocation was made. For example:
		- Not enough resources to assign to requiring job.
		- Resources were released, which can be useful for waiting jobs.

	The JOBS can point out in job updates that a job was changed and therefore
	its priority may be changed, thus requiring a recalcultion of resources
	allocation. This information is encapsulated into the matching update
	session buffering the batch update.

	The structure may also include a pointer to the result of assignment, so
	a conflict could why an assignment ended in failure.
\*****************************************************************************/

/* The cause for creating a conflict. */
typedef enum _F_CONFLICT_CREATION_CAUSE {
	F_RCM_CONFLICT_CAUSE_NONE = 0,

	/* Conflict caused as a result of trying to acquire resources. */
	F_RCM_CONFLICT_CAUSE_ASSIGN = 0x1,

	/* Conflict caused as a result of a job that has released resources. */
	F_RCM_CONFLICT_CAUSE_RELEASE = 0x2,

	/* Conflict caused as a result of a job update */
	F_RCM_CONFLICT_CAUSE_JOBS_UPDATE = 0x4,

	/* Conflict caused as a result of a system update */
	F_RCM_CONFLICT_CAUSE_SYSTEM_UPDATE = 0x8,

	/* Conflict caused as a result of a resource update */
	F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE = 0x10,

	/* a job was created */
	F_RCM_CONFLICT_CAUSE_JOB_CREATED = 0x20,

	/* a job was destroyed */
	F_RCM_CONFLICT_CAUSE_JOB_DESTROYED = 0x40,

	F_RCM_CONFLICT_CAUSE_WATCHER	= 0x80,

	F_RCM_CONFLICT_CAUSE_SELF_CHECKING = 0x100,

	/* set the priority of job */
	F_RCM_CONFLICT_CAUSE_SET_PRIORITY = 0x200,
	
	/* set the strategy of job */
	F_RCM_CONFLICT_CAUSE_SET_STRATEGY = 0x400


} F_CONFLICT_CREATION_CAUSE;
/* typedef for creation cause */
typedef XULONG CONFLICT_CREATION_CAUSE;

/* information regarding conflicts gathered by coordinator */
typedef struct _COORDINATOR_CONFLICT_INFO
{
	/* the context in which the conflict happens in */
	CONFLICT_CREATION_CAUSE	cause;

	/* job handle */
	XRCM_JOB_HANDLE	job_handle;

	/* Destruction code used in DestroyJob */
	int	destruction_code;

	/* List of released resources */
	RCM_RESOURCE_USES_ASSIGNMENT_SET *p_released_resources;
}COORDINATOR_CONFLICT_INFO;

typedef struct _JOBS_CONFLICT_INFO
{
	/* priority effect in job updates */
	RCM_UPDATE_SESSION	*p_update_session;
} JOBS_CONFLICT_INFO;

/* RM part of EXTENDED_CONFLICT_INFO */

typedef enum _RM_CONF_INFO_TYPE{
	/* Dummy and no-conflict value */
	E_RM_CONF_INFO_TYPE_UNDEF = 0,

	/* A set of violated pre assign rules */
	E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES,

	/* A set of resources configuration cannot be assigned */
	E_RM_CONF_INFO_TYPE_NO_RESOURCES,

	/* A set of resource uses that are in conflict due to a resource update */
	E_RM_CONF_INFO_TYPE_RESOURCE_UPDATE,

	/* Dummy */
	E_RM_CONF_INFO_TYPE_LAST
}RM_CONF_INFO_TYPE;

/* Defines a policy rule which is being checked before the assign algorithm
   start. */
typedef struct _PRE_ASSIGN_RULE_VIOLATION
{
	/* The policy rule. The optional values are to be defined in enum located
	in rcm_proj_defs.h */
	int							rule_id;
	/* Array of job handle of jobs that participate in the conflict.
	The job handle of the trigger job is not included in the array. */
	XRCM_JOB_HANDLE				jobs[MAX_AP_CONFLICTING_JOBS];
	/* Actual number of jobs in jobs array. */
	int							num_of_jobs;
} PRE_ASSIGN_RULE_VIOLATION;

/* set of PRE_ASSIGN_HOOK. */
typedef struct _PRE_ASSIGN_RULE_VIOLATION_SET
{
	PRE_ASSIGN_RULE_VIOLATION	violated_rules[MAX_PRE_ASSIGN_HOOKS];
	int							num_violated_rules;
}PRE_ASSIGN_RULE_VIOLATION_SET;

/* Used to describe a resource instance that participates in a conflict that
RM detected. */

/* The resources within a single configuration that caused a conflict */
typedef struct _RM_RESOURCE_CONFIGURATION_CONFLICT_INFO
{
	JR_CONFIG_REQUIREMENT_ID	config_id;
	RCM_RESOURCE_TYPE			resources_list[MAX_RESOURCE_TYPES];
	int							list_size;
} RM_RESOURCE_CONFIGURATION_CONFLICT_INFO;

/* A set of configuration and the resources within them that caused a conflict */
typedef struct _RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET
{
	RM_RESOURCE_CONFIGURATION_CONFLICT_INFO	configurations[
		MAX_CONFIGS_IN_JOB_REQUEST];
	int											num_of_configs;
} RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET;

typedef struct _RM_CONFLICT_INFO{
	RM_CONF_INFO_TYPE	type;

	union{
		/* in case type == E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES
		Lists the violated rules */
		PRE_ASSIGN_RULE_VIOLATION_SET	violated_set;

		/* in case E_RM_CONF_INFO_TYPE_NO_RESOURCES
		Lists the set of resources in conflict */
		RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET	conf_configs;

		/* in case E_RM_CONF_INFO_TYPE_RESOURCE_UPDATE
		Lists the uses that became conflicted as result of resource update */
		RCM_RESOURCE_USES_ASSIGNMENT conflicted_uses;
	}info;

	RCM_RESOURCE_UPDATE_INFO	*p_resource_update_info;
}RM_CONFLICT_INFO;

/* Conflict information gathered by coordinator, both external to
RCM and internal to RCM. Used to determine type of conflict */
typedef struct _EXTENDED_CONFLICT_INFO
{
	/* info from RM */
	RM_CONFLICT_INFO			rm_info;

	/* info from JOBS */
	JOBS_CONFLICT_INFO			jobs_info;

	/* info from Coordinator */
	COORDINATOR_CONFLICT_INFO	coordinator_info;

	/* info to be filled by the conflict */
	RCM_JOB_FAIL_REASON_INFO	*p_fail_reason;

} EXTENDED_CONFLICT_INFO;

/* Forward declarations */
typedef struct _QUERY_INIT_DATA	QUERY_INIT_DATA;
typedef struct _SESSION SESSION;
typedef struct _CONFLICT_FACTORY CONFLICT_FACTORY;
typedef struct _CONFLICT CONFLICT;

/* priority values for pVOD recordings */
typedef enum _PVOD_LIFE_CYCLE_PRIORITY {

    E_PVOD_LIFE_CYCLE_NONE = 0,
    E_PVOD_LIFE_CYCLE_EXPIRY,
    E_PVOD_LIFE_CYCLE_CACHED,
    E_PVOD_LIFE_CYCLE_VISIBLE
}PVOD_LIFE_CYCLE_PRIORITY;

/*===========================================================================*\
	Jobs related
\*===========================================================================*/
typedef struct _RCM_JOB RCM_JOB;


/* All job view ids */
typedef enum _RCM_VIEW_ID {
	E_RCM_VIEW_X_ID_UNDEF = -1,
	E_RCM_DEFAULT_VIEW_ID,
	E_RCM_VIEW_JOBS_FOR_WATCHER,
#include "rcm_non_fw_views.h"
	E_RCM_VIEW_ID_LAST
} RCM_VIEW_ID;


/*** filter function data - common for disk releated views ***/
typedef struct _QUOTA_FILTER_DATA{

    XQUOTA_ID					quota_id;
	RCM_RESOURCE_INSTANCE_ID	disk_instance_id;
    XRCM_JOB_HANDLE				job_handle; /* must be filtered in/out */

} QUOTA_FILTER_DATA;

/*****************************************************************************/
/* Job Properties Definitions */
/* Types of job property (internal, external) */
typedef enum JOB_PROPERTY_TYPE {
	E_JOB_PROP_TYPE_UNDEF,
	E_JOB_PROP_TYPE_INTERNAL,
	E_JOB_PROP_TYPE_EXTERNAL,
	E_JOB_PROP_TYPE_LAST

} JOB_PROPERTY_TYPE;

/* Job property data type, (defined since E_XPROP_TYPE does not include XDATA type) */

typedef XUSHORT PROP_USE_HANDLE;

#define PROP_USE_ILLEGAL ((PROP_USE_HANDLE)0xffff)
#define PROP_ID_ILLEGAL			(-1)

/* Job property info - type (internal, external), id and usage handle */
typedef struct _JOB_PROP_INFO {
    JOB_PROPERTY_TYPE   propType; /* Property type - see JOB_PROPERTY_TYPE */

    int                 prop;     /* Property number (external or internal)*/

                                  /* Handle to prop item in multiple properties
                                   * only. Should be ignored otherwise */
    PROP_USE_HANDLE     propItemHandle;

} JOB_PROP_INFO;

/*****************************************************************************/
/* Job Updates Definitions */
typedef enum _JOB_EVENT
{
	/* dummy */
	E_JOB_EVENT_UNDEF = 0,

	/* assign process events */
	E_JOB_EVENT_ASSIGN_START,
	E_JOB_EVENT_ASSIGN_END,

	/* begin release events */
	E_JOB_EVENT_BEGIN_RELEASE_START,
	E_JOB_EVENT_BEGIN_RELEASE_END,

	/* resources released events */
	E_JOB_EVENT_RESOURCES_RELEASED_START,
	E_JOB_EVENT_RESOURCES_RELEASED_END,

	/* job resources events */
    E_JOB_EVENT_JR_ACTIVE_CONFIG_VIOLATED,
	E_JOB_EVENT_JR_ACTIVE_CONFIG_SATISFIED,

	/* dummy */
	E_JOB_EVENT_LAST
}JOB_EVENT;

typedef struct _JOB_EVENT_INFO {
	JOB_EVENT	event;

	/* place holder */
	int payload;
}JOB_EVENT_INFO;

typedef struct _JOB_UPDATE_PROPERTY_INFO
{
	JOB_PROP_INFO		prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
} JOB_UPDATE_PROPERTY_INFO;

typedef enum _JOB_UPDATE_TYPE
{
	/* dummy */
	E_JOB_UPDATE_TYPE_UNDEF = 0,

    /* update an internal property */
    E_JOB_UPDATE_TYPE_SET_PROPERTY,

	/* trigger an event */
	E_JOB_UPDATE_TYPE_EVENT,

	/* A job updated originated above RCM API */
    E_JOB_UPDATE_TYPE_JOB_UPDATE,

	/* dummy */
	E_JOB_UPDATE_TYPE_LAST
} JOB_UPDATE_TYPE;

typedef struct _JOB_UPDATE_INFO{
	JOB_UPDATE_TYPE	type;

	union{
		JOB_UPDATE_PROPERTY_INFO	prop_info;
		JOB_EVENT_INFO				event_info;
		RCM_JOB_UPDATE_INFO			*p_job_update;
	}info;
}JOB_UPDATE_INFO;

/* forward declaration for struct defined in a project specific file */
typedef struct _RM_RESOURCE_QUERY RM_RESOURCE_QUERY;

/* Defines whether the time is available in the system.*/
extern XBOOL	TimeIsAvailable;
/*Holds the monitored jobs*/
typedef struct _MONITORED_JOB_SET
{
	XRCM_JOB_HANDLE jobs[MAX_MONITORED_JOBS];
	XUSHORT num_jobs;
}MONITORED_JOB_SET;

/*****************************************************************************\
  \Global varaiable for all RCM modules
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifndef USE_OSAL_INTERFACE_API
/*===========================================================================*/
PUBFUNC void RCM_AllowTaskReentrance(void);
/*!<
  \Description: call this function when the task must reenter the RCM.
  This function is not essential, but it makes it safer (since reentrance only
  happens when we plan it). The default state is forbidden.
  See also RCM_ForbidTaskReentrance()
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void RCM_ForbidTaskReentrance(void);
/*!<
  \Description: call this function when the task no longer needs to reenter
  the RCM. See also RCM_AllowTaskReentrance().
  \Returns:
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetResolverByDestination(
			_in_	XULONG						dest,
			_out_	XCLIENT_ID					*p_client,
			_out_	XRCM_RESOLVER_PARAMS_HANDLE	*p_params);
/*!<
  \Description: Returns the first resolver that has registered with the RCM by calling 
				XRCM_RegisterResolver() and is on the same destination as 'dest'.
				If no resolver was found for given dest id an error is returned.
  \Parameters:
      \- dest : Required destination
	  \- p_client : XCLIENT_ID of resolver on the same destination as 'dest' parameter
	  \- p_params : XRCM_RESOLVER_PARAMS_HANDLE of resolver on the same destination as 'dest' parameter
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_GetAllResolvers(
			_out_	XCLIENT_ID					p_client[],
			_out_	XRCM_RESOLVER_PARAMS_HANDLE	p_params[],
			_out_	int							*p_num_resolvers);
/*!<
  \Description: Returns all of the resolvers that have registered with the RCM by calling 
				XRCM_RegisterResolver().
				There is a 1:1 correlation between the two given params, i.e.
				XCLIENT_ID in position Z in the p_client array relates to the 
				XRCM_RESOLVER_PARAMS_HANDLE in position Z in the p_params array and vice versa.
  \Parameters:
	  \- p_client : Array of client ids. Size must be at least MAX_CLIENT_INSTANCES.
	  \- p_params : Array of resolver params. Size must be at least MAX_CLIENT_INSTANCES.
	  \- p_num_resolvers : Number of resolvers returned in given arrays.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
/* those functions are for "making the compiler happy"
In order to avoid warnign of unused parameter (in functions that I did not want
to change their API) I added a static global in each c file and make an assignment
of the unused paramter to this global.
In order to "activate" the global itself (to avoid another wrning) i Am using this 
functions */

void RCM_ARGSUSED_PVOID(void* p);

void RCM_ARGSUSED_INT(XULONG i);
/*===========================================================================*/
#ifdef XTVSER_FEATURE_TBR_WITH_LIVE

PUBFUNC XSTATUS IsTBRSharingLiveRestriction (
				_in_	XRCM_JOB_HANDLE					new_job_handle,
				_out_	XBOOL							*p_is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info);
/*!<
  \Description: This Hook is to make sure that if there is a TBR on the same service as live , it gets 
  the same tuner with live
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- is_violated : True if the constraint is violated.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/	
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */


#endif /* _RCM_COMMON_H_ */

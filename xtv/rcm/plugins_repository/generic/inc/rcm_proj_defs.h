/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: This file contains definitions and types that related only to specific
  project.
  The content of this file must be check (and may be replace) to each project.


\*****************************************************************************/

#ifndef _RCM_PROJ_DEFS_H_
#define _RCM_PROJ_DEFS_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h>

/* project include files */
#include "xtv1_037.h"
#include "xtvser_common.h"
#include "alarm.h"
#include "tv_core.h" /* For MW definitions, e.g. MW_MAX_TUNERS */
#include "rcm.h"
#include "observed_container.h"
#include "pscser_common.h"
#include "live.h"
#include "x37_psched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************/
/* old definitions from 037													 */
/*****************************************************************************/

/** @brief Additional conflict information for conflicts of type
#E_XRCM_TYPE_DISK_IMMEDIATE and #E_XRCM_TYPE_DISK_SAVE. */
typedef struct _DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO
{

	E_XRCM_DISK_CONF_MODE	mode; /*!< @brief Relevant only for conflicts of type #E_XRCM_TYPE_DISK_IMMEDIATE */
    XQUOTA_ID               quota_id;  /*!< @brief Relevant Disk quota for the conflict */
    XQUOTA_PART_HANDLE      quota_part_handle;/*!< @brief Relevant Disk quota part handle for the conflict, added for ehdd support */
} DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO;

/** @brief Conflict information for jobs that have a corresponding entry in the catalog */
typedef struct _CATALOG_ITEM_CONFLICT_INFO
{
	XPROGRAM_ID			program_id; /*!< @brief Program ID of catalog entry corresponding with a job */
	XULONG              start_time;
	XLONG               duration;
	XULONG				prog_size_kb;
	XBOOL				is_cimp;
	XLOCATOR			*locator;
} CATALOG_ITEM_CONFLICT_INFO;

/** @brief Conflict information for live viewing jobs */
typedef struct _LIVE_CONFLICT_INFO
{
	XLOCATOR 			src; /*!< @brief Source #XLOCATOR of the live viewing. */
	XLOCATOR 			dest; /*!< @brief Destination #XLOCATOR of the live viewing. */
	E_RCM_LIVEJOB_TYPE	live_type;
	E_JOB_PRIORITY		priority; /*!< @brief The job's priority*/
	XULONG				strategy; /*!< @brief Bit mask of XPVR_LIVE_STRATEGY */
	XFRONTEND_TYPE		frontend_type;/*!< @brief to store the front end type of the live job */
	/*! @brief  Tuner instance id. Used when the strategy indicates a specific tuner */
	RCM_RESOURCE_INSTANCE_ID	specific_physical_tuner;
} LIVE_CONFLICT_INFO;


/** @brief Specific conflict information. May be used both for providing and retrieving
conflict information. */
typedef union _CONFLICT_SPECIFIC_INFO
{
    CATALOG_ITEM_CONFLICT_INFO		cat_item_info; /*!< @brief  Information on catalog items. Field is relevant for conflict type
    														#E_XRCM_TYPE_TUNER_BOOKING or #E_XRCM_TYPE_DISK_BOOKING. */
	LIVE_CONFLICT_INFO					live_info;    /*!< @brief  Information on live viewing. Field is relevant for conflict type
    													#E_XRCM_TYPE_TUNER_IMMEDIATE. */
} CONFLICT_SPECIFIC_INFO;

/** @brief Parameter providing information regarding conflicts of type
#E_XRCM_TYPE_DISK_IMMEDIATE and #E_XRCM_TYPE_DISK_SAVE. */
typedef union _CONFLICT_ADDITIONAL_INFO
{
	DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO disk_info;  /*!< @brief Additional information regarding disk-related conflicts. */
} CONFLICT_ADDITIONAL_INFO;

/** @brief Predefined jobs queries. This type of queries is not conflict-related. */
typedef enum _SEARCH_TYPE
{
	E_SEARCH_TYPE_UNDEF = 0,

	E_SEARCH_TYPE_RECORDING_BY_PROG_ID,  /*!< @brief Find a job of type recording by its program id */

	E_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION,  /*!< @brief Find the FG recording job with the highest priority that is linked to a
															certain destination */
	E_SEARCH_TYPE_JOB_BY_LOCATOR, /* Find the job using locator information */

	E_SEARCH_TYPE_LAST

} SEARCH_TYPE;


/** @brief Additional information provided when performing a job query */
typedef union _SEARCH_INFO{
	XPROGRAM_ID		program_id; /*!< @brief Used when the type is #E_SEARCH_TYPE_RECORDING_BY_PROG_ID */
	XLOCATOR		destination; /*!< @brief Used when the type is #E_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION */
	XLOCATOR		locator;	/*!< @brief Used when the type is #E_SEARCH_TYPE_JOB_BY_LOCATOR */
} SEARCH_INFO;

/** @brief This information is used by the caller as an _in_ parameter to identify a
conflict when calling XRCM_GetConflictHandle(). It is also used as an
_out_ parameter when retrieving conflict information when calling
XRCM_GetConflictInfo(). */
typedef	struct _CONFLICT_INFO
{
	XRCM_CONFLICT_TYPE					conflict_type; /*!< @brief Specifies conflict type */
	XRCM_CONFLICT_SUBTYPE 				conflict_subType; /*!< @brief Specifies conflict subtype which is a recording job strategy */
	XRCM_STRATEGY_VAL					conflict_strategy; /*!< Specifies conflict strategy */
    CONFLICT_SPECIFIC_INFO				specific_info; /*!< @brief Specific info set according to conflict type */
    CONFLICT_ADDITIONAL_INFO			additional_info; /*!< @brief Additional info set according to conflict type */

} CONFLICT_INFO;

/** @brief This enum specifies possible actions that can be performed on jobs in
a conflict resolution. @see XRCM_UpdateResolution() */
typedef enum _RESOLUTION_ACTION
{
	E_RESOLUTION_ACTION_UNDEF = 0,

	E_RESOLUTION_ACTION_CANCEL, /*!< @brief Signal that the job should be added to the list of candidates
	for cancellation */

	E_RESOLUTION_ACTION_RESTORE, /*!< @brief Signal that the job should be removed from the list of candidates
	for cancellation */

	E_RESOLUTION_ACTION_LAST
} RESOLUTION_ACTION;


/** @brief This enum is used as a parameter in the structure #CONFLICT_CANCEL_INFO to
provide information regarding the cancellation circumstances */
typedef enum _CONFLICT_CANCEL_OPTIONS
{
	E_CONFLICT_CANCEL_OPTIONS_UNDEF = 0,

	E_CONFLICT_CANCEL_OPTIONS_TIMEOUT, /*!< @brief Signal that the cancellation is a result of timeout */

	E_CONFLICT_CANCEL_OPTIONS_USER, /*!< @brief Signal that the cancellation is a result of user decision */

	E_CONFLICT_CANCEL_OPTIONS_LAST
} CONFLICT_CANCEL_OPTIONS;


/** @brief Instruct the RCM what action to take when cancelling a job in the process
of resolving a conflict. */
typedef enum _CONFLICT_CANCEL_INFO_TYPE
{
	E_CONFLICT_CANCEL_INFO_TYPE_UNDEF = 0x0,

	E_CONFLICT_CANCEL_INFO_TYPE_DEFAULT, /*!< @brief Let RCM decide what to do. */

	E_CONFLICT_CANCEL_INFO_TYPE_LAST
} CONFLICT_CANCEL_INFO_TYPE;


/** @brief Used by the client (resolver of a conflict) as a directive saying what
to do with a job that is cancelled in the process of conflict resolution */
typedef struct _CONFLICT_CANCEL_INFO
{
	CONFLICT_CANCEL_INFO_TYPE		info_type; /*!< @brief Type of action to take when
										   cancelling the job */
	CONFLICT_CANCEL_OPTIONS			cancel_options; /*!< @brief	Cancellation circumstances -
												time out, user selection etc. */
	/** @brief Any additional information regarding the action to perform */
	union info_
	{
		int		reserved; /*!< @brief Reserved */
	}	info;
} CONFLICT_CANCEL_INFO;


/** @brief Data used for querying jobs of certain characteristics within the RCM */
typedef struct _JOB_SEARCH_DATA
{
	SEARCH_TYPE	type; /*!< @brief Job query type */
	SEARCH_INFO	info; /*!< @brief Additional job query information */
} JOB_SEARCH_DATA;

/** @brief Data used to store and query the front end type and tuner enable for all
types of tuners,also used this information when Xsetup values are not available*/
typedef struct XTUNER_CFG_INFO_
{
	XFRONTEND_TYPE	frontend_type;/*!< @brief front end type of the tuner */
	XBOOL			tuner_enabled;/*!< @brief tuner enabled information */
	/* Need to finalize on other elements on this structure */
}XTUNER_CFG_INFO;


/*****************************************************************************\
  \Jobs Definitions
\*****************************************************************************/
/* Live, Recording, RB, PDL, DA */
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) && defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*JOBS_MAX_JOB_FACTORIES is increased from 5 to 7 for adding content streaming and transcoding
job factories*/
#define JOBS_MAX_JOB_FACTORIES   (7)
#elif defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*JOBS_MAX_JOB_FACTORIES is increased from 5 to 6 for adding content streaming or transcoding
job factories*/
#define JOBS_MAX_JOB_FACTORIES   (6)
#else
#define JOBS_MAX_JOB_FACTORIES   (5)
#endif

#define JOBS_MAX_CLIENTS         (10)
/* Worst case: Real + tuner immediate simulation + fast forward */
#define RCM_MAX_OBCS             (3)
#define RCM_MAX_CONTEXTS         (RCM_MAX_OBCS)
/* +4 extra for simulation. */
#define MAX_LIVE_JOBS	        (LIVE_MAX_NUM_OF_HANDLES+4)
#ifdef FEATURE_ENABLE_16_TUNERS
#define MAX_RB_JOBS_NUM          (32)
#else
#ifdef XTVSER_FEATURE_USE_TMPFS
#define MAX_RB_JOBS_NUM          (1) 
#else
#define MAX_RB_JOBS_NUM          (8) /* (1 real + 1 simulation) * split * num of destinations (2 in dual) */
#endif/*XTVSER_FEATURE_USE_TMPFS*/
#endif
#define MAX_DA_JOBS				 (2)
#define RCM_MAX_JOBS             (MAX_RECORDING_JOBS_NUM + MAX_LIVE_JOBS + MAX_RB_JOBS_NUM + MAX_DA_JOBS)

#ifdef FEATURE_ENABLE_16_TUNERS
#define RCM_MAX_VIEWS_INSTANCES           (100)   /* Increased the size from 71 to 100 since the tuner instance got increased to 16 */
#else
#define RCM_MAX_VIEWS_INSTANCES  (71) // 50
#endif

/*configuration can include at most 2 reource-types:Tuner and Disk*/
#define MAX_RESOURCES_IN_CONFIGURATION				(2)
/*Only one configuration can be requested*/
#define MAX_CONFIGS_IN_JOB_REQUEST					(1)

/* Job Factory Definitions */
/* Maximal number of properties with multiple instances supported by a single
factory */
#define JOB_FACTORY_MAX_DP							(5)
#ifdef FEATURE_ENABLE_16_TUNERS
#define MAX_STREAMING_JOBS_NUM	 (12)
#else
#define MAX_STREAMING_JOBS_NUM	 (10)
#endif

/*****************************************************************************\
  \RM Definitions
\*****************************************************************************/
#ifdef LABRAT_COMPILATION
	#ifdef foxtel_iq2_4sr
		#define	MW_MAX_TUNERS (4)
	#endif
#endif
/*Maximum amount of tuners in the system.*/
#define MAX_TUNERS		(MW_MAX_TUNERS)
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#define MAX_DECODERS 	(MW_MAX_DECODERS)
#endif

/*Maximum number of different quota-types.*/
#define MAX_QUOTAS				(XQUOTA_MAX_QUOTAS - 2)
/*Maximum amount of disk-instances (both enabled and disabled).*/
#define MAX_DISK_INSTANCES		(MAX_QUOTAS * 10)
/*Maximum amount of physical disks concurrently active in the system. (In ED-phase1: only 1 external disk can be connected at once).*/
#define MAX_CONCURRENT_DISKS	2
/*Maximum amount of disk instances concurrently enabled in the system (disk-instance is enabled if its corresponding physical disk is connected).*/
#define MAX_ACTIVE_DISK_INSTANCES (MAX_CONCURRENT_DISKS * MAX_QUOTAS)

/*Maximum amount of enabled instances per resource-type.*/
/*#define MAX_RESOURCE_INSTANCES	((MAX_DISK_INSTANCES > MAX_TUNERS) ? MAX_DISK_INSTANCES : MAX_TUNERS)*/
#define MAX_RESOURCE_INSTANCES	((MAX_ACTIVE_DISK_INSTANCES > MAX_TUNERS) ? MAX_ACTIVE_DISK_INSTANCES : MAX_TUNERS)
/*Maximum amount of instances (enabled/disabled) per resource-type.*/
#define MAX_RESOURCE_INSTANCES_ALL	((MAX_DISK_INSTANCES > MAX_TUNERS) ? MAX_DISK_INSTANCES : MAX_TUNERS)

/*Maximum amount of ip in the system.*/
#define MAX_IP			 (1)

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*Number of resource-types tuner disk,ip and decoder */
#define MAX_RESOURCE_TYPES   (4)
#else
/*Number of resource-types tuner disk and ip */
#define MAX_RESOURCE_TYPES   (3)
#endif

/* Numer of maximum optional uses of resource. */
#define MAX_USES_STATES		(E_RCM_USE_ASSIGNMENT_STATE_LAST-1)

/* number of jobs holding tuner instance. number of recordings + live + RB + DA */
#define MAX_JOBS_HOLDING_SPECIFIC_RESOURCE		(RCM_MAX_SHARING_JOBS_WITH_RB + 3)

/*Max amount of jobs that can jointly hold resource */
#define MAX_JOBS_HOLDING_RESOURCE (MAX_JOBS_HOLDING_SPECIFIC_RESOURCE*MAX_RESOURCE_INSTANCES)

/* automatic resolution at disk conflict deletes enough recordings resolve the conflict.
 * If recordings are very short, there may be many of them so we need a large number */
#define MAX_JOBS_RELEASING_DISK     (20)

/* Number of pending jobs cannot exceed number of holding jobs */
#define MAX_JOBS_PENDING_FOR_RESOURCE			(MAX_JOBS_HOLDING_RESOURCE)

/*job is logically holding resource if it is holding it or pending for it. */
#define MAX_JOBS_LOGICALLY_HOLDING_RESOURCE		\
				MAX_JOBS_HOLDING_RESOURCE + MAX_JOBS_PENDING_FOR_RESOURCE

/* Number of releasing jobs cannot exceed number of holding jobs */
#define MAX_JOBS_RELEASING_RESOURCE			(MAX_JOBS_HOLDING_RESOURCE)

#define MAX_JOBS_RELEASING_SPECIFIC_RESOURCE	(MAX_JOBS_HOLDING_SPECIFIC_RESOURCE)

#define MAX_JOBS_PENDING_FOR_SPECIFIC_RESOURCE	(MAX_JOBS_HOLDING_SPECIFIC_RESOURCE)

#ifdef FEATURE_ENABLE_16_TUNERS
#define MAX_JOBS_ACTIVE_BG						(12)
#else
#define MAX_JOBS_ACTIVE_BG						(5)
#endif

/*job is logically holding a specific instance if it is holding it or pending
for it. */
#define MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE		\
			MAX_JOBS_HOLDING_SPECIFIC_RESOURCE+MAX_JOBS_PENDING_FOR_SPECIFIC_RESOURCE

/* Assignment policy definitions */
#ifdef   XTVSER_FEATURE_TBR_WITH_LIVE
#define	MAX_PRE_ASSIGN_HOOKS				(5)
#else
#define	MAX_PRE_ASSIGN_HOOKS				(10)
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */
#define	MAX_AP_CONFLICTING_JOBS				(4)
#define	MAX_POST_ASSIGN_HOOKS				(1)

/*All the possible combination of assignments to all configuration.
With 1 configuration in request, 4 tuners and 1 disk the maximum number of
assignments is 4 {T1,D1} or {T2,D1} or {T3,D1} or {T4,D1}*/
#ifdef FEATURE_ENABLE_16_TUNERS
#define MAX_CONFIGURATION_ASSIGNMENTS_TO_INSPECT	(64)
#else
#define MAX_CONFIGURATION_ASSIGNMENTS_TO_INSPECT	(16)//(8)
#endif
/*The maximum amount of possible resource instances among all resources.
In DualTv there are 4 tuners and 1 disk therefor it is 4*/
#define MAX_POSSIBLE_RESOURCE_ASSIGNMENTS			(16)//(8)

/* number of simultaneous iterations */
#define RM_MAX_INSTRUCTIONS_ITERATORS				(16)//(10)

#define RM_INSTRUCTIONS_BUFFER_SIZE					(100)

/* Maximum size of retry notification buffer */
#define RM_MAX_RETRIES_BUFFER_SIZE					(30)//(15)

/* Maximum size of conflict-related pending jobs buffer in the RM.
Consider size carfully as each element may be large (> 100 Bytes) */
#define RM_MAX_PENDING_JOBS_BUFFER_SIZE					(30)//(10)


#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
	#define MAX_RECORDING_JOBS_NUM (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE + MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT + MAX_JOBS_IN_FF )
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
	#define MAX_RECORDING_JOBS_NUM   (1000 + MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT + MAX_JOBS_IN_FF)
#endif  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
#define MAX_CONT_STR_JOBS_NUM 	 (10)
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#define MAX_TRANSCODE_JOBS_NUM	 (10)
#endif


/* There is no limit on the amount of CDL jobs in teh queue. 100 is a reasonable number that the user
would not reach. The extra 2 is because in disk booking confclit I create a dummy cdl job*/
#define MAX_CDL_JOBS_NUM		(102)
/* Represents the assign method that was used to assign resource instance to
job. Instance is chosen to be assigned according to policy. The policy priority
is represented by the values of the assignment methods below.
High priority == high value. E.g. when trying to assign instance A and its
assign_method is F_RM_ASSIGN_METHOD_NO_CHANGE so this instance will be
assigned even if all other instances can be assigned too.*/
typedef enum _F_ASSIGN_METHOD
{
    /* RCM_PATCHES - TBD: replace to enum */
    F_ASSIGN_METHOD_UNDEF                   = 0x0,
    F_ASSIGN_METHOD_PENDING                 = 0x1,
    F_ASSIGN_METHOD_ASSIGNED                = 0x2,
    F_ASSIGN_METHOD_NO_RETUNE	       =  0x4,
    F_ASSIGN_METHOD_SHARING                 = 0x8,	/* this represents sharing of TS */
    F_ASSIGN_METHOD_SHARE_SAME_SERVICE      = 0x10,	/* this represents sharing of service */
   F_ASSIGN_METHOD_SHARE_XSI			    = 0x20	/* this represents sharing of tuner for XSI (shareable) */

}F_ASSIGN_METHOD;
typedef XULONG	ASSIGN_METHOD;

/* Information regarding a conflicting resource type */
/* An enum used when an assignment causes a conflict due to provider specific rules,
e.g. no more than 3 simultaneous BG recordings in DualTV */
typedef enum _AP_CONFLICT_SPECIAL_RULE
{
	E_AP_CONFLICT_SPECIAL_RULE_NONE = 0,

	E_AP_CONFLICT_SPECIAL_RULE_THREE_BG,
	E_AP_CONFLICT_SPECIAL_RULE_TWO_FG_SAME_DISPLAY,
	E_AP_CONFLICT_SPECIAL_RULE_FG_WITH_MENU,
	E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE,
	E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE_OR_RB,
	E_AP_CONFLICT_CHANNEL_CHANGE,
	E_AP_CONFLICT_2_XSI_REQUESTS,
	E_AP_CONFLICT_SPECIAL_RULE_3SR,
	E_AP_CONFLICT_SPECIAL_RULE_MAX_SR,
	#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
	E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY,
	#endif
	#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
	E_AP_CONFLICT_SPECIAL_RULE_TBR_RB,
	#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */
#ifdef XTVSER_FEATURE_CSER_ENABLE
	E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_CSER,
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
#ifdef XTVSER_FEATURE_FCZ
	E_AP_CONFLICT_SPECIAL_RULE_PIP_FCZ,
#endif
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	E_AP_CONFLICT_SPECIAL_RULE_MAX_PVOD,
#endif

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
        E_AP_CONFLICT_SPECIAL_RULE_MAX_OPERATOR_INITIATED_REMOTE_BOOKING,
#endif

	E_AP_CONFLICT_SPECIAL_RULE_LAST

} AP_CONFLICT_SPECIAL_RULE;

typedef enum _RM_RESOURCE_QUERY_TYPE
{
	E_RM_RESOURCE_QUERY_TYPE_UNDEFINED = 0,

	E_RM_RESOURCE_QUERY_TYPE_IS_CONFLICT_RESOLVED_BY_JOB_RELEASE,
	E_RM_RESOURCE_QUERY_TYPE_IS_THRESHOLD_PASSED,
	E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_BOOKING,
    E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_SAVE,
	E_RM_RESOURCE_QUERY_TYPE_WILL_RECORDING_COMPLETE,
	E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_RESERVATION,

	E_RM_RESOURCE_QUERY_TYPE_LAST
} RM_RESOURCE_QUERY_TYPE;


/* Enum that describes the status of a locator */
typedef enum _LOCATOR_STATUS
{
	E_LOCATOR_STATUS_UNDEFINED = 0,

	E_LOCATOR_STATUS_NONE,
	E_LOCATOR_STATUS_WITH_XSI_SHARE, /* requests XSI but allow other jobs to share */
	E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE, /* requests XSI exclusive - can't run with other jobs with XSI */

	E_LOCATOR_STATUS_LAST
} LOCATOR_STATUS;

/* Struct which is used as an _in_ parameter of an array of jobs */
typedef struct _RCM_JOB_HANDLE_SET
{
	XRCM_JOB_HANDLE		*handles_arr;
	int					size;
} RCM_JOB_HANDLE_SET;

/* An array of jobs that were canceled as part of a disk conflict.
   Used as an _in_ parameter in a RM_RESOURCE_QUERY */
typedef struct _QUERY_RELEASE_OFFER
{
    RCM_JOB_HANDLE_SET     releasing_jobs; /* Array of canceled jobs */
    XBOOL                 *release_type_arr; /* Denote whether released job is about to be deleted */
} QUERY_RELEASE_OFFER;


struct _RM_RESOURCE_QUERY
{
	/* _in_ parameter section */
	RM_RESOURCE_QUERY_TYPE		query_type;
    XQUOTA_ID                   quota_id;

    /* Relevant for WILL_RECORDING_COMPLETE.
	Nurit TBD: relevant for IS_ENOUGH_SPACE_FOR_SAVE but sould co-exist also with releasing_jobs */
    XRCM_JOB_HANDLE         job_to_check;

	union {
        /* Valid for query_types
                -  IS_CONFLICT_RESOLVED_BY_JOB_RELEASE
                -  IS_ENOUGH_SPACE_FOR_SAVE
				-  WILL_RECORDING_COMPLETE
            If XNULL then no jobs are releasing */
        QUERY_RELEASE_OFFER     *p_offer;

        /* valid for IS_ENOUGH_SPACE_FOR_BOOKING */
		XRCM_JOB_HANDLE			booking_job;
	} query_info;

	/* _out_ parameter section */
	union {
        /* Valid if query_type == IS_CONFLICT_RESOLVED_BY_JOB_RELEASE
                               or IS_ENOUGH_SPACE_FOR_SAVE
							   or WILL_RECORDING_COMPLETE*/
		XBOOL			is_conflicted;
		/* Valid if query_type == IS_THRESHOLD_PASSED. */
		XBOOL			is_threshold_passed;
        /* Valid if query_type == IS_ENOUGH_SPACE_FOR_BOOKING */
		XBOOL			is_enough_space_for_booking;
	} result;
};

typedef enum _RESOURCE_DATA_CHECK_TYPE
{
   RESOURCE_DATA_CHECK_TYPE_MASK,
   RESOURCE_DATA_CHECK_TYPE_PARTICULAR
}RESOURCE_DATA_CHECK_TYPE;
/* The use of this struct is data for RM_AssociateWithResource filter-function
for a specific views. see obc_specific_views.c.*/
typedef struct _RCM_ASSOCIATE_WITH_RESOURCE_DATA
{
RESOURCE_DATA_CHECK_TYPE      res_data_check_type;
	RCM_RESOURCE_IDENTIFIER			resource_id;
	RCM_USE_TYPE					use_type;
	RCM_USE_ASSIGNMENT_STATE		use_states[MAX_USES_STATES];
	int								num_of_uses;
	RCM_JOB_TYPE					job_types[E_RCM_JOB_TYPE_LAST-1];
	int								num_of_types;
   RCM_RESOURCE_TYPE             resource_type;
   RCM_USE_STATE                 use_state_mask;
}RCM_ASSOCIATE_WITH_RESOURCE_DATA;

/*****************************************************************************\
  \CM Definitions
\*****************************************************************************/
/* A reasonable number of jobs that were deferred in a Tuner Conflict */
#ifdef XTVSER_FEATURE_USE_TMPFS
/*For Zapper Ldai profile, waiting jobs is catalogue size by 10 and max live jobs, since 20 BDL and 40 reminder bookings are supported*/
#define MAX_WAITING_JOBS        ((XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE/10) + (MAX_LIVE_JOBS))
#else
#define MAX_WAITING_JOBS							(100)
#endif/*XTVSER_FEATURE_USE_TMPFS*/

/* RCM_PATCHES - TBD */
#define MAX_JOBS_HOLDING_RESOURCE_USE		(14)

/* The maximal number of sets a query could have. The set contains the stored
job offered to delete. */
#define		MAX_QUERY_SETS		(1)

/* Number of EPGs */
#define		MAX_CLIENT_INSTANCES	(2)

#ifdef FEATURE_ENABLE_16_TUNERS
#define		MAX_ACTIVE_RECORDINGS	(16)
#else
#define		MAX_ACTIVE_RECORDINGS	(8)
#endif

/* XClient name */
#define		RCM_CLIENT_NAME			("RCM")

/* The following max values definitions are grouped together to prevent
errors when updating one of the values since they are based on each other */


#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/* Each factory relates to a certain conflict type, so this can also
   be regarded as MAX_CONFLICT_TYPES:
   Tuner imm & booking; Disk imm & booking & save; Reminder,Decoder Imm */
#define     MAX_CONFLICT_FACTORIES      (7)
#else
/* Each factory relates to a certain conflict type, so this can also
   be regarded as MAX_CONFLICT_TYPES:
   Tuner imm & booking; Disk imm & booking & save; Reminder */
#define     MAX_CONFLICT_FACTORIES      (6)
#endif
   /* The number of concurrent conflicts than might occur:
   Conflicts are resolved either synchronously or asynchronously.
   Assumption: RCM does * NOT * support concurrent synchronous conflict
   resolutions.
   Therefore, there can be only one existing synchronous conflict.
   Regarding the async conflicts - The number of disk immediate conflicts
   is at most the number of disks, the number of booking conflicts could be
   at most the number of EPGs. */

/* RCM_PATCHES - check. We changed 4 to 8. See if it can (and need) to be reduced */
#ifdef FEATURE_ENABLE_16_TUNERS
#define		MAX_CONFLICTS		(20)
#else
#define		MAX_CONFLICTS		(8)
#endif

/* An open conflict can have at most 2 open sessions */
#define		MAX_CONF_SESSIONS	(2)

/* An open session can have at most 1 open query */
#define		MAX_SESSION_QUERIES	(1)

/* Total number of possible sessions */
#define		MAX_SESSIONS				(MAX_CONFLICTS * MAX_CONF_SESSIONS)
/* Total number of possible queries */
#define		MAX_TOTAL_CONFLICT_QUERIES	(MAX_SESSIONS * MAX_SESSION_QUERIES)
/* Number of queries per conflict */
#define		MAX_CONF_QUERIES			(MAX_CONF_SESSIONS * MAX_SESSION_QUERIES)


/****************************************************************************/
/* Various Disk immediate conflict queries - the jobs offered to delete */

#define     MAX_DISK_IMM_QUERY_SIZE         (20) /* To support E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET */
#define     MAX_NETWORK_RECORDINGS        (50)  /* Nurit TBD */
#define     MAX_QUOTA_LP_VIEW_SIZE        (100) /* Nurit TBD */
#define     MAX_DISK_SAVE_QUERY_SIZE      (100)
//#define     MAX_DISK_IMM_INSTANCES        (2)
#ifdef FEATURE_ENABLE_16_TUNERS
/* Increased the size from 10 to 20 since the tuner instance got increased to 16 */
#define     MAX_DISK_IMM_INSTANCES        (20)  /* Changed as disk  instances were hitting 2 sometimes */
#else
#define     MAX_DISK_IMM_INSTANCES        (10)  /* Changed as disk  instances were hitting 2 sometimes */
#endif

/****************************************************************************/

/* Size of buffer allocated for conflict query additional data */
#define QUERY_FILTER_BUFF_SIZE  (40)

#define MAX_CONCURRENT_BOOKING_CONFLICTS (4)

/* number of affecting jobs check in tuner conflict with live */
#define	MAX_AFFECTING_JOBS_IN_VIEW			(12)

#define MAX_TIC_JOBS_IN_VIEW				(MAX_AFFECTING_JOBS_IN_VIEW)
#define MAX_RIC_JOBS_IN_VIEW				(MAX_AFFECTING_JOBS_IN_VIEW)

/* In case of channel change there may be 2 monitored jobs. */
#define	MAX_MONITORED_JOBS					(2)

/* Participating jobs in the conflict are either logically holding a tuner
or waiting for a tuner. */
#define MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT	\
	(MAX_JOBS_LOGICALLY_HOLDING_RESOURCE + MAX_WAITING_JOBS)

#define MAX_PARTICIPATING_JOBS_IN_RIC (MAX_JOBS_LOGICALLY_HOLDING_RESOURCE + MAX_WAITING_JOBS)

/* Participating jobs in the conflict are either logically holding a decoder
or waiting for a decoder. */
#define MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT	\
	(MAX_JOBS_LOGICALLY_HOLDING_RESOURCE + MAX_WAITING_JOBS)


#define MAX_PARTICIPATING_JOBS_IN_IMM_CONFLICT (MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT+MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT)

#ifdef XTVSER_FEATURE_USE_TMPFS
/*For Zapper Ldai profile, waiting jobs is catalogue size by 10 since only 20 bdl and 40 reminder bookings are supported*/
#define	MAX_JOBS_IN_FF        ((XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE/10))
#else
/*Max jobs that participate in FF algorithm. 50 is an arbitrary number.*/
#define	MAX_JOBS_IN_FF						(50)
#endif /*XTVSER_FEATURE_USE_TMPFS*/

/* In 2SR each resolution is for one job. */
#define	MAX_JOBS_IN_TUNER_IMM_RESOLUTION	(1)
#define	MAX_JOBS_IN_RIC_RESOLUTION	(1)

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#define	MAX_JOBS_IN_DECODER_IMM_RESOLUTION	(1)
#endif

#ifndef PC_TEST
/* The period of time that fast forward algorithm is check (in seconds).*/
	#define	FF_TIME_PERIOD					(60)
#else
/* For pc test */
	#define	FF_TIME_PERIOD					(10)
#endif

/* A margin added to the FF time frame in order to catch edge cases */
#define FF_MARGIN	(3)

/* maximum number of POIs taken into consideration in the algorithm */
#define MAX_POIS_IN_LIST	(3 * MAX_JOBS_IN_FF)
#define LATE_EIT_EXTENSION	(5)

/*** Disk Conflict Timers section ***/
typedef enum _TIMER_TYPE
{
	E_TIMER_TYPE_UNDEFINED = 0,
	E_TIMER_TYPE_RESPONSE,
	E_TIMER_TYPE_CLOSE,
	E_TIMER_TYPE_LAST
} TIMER_TYPE;


#define	CONFLICT_NOTIFICATION_RESPONSE_TIME	(MILI_PER_SEC * 20)
#define	CONFLICT_CLOSE_RESPONSE_TIME		(MILI_PER_MIN * 3 + MILI_PER_SEC * 20)


typedef	 struct _DISK_IMM_CONFLICT		DISK_IMM_CONFLICT;
typedef	 struct _DISK_BOOK_CONFLICT		DISK_BOOK_CONFLICT;
typedef  struct _DISK_SAVE_CONFLICT     DISK_SAVE_CONFLICT;
typedef	 struct _REMINDER_BOOK_CONFLICT	REMINDER_BOOK_CONFLICT;


/* Maximum number of concurrent tuner conflicts is 5 but we defind 7 to have 2 spare cells
for resolved but still opened conflicts.*/
#define RIC_MAX_CONCURRENT					(8)
#define TUNER_IMM_CONF_MAX_CONCURRENT					(7)
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#define DECODER_IMM_CONF_MAX_CONCURRENT					(3)
#endif
/* Eitan: Disk Immediate Conflict definitions */
#define LP_ACTIVE_RECORDINGS_VIEW_SIZE					(4)


/*****************************************************************************\
  \Tuner booking conflict Definitions
\*****************************************************************************/
/* Define 2 booking conflicts for each client since if during a booking conflict
 * a reminder OSD should be displayed, EPG need to open another conflict in
 * order to know whether to display R option in the reminder OSD (CQ 95113) */
#define MAX_TUNER_BOOK_CONFLICTS         (MAX_CLIENT_INSTANCES * 2)
#define MAX_REMINDER_BOOK_CONFLICTS       MAX_CLIENT_INSTANCES
#define MAX_TUNER_BOOK_RESOLVE_QUERIES   (2)                 /* maximum queries for each conflict(In Sky - basic and advanced) */
#define MAX_JOBS_IN_BOOK_CONFLICT        (100)   /*increased from 60 to 100, because epg limits the no. of bookings to 100*/
#define MAX_JOBS_IN_REMINDER_CONFLICT	 (50) /* RCM_PATCHES - TBD: Eitan : Heuristic for space optimization */
#ifndef XTVSER_CONFIG_MAX_OVERLAP_BOOKINGS
#define MAX_JOBS_OVERLAP_LEVELS 10
#else
#define MAX_JOBS_OVERLAP_LEVELS XTVSER_CONFIG_MAX_OVERLAP_BOOKINGS
#endif
#define MAX_RECORDING_ALLOWED_TUNERS     MAX_TUNERS
#define RESOLVE_SUGGESTION_MAX_LEVEL     MAX_RECORDING_ALLOWED_TUNERS

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
#define MAX_SR_OPERATOR_INITIATED_REMOTE_BOOKING                     (2)
#endif

typedef enum _E_CP_COMPARISON_TYPE
{
	E_CP_COMPARISON_TYPE_UNDEF = 0,

	E_CP_COMPARISON_TYPE_DISK_IMM_STORED,
	E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE,
	E_CP_COMPARISON_TYPE_TUNER_IMM,
	E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_PRIORITY,
	E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_TIME,
	E_CP_COMPARISON_TYPE_FG_RECORDINGS,
	E_CP_COMPARISON_TYPE_COMPARE_BY_PRIORITY,
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	E_CP_COMPARISON_TYPE_DECODER_IMM,
#endif

	E_CP_COMPARISON_TYPE_LAST

} E_CP_COMPARISON_TYPE;


typedef enum _E_CP_FILTERING_TYPE
{
	E_CP_FILTERING_TYPE_UNDEF = 0,
	E_CP_FILTERING_TYPE_TUNER_BOOK,
	E_CP_FILTERING_TYPE_TUNER_BOOK_RESOLVE_SUGGEST,
	E_CP_FILTERING_TYPE_REMINDER_BOOK,
	E_CP_FILTERING_TYPE_LAST

} E_CP_FILTERING_TYPE;

/* tuner booking conflict refresh modes */
typedef enum _BOOK_CONF_REFRESH_MODE {

	E_REFRESH_MODE_UNDEF,
	E_REFRESH_MODE_FULL,    /* full refresh of the events participating in the conflict */
	E_REFRESH_MODE_RETEST,  /* after committing resolution filter out new events which were not booked by other MI */
	E_REFRESH_MODE_LAST
} BOOK_CONF_REFRESH_MODE;

/* Booking conflict time scale */
typedef struct _BOOK_CONF_TIME_SCALE{

	XULONG      startTime;      /* start time of the conflict, format: UTC in seconds */
	XULONG      endTime;        /* end time of the conflict,   format: UTC in seconds */
} BOOK_CONF_TIME_SCALE;


/* Booking conflict building data  */
typedef struct _BOOK_CONF_BUILD_DATA{

	BOOK_CONF_TIME_SCALE    time_scale;      /* start and end time of the conflict */
	BOOK_CONF_REFRESH_MODE  mode;           /* build mode: full refresh or retest filter */
	XBOOL                   whitelisted;
	XBOOL                   isCancelled;
	XUSHORT					dataHandle;     /* handle to relevant data section in prop E_REC_PROP_BOOKCONF_DATA */
	XRCM_JOB_HANDLE         initiating_job;  /* The job which triggered the conflict */
	XCLIENT_ID				booking_client_id; /* The client that is performing the booking */
} BOOK_CONF_BUILD_DATA;

/* Booking conflict building data  */
typedef struct _REMIDNER_CONF_BUILD_DATA{
	BOOK_CONF_TIME_SCALE    time_scale;		/* start and end time of the conflict */
	XRCM_JOB_HANDLE         initiating_job;	/* The job which triggered the conflict */
	XRCM_STRATEGY_VAL		strategy;		/* The reminder conflict strategy. See options in XRCM_STRATEGY_VAL */
} REMINDER_CONF_BUILD_DATA;

/* data for the resolution suggestion filter function */
typedef struct _BOOK_RESOLVE_DATA {

	XRCM_QUERY_TYPE  type;
	XUSHORT          level;
	XBOOL            isInClash;
	XFRONTEND_TYPE	 initiatingjob_frontendtype;
} BOOK_RESOLVE_DATA;

typedef enum _DESTROY_JOB_CODE{
	/* Code for not relevant destruction */
	E_DESTROY_JOB_CODE_NONE = 0,

	/* Code for destroyed live job */
	E_DESTROY_JOB_CODE_LIVE,

	/* Code for destroyed 'interesting' recording job. Non interesting recordings
	are:
	1. Recrded events.
	2. Scheduled to be started more than FF period from now.
	3. Not with RECORD strategy.
	*/
	E_DESTROY_JOB_CODE_RECORDING,
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
    /* Code for destroyed transcoding job */
    E_DESTROY_JOB_CODE_TRANSCODE,
    /* Code for destroyed content streaming job */
    E_DESTROY_JOB_CODE_CONT_STR,
#endif

	E_DESTROY_JOB_CODE_STREAMING,
	/* Dummy */
	E_DESTROY_JOB_CODE_LAST
}DESTROY_JOB_CODE;

/*****************************************************************************/
/*						RCM Internal Asynchronous Messages					 */
/*****************************************************************************/
#define MAX_MESSAGES_CLIENTS (5)

/*****************************************************************************/
/*								Views Manager								 */
/*****************************************************************************/
#define MAX_VIEWS_CHAIN_LENGTH			(3)
#define VIEWS_MANAGER_MAX_SHARED_VIEWS	(5)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_PROJ_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void RCM_PROJ_Run(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PROJ_JobGetProgId(
					_in_		XRCM_JOB_HANDLE			job_handle,
					_out_		XPROGRAM_ID				*p_prog_id);
/*!<
  \Description: retrieve the program id for a job that represents a catalog
  				entry
  \Parameters:
	  \- job_handle : job to query
      \- p_prog_id : return program_id
  \Returns:
 	 X_OK if job exists and represents a valid catalog entry,
  	 X_ERROR otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char const* type2str(_in_ RCM_JOB_TYPE type);
/*!<
  \Description: Returns a string representation of given job type.
				Used only for debug.
  \Parameters:
      \- type : Job type
  \Returns: String representation of given job type
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_GetConId(
						 _in_	XRCM_JOB_HANDLE			job,
						 _out_	XCONNID					*p_conid);
/*!<
  \Description: Returns the conId for the given job.
  \Parameters:
      \- job : Handle to job that its conId is required.
     \- p_conid : The required conId.
  \Returns: X_OK when no problems occurred X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_SetCached(
					_in_    JOB_SEARCH_DATA        *search_data,
					_in_	XRCM_JOB_SET                *p_job_set);
/*!<
  \Description: notify rcm_proj_defs about a search that was made and about
  its results. This data may be cached and in that case calling
  RCM_PROJ_DEFS_GetCached() may return successfully.
  \Parameters:
      \- search_data : see XRCM_FindJobs
      \- p_job_set : see XRCM_FindJobs
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_GetCached(
					_in_    JOB_SEARCH_DATA        *search_data,
					_out_   XRCM_JOB_SET                *p_job_set,
					_out_	XBOOL						*p_is_cached);
/*!<
  \Description: check if data for that search was cached, and if so returns
  the cached data. It is the responsibility of the user to avoid using data
  that is no longer relevant.
  \Parameters:
      \- search_data : see XRCM_FindJobs
      \- p_job_set : see XRCM_FindJobs
      \- p_is_found : XTRUE if data was found in the cache and XFALSE otherwise
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_FindJobByProgID(
	_in_    XPROGRAM_ID		id,
	_out_   XRCM_JOB_HANDLE *p_job_handle);
/*!<
	\Description: Finds the job with the given program id. A shortcut to use
	XRCM_FindJobs().
	\Parameters:
		\- id:
		\- p_job_handle :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_DEFS_FindJobs(
                    _in_    JOB_SEARCH_DATA        *p_search_data,
                    _out_   XRCM_JOB_SET                *p_job_set);
/*!<
    \Description:
	\Parameters:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetTuneOptions(
    _in_    XLOCATOR                *p_dest,
    _out_   XRCM_TUNE_OPTIONS       *p_tune_options,
    _out_   XRCM_JOB_HANDLE         *p_options_jobs);
/*!<
	\Description: Implements matching call form 37.
 * p_options_jobs - is an internal variable for use of
 *                  E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_GetCatalogHandle(_out_	XCATHANDLE *p_cat_handle);
/*!<
	\Description: Returns a catalog handle to be used by RCM.
\*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetInternalDBHandle(_out_	XCATHANDLE *p_cat_handle);
/*!<
	\Description: Returns a internal db handle to be used by RCM.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_CompareJobs(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			job1,
					_in_	RCM_JOB_COMPARE_INFO	*p_info1,
					_in_	XRCM_JOB_HANDLE			job2,
					_in_	RCM_JOB_COMPARE_INFO	*p_info2,
                    _out_   int                     *p_result);
/*!<
	\Description: See RCM_CompareJobs().
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_NotifyLiveRunning(
					_in_		XRCM_JOB_HANDLE		job);

/*===========================================================================*/
PUBFUNC XSTATUS	RCM_PROJ_GetNumEnabledTuners(
					_out_  int						*p_num_avialable_tuners);
/*!<
	\Description: Return the amount of available tuners. If
	XTVSER_FEATURE_RCM_DYNAMIC_TUNER_CONFIGURATION is defined then the number
	of available tuners is retrieved from XSETUP_GetNumAvailableTuners,
	Else it returns the MAX_TUENRS value.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_SetNumEnabledTuners (
					XULONG			num_enabled_tuners);
/*!<
	\Description: Enable the requested number of tuners. If num_enabled_tuners is bigger then current amound of tuners
	then this functio will increase the amount of tuners, if the requested amount of tuners is less then current tuners status,
	then the function will disable that tuners that were previously enabled.
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetNumOfSR (_out_ int *p_num_of_sr);
/*!<
	\Description: Return the maximum number of SR's supported.
	it is got using the API XSETUP_GetMaxSR, if Xsetup returns not initialized then
	it will be same as MAX_TUNERS or MW_MAX_SR if it is defined
\*===========================================================================*/

/*===========================================================================*/


PUBFUNC XSTATUS RCM_PROJ_GetNumOfSROnFrontendType (
							_in_  XFRONTEND_TYPE currentJobFrontEndType,
							_out_ int *p_num_of_enabled_sr );
/*!<
	\Description: Return the number of SR's for  supported for the particular front end type.
	it is got using the API XSETUP_GetMaxSRforFrontEnd , if Xsetup returns not initialized then
	it will be queried from tuner_cfg_info.
\*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetDiskLabel(_in_ XCATHANDLE	catalogHandle,_in_ XPROGHANDLE prog_handle,
										_in_out_ XUCHAR *diskLabel);
	/*!<
		\Description: Return the the disk label based on the FD, This API is added for
		EHDD, to generalize the RCM code to get the disk label for both EHDD and DVR LITE.
	\*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetConflictResponseTime(_out_ XULONG *notify_response_time,
							_out_ XULONG *close_response_time);
	/*!<
		\Description: Returns response time of RCM internal timer for releasing the conflict handle In case of URCM ,
					timer is not needed.
	\*===========================================================================*/


PUBFUNC XSTATUS RCM_PROJ_IsTunerReservedForLive (_out_ XBOOL *p_is_tuner_reserved);
/*!<
	\Description: Return whether the tuner reserved for live.
\*===========================================================================*/

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)

PUBFUNC XSTATUS RCM_PROJ_GetMaxNumOfDecoders(_out_ XULONG *p_max_num_of_decoders);
/*!<
	\Description: Return the max number of decoders
	it is got from the config file via Xsetup interface.
\*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetNumOfDecodersReservedForLocalLive(_out_ XULONG *p_num_of_reserved_decoders);
/*!<
	\Description: Return the reserved decoders for local live
	it is got from the config file via Xsetup interface.
\*===========================================================================*/

PUBFUNC XSTATUS RCM_PROJ_GetNumOfDecodersForRemoteClients(_out_ XULONG *p_num_of_decoders);
/*!<
	\Description: Return the number of decoders for remote clients(for transcoding and recorded conetent streaming)
	it is got from the config file via Xsetup interface.
\*===========================================================================*/

#endif


/* Point of interest types */
typedef enum _POI_TYPE
{
	E_POI_TYPE_UNDEF = 0,

	E_POI_TYPE_PTT,
	E_POI_TYPE_END_BODY,
	E_POI_TYPE_START_BODY,

	E_POI_TYPE_LAST
} POI_TYPE;

typedef enum _POI_SET_TYPE{
	E_POI_SET_TYPE_UNDEF = 0,
	E_POI_SET_TYPE_STANDARD,
	E_POI_SET_TYPE_LATE_EIT_EXTENSION,
	E_POI_SET_TYPE_LAST
}POI_SET_TYPE;

#endif /* _RCM_PROJ_DEFS_H_ */


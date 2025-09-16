/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"				// for statuses, JOB_ASSIGNMENT
#include "rcm.h"					// for resources types
#include "job_resources_private.h"	// functions prototypes, definitions.
#include "resource_uses.h"
#include "rcm_proj_defs.h"
#include "array_list.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("job_resources_private.c", RCM)


#define USE_ASSIGNMENT_TUNER	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_TUNER_TRIVIAL, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	1 /* number of uses */ \
}


#define TUNER_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_TUNER_TRIVIAL, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	1 /* number of uses */ \
}
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#define DECODER_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_DECODER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_DECODER_TRIVIAL, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	1 /* number of uses */ \
}

#endif



#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
#define DISK_RESERVE_OC_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_DISK, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_DISK_RESERVATION, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF }, \
{{E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	2 /* number of uses */ \
}
#endif


#define DISK_FIX_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_DISK, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_DISK_SPACE, { {0xFFFFFFFF}/*use_info is a struct */} } ,E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	1 /* number of uses */ \
}

#define DISK_FIX_OC_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_DISK, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_DISK_SPACE, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF }, \
{{E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, { {0xFFFFFFFF}/*use_info is a struct */} }, E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	2 /* number of uses */ \
}

#define DISK_FIX_RESERVATION_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_DISK, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_DISK_SPACE,{ {0xFFFFFFFF}/*use_info is a struct */} } ,E_RCM_USE_ASSIGNMENT_STATE_UNDEF }, \
{{E_RCM_USE_TYPE_DISK_RESERVATION,{ {0xFFFFFFFF} /*use_info is a struct */} },E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	2 /* number of uses */ \
}

#define IP_REQ	\
{ \
	/* resource identifier */ \
{ F_RCM_RESOURCE_TYPE_IP, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL }, \
	/* use assignments array */ \
{ \
{{E_RCM_USE_TYPE_IP_BANDWIDTH,{ {0xFFFFFFFF} /*use_info is a struct */} },E_RCM_USE_ASSIGNMENT_STATE_UNDEF } \
}, \
	1 /* number of uses */ \
}

#define CONFIG_TUNER \
{ \
	/* uses assignment set */\
{ {TUNER_REQ}, 1 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_TUNER /* config id */ \
}

#define CONFIG_TUNER_DISK_FIX_OC \
{ \
	/* uses assignment set */\
{ {TUNER_REQ, DISK_FIX_OC_REQ}, 2 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_TUNER_DISK_OC /* config id */ \
}

#define CONFIG_DISK_FIX	\
{ \
	/* uses assignment set */\
{ {DISK_FIX_REQ}, 1 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_DISK_FIX /* config id */ \
}

#define CONFIG_DISK_FIX_RESERVATION	\
{ \
	/* uses assignment set */\
{ {DISK_FIX_RESERVATION_REQ}, 1 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_DISK_RESERVATION /* config id */ \
}

#define CONFIG_IP_DISK_OC \
{ \
	/* uses assignment set */\
{ {IP_REQ, DISK_FIX_OC_REQ}, 2 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_IP_DISK_RESERVATION /* config id */ \
}

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
#define CONFIG_DECODER \
{ \
	/* uses assignment set */\
{ {DECODER_REQ}, 1 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_DECODER/* config id */ \
}
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
#define CONFIG_DISK_OC_RESERVATION	\
{ \
	/* uses assignment set */\
{ {DECODER_REQ,DISK_RESERVE_OC_REQ}, 2 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC /* config id */ \
}
#endif

#define CONFIG_TUNER_DECODER	\
{ \
	/* uses assignment set */\
{ {DECODER_REQ,TUNER_REQ}, 2 /* num assignments */ }, \
	E_JR_CONFIG_REQUIREMENT_ID_TUNER_DECODER /* config id */ \
}

/*****************************************************************************\
  \Assignment Repository Implementation
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* For CQ998107 modified the hardcoded MAX_ASSIGNMENTS_TO_STORE to a derivation factor */
#define EMPTY_ASSIGNMENT_NUM		( 1 )
#define NUM_CONSTANT_ASSIGNMENTS ( 4 ) /* FixedAssignment,FixedRequired,FixedReserved & FixedReleasing */
#define VARIABLE_ASSIGNMENT_TO_STORE (57)/*Magic Value. Need to check for the most realistic value */
#define MAX_ASSIGNMENTS_TO_STORE ( EMPTY_ASSIGNMENT_NUM + ( NUM_CONSTANT_ASSIGNMENTS * XQUOTA_MAX_QUOTAS )\
																										+ VARIABLE_ASSIGNMENT_TO_STORE )

typedef	enum	_DISK_USES_ASSIGNMETNS
{
	E_DISK_USES_ASSIGNMETNS_UNDEF = 0,
	E_DISK_USES_ASSIGNMETNS_FIXED,
	E_DISK_USES_ASSIGNMETNS_FIXED_AND_RESERVATION,
	E_DISK_USES_ASSIGNMETNS_LAST
}DISK_USES_ASSIGNMETNS;

typedef struct _DISK_STATIC_ASSIGNMENT
{
	ASSGN_REPOS_HANDLE			handle;
	RCM_RESOURCE_INSTANCE_ID	disk_inst_id;
} DISK_STATIC_ASSIGNMENT;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Allocation of assignment repository buffer */
AL_PRE_INIT_MACRO(RCM_RESOURCE_USES_ASSIGNMENT_SET, MAX_ASSIGNMENTS_TO_STORE, assign_rep_buffer)
/*! brief Each job has one index of that array that represent its assignment. */
static ARRAY_LIST	AssignmentRepositoryList;

static ASSGN_REPOS_HANDLE	EmptyAssignmetHandle;
static DISK_STATIC_ASSIGNMENT	FixedAssignmetHandle[MAX_DISK_INSTANCES];
static DISK_STATIC_ASSIGNMENT	FixedRequiredAssignmentHandle[MAX_DISK_INSTANCES];
static DISK_STATIC_ASSIGNMENT	FixedReservedAssignmetHandle[MAX_DISK_INSTANCES];
/*For CQ998107 create Fixed job releasing handle in order to accumulate all releasing jobs to single handle */
static DISK_STATIC_ASSIGNMENT	FixedReleasingHandle[MAX_DISK_INSTANCES];

static int handleCounter;
/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/
PRVFUNC	XBOOL OnlyFixedDiskIsUsed(
									  _in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment_set,
									  _in_	RCM_USE_ASSIGNMENT_STATE			queried_use_state,
									  _out_	RCM_RESOURCE_INSTANCE_ID			*p_assigned_inst_id);

PRVFUNC	XBOOL OnlyFixedAndReservationAreAssigned(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment_set,
					_out_	RCM_RESOURCE_INSTANCE_ID			*p_assigned_inst_id);

/*****************************************************************************\
  \ Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_Init(void)
{
	XDEBUG_DEFINE_FUNC(JR_Private_Init)
	
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	int	i;
	
	XSTATUS								stat = X_OK;

	AL_INIT_MACRO(AssignmentRepositoryList, RCM_RESOURCE_USES_ASSIGNMENT_SET, MAX_ASSIGNMENTS_TO_STORE, assign_rep_buffer);
	
	/* Set empty assignment, and save its handle.*/
	assignment.num_assignments = 0;

	stat = AL_AddElem(&AssignmentRepositoryList, &assignment, &EmptyAssignmetHandle);
	XERR_OK_AB(stat);

	/* Add assignments of fixed-disk only and of fixed + reserved disk. 
	For each of these 2 assignment's usage - we save number of assignments according to max number of disk-instances.
	The instance_id within each assignment is currently illegal. 
	The instance id is updated later in the function JR_Private_StoreAssignment, according to the specific assignment */

	/* first - initialize the arrays */
	for (i=0; i < MAX_DISK_INSTANCES; i++) {
		FixedAssignmetHandle[i].handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		FixedAssignmetHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		FixedRequiredAssignmentHandle[i].handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		FixedRequiredAssignmentHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		FixedReservedAssignmetHandle[i].handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		FixedReservedAssignmetHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		/*For CQ998107 initialize Fixed job releasing handle in order to accumulate all releasing jobs to single handle */
		FixedReleasingHandle[i].handle = ASSGN_REPOS_ILLEGAL_HANDLE;
		FixedReleasingHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	}

	/* Now - create static assignments only for MAX_ACTIVE_DISK_INSTANCES (and not for all MAX_DISK_INSTANCES) */
	for (i=0; i < MAX_ACTIVE_DISK_INSTANCES; i++) {
		/* Set assignment of fixed disk only (ASSIGNED) and save its handle. */
		assignment.num_assignments = 1;
		assignment.resource_assignments[0].num_uses = 1;
		assignment.resource_assignments[0].resource_identifier.host_id = 
			RCM_SINGLE_HOST;
		assignment.resource_assignments[0].resource_identifier.instance_id = 
			RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		assignment.resource_assignments[0].resource_identifier.resource_type = 
			F_RCM_RESOURCE_TYPE_DISK;
		
		assignment.resource_assignments[0].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		assignment.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_SPACE;

		stat = AL_AddElem(&AssignmentRepositoryList, &assignment, &(FixedAssignmetHandle[i].handle));
		XERR_OK_AB(stat);
		FixedAssignmetHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

		/* Set assignment of fixed disk only (REQUIRED) and save its handle. */
		assignment.num_assignments = 1;
		assignment.resource_assignments[0].num_uses = 1;
		assignment.resource_assignments[0].resource_identifier.host_id = 
			RCM_SINGLE_HOST;
		assignment.resource_assignments[0].resource_identifier.instance_id = 
			RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		assignment.resource_assignments[0].resource_identifier.resource_type = 
			F_RCM_RESOURCE_TYPE_DISK;

		assignment.resource_assignments[0].use_assignments[0].state = E_INTERNAL_RESOURCE_USE_STATE_REQUIRED;
		assignment.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_SPACE;

		stat = AL_AddElem(&AssignmentRepositoryList, &assignment, &(FixedRequiredAssignmentHandle[i].handle));
		XERR_OK_AB(stat);
		FixedRequiredAssignmentHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

		/* Set assignment of fixed + reserved disk and save its handle.*/
		assignment.resource_assignments[0].num_uses = 2;
		
		assignment.resource_assignments[0].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		assignment.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_SPACE;

		assignment.resource_assignments[0].use_assignments[1].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		assignment.resource_assignments[0].use_assignments[1].resource_use.use_type = E_RCM_USE_TYPE_DISK_RESERVATION;
		
		stat = AL_AddElem(&AssignmentRepositoryList, &assignment, &(FixedReservedAssignmetHandle[i].handle));
		XERR_OK_AB(stat);
		FixedReservedAssignmetHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

		/*For CQ998107 assign Fixed job releasing handle in order to accumulate all releasing jobs to single handle */
		/* Set assignment of fixed disk only (RELEASING) and save its handle. */
		assignment.resource_assignments[0].num_uses = 1;
		assignment.resource_assignments[0].resource_identifier.host_id = 
			RCM_SINGLE_HOST;
		assignment.resource_assignments[0].resource_identifier.instance_id = 
			RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		assignment.resource_assignments[0].resource_identifier.resource_type = 
			F_RCM_RESOURCE_TYPE_DISK;

		assignment.resource_assignments[0].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
		assignment.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_SPACE;

		stat = AL_AddElem(&AssignmentRepositoryList, &assignment, &(FixedReleasingHandle[i].handle));
		XERR_OK_AB(stat);

		FixedReleasingHandle[i].disk_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	}

	XDEBUG_EXIT_POINT;

	handleCounter = 0;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_StoreAssignment(
		_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment_set,
		_out_		ASSGN_REPOS_HANDLE					*p_handle)
{
	XDEBUG_DEFINE_FUNC(JR_Private_StoreAssignment)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_INSTANCE_ID		disk_instance_id;
	int i;
	XBOOL	bHandleFound = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT_SET		*p_stat_assignment;
	XBOOL	bFixedDiskAssignment = XFALSE;
	XBOOL	bFixedDiskRequiredAssignment = XFALSE;
	XBOOL	bFixedAndReservationAssignment = XFALSE;
	XBOOL	bFixedDiskReleasing = XFALSE;
	int	nFixedDiskFreePos = -1;
	int 	nFixedDiskReleasPos = -1;
	int	nFixedDiskRequiredFreePos = -1;
	int nFixedAndReservationFreePos = -1;

	/* ensuring null values */
	XERR_GO(p_assignment_set != XNULL);

	/* Ensure that the handle is illigal, in order to avoid leak in the assignments list.*/
	XDEBUG_ASSERT(*p_handle == ASSGN_REPOS_ILLEGAL_HANDLE);

	/* If there is no assignment in the set then the job has empty assignment. */
	if (p_assignment_set->num_assignments == 0 )
	{
		*p_handle = EmptyAssignmetHandle;
		bHandleFound = XTRUE;
	}
	else if(OnlyFixedDiskIsUsed(p_assignment_set, E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED, &disk_instance_id))
	{
		bFixedDiskAssignment = XTRUE;
		/* Search for a handle of static-assignment which includes the disk-instance-id appears in the _in_-assignment */ 
		for (i=0; i<MAX_DISK_INSTANCES; i++) {
			if (FixedAssignmetHandle[i].disk_inst_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
				/* No static-assignment with this instance-id yet. set one now. */
				if ( FixedAssignmetHandle[i].handle != ASSGN_REPOS_ILLEGAL_HANDLE )
				{
					stat = AL_GET_ELEM(&AssignmentRepositoryList, FixedAssignmetHandle[i].handle, &p_stat_assignment);
					XERR_OK_AB(stat);

					if ((p_stat_assignment->resource_assignments[0].resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK) &&
						(p_stat_assignment->resource_assignments[0].resource_identifier.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL)) 
					{
						p_stat_assignment->resource_assignments[0].resource_identifier.instance_id = disk_instance_id;
						FixedAssignmetHandle[i].disk_inst_id = disk_instance_id;
						*p_handle = FixedAssignmetHandle[i].handle;
						bHandleFound = XTRUE;
						break;
					}
				}
				else {
					nFixedDiskFreePos = i;
				}
			}
			else if (FixedAssignmetHandle[i].disk_inst_id == disk_instance_id) {
				/* A static-assignment with this instance-id already exists. return it's handle. */
				*p_handle = FixedAssignmetHandle[i].handle;
				bHandleFound = XTRUE;
				break;
			}
		}
		if (bHandleFound) {
			XDEBUG_LOW_REPORT_1(0u, "Using static assignment with fixed disk id %d ASSIGNED", disk_instance_id);
		}
	}
	else if(OnlyFixedDiskIsUsed(p_assignment_set, E_INTERNAL_RESOURCE_USE_STATE_REQUIRED, &disk_instance_id))
	{
		bFixedDiskRequiredAssignment = XTRUE;
		/* Search for a handle of static-assignment which includes the disk-instance-id appears in the _in_-assignment */ 
		for (i=0; i<MAX_DISK_INSTANCES; i++) {
			if (FixedRequiredAssignmentHandle[i].disk_inst_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
				/* No static-assignment with this instance-id yet. set one now. */
				if ( FixedRequiredAssignmentHandle[i].handle != ASSGN_REPOS_ILLEGAL_HANDLE )
				{
					stat = AL_GET_ELEM(&AssignmentRepositoryList, FixedRequiredAssignmentHandle[i].handle, &p_stat_assignment);
					XERR_OK_AB(stat);

					if ((p_stat_assignment->resource_assignments[0].resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK) &&
						(p_stat_assignment->resource_assignments[0].resource_identifier.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL)) 
					{
						p_stat_assignment->resource_assignments[0].resource_identifier.instance_id = disk_instance_id;
						FixedRequiredAssignmentHandle[i].disk_inst_id = disk_instance_id;
						*p_handle = FixedRequiredAssignmentHandle[i].handle;
						bHandleFound = XTRUE;
						break;
					}
				}
				else {
					nFixedDiskRequiredFreePos = i;
				}
			}
			else if (FixedRequiredAssignmentHandle[i].disk_inst_id == disk_instance_id) {
				/* A static-assignment with this instance-id already exists. return it's handle. */
				*p_handle = FixedRequiredAssignmentHandle[i].handle;
				bHandleFound = XTRUE;
				break;
			}
		}
		if (bHandleFound) {
			XDEBUG_LOW_REPORT_1(0u, "Using static assignment with fixed disk id %d REQUIRED", disk_instance_id);
		}
	}
	else if(OnlyFixedAndReservationAreAssigned(p_assignment_set, &disk_instance_id))
	{
		bFixedAndReservationAssignment = XTRUE;
		/* Search for a handle of static-assignment which includes the disk-instance-id appears in the _in_-assignment */ 
		for (i=0; i<MAX_DISK_INSTANCES; i++) {
			if (FixedReservedAssignmetHandle[i].disk_inst_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
				/* No static-assignment with this instance-id yet. set one now. */
				if ( FixedReservedAssignmetHandle[i].handle != ASSGN_REPOS_ILLEGAL_HANDLE )
				{
					stat = AL_GET_ELEM(&AssignmentRepositoryList, FixedReservedAssignmetHandle[i].handle, &p_stat_assignment);
					XERR_OK_AB(stat);

					if ((p_stat_assignment->resource_assignments[0].resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK) &&
						(p_stat_assignment->resource_assignments[0].resource_identifier.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL)) 
					{
						p_stat_assignment->resource_assignments[0].resource_identifier.instance_id = disk_instance_id;
						FixedReservedAssignmetHandle[i].disk_inst_id = disk_instance_id;
						*p_handle = FixedReservedAssignmetHandle[i].handle;
						bHandleFound = XTRUE;
						break;
					}
				}
				else {
					nFixedAndReservationFreePos = i;
				}
			}
			else if (FixedReservedAssignmetHandle[i].disk_inst_id == disk_instance_id) {
				/* A static-assignment with this instance-id already exists. return it's handle. */
				*p_handle = FixedReservedAssignmetHandle[i].handle;
				bHandleFound = XTRUE;
				break;
			}
		}
		if (bHandleFound) {
			XDEBUG_LOW_REPORT_1(0u, "Using static assignment with fixed and reserved disk id %d ASSIGNED", disk_instance_id);
		}
	}
	/*For CQ998107 validate Fixed job releasing handle in order to accumulate all releasing jobs to single handle */
	else if ( OnlyFixedDiskIsUsed(p_assignment_set, E_RCM_USE_ASSIGNMENT_STATE_RELEASING, &disk_instance_id) )
	{
		bFixedDiskReleasing = XTRUE;
		/* Search for a handle of static-assignment which includes the disk-instance-id appears in the _in_-assignment */ 
		for (i=0; i<MAX_DISK_INSTANCES; i++) 
		{
			if (FixedReleasingHandle[i].disk_inst_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
				/* No static-assignment with this instance-id yet. set one now. */
				if ( FixedReleasingHandle[i].handle != ASSGN_REPOS_ILLEGAL_HANDLE )
				{
					stat = AL_GET_ELEM(&AssignmentRepositoryList, FixedReleasingHandle[i].handle, &p_stat_assignment);
					XERR_OK_AB(stat);

					if ((p_stat_assignment->resource_assignments[0].resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK) &&
						(p_stat_assignment->resource_assignments[0].resource_identifier.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL)) 
					{
						p_stat_assignment->resource_assignments[0].resource_identifier.instance_id = disk_instance_id;
						FixedReleasingHandle[i].disk_inst_id = disk_instance_id;
						*p_handle = FixedReleasingHandle[i].handle;
						bHandleFound = XTRUE;
						break;
					}
				}
				else {
					nFixedDiskReleasPos = i;
				}
			}
			else if (FixedReleasingHandle[i].disk_inst_id == disk_instance_id) {
				/* A static-assignment with this instance-id already exists. return it's handle. */
				*p_handle = FixedReleasingHandle[i].handle;
				bHandleFound = XTRUE;
				break;
			}
		}
		if (bHandleFound) 
		{
			XDEBUG_LOW_REPORT_1(0u, "Using static assignment with fixed disk id %d ASSIGNED", disk_instance_id);
		}		
	}

	if (!bHandleFound)
	{
		stat = AL_AddElem(&AssignmentRepositoryList, p_assignment_set, p_handle);
		XERR_OK_AB(stat);
		if (bFixedDiskAssignment && (nFixedDiskFreePos >= 0)) {
			FixedAssignmetHandle[nFixedDiskFreePos].handle = *p_handle;
			FixedAssignmetHandle[nFixedDiskFreePos].disk_inst_id = disk_instance_id;
			//XDEBUG_LOW_REPORT_2(0u, "Stored new static assignment for ASSIGNED fixed disk. disk-instance id = %d, stored handle = 0x%x", disk_instance_id, *p_handle);
		}
		else if (bFixedDiskRequiredAssignment && (nFixedDiskRequiredFreePos >= 0)) {
			FixedRequiredAssignmentHandle[nFixedDiskRequiredFreePos].handle = *p_handle;
			FixedRequiredAssignmentHandle[nFixedDiskRequiredFreePos].disk_inst_id = disk_instance_id;
			//XDEBUG_LOW_REPORT_2(0u, "Stored new static assignment for REQUIRED fixed disk. disk-instance id = %d, stored handle = 0x%x", disk_instance_id, *p_handle);
		}
		else if (bFixedAndReservationAssignment && (nFixedAndReservationFreePos >= 0)) {
			FixedReservedAssignmetHandle[nFixedAndReservationFreePos].handle = *p_handle;
			FixedReservedAssignmetHandle[nFixedAndReservationFreePos].disk_inst_id = disk_instance_id;
			//XDEBUG_LOW_REPORT_2(0u, "Stored new static assignment for fixed-and-reserved disk. disk-instance id = %d, stored handle = 0x%x", disk_instance_id, *p_handle);
		}
		/*For CQ998107 Fixed job releasing handle in order to accumulate all releasing jobs to single handle */
		else if ( bFixedDiskReleasing && ( nFixedDiskReleasPos >= 0) )
		{
			FixedReleasingHandle[nFixedDiskReleasPos].handle = *p_handle;
			FixedReleasingHandle[nFixedDiskReleasPos].disk_inst_id = disk_instance_id;
			//XDEBUG_LOW_REPORT_2(0u, "Stored new static assignment for Release disk. disk-instance id = %d, stored handle = 0x%x", disk_instance_id, *p_handle);
		}
		else {
			if (bFixedDiskAssignment || bFixedDiskRequiredAssignment || bFixedAndReservationAssignment || bFixedDiskReleasing) {
				XDEBUG_WARNING_0(0u, "No space for static assignment. adding regular assignment");
			}
			handleCounter++;
			//XDEBUG_LOW_REPORT_2(0u, "Store handle 0x%x handleCounterm = 0x%x" , *p_handle, handleCounter);
		}
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_handle = ASSGN_REPOS_ILLEGAL_HANDLE;
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_RetrieveAssignment(
	_in_	ASSGN_REPOS_HANDLE						handle,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET		*p_assignment_set)
{
	XDEBUG_DEFINE_FUNC(JR_Private_RetrieveAssignment)
	
	XSTATUS									stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET		*p_assignment;

 	if ( handle != ASSGN_REPOS_ILLEGAL_HANDLE )
	{
		stat = AL_GET_ELEM(&AssignmentRepositoryList, handle, &p_assignment);
		XERR_OK_AB(stat);
		
		*p_assignment_set = *p_assignment;
	}
	else
	{
		p_assignment_set->num_assignments = 0;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_ReleaseAssignmentHandle(
	_in_	ASSGN_REPOS_HANDLE	handle)
{
	XDEBUG_DEFINE_FUNC(JR_Private_ReleaseAssignmentHandle)
	XSTATUS			stat = X_OK;
	int i;
	XBOOL bStaticHandle = XFALSE;

	/* Release only the handle of active assignment.*/
	for (i=0; i<MAX_DISK_INSTANCES; i++) {
		if ((handle == FixedAssignmetHandle[i].handle) ||
			(handle == FixedRequiredAssignmentHandle[i].handle) ||
			(handle == FixedReservedAssignmetHandle[i].handle)||
			(handle == FixedReleasingHandle[i].handle)) {
			bStaticHandle = XTRUE;
			break;
		}
	}
	if ( (handle != ASSGN_REPOS_ILLEGAL_HANDLE) && 
		 (handle != EmptyAssignmetHandle) &&
		 (!bStaticHandle) )
	{
		stat = AL_RemoveElem(&AssignmentRepositoryList, handle);
		XERR_OK_AB(stat);
		handleCounter--;
		//XDEBUG_LOW_REPORT_2(0u, "Release handle 0x%x handleCounterm = 0x%x" , handle, handleCounter);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*****************************************************************************\
  \PRIVATE Functions bodies
\*****************************************************************************/

PRVFUNC	XBOOL OnlyFixedDiskIsUsed(
			_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment_set,
			_in_	RCM_USE_ASSIGNMENT_STATE			queried_use_state,
			_out_	RCM_RESOURCE_INSTANCE_ID			*p_assigned_inst_id)
{
	XDEBUG_DEFINE_FUNC(OnlyFixedDiskIsUsed)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_disk;
	XBOOL							result = XFALSE;
	RCM_RESOURCE_IDENTIFIER			resource_identifier;

	*p_assigned_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

	if( p_assignment_set->num_assignments == 1 )
	{

		/* search for a disk resource within the assignment. instance-id value is ignored in the search. */
		resource_identifier.host_id = RCM_SINGLE_HOST;
		resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

		stat = RESOURCES_SET_FindResource(p_assignment_set, &resource_identifier, &p_disk);
		XERR_OK_AB(stat);
		
		if ( (p_disk != XNULL) && (p_disk->num_uses == 1) )
		{
			if ( (p_disk->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_DISK_SPACE)
				&& (p_disk->use_assignments[0].state == queried_use_state) )
			{
				result = XTRUE;
				*p_assigned_inst_id = p_disk->resource_identifier.instance_id;
			}
		}
	}
	XDEBUG_EXIT_POINT;

	return result;
}



PRVFUNC	XBOOL OnlyFixedAndReservationAreAssigned(
			_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment_set,
			_out_	RCM_RESOURCE_INSTANCE_ID			*p_assigned_inst_id)
{
	XDEBUG_DEFINE_FUNC(OnlyFixedAndReservationAreAssigned)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_disk;
	int								i = 0;
	XBOOL							fix_is_assigned = XFALSE;
	XBOOL							reserve_is_assigned = XFALSE;
	RCM_RESOURCE_IDENTIFIER			resource_identifier;

	*p_assigned_inst_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

	if( p_assignment_set->num_assignments == 1 )
	{

		resource_identifier.host_id = RCM_SINGLE_HOST;
		resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

		stat = RESOURCES_SET_FindResource(p_assignment_set, &resource_identifier, &p_disk);
		XERR_OK_AB(stat);
		
		if ( (p_disk != XNULL) && (p_disk->num_uses == 2) )
		{
			*p_assigned_inst_id = p_disk->resource_identifier.instance_id;
			for( i = 0; i < p_disk->num_uses; ++i )
			{
				if ( (p_disk->use_assignments[i].resource_use.use_type == E_RCM_USE_TYPE_DISK_SPACE)
				&& (p_disk->use_assignments[i].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) )
				{
					fix_is_assigned = XTRUE;
				}
				
				else if ( (p_disk->use_assignments[i].resource_use.use_type == E_RCM_USE_TYPE_DISK_RESERVATION)
				&& (p_disk->use_assignments[i].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) )
				{
					reserve_is_assigned = XTRUE;
				}
			}	
		}
	}
	XDEBUG_EXIT_POINT;

	return CAST2BOOL(fix_is_assigned && reserve_is_assigned );
}

/*****************************************************************************\
  \Jobs' Requirements Implementation
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static JOB_CONFIGURATION_REQUIREMENT configs_templates[] =
{
	CONFIG_TUNER, CONFIG_TUNER_DISK_FIX_OC, CONFIG_DISK_FIX, CONFIG_DISK_FIX_RESERVATION, CONFIG_IP_DISK_OC
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
		,CONFIG_DECODER
#endif		
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
        ,CONFIG_DISK_OC_RESERVATION
#endif		

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
	,CONFIG_TUNER_DECODER
#endif	


};
static int config_num = sizeof(configs_templates)/sizeof(configs_templates[0]);

static JOB_REQUIREMENT_TEMPLATE	reqs_templates[] =
{
	{{E_JR_CONFIG_REQUIREMENT_ID_UNDEF},	0, E_JR_REQUIREMENT_ID_EMPTY},
	{{E_JR_CONFIG_REQUIREMENT_ID_TUNER},		1, E_JR_REQUIREMENT_ID_TUNER},
	{{E_JR_CONFIG_REQUIREMENT_ID_TUNER_DISK_OC},1, E_JR_REQUIREMENT_ID_TUNER_DISK_OC},
	{{E_JR_CONFIG_REQUIREMENT_ID_DISK_FIX},		1, E_JR_REQUIREMENT_ID_DISK_FIX},
	{{E_JR_CONFIG_REQUIREMENT_ID_DISK_RESERVATION},		1, E_JR_REQUIREMENT_ID_DISK_RESERVATION},
	{{E_JR_CONFIG_REQUIREMENT_ID_IP_DISK_RESERVATION},		1, E_JR_REQUIREMENT_ID_IP_DISK_RESERVATION},
	#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT) 
    /*for transcoding/content streaming job*/
	{{E_JR_CONFIG_REQUIREMENT_ID_DECODER},		1, E_JR_REQUIREMENT_ID_DECODER},
    #endif
    #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
   	/*for transcoding job*/
	{{E_JR_CONFIG_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC},		1, E_JR_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC},
	#endif
	{{E_JR_CONFIG_REQUIREMENT_ID_TUNER_DECODER},		1, E_JR_REQUIREMENT_ID_TUNER_DECODER},

};
static int reqs_num = sizeof(reqs_templates)/sizeof(reqs_templates[0]);

/*****************************************************************************\
  \Public Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_GetRequirementTemplate(
	_in_	JR_REQUIREMENT_ID			id,
	_out_	JOB_REQUIREMENT_TEMPLATE	**p_template)
{
	/* XDEBUG_DEFINE_FUNC(JR_Private_GetRequirementTemplate) */

	XSTATUS stat = X_ERROR;

	int array_index;

	*p_template = XNULL;

	for (array_index = 0 ; array_index < reqs_num ; array_index++)
	{
		if (reqs_templates[array_index].id == id)
		{
			*p_template = &reqs_templates[array_index];
			stat = X_OK;
			break;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_GetConfigTemplate(
	_in_	JR_CONFIG_REQUIREMENT_ID		id,
	_out_	JOB_CONFIGURATION_REQUIREMENT	**p_template)
{
	/* XDEBUG_DEFINE_FUNC(JR_Private_GetConfigTemplate) */

	XSTATUS stat = X_ERROR;
	int array_index;

	*p_template = XNULL;

	for (array_index = 0 ; array_index < config_num ; ++array_index)
	{
		if (configs_templates[array_index].config_id == id)
		{
			*p_template = &configs_templates[array_index];
			stat = X_OK;
			break;
		}
	}

	return stat;
}


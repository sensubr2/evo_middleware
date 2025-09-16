/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: A set of functions RCM FW needs, but implemented by project
files.

\*****************************************************************************/

#ifndef _RCM_PROJ_FUNCS_H_
#define _RCM_PROJ_FUNCS_H_

/*****************************************************************************\
	\Definitions
\*****************************************************************************/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	#define PROP_VAL_STRLEN			(100)
	#define JOB_PARAMS_STRLEN		(100)
	#define CONFLICT_INFO_STRLEN	(100)
	#define JOB_UPDATE_INFO_STRLEN	(100)
#endif

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)

typedef struct _RCM_RESERVED_JOB_CONFIG
{
    XUSHORT no_of_jobs;
}RCM_RESERVED_JOB_CONFIG;

#define RCM_MAX_RESERVED_JOBS         (100)
#define RCM_RESERVED_JOB_TYPE_ILLEGAL (0xFFFF)

#if (defined XTVSER_FEATURE_CSER_ENABLE)
typedef enum _RCM_RESERVED_JOB_TYPE
{
	E_RCM_RESERVED_JOB_TYPE_LIVE = 0,
	E_RCM_RESERVED_JOB_TYPE_FCZ  = 1,
	E_RCM_RESERVED_JOB_TYPE_CSER = 2,
	E_RCM_RESERVED_JOB_TYPE_REC = 3,
    E_RCM_RESERVED_JOB_TYPE_END   = 4
}RCM_RESERVED_JOB_TYPE;
#else

typedef enum _RCM_RESERVED_JOB_TYPE
{
    E_RCM_RESERVED_JOB_TYPE_LIVE  = 0,
    E_RCM_RESERVED_JOB_TYPE_PIP   = 1,
    E_RCM_RESERVED_JOB_TYPE_IPC   = 2,
    E_RCM_RESERVED_JOB_TYPE_CD    = 3,
    E_RCM_RESERVED_JOB_TYPE_OIRB  = 4,
    E_RCM_RESERVED_JOB_TYPE_REC   = 5,
    E_RCM_RESERVED_JOB_TYPE_END   = 6
}RCM_RESERVED_JOB_TYPE;

#endif

#endif

/*****************************************************************************\
	\General Functions
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_PROJ_Init(void);
/*!<
	\Description: Calls to init project based components.
	\Parameters:
	\Returns: void
\*===========================================================================*/

PUBFUNC void RCM_PROJ_Run(void);

PUBFUNC void RCM_PROJ_Close(void);

/*===========================================================================*/
PUBFUNC XSTATUS PROJ_ObcViewsConfig (void);
/*!<
	\Description: Called by RCM_PROJ_Init. Configures project specific OBCs
				 and views at the framework OBC_VIEWS module.
	\Parameters:
	\Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XRCM_JOB_HANDLE PROJ_UpdateFilter (
	_in_ XPROGRAM_ID	prog_id,
	_in_ XCATALOG_PROP	prop);
/*!<	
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
PUBFUNC XSTATUS RCM_PROJ_GetConId(
	_in_        XRCM_JOB_HANDLE      job,
	_out_       XCONNID             *p_conid);
/*!<
	\Description: A project function which implements the GetConId from rcm.h
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_CreateDummyJob(
	_in_	RCM_JOB_TYPE			job_type,
	_in_	XPROGRAM_ID				prog_id,
	_in_	XCLIENT_ID				client_handle,
	_out_	XRCM_JOB_HANDLE 		*p_job_handle);
/*!<
	\Description: This project function implements creation of dummy job for conflict check in all 
				Booking conflict use cases.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_FindJobs(
	_in_	JOB_SEARCH_DATA				*p_search_data,
	_out_   XRCM_JOB_SET                *p_job_set);
/*!<
	\Description: This project function implements XRCM_FindJobs from 37.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_JobGetProgId(
								  _in_		XRCM_JOB_HANDLE			job_handle,
								  _out_		XPROGRAM_ID				*p_prog_id);
/*!<
	\Description: This project function implements XRCM_JobGetProgId from 37.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_PROJ_CommitInstruction(
                                 _in_  RCM_CLIENT_INSTRUCTION  *p_instruction);
/*!<
    \Description: This project function implements
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC int RCM_PROJ_GetJobDestructionCode(_in_	XRCM_JOB_HANDLE job_handle);
/*!<
	\Description: Returns a project dependent code to be used by specific
	conflicts regarding the job being destructed.
\*===========================================================================*/

/*****************************************************************************\
	\Functions for Debugging
\*****************************************************************************/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

#include "job.h"

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobDestroyed(_in_ XRCM_JOB_HANDLE job_handle);
/*!<
	\Description: Notifies that a job was destroyed. Note that it is legal that
	a job with any relation to a tuner is being destroyed. Specifically it
	occures for live in deferred state that is being replaced by another live.
	The old live is PENDING and then destroyed.
	\Parmeters:
		\- job_handle
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobAssignmentChanged(
	_in_	RCM_JOB								*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment);
/*!<
	\Description: Notifies that a job's assignment has been changed.
	\Parameters:
		\- p_job:
		\- p_assignment:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_JobUpdated(
	_in_	XRCM_JOB_HANDLE job,
	_in_	E_XCATALOG_PROP	prop);
/*!<
	\Description: Notifies that a job's property was changed in catalog.
	\Parameters:
		\- p_job:
		\- p_assignment:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_InternalPropToString(
	_in_ RCM_JOB_TYPE	type,
	_in_ int			prop);
/*!<
	\Description: Returns the string representation of a property.
	\Parameters:
		\- type:
		\- prop:
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_RequirementIdToString(_in_ int requirement_id);
/*!<
	\Description: Returns the string representation of a requirement ID.
	\Parameters:
		\- requirement_id:
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_ConfigIdToString(_in_ int config_id);
/*!<
	\Description: Returns the string representation of a requirement
	configuration ID.
	\Parameters:
		\- config_id:
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void RCM_DEBUG_BeginPrinting(void);
/*!<
	\Description: Notifies the printer to start printing snapshots.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_PropValToString(
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val,
	_out_	char					*string);
/*!<
	\Description: Sets the string representation of given prop value.
	\Parameters:
		\- p_prop_val:
		\- string: A char array at least PROP_VAL_STRLEN long.
	\Returns: pointer to the set string (i.e. string).
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_JobParamsToString(
	_in_	JOB_PARAMS	*p_params,
	_out_	char		*string);
/*!<
	\Description: Sets the string representation of the given job parameters
	into the given string.
	\Parameters:
		\- p_params:
		\- string: A char array at least JOB_PARAMS_STRLEN long.
	\Returns: pointer to given string.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_ConflictInfoToString(
	_in_	CONFLICT_INFO	*p_info,
	_out_	char				*string);
/*!<
	\Description: Sets the string representation of the given conflict info 
	into the given string.
	\Parameters:
		\- p_info:
		\- string: A char array at least CONFLICT_INFO_STRLEN long.
	\Returns: pointer to given string.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC char* RCM_DEBUG_JobUpdateInfoToString(
	_in_	XRCM_JOB_HANDLE		job_handle,
	_in_	RCM_JOB_UPDATE_INFO	*p_info,
	_out_	char				*string);
/*!<
	\Description: Sets the string representation of the given job update info 
	into the given string.
	\Parameters:
		\- p_info:
		\- string: A char array at least JOB_UPDATE_INFO_STRLEN long.
	\Returns: pointer to given string.
\*===========================================================================*/

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)

PUBFUNC XSTATUS RCM_PROJ_Get_Total_Reserved_Jobs(XSHORT *p_total_no_reserved_jobs);

PUBFUNC XSTATUS RCM_PROJ_Get_Reserved_Job_Count(RCM_RESERVED_JOB_TYPE job_type, XUSHORT *p_no_of_jobs);

#endif

#endif

/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose:
  The aim of this file is to define an interface between job resources and the
  auxilliary modules within the job resources, which are project specific and
  not generic, unlike the job resources itself.
  The API defined here is in two dimensions. The first is between the JR and
  the Requirements Manager, which will be built by the builder of each job 
  type. The second dimension is the interface between JR and the holder of 
  resources assignments.
\*****************************************************************************/

#ifndef _JOB_RESOURCES_PRIVATE_H_
#define _JOB_RESOURCES_PRIVATE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_proj_defs.h"	/* for configs and requirements IDs */
#include "rcm_common.h"		/* for JOB_RESOURCE_ASSIGNMENT_STATUS */
#include "job_resources.h"

/******************************************************************************\
  \Definitions
\*******************************************************1**********************/

typedef struct _JOB_REQUIREMENT_TEMPLATE
{
    /* ids of resource configuartions */
	JR_CONFIG_REQUIREMENT_ID	config_ids[MAX_CONFIGS_IN_JOB_REQUEST]; 
    /* actual amount of configurations in the array */
	int					num_configs;
	/* ID of this requirement template */
	JR_REQUIREMENT_ID	id;
} JOB_REQUIREMENT_TEMPLATE;

/* Implementation of the assignments repository and the requirements templates
is project specific. */

/*===========================================================================*/
PUBFUNC	XSTATUS JR_Private_Init(void);
/*!<
  \Description: Initializes the configs template table.
  \Parameters: 
  \Returns: X_OK;
\*===========================================================================*/

/*===========================================================================*/
/* Assignments Repository functions and definitions */
/*===========================================================================*/

typedef XULONG ASSGN_REPOS_HANDLE;

#define ASSGN_REPOS_ILLEGAL_HANDLE	(0)

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_StoreAssignment(
		_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
		_out_	ASSGN_REPOS_HANDLE					*p_handle);
/*!<
  \Description: Stores the given assignment and returns handle for restoring 
  it.
  \Parameters: 
	  \- p_assignment	: the assignment to store, config_id is not stored.
	  \- p_handle		: handle of the stored assignment.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_RetrieveAssignment(
	_in_	ASSGN_REPOS_HANDLE					handle,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignmnent);
/*!<
  \Description: restores the assignment stored by this handle.
  \Parameters: 
	  \- handle			: the handle of the locker.
	  \- p_assignment	: the last stored assignment, the transfered assignment
	  must be clean: Illegal values and UNDEF values where needed.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_ReleaseAssignmentHandle(
	_in_	ASSGN_REPOS_HANDLE	handle);
/*!<
  \Description: Closes the handle.
  \Parameters: 
	  \- handle			: the handle of the locker.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
/* Requirement Teplates*/
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_GetRequirementTemplate(
	_in_	JR_REQUIREMENT_ID			id,
	_out_	JOB_REQUIREMENT_TEMPLATE	**p_template);
/*!<
  \Description: returns pointer to the template with the given id. 
  XNULL on error.
  \Parameters: 
	  \- id			: id.
	  \- p_template	: points to the result.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Private_GetConfigTemplate(
	_in_	JR_CONFIG_REQUIREMENT_ID		id,
	_out_	JOB_CONFIGURATION_REQUIREMENT	**p_template);
/*!<
  \Description: returns pointer to the template with the given id.
  XNULL on error.
  \Parameters: 
	  \- id	: id.
	  \- p_template	: pointer to the config_requirement. Currently there is no
	  special object to represent a config template. Therefore, the flags 
	  points what additional information needs to be drawn from current 
	  assignment, such as tuner instance when SPECIFIC_INSTANCE flag is true.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif

/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:


\*****************************************************************************/

#ifndef _RM_COMMON_H_
#define _RM_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "rcm_proj_defs.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _RESOURCE_INSTANCE	RESOURCE_INSTANCE;
typedef struct _RESOURCE_FACTORY	RESOURCE_FACTORY;

/*Defines what resource the RM assign and what is its result*/
typedef struct _RM_RESOURCE_ASSIGNMENT
{
	/* A resource uses assignment object */
	RCM_RESOURCE_USES_ASSIGNMENT	resource;
	/* The specific way the resource was assign. see definition of ASSIGN_METHOD.*/
	ASSIGN_METHOD					assign_result;
}RM_RESOURCE_ASSIGNMENT;

/*Defines possible implementation of job configuration-request.*/
typedef struct _RM_RESOURCE_ASSIGNMENT_SET
{
    RM_RESOURCE_ASSIGNMENT     resource_assignment[MAX_POSSIBLE_RESOURCE_ASSIGNMENTS];
    int                        num_resources; 
} RM_RESOURCE_ASSIGNMENT_SET;

/*Defines possible implementation of job configuration-request.*/
typedef struct _RM_CONFIGURATION_ASSIGNMENT
{
    RM_RESOURCE_ASSIGNMENT     resource_assignment[MAX_POSSIBLE_RESOURCE_ASSIGNMENTS];
	JR_CONFIG_REQUIREMENT_ID   config_id;
    int                        num_resources; 
}RM_CONFIGURATION_ASSIGNMENT;

/*Configuration assignment choices.
Defines all configuration which should be inspected */

typedef struct RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT
{
    RM_CONFIGURATION_ASSIGNMENT configuration[MAX_CONFIGURATION_ASSIGNMENTS_TO_INSPECT];
    int                         num_of_configs;       
} RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT;

/*Use to tell the job whether the requested configurations have been satisfied*/
typedef struct _RM_CONFIG_STAT
{
	JR_CONFIG_REQUIREMENT_ID		config_id;
	XBOOL					is_satisfy;
} RM_CONFIG_STAT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /*_RM_COMMON_H_*/


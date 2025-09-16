/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements Data Acquisition Job Factory

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h> /* for memcpy */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "array_list.h"
#include "job_factory.h"
#include "da_private.h"
#include "da_job.h"
#include "rcm_proj_defs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("da_factory.c", RCM)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* DA job factory variables */
static RCM_JOB_FACTORY	DaFactory;

/* allocation of DA jobs buffer */
AL_PRE_INIT_MACRO(DA_JOB, MAX_DA_JOBS, da_buffer)
static ARRAY_LIST DaInstancesList;

/* set definitions for da_jobPropDescription */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)   {dataType, externId, ILLEGAL_CACHE_OFFSET, numUses},
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)       {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)      {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},

/* Properties description array */
static JOB_PROP_DESC da_jobPropDescription [] = 
{
    #include "job_prop_def.h"      /* common job properties */
    #include "da_prop_def.h"     /* DA specific properties */

};

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DA_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **pDaFactory)
{
    XDEBUG_DEFINE_FUNC(DA_FACTORY_CreateFactory)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(pDaFactory != XNULL);

	/* return value init */
	*pDaFactory = XNULL;

	/* set DA job VT */
	stat = DA_JOB_InitVirtualTable(&DaFactory.jobInterfaceVT);
	XERR_OK_AB(stat);
	
	/* set DA job props table */
	DaFactory.instances_cache_size = DA_PROP_CACHE_SIZE;
	DaFactory.props_table.table_size = E_DA_PROP_LAST;
	DaFactory.props_table.table = da_jobPropDescription;
	
	/* setting factory's instances list */
	AL_INIT_MACRO(DaInstancesList, DA_JOB, MAX_DA_JOBS, da_buffer);
	DaFactory.p_jobs_al = &DaInstancesList;

	strcpy(DaFactory.name, "DA_Factory");
	DaFactory.type = E_RCM_JOB_TYPE_DATA_ACQUISITION;

	stat = JOB_FACTORY_Init(&DaFactory);
	XERR_OK_AB(stat);

	/* return value setting */
	*pDaFactory = &DaFactory;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*pDaFactory = XNULL;
	}
        
	return stat;
}


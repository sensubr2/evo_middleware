/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements CDL Job Factory

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "array_list.h"
#include "job_factory.h"
#include "cdl_job.h"
#include "cdl_private.h"
#include "rcm_proj_defs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("cdl_factory.c", RCM)

/*****************************************************************************\
	\Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* CDL job factory variables */
static RCM_JOB_FACTORY	cdl_factory;

/* allocation of CDL jobs buffer */
AL_PRE_INIT_MACRO(CDL_JOB, MAX_CDL_JOBS_NUM, cdl_buffer)
static ARRAY_LIST cdl_instances_list;

/* set definitions for cdl_jobPropDescription */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)   {dataType, externId, ILLEGAL_CACHE_OFFSET, numUses},
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)       {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)      {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},

/* Properties description array */
static JOB_PROP_DESC cdl_jobPropDescription [] = {

#include "job_prop_def.h"    /* common job properties */
#include "cdl_prop_def.h" /* CDL properties */

};

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CDL_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_cdl_factory)
{
	XDEBUG_DEFINE_FUNC(CDL_FACTORY_CreateFactory)

	XSTATUS		stat = X_OK;

	XDEBUG_ASSERT(p_cdl_factory);

	/* return value init */
	*p_cdl_factory = XNULL;

	/* set CDL VT */
	stat = CDL_JOB_InitVirtualTable(&cdl_factory.jobInterfaceVT);
	XERR_OK_AB(stat);

	/* set CDL props table */
	cdl_factory.instances_cache_size = CDL_PROP_CACHE_SIZE;
	/* Only common properties, no specific properties */
	cdl_factory.props_table.table_size = E_CDL_PROP_LAST;
	cdl_factory.props_table.table = cdl_jobPropDescription;

	/* setting factory's instances list */
	AL_INIT_MACRO(cdl_instances_list, CDL_JOB, MAX_CDL_JOBS_NUM, cdl_buffer);
	cdl_factory.p_jobs_al = &cdl_instances_list;

	strcpy(cdl_factory.name, "CDL Factory");
	
	cdl_factory.type = E_RCM_JOB_TYPE_CDL;

	stat = JOB_FACTORY_Init(&cdl_factory);
	XERR_OK_AB(stat);

	/* return value setting */
	*p_cdl_factory = &cdl_factory;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_cdl_factory = XNULL;
	}

	return stat;
}

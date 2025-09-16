/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements Live Job Factory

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
#include "rcm_if.h"
#include "job_private.h"
#include "live_job.h"
#include "live_private.h"
#include "rcm_common.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("live_factory.c", RCM)

typedef struct _DECODER_LIVE_MAPPING{
	XULONG	decoder_id;
	RCM_JOB	*p_job;
}DECODER_LIVE_MAPPING;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define ILLEGAL_DECODER_ID	((XULONG)0xffffffff)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Live job factory variables */
static RCM_JOB_FACTORY	liveFactory;

/* allocation of live jobs buffer */
AL_PRE_INIT_MACRO(LIVE_JOB, MAX_LIVE_JOBS*RCM_MAX_OBCS, liveBuffer)
static ARRAY_LIST live_instances_list;

/* set definitions for live_jobPropDescription */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)   {dataType, externId, ILLEGAL_CACHE_OFFSET, numUses},
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)       {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)      {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},

/* Properties description array */
static JOB_PROP_DESC live_jobPropDescription [] = 
{
    #include "job_prop_def.h"      /* common job properties */
    #include "live_prop_def.h"     /* live specific properties */
};

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_liveFactory)
{
    XDEBUG_DEFINE_FUNC(LIVE_FACTORY_CreateFactory)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_liveFactory);

	/* return value init */
	*p_liveFactory = XNULL;

	/* set live VT */
	stat = LIVE_JOB_InitVirtualTable(&liveFactory.jobInterfaceVT);
	XERR_OK_AB(stat);
	
	/* set live props table */
	liveFactory.instances_cache_size = LIVE_PROP_CACHE_SIZE;
	liveFactory.props_table.table_size = E_LIVE_PROP_LAST;
	liveFactory.props_table.table = live_jobPropDescription;
	
	/* setting factory's instances list */
	AL_INIT_MACRO(live_instances_list, LIVE_JOB, MAX_LIVE_JOBS*RCM_MAX_OBCS, liveBuffer);
	liveFactory.p_jobs_al = &live_instances_list;

	strcpy(liveFactory.name, "LIVE Factory");
	liveFactory.type = E_RCM_JOB_TYPE_LIVE;

	stat = JOB_FACTORY_Init(&liveFactory);
	XERR_OK_AB(stat);

	/* return value setting */
	*p_liveFactory = &liveFactory;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_liveFactory = XNULL;
	}
        
	return X_OK;
}


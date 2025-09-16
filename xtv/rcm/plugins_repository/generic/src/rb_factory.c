/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements Review buffer Job Factory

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
#include "job_private.h"
#include "rcm_if.h"
#include "rb_job.h"
#include "rb_private.h"
#include "rcm_common.h"
#include "plugin_factories.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("rb_factory.c", RCM)

/*****************************************************************************\
	\Constants
\*****************************************************************************/


/*****************************************************************************\
	\Variables
\*****************************************************************************/
/* RB job factory variables */
static RCM_JOB_FACTORY	rb_factory;

/* allocation of RB jobs buffer */
AL_PRE_INIT_MACRO(RB_JOB, MAX_RB_JOBS_NUM, rb_buffer)
static ARRAY_LIST rb_instances_list;

/* set definitions for rb_jobPropDescription */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)   {dataType, externId, ILLEGAL_CACHE_OFFSET, numUses},
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)       {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)      {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},

/* Properties description array */
static JOB_PROP_DESC rb_jobPropDescription [] = {

#include "job_prop_def.h"    /* common job properties */
#include "rb_prop_def.h"     /* review buffer specific properties */
};

/*****************************************************************************\
\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_rb_factory)
{
	XDEBUG_DEFINE_FUNC(RB_FACTORY_CreateFactory)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_rb_factory);

	/* return value init */
	*p_rb_factory = XNULL;

	/* set RB VT */
	stat = RB_JOB_InitVirtualTable(&rb_factory.jobInterfaceVT);
	XERR_OK_AB(stat);

	/* set RB props table */
	rb_factory.instances_cache_size = RB_PROP_CACHE_SIZE;
	rb_factory.props_table.table_size = E_RB_PROP_LAST;
	rb_factory.props_table.table = rb_jobPropDescription;

	/* setting factory's instances list */
	AL_INIT_MACRO(rb_instances_list, RB_JOB, MAX_RB_JOBS_NUM, rb_buffer);
	rb_factory.p_jobs_al = &rb_instances_list;

	strcpy(rb_factory.name, "RB Factory");
	
	rb_factory.type = E_RCM_JOB_TYPE_REVIEW_BUFFER;

	stat = JOB_FACTORY_Init(&rb_factory);
	XERR_OK_AB(stat);

	/* return value setting */
	*p_rb_factory = &rb_factory;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_rb_factory = XNULL;
	}

	return X_OK;
}

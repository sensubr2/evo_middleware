/*****************************************************************************\
   Copyright (C) 2004  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Implementation details: This file implements Content stream Job Factory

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
#include "cont_str_job.h"
#include "cont_str_private.h"
#include "rcm_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "plugin_factories.h"

/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("cont_str_factory.c", RCM)

/*****************************************************************************\
        \Constants
\*****************************************************************************/


/*****************************************************************************\
   \Variables
\*****************************************************************************/
/* CONT STR job factory variables */
static RCM_JOB_FACTORY cont_str_factory;

/* allocation of CONT STR jobs buffer */
AL_PRE_INIT_MACRO(CONT_STR_JOB, MAX_CONT_STR_JOBS_NUM, cont_str_buffer)
static ARRAY_LIST cont_str_instances_list;

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)		{ dataType, externId, ILLEGAL_CACHE_OFFSET, numUses },
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)			{ dataType, externId, REQUIRED_CACHE_OFFSET, numUses },
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)			{ dataType, externId, REQUIRED_CACHE_OFFSET, numUses },

/* Properties description array */
static JOB_PROP_DESC cont_str_jobPropDescription [] = {

#include "job_prop_def.h"  /* common job properties */
#include "cont_str_prop_def.h"
};

/*****************************************************************************\
   \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CONTENT_STREAM_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_cont_str_factory)
{
	XDEBUG_DEFINE_FUNC(CONTENT_STREAM_FACTORY_CreateFactory)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_cont_str_factory);

	/* return value init */
	*p_cont_str_factory = XNULL;

	/* set REC VT */
	stat = CONT_STR_JOB_InitVirtualTable(&cont_str_factory.jobInterfaceVT);
	XERR_OK_AB(stat);

	/* set REC props table */
	cont_str_factory.instances_cache_size	= CONT_STR_PROP_CACHE_SIZE;
	cont_str_factory.props_table.table_size = E_CONT_STR_PROP_LAST;
	cont_str_factory.props_table.table		= cont_str_jobPropDescription;

	/* setting factory's instances list */
	AL_INIT_MACRO(cont_str_instances_list, CONT_STR_JOB, MAX_CONT_STR_JOBS_NUM, cont_str_buffer);
	cont_str_factory.p_jobs_al = &cont_str_instances_list;

	strcpy(cont_str_factory.name, "CONT STR Factory");

	cont_str_factory.type = E_RCM_JOB_TYPE_CONTENT_STREAM;

	stat = JOB_FACTORY_Init(&cont_str_factory);
	XERR_OK_AB(stat);

	/* return value setting */
	*p_cont_str_factory = &cont_str_factory;

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_cont_str_factory = XNULL;
	}

	return X_OK;
}



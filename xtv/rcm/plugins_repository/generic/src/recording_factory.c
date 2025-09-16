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
#include "recording_job.h"
#include "recording_private.h"
#include "rcm_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("rec_factory.c", RCM)

/*****************************************************************************\
	\Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* REC job factory variables */
static RCM_JOB_FACTORY	rec_factory;

/* allocation of REC jobs buffer */
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
AL_PRE_INIT_MACRO(REC_JOB, MAX_RECORDING_JOBS_NUM, rec_buffer)
#else
extern unsigned long rcm_memory;
AL_PRE_INIT_NEW_MACRO(REC_JOB, MAX_RECORDING_JOBS_NUM, rec_buffer)
#endif


static ARRAY_LIST rec_instances_list;

/* set definitions for rec_jobPropDescription */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)   {dataType, externId, ILLEGAL_CACHE_OFFSET, numUses},
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)       {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)      {dataType, externId, REQUIRED_CACHE_OFFSET, numUses},

/* Properties description array */
static JOB_PROP_DESC rec_jobPropDescription [] = {

    #include "job_prop_def.h"           /* common job properties */
#include "recording_prop_def.h"	/* review buffer specific properties */

};


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC XSTATUS FreeRecordFactoryGlobalMemory(void);
#endif

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS REC_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_rec_factory)
{
	XDEBUG_DEFINE_FUNC(REC_FACTORY_CreateFactory)

	XSTATUS		stat = X_OK;

	XDEBUG_ASSERT(p_rec_factory);

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */

	if ( headers_rec_buffer   == NULL)
	{
		headers_rec_buffer = (ARRAY_LIST_NODE_HEADER *) xcalloc(sizeof(ARRAY_LIST_NODE_HEADER),MAX_RECORDING_JOBS_NUM); 
		objects_rec_buffer  = (REC_JOB *)xcalloc( sizeof(REC_JOB),MAX_RECORDING_JOBS_NUM);
	}


#endif
	/* return value init */
	*p_rec_factory = XNULL;

	/* set REC VT */
	stat = REC_JOB_InitVirtualTable(&rec_factory.jobInterfaceVT);
	XERR_OK_AB(stat);

	/* set REC props table */
	rec_factory.instances_cache_size = REC_PROP_CACHE_SIZE;
	rec_factory.props_table.table_size = E_REC_PROP_LAST;
	rec_factory.props_table.table = rec_jobPropDescription;

	/* setting factory's instances list */
	AL_INIT_MACRO(rec_instances_list, REC_JOB, MAX_RECORDING_JOBS_NUM, rec_buffer);
	rec_factory.p_jobs_al = &rec_instances_list;

	strcpy(rec_factory.name, "REC Factory");
	
	rec_factory.type = E_RCM_JOB_TYPE_RECORDING;

	stat = JOB_FACTORY_Init(&rec_factory);
	XERR_OK_AB(stat);

	/* return value setting */
	*p_rec_factory = &rec_factory;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_rec_factory = XNULL;
	}

	return X_OK;
}




#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC XSTATUS FreeRecordFactoryGlobalMemory(void)
{

	XDEBUG_DEFINE_FUNC(FreeRecordFactoryGlobalMemory)
	XSTATUS			stat = X_OK;

	if(headers_rec_buffer != NULL)
	{
		xfree(headers_rec_buffer);
		headers_rec_buffer = NULL;
	       xfree(objects_rec_buffer);	
		objects_rec_buffer = NULL;
	}
	return stat;
}

#endif


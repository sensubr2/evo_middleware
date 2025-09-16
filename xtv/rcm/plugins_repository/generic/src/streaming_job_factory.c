/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements streaming Job Factory

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h> /* for memcpy */

/* project include files */
#include "xdebug_ng.h"
#include "x37_rcm.h"
#include "rcm.h"
#include "array_list.h"
#include "job_factory.h"
#include "job_private.h"
#include "streaming_job.h"
#include "rcm_common.h"

#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("streaming_job_factory.c", RCM)
/*****************************************************************************\
	\Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* streaming job factory variables */
static RCM_JOB_FACTORY  streaming_job_factory;

/* allocation of REC jobs buffer */
AL_PRE_INIT_MACRO(STREAMING_JOB, MAX_STREAMING_JOBS_NUM, streaming_job_buffer)
static ARRAY_LIST   streaming_job_instances_list;

/* set definitions for streaming_job_prop_desc */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses)  { dataType, externId, ILLEGAL_CACHE_OFFSET, numUses },
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)      { dataType, externId, REQUIRED_CACHE_OFFSET, numUses },
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)     { dataType, externId, REQUIRED_CACHE_OFFSET, numUses },

/* Properties description array */
static JOB_PROP_DESC    streaming_job_prop_desc[] =
{

#include "job_prop_def.h"
#include "streaming_job_prop_def.h"
};

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS STREAMING_JOB_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **     p_streaming_job_factory)
{
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_FACTORY_CreateFactory)
    /* return value init */
    * p_streaming_job_factory = 0;

    /* set STREAMING VT */
    stat = STREAMING_JOB_InitVirtualTable(&streaming_job_factory.jobInterfaceVT);
    XERR_OK_AB(stat);

    /* set STREAMING props table */
    streaming_job_factory.instances_cache_size = STREAMING_JOB_PROP_CACHE_SIZE;
    streaming_job_factory.props_table.table_size = E_STREAMING_PROP_LAST;
    streaming_job_factory.props_table.table = streaming_job_prop_desc;

    /* setting factory's instances list */
    AL_INIT_MACRO(streaming_job_instances_list, STREAMING_JOB, MAX_STREAMING_JOBS_NUM, streaming_job_buffer);
    streaming_job_factory.p_jobs_al = &streaming_job_instances_list;

    strcpy(streaming_job_factory.name, "STREAMING Factory");

    streaming_job_factory.type = E_RCM_JOB_TYPE_STREAMING;

    stat = JOB_FACTORY_Init(&streaming_job_factory);
    XERR_OK_AB(stat);

    /* return value setting */
    *p_streaming_job_factory = &streaming_job_factory;

    XDEBUG_EXIT_POINT;

    if(stat != XSTATUS_OK)
    {
        *p_streaming_job_factory = 0;
    }

    return XSTATUS_OK;
}

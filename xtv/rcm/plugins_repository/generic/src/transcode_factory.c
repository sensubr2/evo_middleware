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
#include <string.h>                    /* for memcpy */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "array_list.h"
#include "job_factory.h"
#include "job_private.h"
#include "transcode_job.h"
#include "transcode_job_private.h"
#include "rcm_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("transcode_factory.c", RCM)
/*****************************************************************************\
	\Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* REC job factory variables */
static RCM_JOB_FACTORY  transcode_factory;

/* allocation of REC jobs buffer */
AL_PRE_INIT_MACRO(TRANSCODE_JOB, MAX_TRANSCODE_JOBS_NUM, transcode_buffer)
static ARRAY_LIST transcode_job_instances_list;

/* set definitions for transcode_job_prop_description */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_NON_CACHED_PROP(prop, dataType, externId, numUses) { dataType, externId, ILLEGAL_CACHE_OFFSET, numUses },
#define RCM_CACHED_PROP(prop, dataType, externId, numUses)     { dataType, externId, REQUIRED_CACHE_OFFSET, numUses },
#define RCM_BCACHED_PROP(prop, dataType, externId, numUses)    { dataType, externId, REQUIRED_CACHE_OFFSET, numUses },

/* Properties description array */
static JOB_PROP_DESC transcode_job_prop_description[] =
{

#include "job_prop_def.h"              /* common job properties */
#include "transcode_job_prop_def.h"  /* review buffer specific properties */
};

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_JOB_FACTORY_Create(_out_ RCM_JOB_FACTORY **    p_transcode_job_factory)
{
   XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_FACTORY_Create)

   XSTATUS stat = X_OK;

   XDEBUG_ASSERT(p_transcode_job_factory);

   /* return value init */
   *p_transcode_job_factory = XNULL;

   /* set REC VT */
   stat = TRANSCODE_JOB_InitVirtualTable(&transcode_factory.jobInterfaceVT);
   XERR_OK_AB(stat);

   /* set REC props table */
   transcode_factory.instances_cache_size = TRANSCODE_JOB_PROP_CACHE_SIZE;
   transcode_factory.props_table.table_size = E_TRANSCODE_JOB_PROP_LAST;
   transcode_factory.props_table.table = transcode_job_prop_description;

   /* setting factory's instances list */
   AL_INIT_MACRO(transcode_job_instances_list, TRANSCODE_JOB, MAX_TRANSCODE_JOBS_NUM, transcode_buffer);
   transcode_factory.p_jobs_al = &transcode_job_instances_list;

   strcpy(transcode_factory.name, "TRANSCODE Factory");

   transcode_factory.type = E_RCM_JOB_TYPE_TRANSCODE;

   stat = JOB_FACTORY_Init(&transcode_factory);
   XERR_OK_AB(stat);

   /* return value setting */
   *p_transcode_job_factory = &transcode_factory;

   XDEBUG_EXIT_POINT;

   if(stat != X_OK)
   {
      *p_transcode_job_factory = XNULL;
   }

   return X_OK;
}

/*****************************************************************************\
Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

	  ===========================================================================
	  \Implementation details:
	  Decoder immediate conflict deals with three types of contexts:

		Algorithm of detecting and resolving decoder immediate conflict:
		The algorithm is based on a simulation environment. First, participating
		jobs are determined. These are both jobs that are logically holding a decoder,
		and jobs that are waiting for a decoder.
		A new context that contains all the participating jobs is created.
		The simulation is performed in the new context. A set of possible losers is
		built - these are jobs logically holding a decoder. Then, the lowest priority
		jobs (of the possible losers)are preempted first and requesting jobs try to
		assign. If assignment succeeds then algorithm stops, otherwise changes are
		rolled back and a new simulation is tested. Jobs are denoted out of
		simulation as the algorithm progresses. This algorithm runs for all
		participating jobs.

\*****************************************************************************/
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "xdebug_ng.h"
#include "decoder_imm_conf.h"
#include "transcode_job.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "conflict_policy.h"
#include "conflict_query.h"
#include "resolve_instructions.h"
#include "cm_api.h"
#include "live_job.h"
#include "rcm_proj_defs.h"
#include "rcm_common.h"
#include "resource_uses.h"
#include "disk_resource_instance.h"
#include "decoder_resource_instance.h"
#include "xtvser_common.h" 
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "job.h"
#include "jobs_api.h"
#include "rcm_if.h"
#include "x37_rcm.h"
#include "decoder_imm_conf_prv.h"/*For private function prototypes*/
/* xinfo is required for ctlg to compile */
#include "xinfo.h"
#include "ctlg.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("decoder_imm_conf.c", RCM)
#define _FILE_NAME_  "decoder_imm_conf"



/*****************************************************************************\
\Constants
\*****************************************************************************/
/*****************************************************************************\
\Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char*                              p_rcm_un_used_var;
extern XULONG                             rcm_un_used_var;

/* RCM xclient id */
extern XCLIENT_ID                         rcm_xclient_id;

/* Indicates the current system mode.
The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK               rcm_current_mode;

/* rcm job client and client handle used in simulations */
static RCM_CLIENT_HANDLE                  RcmClientHandle;
static RCM_CLIENT						  DecoderImmConfRcmClient;

static RM_COMMIT_RESOLUTION_JOB_INFO_SET  gDecImmConf_ResMgrResolutionSet;


/* Array of jobs participating in the conflict */
XRCM_JOB_HANDLE                           gDecImmConf_ParticipatingJobs[MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT];

/* Array of jobs that might be preempted to allow requesting job to run */
XRCM_JOB_HANDLE                           gDecImmConf_PossibleLosingJobs[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
static int  gDecImmConf_SessionId = 0;
#endif

/* General decoder identifier to be used for RESOURCES_SET_FindResource and other such functions */
static RCM_RESOURCE_IDENTIFIER   gDecImmConf_AnyDecoderId = { F_RCM_RESOURCE_TYPE_DECODER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL };

/*****************************************************************************\
	\Functions prototypes
	\*****************************************************************************/
/* Virtual Table functions. See conflict.h for description of each function.
	\============================================================================*/

/*---------------------------------------------------------------------------*/
/* Functions for construct algorithm.
	\============================================================================*/
PRVFUNC XSTATUS                  InitConflict(_in_out_ DECODER_IMM_CONFLICT* p_this, _in_ CONFLICT_CONSTRUCTION_INFO* p_info, _out_ XBOOL* p_is_relevant);

/*---------------------------------------------------------------------------*/
/*		Callbacks for RCM client
 \============================================================================*/
PRVFUNC void                     PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);

PRVFUNC void                     RetryAssignment(_in_ XRCM_JOB_HANDLE job);

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void                     DumpSortedSet(XRCM_JOB_SET* p_set, XUCHAR* p_setName);
#else
#define DumpSortedSet(a, b)
#endif

/*****************************************************************************\
	\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DECODER_IMM_CONF_Init(_out_ CONFLICT_VIRTUAL_TABLE*    p_decoder_imm_vt)

{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_Init) 

   XSTATUS stat = X_OK;

   /* Safe init */
   memset(p_decoder_imm_vt, 0, sizeof(*p_decoder_imm_vt));

   /* constructor */
   p_decoder_imm_vt->construct = DECODER_IMM_CONF_INTL_Construct;
   p_decoder_imm_vt->destruct = DECODER_IMM_CONF_INTL_Destruct;

   /* update notification */
   p_decoder_imm_vt->update = DECODER_IMM_CONF_INTL_Update;

   /* 37 implementation */
   p_decoder_imm_vt->is_resolved = DECODER_IMM_CONF_INTL_IsResolved;
   p_decoder_imm_vt->get_info = DECODER_IMM_CONF_INTL_GetInfo;
   p_decoder_imm_vt->get_string_info = DECODER_IMM_CONF_INTL_GetStringInfo;

   /* release conflict handle */
   p_decoder_imm_vt->release_handle = DECODER_IMM_CONF_INTL_ReleaseHandle;

   /* query related methods */
   p_decoder_imm_vt->query_init = XNULL;
   p_decoder_imm_vt->query_term = XNULL;
   p_decoder_imm_vt->open_query = XNULL;
   p_decoder_imm_vt->close_query = XNULL;
   p_decoder_imm_vt->query_get_next_sets = XNULL;
   p_decoder_imm_vt->query_get_prev_sets = XNULL;
   p_decoder_imm_vt->query_get_next_jobs = XNULL;
   p_decoder_imm_vt->query_get_prev_jobs = XNULL;
   p_decoder_imm_vt->query_get_num_sets = XNULL;
   p_decoder_imm_vt->query_get_num_jobs = XNULL;

   /* Session and resolution methods */
   p_decoder_imm_vt->can_open_session = XNULL;
   p_decoder_imm_vt->update_resolution = CONF_COMMON_UpdateResolution;
   p_decoder_imm_vt->reset_resolution = CONF_COMMON_ResetResolution;
   p_decoder_imm_vt->test_resolution = DECODER_IMM_CONF_INTL_TestResolution;
   p_decoder_imm_vt->commit_resolution = XNULL;

   /* Auxiliaries methods for conflict-related modules */
   p_decoder_imm_vt->get_resolution_buffer = XNULL;
   p_decoder_imm_vt->release_resolution_buffer = XNULL;
   p_decoder_imm_vt->is_open = DECODER_IMM_CONF_INTL_IsOpen;

   /* Set callbacks. */
   DecoderImmConfRcmClient.perform_instructions = PerformInstruction;
   DecoderImmConfRcmClient.retry_assignment	   = RetryAssignment;
   strcpy(DecoderImmConfRcmClient.name, "decoder_imm__conf");
   /* Register the tuner_conflict as RCM's client. */
   stat = RCM_AddClient(&DecoderImmConfRcmClient, &RcmClientHandle);
   XERR_OK_AB(stat);

   XDEBUG_EXIT_POINT;
   return;
}

/*****************************************************************************/
/***    V i r t u a l    F u n c t i o n s  I m p l e m e n t a t i o n    ***/

/*****************************************************************************/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_Construct(_in_ CONFLICT*                         p_conflict,
                                                _in_out_ CONFLICT_CONSTRUCTION_INFO*   p_info)
/*!<
		\Description: Implements the virtual function CONFLCIT_construct. See
		details in conflict.h.
		This function implements the construct algorithm. Conflicts that can be
		resolved synchronously are created and resolved immediately. 
		conflict created and resolved when the decoder assignement fails
		\Parameters:
		\- p_conflict : The conflict object.
		\- p_info : Information about the conflict. In case of failure-assign-
		request the function fills in relevant information as defined in
		RCM_FAIL_REASIN_INFO.
		\Returns: X_OK when no problems occurred, X_ERROR otherwise.
		\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_Construct)

   XSTATUS stat = X_OK;
   DECODER_IMM_CONFLICT*                                       p_this = (DECODER_IMM_CONFLICT*) p_conflict;
   XBOOL                                                       is_relevant;
   XSTATUS                                                     disable_disk_stat = X_ERROR;

   /* Initialize the conflict.*/
   stat = InitConflict(p_this, p_info, &is_relevant);
   XERR_OK_AB(stat);

   XDEBUG_LOW_REPORT_2(0u, "p_this = 0x%x is_relevant = %d", p_this, is_relevant);

   if(!is_relevant)
   {
      XDEBUG_HIGH_REPORT_1(0u, "conf_handle = 0x%x is closed irrelevant reason", p_this->abstract_conflict.internal_handle);
      XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
      XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
      return X_OK;
   }

   /* Allow disk assignment regardless of the system state.
		Simulation is only relevant for tuners */
   disable_disk_stat = DISK_EnableBlindAssignment();
   XERR_OK_AB(stat);

   XDEBUG_LOW_REPORT_1(0u, "conf_handle = 0x%x", p_this->abstract_conflict.internal_handle);

   /* Stop allowing disk assignment regardless of the system state. */
  if(disable_disk_stat == X_OK)
  {
     DISK_DisableBlindAssignment();
  }

   /* Check and resolve immediate conflicts. */
   stat = DECODER_IMM_CONF_INTL_FindAndResolveImmConf(p_this, p_info);
   XERR_OK_AB(stat);
   
   XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

   
   XDEBUG_EXIT_POINT;

   /* Stop allowing disk assignment regardless of the system state. */
   if(disable_disk_stat == X_OK)
   {
      DISK_DisableBlindAssignment();
   }

   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}  /* construct */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_Destruct(_in_ CONFLICT*    p_conflict)
/*!<
\Description: Destruction of conflict.
Implementation of CONFLICT_Destruct. See conflict.h for more details.
\Parameters:
\- p_conflict : Pointer to the conflict.
\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_Destruct)

   XSTATUS                                                                    stat = X_OK;

   XDEBUG_LOW_REPORT_2(0u, "Destroy external conf_handle 0x%x internal conf_handle 0x%x", p_conflict->external_handle, p_conflict->internal_handle);

   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetStringInfo(_in_ CONFLICT*    p_conflict,
                                                    _out_ char*       p_string_info)
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_GetStringInfo)

   XSTATUS   stat = X_OK;
   DECODER_IMM_CONFLICT*                                             p_this = XNULL;

   XDEBUG_ASSERT(p_conflict);
   XDEBUG_ASSERT(p_string_info);

   p_this = (DECODER_IMM_CONFLICT*) p_conflict;

   return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_IsResolved(_in_ CONFLICT*    p_conflict,
                                                 _out_ XBOOL*      p_is_resolved)
/*!<
  Description: Implementation of CONFLICT_IsResolved.
			  See conflict.h for more details.

\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
  /*function implementation is not required becuase there is no external conflict
  resolution*/
  return X_OK;
}
/*THE BELOW API MIGHT NOT BE REQUIRED*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_ReleaseHandle(_in_ CONFLICT*    p_conflict,
                                                    _in_ XCLIENT_ID   client,
                                                    _out_ XBOOL*      p_unregister)
/*!<
 \Description: Implementation of CONFLICT_Release. See conflict.h for more
 details.
 \Parameters:
 \- p_conflict :
 \- client :
 \- p_unregister :
 \Returns:
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_ReleaseHandle)

   XSTATUS   stat = X_OK;
   DECODER_IMM_CONFLICT*                                             p_this = (DECODER_IMM_CONFLICT*) p_conflict;

 
   /* Next line is only for warning removal 'unused variable'*/
   rcm_un_used_var = (XULONG) client;

   /* Safe init. */
   *p_unregister = XTRUE;

   XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);

   XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

   /* Keep the conflict registered if the viewer pressed backup in order to resolve
	the conflict.*/
   if(p_this->state == E_DECODER_CONFLICT_STATE_MONITORED)
   {
          *p_unregister = XFALSE;
         XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "conf_handle = 0x%x is still registered in CM because monitored live was canceled", p_conflict->external_handle);
    }


   XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "conf_handle 0x%x is released", p_conflict->external_handle);

   XDEBUG_LOW_REPORT_3(0u, "Conflict handle external 0x%x internal 0x%x is released, *p_unregister = %d", p_conflict->external_handle, p_conflict->internal_handle, *p_unregister);

   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_IsOpen(_in_ CONFLICT*    p_conflict,
                                             _out_ XBOOL*      p_is_open)
/*!<
\Description: Implementation of CONFLICT_IsOpen. See conflict.h for more
			details. See also description of is_open in tuner_imm_conf.h
\Parameters:
	\- p_conflict :
	\- p_is_open :
\Returns:
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_IsOpen)

   DECODER_IMM_CONFLICT*  p_this = (DECODER_IMM_CONFLICT*) p_conflict;

	/*return false because it is a internal conflict*/
   *p_is_open = XFALSE;

   XDEBUG_LOW_REPORT_4(0u, "Conflict external 0x%x internal 0x%x Current state = %d, *p_is_open = %d", p_conflict->external_handle, p_conflict->internal_handle, p_this->state, *p_is_open);

   return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_Update(_in_ CONFLICT*                p_conflict,
                                             _in_ EXTENDED_CONFLICT_INFO*  p_info)
/*!<
\Description: Implementation of CONFLICT_Update. See conflict.h for more
			  details.
\Parameters:
  \- p_conflict :
  \- p_info :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_conflict;
    p_rcm_un_used_var = (char*) p_info;

/*conflict update is not required now because conflict is created by only one client
that is through assigment flow*/
   return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_TestResolution(_in_ CONFLICT*             p_conflict,
                                                     _in_ XRCM_SESSION_HANDLE   session_handle,
                                                     _out_ XBOOL*               p_is_resolved)
/*!<
\Description: Implementation of CONFLICT_TestResolution. See conflict.h for
			  more details.
\Parameters:
  \- p_conflict :
  \- session_handle :
  \- p_is_resolved :
  \Returns:
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_TestResolution)
   /* Next 3 lines is only for warning removal 'unused variable'*/
   p_rcm_un_used_var = (char*) p_is_resolved;
   p_rcm_un_used_var = (char*) p_conflict;
   rcm_un_used_var = (XULONG) session_handle;

   /*implementation is not required now because there is no external conflict resolution*/

   XDEBUG_ASSERT_ZERO("DECODER_IMM_CONF_INTL_TestResolution is not supported in decoder immediate conflict");
   return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetInfo(_in_ CONFLICT*          p_conflict,
						_out_ CONFLICT_INFO   *p_info)
{
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_conflict;
    p_rcm_un_used_var = (char*) p_info;

    /*implementation is not required now*/
	return X_OK;
}

/*****************************************************************************/
/*							Auxiliaries functions.							*/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_FindAndResolveImmConf(_in_ DECODER_IMM_CONFLICT*             p_this,
                                                            _in_out_ CONFLICT_CONSTRUCTION_INFO*   p_info)
/*!<
\Description: Checks if there an immediate conflict in the system and
				resolves it.
\Parameters:
	\- p_this : Pointer to the conflict.
	\- p_info : Information of the conflict.
	\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{

   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_FindAndResolveImmConf)

   XSTATUS stat = X_OK;

   stat = DECODER_IMM_CONF_INTL_CheckImmConf(p_this, p_info, &gDecImmConf_ResMgrResolutionSet);
   XERR_OK_AB(stat);

   /* If the resolution-set is not empty. */
   if(gDecImmConf_ResMgrResolutionSet.num_of_jobs > 0)
   {
      /* Commit the resolution. */
      stat = DECODER_IMM_CONF_INTL_SetResolution(&gDecImmConf_ResMgrResolutionSet);
      XERR_OK_AB(stat);
   }

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

   return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_CheckImmConf(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                   _in_out_ CONFLICT_CONSTRUCTION_INFO*      p_info,
                                                   _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set)
/*!<
\Description: Checks if there is an immediate conflict in the system and
				defines a resolution for it.
\Parameters:
	\- p_this : Pointer to the conflict.
	\- p_info : Information of the conflict. In case of unsuccessful assign-
				request, the denied info is updated.
	\- p_resolution_set : Set of resolutions for the conflict that was found..
	\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_CheckImmConf)

   XSTATUS stat = X_OK;

   /* Sets that wrap arrays */
   XRCM_JOB_SET                                                   participating_set;
   XRCM_JOB_SET                                                   possible_losers_set;


   ENTER_NON_ENTRANT;

   /* return value init */
   p_resolution_set->num_of_jobs = 0;

   /* Initialize sets */
   participating_set.p_jobs = gDecImmConf_ParticipatingJobs;
   participating_set.max_jobs = MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT;
   participating_set.actual_num_jobs = 0;

   possible_losers_set.p_jobs = gDecImmConf_PossibleLosingJobs;
   possible_losers_set.max_jobs = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;
   possible_losers_set.actual_num_jobs = 0;

   XDEBUG_LOW_REPORT_1(0u, "opening decoder immediate context [DEC_IMM_%d]", gDecImmConf_SessionId);

   /* Open a new context for simulation. */
   stat = DECODER_IMM_CONF_INTL_OpenNewContext(E_RCM_VIEW_PARTICPATING_JOBS_IN_DECODER_CONFLICT_VIEW_ID, XNULL);
   XERR_OK_AB(stat);
    /*get the participating and losers set*/
   stat = DECODER_IMM_CONF_INTL_GetAlgorithmSets(p_this, &participating_set, &possible_losers_set);
   XERR_OK_AB(stat);
    /*run the algorithm and find the resolution*/
   stat = DECODER_IMM_CONF_INTL_DecoderImmAlgorithm(p_this, &participating_set, &possible_losers_set, p_info, p_resolution_set);
   XERR_OK_AB(stat);

   /* Close child context */
   stat = RCM_CONTEXT_Close();
   XERR_OK_AB(stat);

   XDEBUG_LOW_REPORT_1(0u, "closing decoder immediate context [DEC_IMM_%d]", gDecImmConf_SessionId);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
   ++gDecImmConf_SessionId;
#endif

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

   EXIT_NON_ENTRANT;

   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_DecoderImmAlgorithm(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                          _in_ XRCM_JOB_SET*                        p_participating_set,
                                                          _in_ XRCM_JOB_SET*                        p_possible_losers_set,
                                                          _in_out_ CONFLICT_CONSTRUCTION_INFO*      p_conf_info,
                                                          _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set)
/*!<
								  \Description: Implements the decoder immediate algorithm. Checks if there is an
								  immediate decoder conflict and supplies a resolution for it.
								  \Parameters:
								  \- p_this : Pointer to the conflict.
								  \- p_participating_set : Jobs that are participating in the conflict.
								  \- p_possible_losers_set : Jobs that may lose their resources in the conflict.
								  \- p_conf_info : Information about the conflict. If the function is called in
								  a failure assign-request, the function add relevant information.
								  \- p_resolution_set : A list of jobs and their resolutions.
								  its resolution.
								  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
								  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_DecoderImmAlgorithm)

   XSTATUS   stat = X_OK;

   /* A job that tries to run as part of the algorithm */
   XRCM_JOB_HANDLE                                                         requesting_job;
   XRCM_JOB_HANDLE                                                         requesting_job_parent;

   XBOOL                                                                   is_decoder_holder = XFALSE;

   /* Set of jobs that lose their resources in due to the conflict. */
   XRCM_JOB_SET                                                            losers_set;

   /* Loop variables */
   int                                                                     i = 0;
   int                                                                     j = 0;

   /* Array of jobs that might be preempted to allow requesting job to run */
   XRCM_JOB_HANDLE                                                         conflict_losers_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

   ENTER_NON_ENTRANT;

   /* Sort possible losers */
   stat = DECODER_IMM_CONF_INTL_SortJobs(p_possible_losers_set);
   XERR_AB(stat == X_OK);

   /* Sort participating jobs */
   stat = DECODER_IMM_CONF_INTL_SortJobs(p_participating_set);
   XERR_AB(stat == X_OK);

   DumpSortedSet(p_participating_set, (XUCHAR*) "participating");
   DumpSortedSet(p_possible_losers_set, (XUCHAR*) "possible losers");

   losers_set.p_jobs = conflict_losers_arr;
   losers_set.max_jobs = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;

   /* Run decoder immediate conflict algorithm */
   for(i = 0; i < p_participating_set->actual_num_jobs; ++i)
   {
      losers_set.actual_num_jobs = 0;
      requesting_job = p_participating_set->p_jobs[i];

      /* Remove possible losers with priority > requesting job's priority */
      stat = DECODER_IMM_CONF_INTL_RefinePossibleLosers(requesting_job, p_possible_losers_set);
      XERR_OK_AB(stat);

      /* Try to run job */
      stat = DECODER_IMM_CONF_INTL_RunJob(p_this, p_possible_losers_set, requesting_job, &losers_set, p_resolution_set);
      XERR_OK_AB(stat);

      /* Set denied assignment information. */
      if(p_this->conf_info.decoder_denied && p_conf_info->construction_info.p_internal_info->p_fail_reason)
      {
         stat = JOBS_GetClonedJobParent(requesting_job, &requesting_job_parent);
         XERR_OK_AB(stat);

         if(p_conf_info->construction_info.p_internal_info->coordinator_info.job_handle == requesting_job_parent)
         {
            /* Check if it has a decoder now (either assigned or pending).
				If not, fill up the reason for the failure to assign */
            stat = DECODER_IMM_CONF_INTL_IsLogicallyHolding(requesting_job, &is_decoder_holder);
            XERR_OK_AB(stat);

            if(!is_decoder_holder)
            {
               stat = HandleDeniedAssignment(p_conf_info->construction_info.p_internal_info->p_fail_reason);
               XERR_OK_AB(stat);
            }
         }
      }

      /* Remove losers from participating jobs list and possible losers list. */
      for(j = 0; j < losers_set.actual_num_jobs; ++j)
      {
         /* Assumption: Jobs that have lost resources cannot regain them */
         DECODER_IMM_CONF_INTL_CutJob(p_participating_set, losers_set.p_jobs[j]);
         DECODER_IMM_CONF_INTL_CutJob(p_possible_losers_set, losers_set.p_jobs[j]);
      }
   }

   XDEBUG_EXIT_POINT;

   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

   EXIT_NON_ENTRANT;

   return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*   p_resolution_set)
/*!<
							  \Description: Commits resolution for each job in the resulotion_set and
							  completes the resolution.
							  \Parameters:
							  \- p_this : Pointer to the conflict.
							  \- p_resolution_set : Pointer to the resolution set.
							  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
							  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_SetResolution)

   XSTATUS   stat = X_OK;
   XSTATUS                                                           blind_assign_stat = X_OK;
   int                                                               i = 0;

   for(i = 0; i < p_resolution_set->num_of_jobs; ++i)
   {
      /* Commit each resolution.*/
      stat = RM_CommitResolution(&p_resolution_set->jobs_resolutions[i]);
      XERR_OK_AB(stat);
   }  /* for loop */

   /*Complete the resolution. RM_CompleteResolution refers to the job's client
	 that is existed in the resolution buffer.
	(The client is the client of the original job) */
   /* Disable blind assignment as RM_CompleteResolution checks
	assignment feasibility before sending retry notifications */
   blind_assign_stat = DISK_DisableBlindAssignment();

   stat = RM_CompleteResolution();
   XERR_OK_AB(stat);

   if(blind_assign_stat == X_OK)
   {
      /* Reinstate blind assignment if it was previously set */
      blind_assign_stat = DISK_EnableBlindAssignment();
      stat = blind_assign_stat;
      XERR_OK_AB(stat);
   }

   XDEBUG_EXIT_POINT;

   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set)
/*!<
						  \Description: Sorts given job set according to Tuner Conflict rules.
						  Sort is in an descending order.
						  \Parameters:
						  \- p_job_set : Job set to sort.
						  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
						  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_SortJobs)

   XDEBUG_ASSERT(p_job_set->actual_num_jobs >= 0);
   /*sort jobs based on the priority*/ 
   qsort(p_job_set->p_jobs, p_job_set->actual_num_jobs, sizeof(XRCM_JOB_HANDLE), DECODER_IMM_CONF_INTL_Comparator);
   return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int DECODER_IMM_CONF_INTL_Comparator(_in_ const void*  p_lhs_elem,
                                             _in_ const void*  p_rhs_elem)
/*!<
						\Description: Comparator wrapper used by qsort
						\Parameters:
						\- p_lhs_elem : See qsort
						\- p_rhs_elem : See qsort
						\Returns: result > 0 is p_lhs_elem is bigger then p_rhs_elem
						result < 0 if p_rhs_elem is bigger then p_lhs_elem
						result == 0 if p_rhs_elem == p_lhs_elem.
						\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_Comparator) XSTATUS   stat = X_OK;

   RCM_JOB*                                                       p_lhs_job = XNULL;
   RCM_JOB*                                                       p_rhs_job = XNULL;
   XRCM_JOB_HANDLE*                                               p_lhs_handle = (XRCM_JOB_HANDLE*) p_lhs_elem;
   XRCM_JOB_HANDLE*                                               p_rhs_handle = (XRCM_JOB_HANDLE*) p_rhs_elem;

   int                                                            result = 0;

   stat = JOBS_GetJobByHandle(*p_lhs_handle, &p_lhs_job);
   XDEBUG_ASSERT(stat == X_OK);
   stat = JOBS_GetJobByHandle(*p_rhs_handle, &p_rhs_job);
   XDEBUG_ASSERT(stat == X_OK);

   stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_DECODER_IMM, &result);
   XDEBUG_ASSERT(stat == X_OK);

   USE_STAT(stat) /* avoid warning in non-debug version */

   /* Reverse result sign for Descending order sort */
   return (result * -1);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DECODER_IMM_CONF_INTL_CutJob(_in_out_ XRCM_JOB_SET*  p_jobs_set,
                                          _in_ XRCM_JOB_HANDLE    job_to_cut)
/*!<
					\Description: Removes a job from an array of jobs. If job is not contained in
					array it is considered an error. If job is found, then array is
					defragmented. Updates the number of actual jobs in the set.
					\Parameters:
					\- jobs_set : The set of jobs from which job is cut. The number of jobs
					in the set is decreased by 1.
					\- job_to_cut : The job handle to remove from the array.
					\Returns: void.
					\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_CutJob)
   /* Denote whether job to cut is in set */
   XBOOL is_job_in_set = XFALSE;

   /* Loop variable */
   int   i = 0;

   for(i = 0; i < p_jobs_set->actual_num_jobs; ++i)
   {
      if(p_jobs_set->p_jobs[i] == job_to_cut)
      {
         is_job_in_set = XTRUE;

         /* Defragment array */
         while(i < (p_jobs_set->actual_num_jobs - 1))
         {
            p_jobs_set->p_jobs[i] = p_jobs_set->p_jobs[i + 1];
            ++i;
         }
         break;
      }
   }

   if(is_job_in_set)
   {
      /* Update set size */
      (p_jobs_set->actual_num_jobs)--;
   }
   else
   {
      XDEBUG_WARNING_1(0u, "Job 0x%lx not found in set", job_to_cut);
   }

   return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RunJob(_in_ DECODER_IMM_CONFLICT*                p_this,
                                             _in_ XRCM_JOB_SET*                        p_possible_losers_set,
                                             _in_ XRCM_JOB_HANDLE                      requesting_job,
                                             _out_ XRCM_JOB_SET*                       p_losers_set,
                                             _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set)
/*!<
					   \Description: Tries to run a given job on expense of other jobs, if needed.
					   Uses an algorithm that simulates the release of resources by logically
					   holding jobs in favor of the requesting job. Lower priority jobs are
					   denoted	as releasing before higher priority ones. The simulation is done
					   using a new context.
					   \Parameters:
					   \- p_this : The Decoder Immediate Conflict object
					   \- p_possible_losers_set : The set of jobs that might lose their resources
					   in order to allow requesting job to run.
					   \- requesting_job : The job that is trying to run.
					   \- p_assign_result : True if the requesting_job was assigned, otherwise false.
					   \- p_losers_set : list of job-handles that lost their tuners.
					   \- p_resolution_set : Jobs that their assignments were changed as a
					   result of the conflict.
					   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
					   \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_RunJob) XSTATUS stat = X_OK;

   /* LSB bit matches possible loser with lowest priority.
	1 denotes job retains its resources in simulation
	0 denotes job forfeits its resources in simulation */
   int                                                      bitmap = 0;

   /* Extended conflict info */
   EXTENDED_CONFLICT_INFO                                   extended_info;

   /* Initialize return value */
   p_losers_set->actual_num_jobs = 0;

   /* Initial bitmap (all 1's) - no jobs are revoked. */
   for(bitmap = (1 << p_possible_losers_set->actual_num_jobs) - 1; bitmap >= 0; --bitmap)
   {
      stat = DECODER_IMM_CONF_INTL_RevokeResourcesAccordingToBitmap(bitmap, p_possible_losers_set, p_losers_set);
      XERR_OK_AB(stat);

      /* Try to assign requesting job */
      stat = RM_AssignJobResources(requesting_job, &extended_info);
      XERR_AB(stat == X_OK);

      if(extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF)
      {
         XDEBUG_HIGH_REPORT_1(0u, "Assignment succeeded on hex bitmap 0x%x", bitmap);

         /* Check if it is a channel change conflict. */
         stat = DECODER_IMM_CONF_INTL_HandleConflictWinner(p_this, requesting_job, p_resolution_set);
         XERR_OK_AB(stat);

         stat = DECODER_IMM_CONF_INTL_HandleConflictLosers(p_this, p_losers_set, p_resolution_set);
         XERR_OK_AB(stat);

         break;

      }  /* if (extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF) */

      /* Reset simulation environment for next bitmap env */
      stat = DECODER_IMM_CONF_INTL_ResetSimulationEnv(p_losers_set);
      XERR_OK_AB(stat);

      /* set no losers left */
      p_losers_set->actual_num_jobs = 0;

   }     /* for */

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetPossibleLosersInImmConflict(_out_ XRCM_JOB_SET*  p_job_set)
/*!<
												\Description: Gets jobs that are possible to lose their resources in immediate
												conflict. These jobs are jobs that currently hold tuners.
												\Parameters:
												\- p_job_set : The set of possible loser jobs.
												\Returns: X_OK when no problems occurred, X_ERROR otherwise.
												\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_GetPossibleLosersInImmConflict) XSTATUS stat = X_OK;

   RCM_ASSOCIATE_WITH_RESOURCE_DATA                                                 data;

   /* views chain variables */
   RCM_VIEW_ID                                                                      ids_list[] = { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID };
   void*                                                                            p_views_data[] = { XNULL, XNULL };

   /* Set more details to data in order to extract the logically holding jobs
	of tuners. */
   data.resource_id.host_id = RCM_HOST_ID_ILLEGAL;
   data.resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   data.resource_id.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
   data.num_of_uses = 2;
   data.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
   data.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
   data.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
   data.num_of_types = 0;

   p_views_data[1] = &data;

   /* Get logically holding jobs */
   stat = DECODER_IMM_CONF_INTL_ExtractChainToSet(ids_list, p_views_data, 2, p_job_set);
   XERR_AB(stat == X_OK);

   XDEBUG_HIGH_REPORT_1(0u, "Returned %d logically holding jobs", p_job_set->actual_num_jobs);

   XDEBUG_ASSERT(p_job_set->actual_num_jobs >= 0);

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_ExtractChainToSet(_in_ RCM_VIEW_ID        views_id_list[],
                                                        _in_ void*              views_data_list[],
                                                        _in_ int                chain_size,
                                                        _in_out_ XRCM_JOB_SET*  p_set)
/*!<
								  \Description: Extracts the contents of the last view in the chain into
								  given jobs set.
								  \Parameters:
								  \- view_id : Id of the view to extract from.
								  \- view_data : Data that required for filtering the view.
								  \- chain_size : Size of the chain.
								  \- p_set : Set of handles from iterator
								  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
								  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_ExtractChainToSet)

   XSTATUS  stat = X_OK;
   int                                                                  tail_max_jobs = 0;

   XDEBUG_ASSERT(views_id_list);
   XDEBUG_ASSERT(views_data_list);
   XDEBUG_ASSERT(chain_size > 0);

   /* getting the views contents */
   stat = VIEWS_MANAGER_GetViewsChainContents(chain_size, views_id_list, views_data_list, XFALSE, p_set->max_jobs, p_set->p_jobs, &p_set->actual_num_jobs, &tail_max_jobs);
   XERR_OK_AB(stat);

   XDEBUG_ASSERT(p_set->actual_num_jobs >= 0);
   XDEBUG_ASSERT(tail_max_jobs <= p_set->max_jobs);

   XDEBUG_EXIT_POINT;

   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RefinePossibleLosers(_in_ XRCM_JOB_HANDLE    job,
                                                           _in_out_ XRCM_JOB_SET*  p_set)
/*!<
									 \Description: Removes jobs from set with priority >= requesting job's priority.
									 Assumes set is sorted according to Immediate-Tuner-Conflict rules.
									 Removed jobs are assumed in simulation and are denoted that simulation ended.
									 \Parameters:
									 \- requesting_job : Reference job
									 \- p_set : Set of jobs
									 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
									 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_RefinePossibleLosers) XSTATUS  stat = X_OK;
   int                                                                     comparison_result = 0;

   RCM_JOB*                                                                p_reference_job = XNULL;
   RCM_JOB*                                                                p_temp_job = XNULL;

   XDEBUG_HIGH_REPORT_1(0u, "Reference job handle 0x%lx", job);

   /* Get job object */
   stat = JOBS_GetJobByHandle(job, &p_reference_job);
   XERR_AB(stat == X_OK);

   /* exit loop when no more jobs or by break */
   while(p_set->actual_num_jobs > 0)
   {
      if(job != p_set->p_jobs[0])
      {
         stat = JOBS_GetJobByHandle(p_set->p_jobs[0], &p_temp_job);
         XERR_AB(stat == X_OK);
         XDEBUG_HIGH_REPORT_1(0u, "Next possible loser 0x%lx", p_set->p_jobs[0]);

         stat = CP_CompareJobs(p_reference_job, p_temp_job, E_CP_COMPARISON_TYPE_DECODER_IMM, &comparison_result);
         XERR_OK_AB(stat);
      }

      if(comparison_result > 0)
      {
         /* Left hand side is greater than job in current index. The set is
		sorted in decreasing order so we break when finding the first
			matching job. */
         XDEBUG_HIGH_REPORT_0(0u, "break");
         break;
      }

      /* Job is of greater or equal priority to reference job,
		as a result actual_num_jobs will be reduced by one */
      DECODER_IMM_CONF_INTL_CutJob(p_set, p_set->p_jobs[0]);
   }

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RevokeResources(_in_ XRCM_JOB_HANDLE job)
/*!<
								\Description: Denote job as if all of its resources were freed.
								Resources of holding jobs are denoted as "releasing",
								Resources of pending jobs are denoted as "none".
								\Parameters:
								\- job : Job that resources are set as free.
								\Returns: X_OK when no problems occurred, X_ERROR otherwise.
								\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_RevokeResources) XSTATUS stat = X_OK;

   int                                                               i = 0;         /* Loop variable */

   /* Denote whether fixed portion of a resource assignment
	should be revoked */
   XBOOL                                                             fix_needed = XFALSE;

   RCM_JOB*                                                          p_job = XNULL; /* Job object */

   RCM_JOB_TYPE                                                      job_type;      /* Revoked job's type */

   /* Job's resources */
   RCM_RESOURCE_USES_ASSIGNMENT_SET                                  assignment_set;

   /* General variables used to retrieve information on jobs */
   RCM_JOB_PROPERTY_VALUE                                            job_prop_val;

   /* Get job object from handle */
   stat = JOBS_GetJobByHandle(job, &p_job);
   XERR_AB(stat == X_OK);

   /* Get job's type */
   stat = JOB_GetType(p_job, &job_type);
   XERR_AB(stat == X_OK);

   /* if this is a recording job, getting its record state */
   if(job_type == E_RCM_JOB_TYPE_TRANSCODE)
   {
      /* Get job recording state */
      stat = JOB_GetProp(p_job, E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS, PROP_USE_ILLEGAL, &job_prop_val);
      XDEBUG_HIGH_REPORT_2(0u, "Job 0x%lx Record state %d", job, job_prop_val.value.ushortVal);
      XERR_AB(stat == X_OK);

      if(job_prop_val.value.ulongVal == E_XTRANSCODE_BOOKING_STATUS_TRANSCODING)
      {
         fix_needed = XTRUE;
      }
   }

   /* In order to revoke job's resources we declare an assignment update */
   stat = JOB_BeginAssignmentUpdate(p_job);
   XERR_AB(stat == X_OK);

   /* Get resources currently held by job */
   stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
   XERR_AB(stat == X_OK);
   XDEBUG_HIGH_REPORT_2(0u, "job handle %d num resources in assignment %d", job, assignment_set.num_assignments);

   stat = RESOURCES_SET_ReleaseAllAssignment(&assignment_set);
   XERR_OK_AB(stat);

   if(fix_needed == XTRUE)
   {
      stat = RESOURCES_SET_RestoreResourceUse(F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_RESERVATION, &assignment_set);
      XERR_OK_AB(stat);
   }

   for(i = 0; i < assignment_set.num_assignments; ++i)
   {
      if(assignment_set.resource_assignments[i].num_uses > 0)
      {
         stat = JOB_SetResourceAssignment(p_job, &(assignment_set.resource_assignments[i]));
      }

      XERR_OK_AB(stat);
   }

   stat = JOB_EndAssignmentUpdate(p_job);
   XERR_AB(stat == X_OK);

   XDEBUG_EXIT_POINT;
   XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RevokeResourcesAccordingToBitmap(_in_ int             bitmap,
                                                                       _in_ XRCM_JOB_SET*   p_jobs_set,
                                                                       _out_ XRCM_JOB_SET*  p_losers_set)
/*!<
												 \Description: Revoke resources from jobs_set according to bitmap
												 LSB bit of bitmap matches possible loser with lowest priority.
												 1 denotes job retains its resources in simulation,
												 0 denotes job forfeits its resources in simulation.
												 Assumes bitmap matches in size to p_jobs_set and that
												 p_jobs_set is already sorted according to Tuner Immediate
												 rules.
												 \Parameters:
												 \- bitmap : Bitmap according to which resources are revoked.
												 \- p_jobs_set : Jobs' set that contains jobs that are revoked according
												 to bitmap.
												 \- p_losers_set : Set of jobs that their resources were revoked.
												 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
												 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_RevokeResourcesAccordingToBitmap)

   XSTATUS  stat = X_OK;

   int                                                                                 i = 0;   /* Loop variable */

   int                                                                                 num_jobs = p_jobs_set->actual_num_jobs;

   /* Reset p_losers_set. */
   p_losers_set->actual_num_jobs = 0;

   /* Assert correct size of bitmap */
   XDEBUG_ASSERT((((1 << num_jobs) - 1) >= bitmap) && (bitmap >= 0));

   for(i = 0; i < num_jobs; ++i)
   {
      /* Revoke resources according to bitmap */
      if((bitmap & 1) == 0)
      {
         XDEBUG_LOW_REPORT_1(0u, "Revoking resources from job 0x%lx ", p_jobs_set->p_jobs[num_jobs - i - 1]);

         stat = DECODER_IMM_CONF_INTL_RevokeResources(p_jobs_set->p_jobs[num_jobs - i - 1]);
         XERR_AB(stat == X_OK);

         XDEBUG_ASSERT(p_losers_set->actual_num_jobs < p_losers_set->max_jobs);

         /* Update the set of the losers jobs. */
         p_losers_set->p_jobs[p_losers_set->actual_num_jobs] = p_jobs_set->p_jobs[num_jobs - i - 1];

         /* Increase the actual number of losers. */
         ++(p_losers_set->actual_num_jobs);
      }

      /*  Right shift to check next job */
      bitmap = bitmap >> 1;
   }  /* for */

   XDEBUG_EXIT_POINT;
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_HandleConflictWinner(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                           _in_ XRCM_JOB_HANDLE                      requesting_job,
                                                           _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set)
/*!<
									 \Description: Builds an instruction denoting requesting_job as conflict
									 winner. The assumption is that this function is called only in simulation
									 mode - i.e. in a new (child) context. The instruction for the winning job
									 is built for the corresponding job in the parent context.

									   \Parameters:
									   \- p_this : Pointer to the conflict.
									   \- requesting_job : The job that is trying to run.
									   \- is_channel_change : XTRUE if the function is called in channel change
									   context, XFALSE otherwise.
									   \- p_resolution_set : The function adds a resolution for the winning job
									   into the resolution set.

										 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
										 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_HandleConflictWinner)

   XSTATUS  stat = X_OK;

   /* Auxiliary pointer for accessing job objects */
   RCM_JOB*                                                                p_winning_job = XNULL;

   /* The corresponding job of the winner job in the parent context.*/
   XRCM_JOB_HANDLE                                                         parent_job = XRCM_JOB_HANDLE_ILLEGAL;
   RCM_JOB*                                                                p_parent;
   RCM_RESOURCE_USES_ASSIGNMENT_SET                                        parent_assignment;

   /* The resources assigned to the winning job */
   RCM_RESOURCE_USES_ASSIGNMENT_SET                                        winning_job_assignment;

   /* The job's assignment configuration id */
   JR_CONFIG_REQUIREMENT_ID                                                config_id = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;

   /* The information for committing the resolution through RM */
   RM_COMMIT_RESOLUTION_JOB_INFO*                                          p_resolution_info;

   RCM_RESOURCE_USES_ASSIGNMENT*                                           p_resource = XNULL;

   /* Indicates whether the winning job is in assign process.*/
   XBOOL                                                                   is_in_assign = XFALSE;

   XDEBUG_ASSERT(p_resolution_set->num_of_jobs < MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT);

   /* The instruction is built for the corresponding job in the parent context.*/
   stat = JOBS_GetClonedJobParent(requesting_job, &parent_job);
   XERR_OK_AB(stat);

   stat = JOBS_GetJobByHandle(parent_job, &p_parent);
   XERR_OK_AB(stat);

   stat = JOB_GetCurrentAssignment(p_parent, &parent_assignment);
   XERR_OK_AB(stat);

   stat = RESOURCES_SET_FindResource(&parent_assignment, &gDecImmConf_AnyDecoderId, &p_resource);
   XERR_OK_AB(stat);

   if((!p_resource) || (p_resource->use_assignments[0].state == E_INTERNAL_RESOURCE_USE_STATE_REQUIRED))
   {
      /* For shorthand.  */
      p_resolution_info = &p_resolution_set->jobs_resolutions[p_resolution_set->num_of_jobs];

      /* init of instruction */
      p_resolution_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

      /* Initialize object */
      winning_job_assignment.num_assignments = 0;

      /* Get the job object */
      stat = JOBS_GetJobByHandle(requesting_job, &p_winning_job);
      XERR_OK_AB(stat);

      /* Get the job's new assignment */
      stat = JOB_GetCurrentAssignment(p_winning_job, &winning_job_assignment);
      XERR_OK_AB(stat);

      /* Get the job's active configuration id that matches the new assignment */
      stat = JOB_GetActiveConfigurationId(p_winning_job, &config_id);
      XERR_OK_AB(stat);

      /* A resolution is set only for winner without previous relation to
	a decoder. If job already has decoder in PENDING then retry is to be sent only
	as result of release, under the responsibility of the RM. If the job
		holds the decoder in ASSIGN, no resolution is needed. */
      if(parent_job == p_this->conf_info.job_in_assign)
      {
         is_in_assign = XTRUE;
      }

      /* Denote assigned job as conflict winner */
      stat = RESOLVE_INSTRUCT_BuildWinInstruction(parent_job, is_in_assign, &winning_job_assignment, config_id, p_resolution_info);
      XERR_AB(stat == X_OK);

      p_resolution_set->num_of_jobs++;
   }
   else
   {
      XDEBUG_LOW_REPORT_1(0u, "Winner resolution for 0x%lx is ignored", parent_job);
   }

   XDEBUG_EXIT_POINT;
   return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_HandleConflictLosers(_in_ DECODER_IMM_CONFLICT*                   p_this,
                                                           _in_ XRCM_JOB_SET*                           p_losers_set,
                                                           _in_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set)
/*!<
									 \Description: Builds an instructions for the jobs that lost their resources
									 due to the conflict. The assumption is that this function is called
									 only in simulation mode - i.e. in a new (child) context.
									 The instruction for the loser job is built for the corresponding job in
									 the parent context.
									 \Parameters:
									 \- p_this : Pointer to the conflict.
									 \- is_channel_change: True upon calling this function in channel change
									 context.
									 \- p_losers_set : Set of losers jobs.
									 \- p_resolution_set : The function adds resolutions for the loser jobs
									 into the resolution set.
									 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
									 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_HandleConflictLosers)

   XSTATUS  stat = X_OK;

   /* The corresponding job of the loser job in the parent context.*/
   XRCM_JOB_HANDLE                                                         parent_handle = XRCM_JOB_HANDLE_ILLEGAL;

   int                                                                     i = 0;   /* Loop variable */

   /* Auxiliary pointer for retrieving job objects */
   RCM_JOB*                                                                p_temp_job = XNULL;

   /* The information for committing the resolution through RM */
   RM_COMMIT_RESOLUTION_JOB_INFO*                                          p_resolution_info;

   RCM_JOB_TYPE                                                            job_type = E_RCM_JOB_TYPE_UNDEF;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 			   
   /* Variables for extracting the jobs that hold tuners.*/
   int                                                                     num_of_holders = 0;

   XRCM_JOB_HANDLE                                                         decoder_holders[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];


   /* Indicates whether the instruction is valid. */
   XBOOL                                                                   is_valid = XFALSE;

   RCM_CONFLICT_TYPE                                                       conf_type = E_RCM_CONFLICT_TYPE_DECODER_IMMEDIATE_INTERNAL;
#endif

   /* Denote revoked jobs as conflict losers */
   for(i = 0; i < p_losers_set->actual_num_jobs; ++i)
   {
      /* Ensure that size of resolution is legal. */
      XDEBUG_ASSERT(p_resolution_set->num_of_jobs < MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT);

      /* For shorthand. */
      p_resolution_info = &p_resolution_set->jobs_resolutions[p_resolution_set->num_of_jobs];
      ++(p_resolution_set->num_of_jobs);

      stat = JOBS_GetClonedJobParent(p_losers_set->p_jobs[i], &parent_handle);
      XERR_OK_AB(stat);

      stat = JOBS_GetJobByHandle(p_losers_set->p_jobs[i], &p_temp_job);
      XERR_OK_AB(stat);

      stat = JOB_GetType(p_temp_job, &job_type);
      XERR_OK_AB(stat);

      switch(job_type)
      {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
         case E_RCM_JOB_TYPE_TRANSCODE:
				stat = DECODER_IMM_CONF_INTL_GetDeniedInfoJobs(decoder_holders, &num_of_holders);
				XERR_OK_AB(stat);

				DECODER_IMM_CONF_INTL_ConvertHndlsToParentHndls(decoder_holders, num_of_holders);

            /*The Instruction is built for the job in the parent context. */
            stat = RESOLVE_INSTRUCT_BuildStopTranscodeInstruction(parent_handle, E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC, decoder_holders, num_of_holders, conf_type, p_resolution_info, &is_valid);
            XDEBUG_ASSERT(is_valid == XTRUE);
            XERR_OK_AB(stat);
            break;
#endif            
#if defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)
         case E_RCM_JOB_TYPE_STREAMING:
         case E_RCM_JOB_TYPE_CONTENT_STREAM:
            stat = RESOLVE_INSTRUCT_BuildStopContentStreamInstruction(parent_handle, E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC, p_resolution_info);
            XERR_OK_AB(stat);
            break;
#endif
         default:
            XDEBUG_ASSERT_ZERO("not expected");
      }

   }  /* for */

   XDEBUG_EXIT_POINT;
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_ResetSimulationEnv(_in_ XRCM_JOB_SET*   p_jobs_set)
/*!<
\Description: Rollback simulation for all jobs in p_jobs_set. The rollback
is done by getting the information from the original job (in the parent context)
and set it to the corresponding job in the current context.
\Parameters:
\- p_jobs_set : Set of jobs to be rolled back.
\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_ResetSimulationEnv)

   XSTATUS stat = X_OK;

   int                                                                  i = 0;   /* Loop variable */

   for(i = 0; i < p_jobs_set->actual_num_jobs; ++i)
   {
      XDEBUG_HIGH_REPORT_1(0u, "Reset job number 0x%lx ", p_jobs_set->p_jobs[i]);
      stat = RCM_CONTEXT_ResetJob(p_jobs_set->p_jobs[i]);
      XERR_OK_AB(stat);
   }

   XDEBUG_EXIT_POINT;
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HandleDeniedAssignment(_out_ RCM_JOB_FAIL_REASON_INFO*  p_info)
/*!<
									   \Description: Updates denied info of a failed assignment due to a decoder
									   immediate conflict.
									   \Parameters:
									   \- p_info : Information about the conflict.
									   \Returns: X_OK or ERROR
									   \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(HandleDeniedAssignment)

   XSTATUS stat = X_OK;
   XRCM_JOB_SET                                       jobs_with_decoder;
   int                                                i;
   RCM_JOB*                                           p_job;
   RCM_JOB_TYPE                                       job_type;
   XRCM_JOB_HANDLE                                    DecoderHolders[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
   XULONG                                             max_decoders;

   jobs_with_decoder.p_jobs			= DecoderHolders;
   jobs_with_decoder.actual_num_jobs = 0;
    /*set the reason for job assignment failure*/
   p_info->reason = E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC;
   p_info->num_jobs = 0;

   stat = RCM_PROJ_GetMaxNumOfDecoders(&max_decoders);
   XERR_OK_AB(stat);
   
   jobs_with_decoder.max_jobs = (int)max_decoders;


   /* Get all jobs that logically hold decoders*/
   stat = DECODER_IMM_CONF_INTL_GetPossibleLosersInImmConflict(&jobs_with_decoder);
   XERR_OK_AB(stat);

   DECODER_IMM_CONF_INTL_ConvertHndlsToParentHndls(jobs_with_decoder.p_jobs, jobs_with_decoder.actual_num_jobs);

   for(i = 0; i < jobs_with_decoder.actual_num_jobs; ++i)
   {
      stat = JOBS_GetJobByHandle(jobs_with_decoder.p_jobs[i], &p_job);
      XERR_OK_AB(stat);
      stat = JOB_GetType(p_job, &job_type);
      XERR_OK_AB(stat);

      if((job_type == E_RCM_JOB_TYPE_TRANSCODE) || (job_type == E_RCM_JOB_TYPE_CONTENT_STREAM) || (job_type == E_RCM_JOB_TYPE_STREAMING))
      {
            if(p_info->num_jobs >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
            {
               XDEBUG_ERROR_1(0u, "Too many jobs %d. Suspicion", p_info->num_jobs);
               break;
            }
            /*fill the denied jobs info*/
            p_info->job[p_info->num_jobs] = jobs_with_decoder.p_jobs[i];
            ++(p_info->num_jobs);
      }
   }

   XDEBUG_EXIT_POINT;

   if(stat != 0)
   {
      p_info->num_jobs = 0;
   }

   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_OpenNewContext(_in_ RCM_VIEW_ID  view_id,
                                                     _in_ void*        p_view_data)
/*!<
							   \Description: Opens a new context.The new context will include all the jobs
							   in the given view.
							   \Parameters:
							   \- view_id : Id of the view that contains the jobs for the new context.
							   \- p_view_data : Data for the given view_id.
							   \Returns: X_OK when no problems occur, X_ERROR otherwise.
							   \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_OpenNewContext)

   XSTATUS  stat = X_OK;
   XSTATUS                                                           ref_stat = X_ERROR;
   XSTATUS                                                           view_stat = X_ERROR;
   XSTATUS                                                           itr_stat = X_ERROR;

   /* OBC reference */
   OBC                                                               obc = XNULL;

   VIEW_REFERENCE*                                                   p_view_ref = XNULL;
   OBC_READ_ITERATOR                                                 temp_itr = XNULL;

   /* resource (decoder) and use (E_RCM_USE_TYPE_TUNER_TRIVIAL)
	that relevant for the new context.*/
   RCM_RESOURCE_USES_ASSIGNMENT_SET                                  resources;

   /* Indicates that the new context reference point is the current state of the
	system.*/
   CONTEXT_REF_POINT                                                 ref_point = E_CTX_REF_POINT_CURRENT;

   int                                                               num_jobs = 0;

   /* Get obc reference */
   stat = RCM_CONTEXT_GetCurrentOBC(&obc);
   XERR_OK_AB(stat);

   /* Get view reference */
   ref_stat = VIEWS_MANAGER_GetViewReference(view_id, &p_view_ref);
   XERR_OK_AB(ref_stat);

   /* Enable the view */
   view_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, XNULL);
   XERR_OK_AB(view_stat);

   itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &temp_itr);
   XERR_OK_AB(itr_stat);

   stat = OBC_View_GetSize(obc, p_view_ref->view, &num_jobs);
   XERR_OK_AB(stat);

   /* Only the type of the resource and its use is relevant to context*/
   resources.num_assignments = 1;
   resources.resource_assignments[0].num_uses = 1;
   resources.resource_assignments[0].resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
   resources.resource_assignments[0].resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   resources.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;

   XDEBUG_LOW_REPORT_1(0u, "num of jobs in new context is %d", num_jobs);
   stat = RCM_CONTEXT_Open(num_jobs, temp_itr, &resources, RcmClientHandle, ref_point);
   XERR_OK_AB(stat);

   /* Clean up*/
   if(itr_stat == X_OK)
   {
      OBC_View_ReleaseIterator(temp_itr);
   }

   if(view_stat == X_OK)
   {
      OBC_View_Disable(p_view_ref->view);
   }

   if(ref_stat == X_OK)
   {
      VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
   }

   XDEBUG_EXIT_POINT;
   XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_IsLogicallyHolding(_in_ XRCM_JOB_HANDLE job_handle,
                                                         _out_ XBOOL*         p_is_logically_holding)
/*!<
\Description: Checks if the given job logically holds a decoder, i.e. has a
				decoder in either ASSIGNED or PENDING state.
\Parameters:
	\- job_handle : Handle to the job to be checked.
	\- p_is_logically_holding : True if the job holds a decoder logically,
								false otherwise.
  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
	\Assumption: job_handle points to a valid job
\*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_IsLogicallyHolding)

   XSTATUS stat = X_OK;

   RCM_JOB*                                                             p_job;
   JOB_ASSOCIATION_WITH_RESOURCE                                        res_association;

   /* data for checking whether job is assigned or pending on a decoder */
   res_association.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
   res_association.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
   res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
   res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
   res_association.num_states = 2;

   /* see assumptions - it is assumed that the handle is of a valid job */
   stat = JOBS_GetJobByHandle(job_handle, &p_job);
   XERR_OK_AB(stat);

   stat = JOB_IsAssociatedWithResource(p_job, &res_association, p_is_logically_holding, XNULL, XNULL);

   XDEBUG_EXIT_POINT;
   return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE


/*---------------------------------------------------------------------------*/
PRVFUNC void DumpSortedSet(XRCM_JOB_SET*  p_set,
                           XUCHAR*        p_setName)
{
   XDEBUG_DEFINE_FUNC(DumpSortedSet)

   XSTATUS stat = X_OK;

   int                                       i;
   int                                       num_job_instances = 0;

   XRCM_JOB_HANDLE                           current_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
   XRCM_JOB_HANDLE                           parent_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

   char                                      str_to_print[80];
   char                                      temp_str[25];

   XDEBUG_LOW_REPORT_1(0u, "The order of jobs that %s in Imm algorithm", p_setName);

   for(i = 0; i < p_set->actual_num_jobs; ++i)
   {
      /* Init of string */
      sprintf(str_to_print, "Job 0x%lx ", p_set->p_jobs[i]);

      current_job_handle = p_set->p_jobs[i];
      num_job_instances = 1;

      /* Get jobs ancestors and continue filling array */
      while(num_job_instances < RCM_MAX_CONTEXTS)
      {
         stat = JOBS_GetClonedJobParent(current_job_handle, &parent_job_handle);
         if((parent_job_handle == XRCM_JOB_HANDLE_ILLEGAL) || (stat != X_OK))
         {
            break;
         }

         /* Add job to string */
         sprintf(temp_str, "parent[%d] 0x%lx ", num_job_instances, parent_job_handle);
         strcat(str_to_print, temp_str);

         current_job_handle = parent_job_handle;
         num_job_instances++;
      }  /* while */

      XDEBUG_LOW_REPORT_1(0u, "%s", str_to_print);
   }
}
#endif /* DEBUG*/


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflict(_in_out_ DECODER_IMM_CONFLICT*      p_this,
                             _in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
                             _out_ XBOOL*                        p_is_relevant)
/*!<
							 \Description: Initializes a decoder conflict.
							 \Parameters:
							 \- p_this : Pointer to the conflict.
							 \- p_info:  information about the reason for triggering a conflict
							 \- p_is_relevant: TRUE when information indicates possible conflict
							 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
							 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(InitConflict)

   XSTATUS  stat = X_OK;

   EXTENDED_CONFLICT_INFO*                   p_extended_info = p_info->construction_info.p_internal_info;

   RCM_JOB*                                  p_job;

   *p_is_relevant = XTRUE;

   /* Ensure legal values for construction type. */
   //XDEBUG_ASSERT(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL);
   if(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL)
   {
		*p_is_relevant = XFALSE;
		return stat;
   }

   p_this->state = E_DECODER_CONFLICT_STATE_UNDEF;

   p_this->conf_info.decoder_denied = XFALSE;
   p_this->conf_info.job_in_assign = XRCM_JOB_HANDLE_ILLEGAL;
   p_this->conf_info.job_in_assign_type = E_RCM_JOB_TYPE_UNDEF;

   /* Set the obc data field.*/
   stat = RCM_CONTEXT_GetCurrentOBC(&p_this->conf_info.obc);
   XERR_OK_AB(stat);
   /* set the selector variable to 0.*/
   p_this->conf_info.current_use_handle = 0;

   /* Check if the conflict was created internally */
   if(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL)
   {
      switch(p_extended_info->coordinator_info.cause)
      {
         case F_RCM_CONFLICT_CAUSE_ASSIGN:
            
            p_this->conf_info.decoder_denied = XTRUE;
            

            p_this->conf_info.job_in_assign = p_extended_info->coordinator_info.job_handle;

            XDEBUG_ASSERT(p_this->conf_info.job_in_assign != XRCM_JOB_HANDLE_ILLEGAL);

            stat = JOBS_GetJobByHandle(p_this->conf_info.job_in_assign, &p_job);
            XERR_OK_AB(stat);

            stat = JOB_GetType(p_job, &(p_this->conf_info.job_in_assign_type));
            XERR_OK_AB(stat);

            switch(p_extended_info->rm_info.type)
            {
               case E_RM_CONF_INFO_TYPE_NO_RESOURCES:
                  /* Check if the missing resource is decoder.*/
                  if(DECODER_IMM_CONF_INTL_IsOnlyDecoderMissing(&(p_extended_info->rm_info.info.conf_configs)))
                  {
                     p_this->conf_info.decoder_denied = XTRUE;
                  }
                  else
                  {
                     *p_is_relevant = XFALSE;
                  }
                  break;

               case E_RM_CONF_INFO_TYPE_UNDEF:
               case E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES:
                     *p_is_relevant = XFALSE;
                  break;

               default:
                  *p_is_relevant = XFALSE;
                  XDEBUG_WARNING_1(0u, "RM info type %d is not unexpected", p_extended_info->rm_info.type);
                  XDEBUG_ASSERT_ZERO("Illegal rm info type value");
            }
            break;

         case F_RCM_CONFLICT_CAUSE_RELEASE:
            if(DECODER_IMM_CONF_INTL_IsInterestingResRelease(p_extended_info->coordinator_info.p_released_resources) == XFALSE)
            {
               *p_is_relevant = XFALSE;
            }
            break;

         case F_RCM_CONFLICT_CAUSE_JOB_DESTROYED:
            if((p_extended_info->coordinator_info.destruction_code != E_DESTROY_JOB_CODE_TRANSCODE) || (p_extended_info->coordinator_info.destruction_code != E_DESTROY_JOB_CODE_CONT_STR))
            {
               *p_is_relevant = XFALSE;
            }

         case F_RCM_CONFLICT_CAUSE_JOBS_UPDATE:
         case F_RCM_CONFLICT_CAUSE_JOB_CREATED:
         case F_RCM_CONFLICT_CAUSE_SELF_CHECKING:
		 	
     	 case F_RCM_CONFLICT_CAUSE_WATCHER:
            break;
			
		case F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE:
		case F_RCM_CONFLICT_CAUSE_SYSTEM_UPDATE:
			*p_is_relevant = XFALSE;
			break;

         case F_RCM_CONFLICT_CAUSE_SET_PRIORITY:
            *p_is_relevant = XTRUE;
            break;

         default:
            *p_is_relevant = XFALSE;
            XDEBUG_WARNING_1(0u, "%d is illegal coordinator creation cause value", p_extended_info->coordinator_info.cause);
            XDEBUG_ASSERT_ZERO("illegal coordinator creation cause value");
      }              /*switch*/
   }                 

   XDEBUG_EXIT_POINT;
   return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetAlgorithmSets(_in_ DECODER_IMM_CONFLICT*    p_this,
                                                       _out_ XRCM_JOB_SET*           p_participating,
                                                       _out_ XRCM_JOB_SET*           p_possible_losers)
/*!<
								 \Description: Gets sets of jobs required by decoder immediate algorithm.
								 \Parameters:
								 \- p_participating : Pointer to the participating jobs. A participating
								 job is a job that requires a decoder.
								 \- p_possible_losers : Pointer to the jobs that might lose their decoder
								 due to the conflict. A possible lose is a job that currently logically
								 holds a decoder.
								 \Returns: X_OK when no problems occurred, X_ERROR otherwise.
								 \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_GetAlgorithmSets)

   XSTATUS   stat = X_OK;
   XSTATUS                                                              itr_stat = X_ERROR;

   XRCM_JOB_HANDLE                                                      current_job = XRCM_JOB_HANDLE_ILLEGAL;
   RCM_JOB*                                                             p_job = XNULL;
   int                                                                  num_returned = 0;
   XBOOL                                                                is_dirty = XFALSE;
   XBOOL                                                                is_holding = XFALSE;

   OBC_READ_ITERATOR                                                    itr = XNULL;
   OBC                                                                  obc = XNULL;

   RCM_RESOURCE_USES_ASSIGNMENT*                                        p_resource = XNULL;

   JOB_REQUIREMENT                                                      job_requirement;

   XDEBUG_ASSERT(p_participating);
   XDEBUG_ASSERT(p_possible_losers);

   p_participating->actual_num_jobs = 0;
   p_possible_losers->actual_num_jobs = 0;

   stat = RCM_CONTEXT_GetCurrentOBC(&obc);
   XERR_OK_AB(stat);

   /* When using XNULL instead of view then the iterator is over the default-
	view, which is all the jobs in the RCM.*/
   itr_stat = OBC_View_GetIterator(obc, XNULL, &itr);
   stat = itr_stat;
   XERR_OK_AB(stat);

   do
   {
      stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
      XERR_OK_AB(stat);

      if(num_returned > 0)
      {
         RCM_JOB_TYPE   job_type;

         stat = JOBS_GetJobByHandle(current_job, &p_job);
         XERR_OK_AB(stat);

         stat = JOB_GetType(p_job, &job_type);
         XERR_OK_AB(stat);

         /* Handling participating set */
         stat = JOB_GetRequirement(p_job, &job_requirement);
         XERR_OK_AB(stat);

         if(job_requirement.num_configs > 0)
         {
            XDEBUG_ASSERT(job_requirement.num_configs == 1);

            /* Check if decoder is part of the job's requirement */
            p_resource = XNULL;
            stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources), &gDecImmConf_AnyDecoderId, &p_resource);
            XERR_OK_AB(stat);

            if(p_resource)
            {
               XDEBUG_ASSERT(p_participating->actual_num_jobs < p_participating->max_jobs);
               /*add the jobs that needs/has decoder in the participating list*/ 
               p_participating->p_jobs[p_participating->actual_num_jobs] = current_job;

               ++(p_participating->actual_num_jobs);
            }
         }

         stat = DECODER_IMM_CONF_INTL_IsLogicallyHolding(current_job, &is_holding);
         XERR_OK_AB(stat);

         if(is_holding)
         {
            XDEBUG_ASSERT(p_possible_losers->actual_num_jobs < p_possible_losers->max_jobs);
            /*add the jobs that has deoder in the possible losers list*/
            p_possible_losers->p_jobs[p_possible_losers->actual_num_jobs] = current_job;

            ++(p_possible_losers->actual_num_jobs);
         }
      }  /* if(num_returned > 0) */
   } while((num_returned > 0) && (is_dirty == XFALSE));

   XDEBUG_EXIT_POINT;

   if(itr_stat == X_OK)
   {
      itr_stat = OBC_View_ReleaseIterator(itr);
      XDEBUG_ASSERT(itr_stat == X_OK);
   }

   if(stat != X_OK)
   {
      p_possible_losers->actual_num_jobs = 0;
      p_participating->actual_num_jobs = 0;
   }

   return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DECODER_IMM_CONF_INTL_ConvertHndlsToParentHndls(_in_out_ XRCM_JOB_HANDLE*  p_job_handles,
                                                             _in_ int                   num_of_handles)
/*!<
										   \Description: Converts a list of handles to their corresponding jobs in the
										   parent OBC.
										   \Parameters:
										   \- p_job_handles : Pointer to jobs in current OBC.
										   \- num_of_handles : The actual number of jobs in the given list.
										   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
										   \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_ConvertHndlsToParentHndls)

   XSTATUS   stat = X_OK;

   int                                                                           i = 0;

   for(i = 0; i < num_of_handles; ++i)
   {
      /* Convert the handle that in the i cell into its parent handle. */
      stat = JOBS_GetClonedJobParent(p_job_handles[i], &(p_job_handles[i]));
      XERR_OK_AB(stat);
   }

   XDEBUG_EXIT_POINT;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL DECODER_IMM_CONF_INTL_IsOnlyDecoderMissing(_in_ RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET*  p_config_set)
/*!<
								   \Description: Returns TRUE a only a decoder is missing in the configuration.
								   If decoder is not missing or configuration doesn't have other resources
								   as well, returns FALSE.
								   \Parameters:
								   \- p_config_set : Pointer to the configuration.
								   \Returns: See description.
								   \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_IsOnlyDecoderMissing) int   i = 0;

   XBOOL                                                                missing_decoder = XFALSE;
   XBOOL                                                                missing_other_resources = XFALSE;

   /* Assume only one configuration. */
   XDEBUG_ASSERT(p_config_set->num_of_configs <= 1);
   for(i = 0; i < p_config_set->configurations[0].list_size; ++i)
   {
      if(p_config_set->configurations->resources_list[i] == F_RCM_RESOURCE_TYPE_DECODER)
      {
         missing_decoder = XTRUE;
      }
      else
      {
         missing_other_resources = XTRUE;
      }
   }

   return CAST2BOOL((missing_decoder == XTRUE) && (missing_other_resources == XFALSE));
}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE   jobs_list[],
                                  _out_ int*              p_num_jobs)
/*!<
								  \Description: Returns a list of jobs currently holding decoders. This list
								  contains:
								  1. Content streaming jobs.
								  2. Transcoding jobs.
								  \Parameters:
								  \- jobs_list : An array of jobs assumed to be at least
								  RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS long.
								  \- num_jobs:
								  \Returns: X_OK or X_ERROR.
								  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_GetDeniedInfoJobs)

   XSTATUS   stat = X_OK;

   /* data for the view on all decoder (logical) holders */
   RCM_RESOURCE_USES_ASSIGNMENT                    decoder_trivial;

   /* Variables for OBC and view access */
   OBC                                             obc;
   VIEW_REFERENCE*                                 p_view_ref = XNULL;
   OBC_READ_ITERATOR                               itr;

   /* status variables for OBC access cleanup, init to error */
   XSTATUS                                         enable_stat = X_ERROR;
   XSTATUS                                         itr_stat = X_ERROR;

   /* Iteration variables */
   int                                             num_returned;
   XBOOL                                           is_dirty;
   XRCM_JOB_HANDLE                                 job_handle;
   RCM_JOB*                                        p_job;
   RCM_JOB_TYPE                                    job_type;
   XBOOL                                           add_job;

   /* view data setting */
   decoder_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
   decoder_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
   decoder_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
   decoder_trivial.num_uses = 1;
   decoder_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;

   stat = RCM_CONTEXT_GetCurrentOBC(&obc);
   XERR_OK_AB(stat);

   stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
   XERR_OK_AB(stat);

   enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &decoder_trivial);
   stat = enable_stat;
   XERR_OK_AB(stat);

   itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
   stat = itr_stat;
   XERR_OK_AB(stat);

   do
   {
      stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
      XERR_OK_AB(stat);

      if(num_returned > 0)
      {
         /* in default a job is not added to the list */
         add_job = XFALSE;

         stat = JOBS_GetJobByHandle(job_handle, &p_job);
         XERR_OK_AB(stat);

         stat = JOB_GetType(p_job, &job_type);
         XERR_OK_AB(stat);

         if(job_type == E_RCM_JOB_TYPE_TRANSCODE)
         {
               add_job = XTRUE;
         }
         else if(job_type == E_RCM_JOB_TYPE_CONTENT_STREAM) 
         {
            add_job = XTRUE;
         }
         else if(job_type == E_RCM_JOB_TYPE_STREAMING) 
         {
            add_job = XTRUE;
         }

         if(add_job)
         {
            if((*p_num_jobs) >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
            {
               break;
            }

            jobs_list[(*p_num_jobs)] = job_handle;
            ++(*p_num_jobs);
         }
      }
   } while(num_returned > 0);

   XDEBUG_EXIT_POINT;

   if(itr_stat == X_OK)
   {
      stat = OBC_View_ReleaseIterator(itr);
      XDEBUG_ASSERT(stat == X_OK);
   }

   if(enable_stat == X_OK)
   {
      stat = OBC_View_Disable(p_view_ref->view);
      XDEBUG_ASSERT(stat == X_OK);
   }

   if(p_view_ref)
   {
      stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
      XDEBUG_ASSERT(stat == X_OK);
   }

   return stat;
}
#endif

PRVFUNC XBOOL DECODER_IMM_CONF_INTL_IsInterestingResRelease(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET*    p_released_set)
{
   XDEBUG_DEFINE_FUNC(DECODER_IMM_CONF_INTL_IsInterestingResRelease)

   XSTATUS  stat = X_OK;

   /* Variables for OBC access */
   OBC                                                                        obc;
   OBC_READ_ITERATOR                                                          itr;
   XSTATUS                                                                    itr_stat = X_ERROR;
   XBOOL                                                                      is_dirty;
   int                                                                        num_returned;

   /* Variables for jobs iteration */
   XRCM_JOB_HANDLE                                                            job_handle;
   RCM_JOB*                                                                   p_job;
   JOB_REQUIREMENT                                                            job_requirement;

   /* Variables for requirement browsing */
   int                                                                        config_idx;
   RCM_RESOURCE_USES_ASSIGNMENT*                                              p_decoder_resource;

   /* return value */
   XBOOL                                                                      result = XFALSE;

   stat = RESOURCES_SET_FindResource(p_released_set, &gDecImmConf_AnyDecoderId, &p_decoder_resource);
   XERR_OK_AB(stat);

   if(!p_decoder_resource)
   {
      return XFALSE;
   }

   stat = RCM_CONTEXT_GetCurrentOBC(&obc);
   XERR_OK_AB(stat);

   itr_stat = OBC_View_GetIterator(obc, XNULL, &itr);
   stat = itr_stat;
   XERR_OK_AB(stat);

   do
   {
      stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
      XERR_OK_AB(stat);

      if(num_returned > 0)
      {
         stat = JOBS_GetJobByHandle(job_handle, &p_job);
         XERR_OK_AB(stat);

         stat = JOB_GetRequiredResourcesOnly(p_job, &job_requirement);
         XERR_OK_AB(stat);

         for(config_idx = 0; config_idx < job_requirement.num_configs; ++config_idx)
         {
            stat = RESOURCES_SET_FindResource(&(job_requirement.configs[config_idx].resources), &gDecImmConf_AnyDecoderId, &p_decoder_resource);
            XERR_OK_AB(stat);
            /*if the released resource is decioder then return true*/
            if(p_decoder_resource)
            {
               XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx is waiting for decoder", job_handle);
               result = XTRUE;
            }
         }
      }
   } while(num_returned > 0 && result == XFALSE);

   XDEBUG_EXIT_POINT;

   if(itr_stat == X_OK)
   {
      stat = OBC_View_ReleaseIterator(itr);
      XDEBUG_ASSERT(stat == X_OK);
   }

   if(stat != X_OK)
   {
      result = XFALSE;
   }

   return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator)
/*!<
   \Description: Implement RCM's client callback. See description in rcm.h.
   This function is degenerated.
   \Parameters:
   \- instruction_iterator :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PerformInstruction) XDEBUG_ASSERT_ZERO("This function shouldn't be called");

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) instruction_iterator;

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RetryAssignment(_in_ XRCM_JOB_HANDLE job)
/*!<
   \Description: Implement RCM's client callback. See description in rcm.h
   This function is degenerated.
   \Parameters:
   \- job :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RetryAssignment) XDEBUG_ASSERT_ZERO("This function shouldn't be called");

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) job;

	return;
}


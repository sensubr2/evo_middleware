/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xporting.h"
#include "xdebug_ng.h"

/* project include files */
#include "CUnit.h"
#include "rcm.h"
#include "xtvser_used_by_rcm.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "manual_sized_xquota_test_support.h"
#include "rcm_test_common.h"
#include "x37_rcm.h"
#include "tdate_mtu_test_support.h"
#include "xclient_cdu_test_support.h"
#include "xtv_stubs.h"
#include "deviceman_ms_stubs.h"
#include "xt_t048.h"
#include "x37_pvr.h"
#include "alarm.h"
#include "rcm_test_basic_steps.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, TEST);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* list of callback information types */
#define RCM_TEST_MAX_INFO_BUFFER_NUM   (30)
#define RCM_TEST_ILLEGAL_INFO_INDEX    (-1)

typedef enum _RCM_TEST_INFORMATION_TYPE
{
   E_RCM_TEST_INFORMATION_TYPE_UNDEF   = 0,
   E_RCM_TEST_INFORMATION_TYPE_ITERATOR,
   E_RCM_TEST_INFORMATION_TYPE_RETRY,
   E_RCM_TEST_INFORMATION_TYPE_DENIED,
   E_RCM_TEST_INFORMATION_TYPE_LAST
} RCM_TEST_INFORMATION_TYPE;

/* buffer to include the required instruction (retry, denied or iterator */
typedef struct _RCM_TEST_INFORMATION_BUFFER
{
   RCM_TEST_INFORMATION_TYPE  type;
   union
   {
      XRCM_JOB_HANDLE            job_handle;    /* used on RETRY or DENIED */
      RCM_INSTRUCTION_ITERATOR   instruction;   /* used when type is ITERATOR */
   } specific;
} RCM_TEST_INFORMATION_BUFFER;

RCM_CLIENT_HANDLE          g_crcm_psc_handle;
XCLIENT_ID                 g_crcm_epg_client_id;

XBOOL                      bPerform_Instruction_CB_Called;
RCM_INSTRUCTION_ITERATOR   last_instruction_iterator;
XBOOL                      bRetry_CB_Called;
XPVR_RB_INFO               rb_info;

XBOOL                      bConflictNotified;
XULONG                     gNotifiedConflictHandle;

static RCM_TEST_INFORMATION_BUFFER  informationBuffer[RCM_TEST_MAX_INFO_BUFFER_NUM];
static int                          infoIndex = RCM_TEST_ILLEGAL_INFO_INDEX;

CRCM_MAX_SR_CONFIG                  g_crcm_max_sr_config[E_CRCM_SR_CONFIG_LAST] =
{
   {     /*E_CRCM_SR_CONFIG_SAT_2SR*/
      2, /*max_sr*/
      {  /*fe_sr_config*/
         { XSATELLITE_FRONTEND,  /*fe_type*/
            2,                   /*no_of_fe*/
            2                    /*fe_sr*/
         } }, 1 /*no_of_fe_config*/ },
   {     /*E_CRCM_SR_CONFIG_PRIME_TIME*/
      4, /*max_sr*/
      {  /*fe_sr_config*/
         { XSATELLITE_FRONTEND,  /*fe_type*/
            8,                   /*no_of_fe*/
            4                    /*fe_sr*/
         } }, 1                  /*no_of_fe_config*/
   }
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void                        CRCM_InitOtherComponents(void);
PRVFUNC void                        CRCM_InitTestResourceStubs(void);
PRVFUNC void                        CRCM_InitRcm(void);
PRVFUNC void                        CRCM_SetDefaultsStubs(void);
XSTATUS                    RCM_TEST_InitRbInfo(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*****************************************************************************/
/***********************		Private functions 	   ***********************/

/*****************************************************************************/
PUBFUNC void CRCM_SetSRConfig(CRCM_SR_CONFIG_ID sr_config_id)
{
   CRCM_MAX_SR_CONFIG*  sr_config;
   int                  i;

   if(sr_config_id < 0 || sr_config_id > E_CRCM_SR_CONFIG_LAST)
   {
      return;
   }

   sr_config = &g_crcm_max_sr_config[sr_config_id];

   XSETUP_SetMaxSR(sr_config->max_sr);

   for(i = 0; i < sr_config->no_of_fe_config; i++)
   {
      CRCM_FE_SR_CONFIG*   fe_sr_config = &sr_config->fe_sr_config[i];

      XMW_SetTotalFrontendsOfType(fe_sr_config->fe_type, fe_sr_config->no_of_fe);
      XSETUP_SetMaxSRforFrontEnd(fe_sr_config->fe_type, fe_sr_config->fe_sr);
   }
}

static void rcm_client_retry_assignment_callback(XRCM_JOB_HANDLE   job)
{
#if 0
   if(infoIndex + 1 == RCM_TEST_MAX_INFO_BUFFER_NUM)
   {
      XDEBUG_ASSERT_ZERO("info buffer overflow  \n");
      return;  /* for nondebug */
   }
#endif
   infoIndex++;
   informationBuffer[infoIndex].type = E_RCM_TEST_INFORMATION_TYPE_RETRY;
   informationBuffer[infoIndex].specific.job_handle = job;
   bRetry_CB_Called = XTRUE;
}

static void rcm_client_perform_instructions_callback(RCM_INSTRUCTION_ITERATOR   instruction_iterator)
{
	XSTATUS								stat = X_OK;
   RCM_CLIENT_INSTRUCTION        clientInstruct;
   XBOOL                         isValid;
   XRCM_JOB_HANDLE               job_handle; /* used on RETRY or DENIED */
   RCM_CLIENT_INSTRUCTION_TYPE   instruction;

   if(infoIndex + 1 == RCM_TEST_MAX_INFO_BUFFER_NUM)
   {
      XDEBUG_ASSERT_ZERO("info buffer overflow  \n");
      return;  /* for nondebug */
   }

	infoIndex++;
	informationBuffer[infoIndex].type = E_RCM_TEST_INFORMATION_TYPE_ITERATOR;
	informationBuffer[infoIndex].specific.instruction = instruction_iterator;

	RCM_GetNextInstruction(instruction_iterator, &clientInstruct, &isValid);

	while ((stat == X_OK) && (isValid == XTRUE))
	{
		stat = RCM_GetNextInstruction (instruction_iterator, &clientInstruct, &isValid);
	}

	RCM_ReleaseInstructionIterator(informationBuffer[infoIndex].specific.instruction);

   bPerform_Instruction_CB_Called = XTRUE;
   last_instruction_iterator = instruction_iterator;
}

static void caller_entermode_callback(XSYSTEM_MODE_BITMASK required_mode,
                                      XSTATUS              mode_status,
                                      XULONG               compTag)
{
}

XSTATUS RCM_TEST_ProcessInformationBuffer(void)
{
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CRCM_InitOtherComponents(void)
{
   XDEBUG_DEFINE_FUNC(CRCM_InitOtherComponents) XSTATUS status;

   XDEBUG_LOW_REPORT_0(0u, "Start Test");

   status = MY_XTV_Init();
   CU_ASSERT(status == XSTATUS_OK);

   XDEBUG_LOW_REPORT_0(0u, "End Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CRCM_InitTestResourceStubs(void)
{
   XDEBUG_DEFINE_FUNC(CRCM_InitTestResourceStubs)

   /*TEST_RESOURCE_Initialize(20, 30);*/
   ALARM_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS);

   TDATE_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS);

   X37_CLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS);

   X37_PVR_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS);

   X37_XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_MANUAL_SETUP);

   XSETUP_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_MANUAL_SETUP);

   X37_XDEVMAN_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_MANUAL_SETUP);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CRCM_InitRcm(void)
{
   XDEBUG_DEFINE_FUNC(CRCM_InitRcm) XSTATUS stat;
   RCM_CLIENT                                   rcm_client;

   bPerform_Instruction_CB_Called = XFALSE;
   last_instruction_iterator = RCM_INSTRUCTION_ITERATOR_ILLEGAL;

   bConflictNotified = XFALSE;
   gNotifiedConflictHandle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   infoIndex = -1;

   stat = RCM_Init();
   CU_ASSERT(stat == XSTATUS_OK);

   rcm_client.retry_assignment = rcm_client_retry_assignment_callback;
   rcm_client.perform_instructions = rcm_client_perform_instructions_callback;
   strcpy(rcm_client.name, "PCS");

   stat = RCM_AddClient(&rcm_client, &g_crcm_psc_handle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, caller_entermode_callback, 0);

   if(stat != XSTATUS_OK)
   {
      int   x = 0;
   }

   CU_ASSERT(stat == XSTATUS_OK);
   stat = RCM_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, caller_entermode_callback, 0);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, caller_entermode_callback, 0);
   CU_ASSERT(stat == XSTATUS_OK);
   stat = RCM_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, caller_entermode_callback, 0);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = RCM_MW_Tuned();
   CU_ASSERT(stat == XSTATUS_OK);

   stat = TIME_MTU_SetClock(0);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XCLIENT_CDU_Add("EPG_0", 1, &g_crcm_epg_client_id);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_RegisterResolver(g_crcm_epg_client_id, XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL);
   CU_ASSERT(stat == XSTATUS_OK);

   X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 3);
   XDEBUG_LOW_REPORT_0(0u, "End Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CRCM_SetDefaultsStubs(void)
{
   XDEBUG_DEFINE_FUNC(CRCM_SetDefaultsStubs)

   XSTATUS stat;

   XDEVMAN_LOGICAL_DEVICE_INFO                           device_info;
memset(&device_info,0,sizeof(XDEVMAN_LOGICAL_DEVICE_INFO));
   device_info.deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL;
   strcpy(device_info.deviceSpec.diskInfo.diskLabel, "disk1");
device_info.nCapabilitiesFlags |= XDEVMAN_LD_CAPABILITY_PVR; 

   stat = DEVICEMAN_MS_STUB_SetDeviceInfo(device_info);

   /* Assume internal disk only. each quota has one part */
   stat = MANUAL_SIZED_XQUOTA_SetNumOfParts(1);
}

void CRCM_UTIL_MakeEventLocator(int         service_id,
                                int         eventId,
                                XLOCATOR*   eventLocator)
{
   MW_EVENT_REF   event_ref;

   memset(&event_ref, 0, sizeof(event_ref));
   event_ref.event_id = eventId;
   event_ref.service_id = (XUSHORT) service_id;

   XMW_LOCATOR_MakeEvent(XTRUE, event_ref, eventLocator);
}

#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
void CRCM_UTIL_MakeContext(int         context_id,
                           XLOCATOR*   context_locator)
{
   XMW_LOCATOR_MakeContext(context_id, context_locator);
}

#else
void CRCM_UTIL_MakeDecoder(int         decoder_id,
                           XLOCATOR*   decoder_locator)
{
   XMW_LOCATOR_MakeDecoder(decoder_id, decoder_locator);
}
#endif

/*****************************************************************************/
/***********************		Public functions 	   ***********************/

/*****************************************************************************/
PUBFUNC void CRCM_UTIL_PreInit(void)
{
   CRCM_InitOtherComponents();
   CRCM_InitTestResourceStubs();
}

PUBFUNC void CRCM_UTIL_Init(void)
{
   /* Set some defaults settings */
   CRCM_SetDefaultsStubs();

   CRCM_InitRcm();
}

/*===========================================================================*/
PUBFUNC void CRCM_UTIL_Term(void)
{
   XSTATUS  stat = MY_Stubs_Term();
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateLiveJob(
									#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
										_in_ int                contextId,
                                    #else
										_in_ int                decoderId,
									#endif
										_in_ int                eventId,
                                        _in_ int                channelNumber,
										_in_ int				live_job_type,
                                        _in_ XBOOL              strategy,
                                        _out_ XRCM_JOB_HANDLE*  p_job_handle)
{
   XSTATUS        stat = X_OK;
   XLOCATOR       source_loc;
   XLOCATOR       dest_loc;
   JOB_PARAMS     creation_params;
   MW_EVENT_REF   event_ref;

   memset(&event_ref,0,sizeof(MW_EVENT_REF));
   
   memset(&source_loc,0,sizeof(XLOCATOR));

   creation_params.type = E_RCM_JOB_TYPE_LIVE;
   creation_params.specific.live.live_job_subtype = live_job_type;
   creation_params.specific.live.p_dest = &dest_loc;
   creation_params.specific.live.p_source = &source_loc;
   creation_params.specific.live.strategy = (strategy ? F_XPVR_LIVE_STRATEGY_MONITOR : F_XPVR_LIVE_STRATEGY_NONE);
   creation_params.specific.live.priority = E_JOB_PRIORITY_LIVE_HIGH;

   if ( eventId < 100 )
   {
	   creation_params.specific.live.frontend_type = XSATELLITE_FRONTEND;
   }
   else if ( eventId > 100 )
   {
	   creation_params.specific.live.frontend_type = XTERRESTRIAL_FRONTEND;

   }

#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
	stat = XMW_LOCATOR_MakeDecoder(decoderId, &dest_loc);
#else
	stat = XMW_LOCATOR_MakeContext(contextId, &dest_loc);
#endif

   memset(&event_ref, 0, sizeof(event_ref));
   event_ref.event_id = eventId;
   event_ref.service_id = (XUSHORT) channelNumber;
   event_ref.transport_stream_id =(XUSHORT) channelNumber;
   event_ref.original_network_id = (XUSHORT)channelNumber;
   XMW_LOCATOR_MakeEvent(XTRUE, event_ref, &source_loc);

   stat = RCM_CreateJob(&creation_params, g_crcm_psc_handle, p_job_handle);

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateAssignLiveJob(
											#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
											  _in_ int                                  contextId,
											#else
											  _in_ int                                  decoderId,
                                            #endif
     										  _in_ int                                  eventId,
                                              _in_ int                                  channelNumber,
											 _in_  int									live_job_type,
                                              _in_ XBOOL                                strategy,
                                              _out_ XRCM_JOB_HANDLE*                    p_job_handle,
                                              _out_ RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                              _out_ RCM_ASSIGNMENT_REQUEST_STATUS*      p_result)
{
   XSTATUS                    stat = X_OK;
   RCM_JOB_FAIL_REASON_INFO   cancelInfo;

   #ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
		stat = CRCM_UTIL_CreateLiveJob(contextId, eventId, channelNumber, live_job_type, strategy, p_job_handle);
   #else
		stat = CRCM_UTIL_CreateLiveJob(decoderId, eventId, channelNumber, live_job_type, strategy, p_job_handle);
   #endif

   stat = RCM_AssignJobResources(*p_job_handle, p_assignment, p_result, &cancelInfo);

   CU_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);
//   CU_ASSERT(1 == p_assignment->num_assignments);

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateRecordingJob(XPROGRAM_ID       prog_id,
                                             XPROGHANDLE       prog_handle,
                                             SERVICE_ID		   service_id,
                                             XULONG            start_time,
                                             XULONG            duration,
                                             XULONG            record_state,
                                             XBOOL             is_temp,
                                             XBOOL             is_keep,
                                             XRCM_JOB_HANDLE*  p_job_handle)
{
   XSTATUS                    status;
   JOB_PARAMS                 job_params;
   CTLG_PARTIAL_ENTRY         ctlg_entry;

   ctlg_entry.prog_id = prog_id;
   ctlg_entry.prog_handle = prog_handle;
   ctlg_entry.service_id = service_id;
   ctlg_entry.start_time = start_time;
   ctlg_entry.duration = duration;
   ctlg_entry.record_state = (XUCHAR) record_state;
   ctlg_entry.temp = is_temp;
   status = SQLITE_XCATALOG_SIM_SetPartialEntry(&ctlg_entry);

//   MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_KEEP, is_keep);
   job_params.type = E_RCM_JOB_TYPE_RECORDING;
   job_params.specific.recording.prog_id = prog_id;

   if ( prog_id < 100 )
   {
      job_params.specific.recording.frontend_type = XSATELLITE_FRONTEND;
   }
   else if ( prog_id >= 100 )
   {
      job_params.specific.recording.frontend_type = XTERRESTRIAL_FRONTEND;

   }

   status = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
   CU_ASSERT(status == XSTATUS_OK);

   MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_KEEP, is_keep);
  return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateContStrJob(XPROGRAM_ID       prog_id,
                                             XPROGHANDLE       prog_handle,
                                             XULONG            duration,
                                             XRCM_JOB_HANDLE*  p_job_handle)
{
   XSTATUS                    status;
   JOB_PARAMS                 job_params;
   CTLG_PARTIAL_ENTRY         ctlg_entry;

   ctlg_entry.prog_id = prog_id;
   ctlg_entry.prog_handle = prog_handle;
   ctlg_entry.duration = duration;
   status = SQLITE_XCATALOG_SIM_SetPartialEntry(&ctlg_entry);

#ifdef   XTVSER_FEATURE_STREAMING_SUPPORT
   job_params.type = E_RCM_JOB_TYPE_CONTENT_STREAM;
#endif
   
   status = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
   CU_ASSERT(status == XSTATUS_OK);

   return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_TranscodeJob(XPROGRAM_ID       prog_id,
                                             XPROGHANDLE       prog_handle,
                                             XULONG                              	transcode_state,
                                            XRCM_JOB_HANDLE*  p_job_handle)
{
   XSTATUS                    status;
   MY_JOB_PARAMS                 job_params;
   CTLG_PARTIAL_ENTRY         ctlg_entry;

   ctlg_entry.prog_id = prog_id;
   ctlg_entry.prog_handle = prog_handle;
   ctlg_entry.transcode_state = (XUCHAR) transcode_state;

   status = SQLITE_XCATALOG_SIM_SetPartialEntry(&ctlg_entry);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 

   job_params.type = E_RCM_JOB_TYPE_TRANSCODE;
   job_params.specific.tr.prog_id = prog_id;
#endif   

   status = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
   CU_ASSERT(status == XSTATUS_OK);

   return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CreateRbJob(XPROGRAM_ID       prog_id,
                                XPROGHANDLE       prog_handle,
                                SERVICE_ID		  service_id,
                                XULONG            start_time,
                                XULONG            duration,
                                XULONG            record_state,
                                XBOOL             is_temp,
                                XBOOL             is_keep,
                                XRCM_JOB_HANDLE*  p_job_handle)
{
   XSTATUS                    status;
   MY_JOB_PARAMS              job_params;
   CTLG_PARTIAL_ENTRY         ctlg_entry;

   RCM_TEST_InitRbInfo();

   /* create progId=1 in catalog */
   ctlg_entry.prog_id = prog_id;
   ctlg_entry.prog_handle = prog_handle;
   ctlg_entry.service_id = service_id;
   ctlg_entry.start_time = start_time;

   /* The duratino will be used also as teh size in KB */
   ctlg_entry.duration = duration;
   ctlg_entry.record_state = (XUCHAR) record_state;
   ctlg_entry.temp = is_temp;
   status = SQLITE_XCATALOG_SIM_SetPartialEntry(&ctlg_entry);

   SQLITE_XCATALOG_SIM_SetPropNumber(prog_handle, E_XCATALOG_PROP_KEEP, is_keep);

   job_params.type = E_RCM_JOB_TYPE_REVIEW_BUFFER;
   job_params.specific.rb.rb = prog_handle;
   status = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
   CU_ASSERT(status == XSTATUS_OK);

   return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateAssignRecordingJob(XPROGRAM_ID                         prog_id,
                                                   XPROGHANDLE                         prog_handle,
                                                   SERVICE_ID		  				   service_id,
                                                   XULONG                              start_time,
                                                   XULONG                              duration,
                                                   XULONG                              record_state,
                                                   XBOOL                               is_temp,
                                                   XBOOL                               is_keep,
                                                   XRCM_JOB_HANDLE*                    p_job_handle,
                                                   RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                   RCM_ASSIGNMENT_REQUEST_STATUS*      p_result)
{
   XSTATUS                          status;
   RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;
   RCM_JOB_FAIL_REASON_INFO         info;

   status = CRCM_UTIL_CreateRecordingJob(prog_id, prog_handle, service_id, start_time, duration, record_state, is_temp, is_keep, p_job_handle);
   CU_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(status == XSTATUS_OK);

   status = RCM_AssignJobResources(*p_job_handle, p_assignment, p_result, &info);
   CU_ASSERT(status == XSTATUS_OK);

   MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_RECORD_STATE, E_RECORD_STATE_BODY);
   CU_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);

//   CU_ASSERT(2 == p_assignment->num_assignments);
   return status;
}

PUBFUNC XSTATUS CRCM_UTIL_AssignJobResources(XRCM_JOB_HANDLE                     job,
                                             RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                             RCM_ASSIGNMENT_REQUEST_STATUS*      p_result)
{
    XSTATUS     status;
    RCM_JOB_FAIL_REASON_INFO         info;

    status = RCM_AssignJobResources(job, p_assignment, p_result, &info);
    CU_ASSERT(status == XSTATUS_OK);

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateAssignContStrJob(XPROGRAM_ID                         prog_id,
                                                   XPROGHANDLE                         prog_handle,
                                                   XULONG                              duration,
                                                   XRCM_JOB_HANDLE*                    p_job_handle,
                                                   RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                   RCM_ASSIGNMENT_REQUEST_STATUS*      p_result,
                                                   RCM_JOB_FAIL_REASON_INFO*         p_info)
{
   XSTATUS                          status;
   RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;

   status = CRCM_UTIL_CreateContStrJob(prog_id, prog_handle, duration,p_job_handle);
   CU_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(status == XSTATUS_OK);

   status = RCM_AssignJobResources(*p_job_handle, p_assignment, p_result, p_info);
   CU_ASSERT(status == XSTATUS_OK);

   return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRCM_UTIL_CreateAssignTranscodeJob(XPROGRAM_ID                         prog_id,
                                                   XPROGHANDLE                         prog_handle,
                                                   XULONG                              	transcode_state,
                                                   XRCM_JOB_HANDLE*                    p_job_handle,
                                                   RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                   RCM_ASSIGNMENT_REQUEST_STATUS*      p_result,
                                                   RCM_JOB_FAIL_REASON_INFO*         p_info)
{
   XSTATUS                          status;
   RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;

   status = CRCM_UTIL_TranscodeJob(prog_id, prog_handle,transcode_state,p_job_handle);
   CU_ASSERT(*p_job_handle != XRCM_JOB_HANDLE_ILLEGAL);
   CU_ASSERT(status == XSTATUS_OK);

   status = RCM_AssignJobResources(*p_job_handle, p_assignment, p_result, p_info);
   CU_ASSERT(status == XSTATUS_OK);

   return status;
}

PUBFUNC XSTATUS CRCM_UTIL_BeginReleaseResource(XRCM_JOB_HANDLE   job_handle)
{
   RCM_JOB_INFO                     job_info;
   int                              i;
   int                              j;
   RCM_RESOURCE_USES_ASSIGNMENT_SET releasing_resource_set;

   RCM_GetJobInfo(job_handle, &job_info);

   releasing_resource_set.num_assignments = 0;

   for(i = 0; i < job_info.assignment.num_assignments; i++)
   {
      if((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0)
      {
         memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments]),
                &(job_info.assignment.resource_assignments[i]),
                sizeof(RCM_RESOURCE_USES_ASSIGNMENT));
         releasing_resource_set.num_assignments++;
      }
      else if((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0)
      {
         for(j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++)
         {
            if(job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type == E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE)
            {

               memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].resource_identifier),
                      &(job_info.assignment.resource_assignments[i].resource_identifier),
                      sizeof(RCM_RESOURCE_IDENTIFIER));
               releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].num_uses = 1;
               memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].use_assignments[0]),
                      &(job_info.assignment.resource_assignments[i].use_assignments[j]),
                      sizeof(RCM_USE_ASSIGNMENT));

               releasing_resource_set.num_assignments++;
               break;
            }
         }  /* for j	*/
      }
   }        /* for i*/

   RCM_BeginReleasing(job_handle, &releasing_resource_set);

   return X_OK;
}

PUBFUNC XSTATUS CRCM_UTIL_ReleaseTuner(XRCM_JOB_HANDLE   job_handle)
{
   RCM_JOB_INFO                     job_info;
   int                              i;
   int                              j;
   RCM_RESOURCE_USES_ASSIGNMENT_SET releasing_resource_set;

   RCM_GetJobInfo(job_handle, &job_info);

   releasing_resource_set.num_assignments = 0;
   for(i = 0; i < job_info.assignment.num_assignments; i++)
   {
      if((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0)
      {
         memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments]),
                &(job_info.assignment.resource_assignments[i]),
                sizeof(RCM_RESOURCE_USES_ASSIGNMENT));
         releasing_resource_set.num_assignments++;
      }
      else if((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0)
      {
         for(j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++)
         {
            if(job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type == E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE)
            {

               memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].resource_identifier),
                      &(job_info.assignment.resource_assignments[i].resource_identifier),
                      sizeof(RCM_RESOURCE_IDENTIFIER));
               releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].num_uses = 1;
               memcpy(&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].use_assignments[0]),
                      &(job_info.assignment.resource_assignments[i].use_assignments[j]),
                      sizeof(RCM_USE_ASSIGNMENT));

               releasing_resource_set.num_assignments++;
               break;
            }
         }  /* for j	*/
      }
   }        /* for i*/

   RCM_ResourcesReleased(job_handle, &releasing_resource_set);
   return X_OK;
}

PUBFUNC XSTATUS CRCM_UTIL_ReleaseDisk(XRCM_JOB_HANDLE   job_handle)
{
   RCM_JOB_INFO                     job_info;
   int                              i;
   int                              j;
   RCM_RESOURCE_USES_ASSIGNMENT_SET released_resource_set;

   RCM_GetJobInfo(job_handle, &job_info);

   released_resource_set.num_assignments = 0;

   for(i = 0; i < job_info.assignment.num_assignments; i++)
   {
      if((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0)
      {
         for(j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++)
         {
            if(job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type == E_RCM_USE_TYPE_DISK_SPACE)
            {

               memcpy(&(released_resource_set.resource_assignments[released_resource_set.num_assignments].resource_identifier),
                      &(job_info.assignment.resource_assignments[i].resource_identifier),
                      sizeof(RCM_RESOURCE_IDENTIFIER));
               released_resource_set.resource_assignments[released_resource_set.num_assignments].num_uses = 1;
               memcpy(&(released_resource_set.resource_assignments[released_resource_set.num_assignments].use_assignments[0]),
                      &(job_info.assignment.resource_assignments[i].use_assignments[j]),
                      sizeof(RCM_USE_ASSIGNMENT));

               released_resource_set.num_assignments++;
               break;
            }
         }  /* for j	*/
      }
   }        /* for */

   RCM_ResourcesReleased(job_handle, &released_resource_set);

   memset(&job_info.assignment,0,sizeof(RCM_JOB_INFO));
   RCM_GetJobInfo(job_handle,&job_info);
   return X_OK;
}

PUBFUNC XSTATUS CRCM_UTIL_GetAffectingJobs(XRCM_CONFLICT_HANDLE conflict_handle,
                                           XRCM_JOB_HANDLE*     job_handle_array,
                                           XUSHORT*             job_handle_size)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_SET         affecting_jobs;
   XRCM_SESSION_HANDLE  sessionHandle;
   XRCM_QUERY_HANDLE    queryHandle;

   affecting_jobs.p_jobs = job_handle_array;
   affecting_jobs.max_jobs = *job_handle_size;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, queryHandle, &affecting_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   *job_handle_size = affecting_jobs.actual_num_jobs;

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;
}

PUBFUNC XSTATUS CRCM_UTIL_GetDependantJobs(XRCM_CONFLICT_HANDLE conflict_handle,
                                           XRCM_JOB_HANDLE      monitored_hndl,
                                           XRCM_JOB_HANDLE*     job_handle_array,
                                           XUSHORT*             job_handle_size)
{
   XSTATUS                 stat = X_OK;
   XRCM_JOB_SET            dependent_jobs;
   XRCM_SESSION_HANDLE     sessionHandle;
   XRCM_QUERY_HANDLE       queryHandle;
   XRCM_QUERY_PARAMETERS   query_parameters;

   dependent_jobs.p_jobs = job_handle_array;
   dependent_jobs.max_jobs = *job_handle_size;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   if(monitored_hndl != XNULL)
   {
      query_parameters.params.tuner_imm_param.job_handle = monitored_hndl;

      stat = XRCM_OpenQueryWithParams(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &query_parameters, &queryHandle);
      CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   }
   else
   {
      stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &queryHandle);
      CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   }

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, queryHandle, &dependent_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   *job_handle_size = dependent_jobs.actual_num_jobs;

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;
}

PUBFUNC XSTATUS CRCM_UTIL_GetMonitoredJobs(XRCM_CONFLICT_HANDLE conflict_handle,
                                           XRCM_JOB_HANDLE*     job_handle_array,
                                           XUSHORT*             job_handle_size)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_SET         monitored_jobs;
   XRCM_SESSION_HANDLE  sessionHandle;
   XRCM_QUERY_HANDLE    queryHandle;

   monitored_jobs.p_jobs = job_handle_array;
   monitored_jobs.max_jobs = *job_handle_size;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_MONITORED, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, queryHandle, &monitored_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   *job_handle_size = monitored_jobs.actual_num_jobs;

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;
}

PUBFUNC XSTATUS CRCM_UTIL_GetInitiatingJobs(XRCM_CONFLICT_HANDLE conflict_handle,
                                            XRCM_JOB_HANDLE*     job_handle_array,
                                            XUSHORT*             job_handle_size)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_SET         initiating_jobs;
   XRCM_SESSION_HANDLE  sessionHandle;
   XRCM_QUERY_HANDLE    queryHandle;

   initiating_jobs.p_jobs = job_handle_array;
   initiating_jobs.max_jobs = *job_handle_size;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, queryHandle, &initiating_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   *job_handle_size = initiating_jobs.actual_num_jobs;

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;
}

PUBFUNC void CRCM_UTIL_CheckConflictQueries(XRCM_CONFLICT_HANDLE conflict_handle)
{
   XRCM_CONFLICT_TYPE   conflict_type;
   XSTATUS              stat = X_OK;
   XRCM_SESSION_HANDLE  sessionHandle;
   XRCM_QUERY_HANDLE    initiatingQueryHandle;

   XRCM_JOB_HANDLE      pAffectingHandles[5];
   XRCM_JOB_HANDLE      pDependantHandles[5];
   XRCM_JOB_HANDLE      pMonitoringMonitoredHandles[5];
   XRCM_JOB_HANDLE      pInitiatingHandles[5];
   XRCM_JOB_HANDLE      pSharedWithMonitoredHandles[5];

   XRCM_JOB_SET         affecting_jobs;
   XRCM_JOB_SET         dependant_jobs;
   XRCM_JOB_SET         monitoring_jobs;
   XRCM_JOB_SET         initiating_jobs;
   XRCM_JOB_SET         shared_with_monitored_jobs;

   XRCM_GetConflictType(conflict_handle, &conflict_type);

   CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE);

   affecting_jobs.p_jobs = pAffectingHandles;
   affecting_jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &affecting_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(affecting_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   dependant_jobs.p_jobs = pDependantHandles;
   dependant_jobs.max_jobs = 5;

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &dependant_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(dependant_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   monitoring_jobs.p_jobs = pMonitoringMonitoredHandles;
   monitoring_jobs.max_jobs = 5;

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_MONITORED, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &monitoring_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(monitoring_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   initiating_jobs.p_jobs = pInitiatingHandles;
   initiating_jobs.max_jobs = 5;

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &initiating_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(initiating_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   shared_with_monitored_jobs.p_jobs = pSharedWithMonitoredHandles;
   shared_with_monitored_jobs.max_jobs = 5;

   stat = XRCM_OpenQuery(conflict_handle, sessionHandle, E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE, XTRUE, &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &shared_with_monitored_jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(shared_with_monitored_jobs.actual_num_jobs > 0)
   {
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC void CRCM_UTIL_CreateAssignRecordedJob(XPROGRAM_ID                         prog_id,
                                               XPROGHANDLE                         prog_handle,
                                               SERVICE_ID						   service_id,
                                               XULONG                              start_time,
                                               XULONG                              duration,
                                               XUCHAR                              record_state,
                                               XBOOL                               temp,
                                               XRCM_JOB_HANDLE*                    p_job_handle,
                                               RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                               RCM_ASSIGNMENT_REQUEST_STATUS*      p_result)
{
   XDEBUG_DEFINE_FUNC(CRCM_UTIL_CreateAssignRecordedJob)

   XSTATUS                    status;
   JOB_PARAMS                 job_params;
   RCM_JOB_FAIL_REASON_INFO   info;
   CTLG_PARTIAL_ENTRY         ctlg_entry;

   ctlg_entry.prog_id = prog_id;
   ctlg_entry.prog_handle = prog_handle;
   ctlg_entry.service_id = service_id;
   ctlg_entry.start_time = start_time;

   /* The duration will be used also as the size in KB */
   ctlg_entry.duration = duration;
   ctlg_entry.record_state = record_state;
   ctlg_entry.temp = temp;
   status = SQLITE_XCATALOG_SIM_SetPartialEntry(&ctlg_entry);
   CU_ASSERT(status == XSTATUS_OK);
  
  job_params.type = E_RCM_JOB_TYPE_RECORDING;
  job_params.specific.recording.prog_id = prog_id;
  
  if ( prog_id < 100 )
   {
      job_params.specific.recording.frontend_type = XSATELLITE_FRONTEND;
   }
  else if ( prog_id > 100 )
   {
      job_params.specific.recording.frontend_type = XTERRESTRIAL_FRONTEND;
  
   }

  status = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
  CU_ASSERT(status == XSTATUS_OK);
  
  status = MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_TEMP, (XULONG)temp);
  CU_ASSERT(status == XSTATUS_OK);
  
  status = MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
  CU_ASSERT(status == XSTATUS_OK);
  
  status = MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);
  CU_ASSERT(status == XSTATUS_OK);
  
  status = MY_XCATALOG_SetPropNumber_UpdateJob(prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, (XULONG)temp);
  CU_ASSERT(status == XSTATUS_OK);
  
  status = RCM_AssignJobResources(*p_job_handle, p_assignment, p_result, &info);
  CU_ASSERT(status == XSTATUS_OK);
  CU_ASSERT(*p_result == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS);
  
  XDEBUG_LOW_REPORT_0(0u, "End Test");
  
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_BASIC_Create_Cdl_Job(_in_ XPROGRAM_ID        prog_id,
                                           _in_ XPROGHANDLE        prog_handle,
                                           _in_ XULONG             expectedSize,
                                           _in_ XBOOL              is_temp,
                                           _out_ XRCM_JOB_HANDLE*  p_job_handle)
{
   XDEBUG_DEFINE_FUNC(RCM_TEST_BASIC_Create_Cdl_Job) XSTATUS   stat;
   CDL_PARTIAL_ENTRY                                           cdlEntry;
   MY_JOB_PARAMS                                               job_params;

   XDEBUG_LOW_REPORT_0(0u, "Start Test");

   cdlEntry.prog_id = prog_id;
   cdlEntry.prog_handle = prog_handle;
   cdlEntry.size = expectedSize;
   cdlEntry.is_temp = is_temp;
   stat = SQLITE_XCATALOG_SIM_SetCDLEntry(&cdlEntry);
   CU_ASSERT(stat == XSTATUS_OK);

   job_params.type = E_RCM_JOB_TYPE_CDL;
   job_params.specific.cdl.prog_id = prog_id;
   job_params.specific.cdl.prog_handle = prog_handle;

   stat = MY_RCM_CreateJob(&job_params, g_crcm_psc_handle, p_job_handle);
   CU_ASSERT(stat == XSTATUS_OK);

   XDEBUG_LOW_REPORT_0(0u, "End Test");
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_BASIC_Set_Quota_Sizes(_in_ XQUOTA_PART_HANDLE part,
                                            _in_ XULONG             maxSizeInKB,
                                            _in_ XULONG             freeSizeInKB,
                                            _in_ XULONG             warningLimit,
                                            _in_ XULONG             freeSizeInSec)
{
   XSTATUS  stat;

   /* The size should be devided by 1000 because the duration is in miliseconds */
   stat = MANUAL_SIZED_XQUOTA_SetMaxSizeInKB(part, maxSizeInKB);
   stat = MANUAL_SIZED_XQUOTA_SetFreeSizeInKB(part, freeSizeInKB);
   stat = MANUAL_SIZED_XQUOTA_SetWarningLimit(part, warningLimit);

   /* RCM calls XQUOTA_SetFreeSizeInSeconds once in disk immediate and if we don't want to simulate
	Total full disk which cause "StopAllActiveRecordings" then the value should be larger then 180 */
   stat = MANUAL_SIZED_XQUOTA_SetFreeSizeInSeconds(part, freeSizeInSec);
}

PUBFUNC void CRCM_UTIL_GetConflictHandle(
										#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
										  int                     context_id,
										#else
										  int                     decoder_id,
										#endif
										 int                     service_id,
										 int					 live_type,
                                         XRCM_CONFLICT_HANDLE*   conflictHandle,
                                         XBOOL*                  bIsExist)
{
   XSTATUS                       stat;
   XRCM_CONFLICT_PARAMS_HANDLE   param_bag;
   #ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   XLOCATOR                      context_locator;
   #else
   XLOCATOR                      decoder_locator;
   #endif
   XLOCATOR                      src_loc;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_IMMEDIATE);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictStrategy(param_bag, E_XRCM_STRATEGY_VAL_CHECK_AHEAD);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveType(param_bag, live_type);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveStrategy(param_bag, F_XPVR_LIVE_STRATEGY_MONITOR);
   CU_ASSERT(stat == XSTATUS_OK);

   #ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   CRCM_UTIL_MakeContext(context_id, &context_locator);
   stat = XRCM_SetLiveDestination(param_bag, &context_locator);
   #else
   CRCM_UTIL_MakeDecoder(decoder_id, &decoder_locator);
   stat = XRCM_SetLiveDestination(param_bag, &decoder_locator);
   #endif
   CU_ASSERT(stat == XSTATUS_OK);

   CRCM_UTIL_MakeEventLocator(service_id, 0, &src_loc);
   stat = XRCM_SetLiveSource(param_bag, &src_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, conflictHandle, bIsExist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_TEST_BASIC_Check_DBC_Reservation(XPROGRAM_ID             prog_id,
                                                     XRCM_CONFLICT_HANDLE*   p_conflict_hadnle,
                                                     XBOOL*                  p_is_exist)
{
   XSTATUS                       stat = X_OK;
   XRCM_CONFLICT_PARAMS_HANDLE   param_bag;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_DISK_IMMEDIATE);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetProgramId(param_bag, prog_id);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, p_conflict_hadnle, p_is_exist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_Check_TBC(XPROGRAM_ID             prog_id,
                              XRCM_CONFLICT_HANDLE*   p_conflict_hadnle,
                              XBOOL*                  p_is_exist)
{
   XDEBUG_DEFINE_FUNC(RCM_Check_TBC) XSTATUS stat = X_OK;
   XRCM_CONFLICT_PARAMS_HANDLE               param_bag;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_BOOKING);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetProgramId(param_bag, prog_id);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, p_conflict_hadnle, p_is_exist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_Check_TIC(XPROGRAM_ID             prog_id,
                              XRCM_CONFLICT_HANDLE*   p_conflict_hadnle,
                              XBOOL*                  p_is_exist)
{
   XDEBUG_DEFINE_FUNC(RCM_Check_TBC) XSTATUS stat = X_OK;
   XRCM_CONFLICT_PARAMS_HANDLE               param_bag;
   XLOCATOR                                  dest_loc;
   XLOCATOR                                  src_loc;
   MW_EVENT_REF                              event_ref;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_IMMEDIATE);
   CU_ASSERT(stat == XSTATUS_OK);

#if 0
   stat = XRCM_SetProgramId(param_bag, prog_id);
   CU_ASSERT(stat == XSTATUS_OK);
#endif

   stat = XRCM_SetConflictStrategy(param_bag, E_XRCM_STRATEGY_VAL_CHECK_AHEAD);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveStrategy(param_bag, F_XPVR_LIVE_STRATEGY_MONITOR);
   CU_ASSERT(stat == XSTATUS_OK);

   #ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   stat = XMW_LOCATOR_MakeDecoder(EPG_DEST_ID1, &dest_loc);
   #else
   stat = XMW_LOCATOR_MakeContext(EPG_DEST_ID1, &dest_loc);
   #endif
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetLiveDestination(param_bag, &dest_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   if(X_OK == stat)
   {
      memset(&event_ref, 0, sizeof(event_ref));
      event_ref.service_id = (XUSHORT) prog_id;
      stat = XMW_LOCATOR_MakeEvent(XFALSE, event_ref, &src_loc);
   }

   stat = XRCM_SetLiveSource(param_bag, &src_loc);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, p_conflict_hadnle, p_is_exist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);;
   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_RESOLVE_TBC_CONFLICT(XRCM_CONFLICT_HANDLE conflict_hadnle)
{
   XDEBUG_DEFINE_FUNC(RCM_RESOLVE_TBC_CONFLICT) XSTATUS  stat = X_OK;

   XRCM_SESSION_HANDLE                                   sessionHandle;
   XRCM_QUERY_HANDLE                                     queryHandle;

   XRCM_JOB_HANDLE                                       pJobHandle[5];
   XRCM_JOB_SET                                          jobs;

   jobs.p_jobs = pJobHandle;
   jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_hadnle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(jobs.actual_num_jobs > 0)
   {
      stat = RCMSIM_CancelJob(jobs.p_jobs[0], F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG);
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_hadnle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_RESOLVE_TIC_CONFLICT(XRCM_CONFLICT_HANDLE conflict_hadnle,
                                            XRCM_JOB_HANDLE job_for_resolution)
{
   XDEBUG_DEFINE_FUNC(RCM_RESOLVE_TIC_CONFLICT) XSTATUS  stat = X_OK;

   XBOOL                                                 bIsResolved;
   XRCM_SESSION_HANDLE                                   sessionHandle;
   XRCM_QUERY_HANDLE                                     queryHandle;

   XRCM_JOB_HANDLE                                       pJobHandle[5];
   XRCM_JOB_SET                                          jobs;
   int                                                   loop_index = 0;
   XBOOL                                                 bJobForResolFound = XFALSE;    

   jobs.p_jobs = pJobHandle;
   jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_hadnle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

#if 0
   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_MONITORED, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);
   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);
   queryHandle = 0;

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);
   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);
   queryHandle = 0;

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);
   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);
   queryHandle = 0;

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_INITIATING_JOBS, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);
   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);
   queryHandle = 0;

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);
   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

#else
   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);
#endif

   for(loop_index=0;loop_index<5;loop_index++)
   {
        if(jobs.p_jobs[loop_index] == job_for_resolution)
        {
            bJobForResolFound = XTRUE;
            break;
        }
   }

   CU_ASSERT(bJobForResolFound == XTRUE);
   stat = XRCM_AddJobToResolution(conflict_hadnle, sessionHandle, jobs.p_jobs[loop_index], XNULL);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_CommitResolution(conflict_hadnle, sessionHandle, XFALSE, &bIsResolved);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_hadnle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}

PUBFUNC XSTATUS XCLIENT_RCM_SendNotification(_in_ XUSHORT   event,
                                             _in_ XULONG    conflictHandle)
{
   XSTATUS  stat = X_OK;

   switch(event)
   {
      case E_XRCM_NOTIFY_CONFLICT_OPENED:

         bConflictNotified = XTRUE;
         gNotifiedConflictHandle = conflictHandle;

         break;

      default:
         //	TODO: Handle other events
         break;
   }
}

PUBFUNC XSTATUS RCM_IS_CONFLICT_NOTIFIED(XBOOL*                  pbNotify,
                                         XRCM_CONFLICT_HANDLE*   pHandle)
{
   *pbNotify = bConflictNotified;
   *pHandle = gNotifiedConflictHandle;

   return X_OK;
}

PUBFUNC XSTATUS RCM_RESOLVE_DIC_CONFLICT(XRCM_CONFLICT_HANDLE conflict_hadnle)
{
   XDEBUG_DEFINE_FUNC(RCM_RESOLVE_TIC_CONFLICT) XSTATUS  stat = X_OK;

   XBOOL                                                 bIsResolved;
   XRCM_SESSION_HANDLE                                   sessionHandle;
   XRCM_QUERY_HANDLE                                     queryHandle;

   XRCM_JOB_HANDLE                                       pJobHandle[5];
   XRCM_JOB_SET                                          jobs;

   jobs.p_jobs = pJobHandle;
   jobs.max_jobs = 5;

   stat = XRCM_BeginConflictSession(conflict_hadnle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_hadnle, sessionHandle, E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER, XTRUE, &queryHandle);
   CU_ASSERT(stat == XSTATUS_OK && queryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_hadnle, sessionHandle, queryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_AddJobToResolution(conflict_hadnle, sessionHandle, jobs.p_jobs[0], XNULL);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_CommitResolution(conflict_hadnle, sessionHandle, XFALSE, &bIsResolved);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_CloseQuery(conflict_hadnle, sessionHandle, queryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_EndConflictSession(conflict_hadnle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

}

/*===========================================================================*/
#if 1
PUBFUNC XSTATUS RCM_TEST_BASIC_GET_JOB_INFO(XRCM_JOB_HANDLE   job,
                                            RCM_JOB_INFO*     p_info)
{
   XSTATUS  stat = X_OK;

   stat = RCM_GetJobInfo(job, p_info);
   return stat;
}
#endif

/*****************************************************************************/
/***********************		Private functions 	   ***********************/

/*****************************************************************************/
XSTATUS RCM_TEST_InitRbInfo(void)
{
#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   XMW_LOCATOR_MakeContext(1, &rb_info.dest);
   rb_info.dest.locator_type = XLOCATOR_TYPE_CONTEXT;
#else
   XMW_LOCATOR_MakeDecoder(1, &rb_info.dest);
   rb_info.dest.locator_type = XLOCATOR_TYPE_DECODER;
#endif
   rb_info.current_prog_id = 100;

   return X_OK;
}

XSTATUS RCM_TEST_GetRbInfo(XPVR_RB_INFO*  pRb_info)
{
#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
   XMW_LOCATOR_CONTEXT_Copy(&pRb_info->dest, &rb_info.dest);
#else
   XMW_LOCATOR_DECODER_Copy(&pRb_info->dest, &rb_info.dest);
#endif
   pRb_info->dest.locator_type = rb_info.dest.locator_type;

   pRb_info->current_prog_id = rb_info.current_prog_id;

   return X_OK;
}

XSTATUS RCM_TEST_SetRemainingProgramSize(_in_ XPROGHANDLE     prog_handle,
                                         _in_ XCATALOG_PROP   prop_num,
                                         _in_ XULONG          val)
{
   SQLITE_XCATALOG_SIM_SetPropNumber(prog_handle, prop_num, val);
}

XSTATUS RCM_TEST_SetPropNumberWithoutUpdate(_in_ XPROGHANDLE     prog_handle,
                                         _in_ XCATALOG_PROP   prop_num,
                                         _in_ XULONG          val)
{
   SQLITE_XCATALOG_SIM_SetPropNumber(prog_handle, prop_num, val);
}

void XDEBUG_ASSERT_(XBOOL value)
{
}

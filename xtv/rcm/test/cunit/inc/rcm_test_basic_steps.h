/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef RCM_TEST_BASIC_STEPS_H
#define RCM_TEST_BASIC_STEPS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "xtvtypes.h"
#include "x37_common.h"
#include "x37_ctlg.h"
#include "x37_psched.h"
#include "x37_rcm.h"
#include "rcm.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CRCM_DECODER_ID_1  1
#define CRCM_DECODER_ID_2  2
#define CRCM_DECODER_ID_3  3

#define CRCM_CHANNEL_NUM_1 1
#define CRCM_CHANNEL_NUM_2 2
#define CRCM_CHANNEL_NUM_3 3
#define CRCM_CHANNEL_NUM_4 4
#define CRCM_CHANNEL_NUM_5 5

#define CRCM_PROG_ID_1     1
#define CRCM_PROG_ID_2     2
#define CRCM_PROG_ID_3     3
#define CRCM_PROG_ID_4     4
#define CRCM_PROG_ID_5     5
#define CRCM_PROG_ID_6     6
#define CRCM_PROG_ID_7     7
#define CRCM_PROG_ID_8     8
#define CRCM_PROG_ID_9     9
#define CRCM_PROG_ID_10    10
#define CRCM_PROG_ID_11       11
#define CRCM_PROG_ID_12       12
#define CRCM_PROG_ID_13       13
#define CRCM_PROG_ID_14       14
#define CRCM_PROG_ID_15       15
#define CRCM_PROG_ID_100   100
#define CRCM_PROG_ID_101   101
#define CRCM_PROG_ID_102   102
#define CRCM_PROG_ID_103   103
#define CRCM_PROG_ID_104   104
#define CRCM_PROG_ID_105   105

#define CRCM_PROG_HNDL_1   1
#define CRCM_PROG_HNDL_2   2
#define CRCM_PROG_HNDL_3   3
#define CRCM_PROG_HNDL_4   4
#define CRCM_PROG_HNDL_5   5
#define CRCM_PROG_HNDL_6   6
#define CRCM_PROG_HNDL_7   7
#define CRCM_PROG_HNDL_8   8
#define CRCM_PROG_HNDL_9   9
#define CRCM_PROG_HNDL_10  10
#define CRCM_PROG_HNDL_11     11
#define CRCM_PROG_HNDL_12     12
#define CRCM_PROG_HNDL_13     13
#define CRCM_PROG_HNDL_14     14
#define CRCM_PROG_HNDL_15     15
#define CRCM_PROG_HNDL_100 100
#define CRCM_PROG_HNDL_101 101
#define CRCM_PROG_HNDL_102 102
#define CRCM_PROG_HNDL_103 103
#define CRCM_PROG_HNDL_104 104
#define CRCM_PROG_HNDL_105 105

#define CRCM_SERVICE_ID_1     1
#define CRCM_SERVICE_ID_2     2
#define CRCM_SERVICE_ID_3     3
#define CRCM_SERVICE_ID_4     4
#define CRCM_SERVICE_ID_5     5
#define CRCM_SERVICE_ID_6     6
#define CRCM_SERVICE_ID_7     7
#define CRCM_SERVICE_ID_8     8
#define CRCM_SERVICE_ID_9     9
#define CRCM_SERVICE_ID_10    10
#define CRCM_SERVICE_ID_100   100
#define CRCM_SERVICE_ID_101   101
#define CRCM_SERVICE_ID_102   102
#define CRCM_SERVICE_ID_103   103
#define CRCM_SERVICE_ID_104   104
#define CRCM_SERVICE_ID_105   105

#define CRCM_DURATION_30_MIN   1800000
#define CRCM_DURATION_15_MIN   900000
#define CRCM_DURATION_10_MIN   600000
#define CRCM_DURATION_5_MIN    300000
#define CRCM_DURATION_2_MIN    120000
#define CRCM_DURATION_1_MIN    60000

typedef struct _CRCM_FE_SR_CONFIG
{
   XUCHAR   fe_type;
   XUCHAR   no_of_fe;
   XUCHAR   fe_sr;
} CRCM_FE_SR_CONFIG;

typedef struct _CRCM_MAX_SR_CONFIG
{
   XUCHAR            max_sr;
   CRCM_FE_SR_CONFIG fe_sr_config[XLAST_FRONTEND];
	XUCHAR				no_of_fe_config;
} CRCM_MAX_SR_CONFIG;

typedef enum _CRCM_SR_CONFIG_ID
{
   E_CRCM_SR_CONFIG_SAT_2SR   = 0,
   E_CRCM_SR_CONFIG_PRIME_TIME= 1,
   E_CRCM_SR_CONFIG_LAST
} CRCM_SR_CONFIG_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void		CRCM_UTIL_PreInit(void);

PUBFUNC void      CRCM_UTIL_Init(void);

PUBFUNC void      CRCM_UTIL_Term(void);

void              CRCM_UTIL_MakeEventLocator(int service_id, int eventId, XLOCATOR* eventLocator);
void              CRCM_UTIL_MakeDecoder(int decoder_id, XLOCATOR* decoder_locator);

XSTATUS           CRCM_UTIL_CreateLiveJob(_in_ int                decoderId,
                                          _in_ int                eventId,
                                          _in_ int                channelNumber,
										  _in_  int				  live_job_type,
                                          _in_ XBOOL              strategy,
                                          _out_ XRCM_JOB_HANDLE*  p_job_handle);

PUBFUNC XSTATUS   CRCM_UTIL_CreateAssignLiveJob(
                              #ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
                                             _in_ int contextId,
                           #else
                                                _in_ int decoderId,
                           #endif
                                                _in_ int                                  eventId,
                                                _in_ int                                  channelNumber,
												_in_  int									live_job_type,
                                                _in_ XBOOL                                strategy,
                                                _out_ XRCM_JOB_HANDLE*                    p_job_handle,
                                                _out_ RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                _out_ RCM_ASSIGNMENT_REQUEST_STATUS*      p_result);

PUBFUNC XSTATUS CRCM_UTIL_CreateAssignRecordingJob(XPROGRAM_ID                         prog_id,
												  XPROGHANDLE prog_handle,
												  SERVICE_ID  service_id,
												  XULONG start_time,
												  XULONG duration,
                                                   XULONG                              record_state,
                                                   XBOOL                               is_temp,
                                                   XBOOL                               is_keep,
												  XRCM_JOB_HANDLE *p_job_handle,
												  RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment,
												  RCM_ASSIGNMENT_REQUEST_STATUS *p_result);

PUBFUNC XSTATUS CRCM_UTIL_CreateAssignContStrJob(XPROGRAM_ID                         prog_id,
                                                   XPROGHANDLE                         prog_handle,
                                                   XULONG                              duration,
                                                   XRCM_JOB_HANDLE*                    p_job_handle,
                                                   RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                   RCM_ASSIGNMENT_REQUEST_STATUS*      p_result,
                                                   RCM_JOB_FAIL_REASON_INFO*         p_info);
PUBFUNC XSTATUS CRCM_UTIL_CreateAssignTranscodeJob(XPROGRAM_ID                         prog_id,
                                                   XPROGHANDLE                         prog_handle,
                                                   XULONG                              	transcode_state,
                                                   XRCM_JOB_HANDLE*                    p_job_handle,
                                                   RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_assignment,
                                                   RCM_ASSIGNMENT_REQUEST_STATUS*      p_result,
                                                   RCM_JOB_FAIL_REASON_INFO*         p_info);

PUBFUNC void      CRCM_UTIL_CreateAssignRecordedJob(XPROGRAM_ID                         prog_id,
													XPROGHANDLE prog_handle,
													SERVICE_ID  service_id,
													XULONG start_time,
													XULONG duration,
													XUCHAR record_state,
													XBOOL  temp,
													XRCM_JOB_HANDLE *p_job_handle,
													RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment,
													RCM_ASSIGNMENT_REQUEST_STATUS *p_result);

PUBFUNC XSTATUS   CRCM_UTIL_CreateRecordingJob(XPROGRAM_ID       prog_id,
										XPROGHANDLE			prog_handle,
										SERVICE_ID  		service_id,
										XULONG				start_time,
										XULONG				duration,
										XULONG				record_state,
										XBOOL				is_temp,
										XBOOL				is_keep,
										XRCM_JOB_HANDLE		*p_job_handle);

PUBFUNC XSTATUS   CRCM_UTIL_CreateContStrJob(XPROGRAM_ID prog_id, XPROGHANDLE prog_handle, XULONG duration, XRCM_JOB_HANDLE* p_job_handle);

PUBFUNC void      RCM_TEST_BASIC_Create_Cdl_Job(_in_ XPROGRAM_ID        prog_id,
                                                _in_ XPROGHANDLE        prog_handle,
                                                _in_ XULONG             expectedSize,
                                                _in_ XBOOL              is_temp,
                                                _out_ XRCM_JOB_HANDLE*  p_job_handle);

PUBFUNC void      RCM_TEST_BASIC_Set_Quota_Sizes(_in_ XQUOTA_PART_HANDLE part,
                                                 _in_ XULONG             maxSizeInKB,
                                                 _in_ XULONG             freeSizeInKB,
                                                 _in_ XULONG             warningLimit,
                                                 _in_ XULONG             freeSizeInSec);

PUBFUNC void      CRCM_UTIL_GetConflictHandle(int decoder_id, int service_id, int live_type, XRCM_CONFLICT_HANDLE* conflictHandle, XBOOL* bIsExist);

PUBFUNC void      CRCM_UTIL_CheckConflictQueries(XRCM_CONFLICT_HANDLE conflict_handle);

PUBFUNC XSTATUS   RCM_TEST_BASIC_Check_DBC_Reservation(XPROGRAM_ID prog_id, XRCM_CONFLICT_HANDLE* p_conflict_hadnle, XBOOL* p_is_exist);

PUBFUNC XSTATUS RCM_CreateRbJob(XPROGRAM_ID			prog_id,
								XPROGHANDLE			prog_handle,
								SERVICE_ID  		service_id,
								XULONG				start_time,
								XULONG				duration,
								XULONG				record_state,
								XBOOL				is_temp,
								XBOOL				is_keep,
								XRCM_JOB_HANDLE		*p_job_handle);

PUBFUNC XSTATUS   CRCM_UTIL_GetAffectingJobs(XRCM_CONFLICT_HANDLE conflict_handle, XRCM_JOB_HANDLE* job_handle_array, XUSHORT* job_handle_size);
PUBFUNC XSTATUS   CRCM_UTIL_GetDependantJobs(XRCM_CONFLICT_HANDLE conflict_handle,
                                             XRCM_JOB_HANDLE      monitored_hndl,
                                             XRCM_JOB_HANDLE*     job_handle_array,
                                             XUSHORT*             job_handle_size);
PUBFUNC XSTATUS   CRCM_UTIL_GetMonitoredJobs(XRCM_CONFLICT_HANDLE conflict_handle, XRCM_JOB_HANDLE* job_handle_array, XUSHORT* job_handle_size);
PUBFUNC XSTATUS   CRCM_UTIL_GetInitiatingJobs(XRCM_CONFLICT_HANDLE conflict_handle, XRCM_JOB_HANDLE* job_handle_array, XUSHORT* job_handle_size);

XSTATUS           RCM_TEST_SetRemainingProgramSize(_in_ XPROGHANDLE prog_handle, _in_ XCATALOG_PROP prop_num, _in_ XULONG val);

PUBFUNC XSTATUS   RCM_Check_TIC(XPROGRAM_ID prog_id, XRCM_CONFLICT_HANDLE* p_conflict_hadnle, XBOOL* p_is_exist);

PUBFUNC XSTATUS   RCM_RESOLVE_TIC_CONFLICT(XRCM_CONFLICT_HANDLE conflict_hadnle, XRCM_JOB_HANDLE job_for_resolution);

PUBFUNC XSTATUS   RCM_Check_TBC(XPROGRAM_ID prog_id, XRCM_CONFLICT_HANDLE* p_conflict_hadnle, XBOOL* p_is_exist);

PUBFUNC XSTATUS RCM_RESOLVE_TBC_CONFLICT(  XRCM_CONFLICT_HANDLE	conflict_hadnle );

#endif /* RCM_TEST_BASIC_STEPS_H */

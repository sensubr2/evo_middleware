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
#include "rcm_test_common.h"
#include "rcm_test_basic_steps.h"
#include "rcm_test_description.h"
#include "rcm_proj_defs.h"
#include "recording_job.h"

/*****************************************************************************\
  \Definitions
  
\*****************************************************************************/
#define MAX_CONFLICT_HANDLES     10
#define MAX_NON_CONFLICT_HANDLES 1

typedef struct _JOB_HANDLE_INFO
{
     XRCM_JOB_HANDLE job_handle[MAX_CONFLICT_HANDLES];
     XUSHORT         no_jobs;   
     XUSHORT         no_jobs_resolve;
}JOB_HANDLE_INFO;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void         RCM_TEST_TBC_TwoRecordingNoConflict(void);
PUBFUNC void         RCM_TEST_TBC_ThreeRecordingWithConflict(void);
PUBFUNC void         RCM_TEST_TBC_ThreeRecordingWithConflictAndResolve(void);

PUBFUNC void 		 RCM_TEST_TBC_1S1O_O_Booking(void);
PUBFUNC void 		 RCM_TEST_TBC_1O_O_Booking(void);
PUBFUNC void 		 RCM_TEST_TBC_2S_O_Booking (void);
PUBFUNC void 		 RCM_TEST_TBC_1S1O_S_Booking (void);
PUBFUNC void         RCM_TEST_TBC_1O1S_O_Booking(void);
PUBFUNC void         RCM_TEST_TBC_1O1S_S_Booking(void);


PUBFUNC void 		 RCM_TEST_TBC_3SR_1JobNotInResolution(void);
PUBFUNC void         RCM_TEST_TBC_FiveRecordingWithConflictAndResolve(void);
PUBFUNC void         RCM_TEST_TBC_B2BReecordingsWithConflictAndResolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_1S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_1T_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_3S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_3T_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_3T_B2B_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_1SR_2T1S_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_1SR_3S_B2B_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_1SR_3S_S_2Jobs_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_1S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_1T_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_1T1S_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_3T1S_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_1T_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_2SR_3T_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_2SR_2S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_1T_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_1T2S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_3T2S_T_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_1T1S_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_3SR_3T1S_S_Booking_No_Conflict(void);
PUBFUNC void         RCM_TEST_TBC_3SR_5S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_4S2T_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_2SR_2S_S_Booking_Conflict_Resolve(void);
PUBFUNC void         RCM_TEST_TBC_3SR_4S2O_S_Booking_Conflict_Resolve();
PUBFUNC void         RCM_TEST_TBC_4SR_4S_S_Booking_Conflict_Resolve();
PUBFUNC void         RCM_TEST_TBC_4SR_3S_S_Booking_Conflict_Resolve();




static XSTATUS       RCM_TEST_TBC_INTL_CheckTBC(XPROGRAM_ID prog_id, XRCM_CONFLICT_HANDLE* p_conflict_hadnle, XBOOL* p_is_exist);
static XSTATUS RCM_TEST_TBC_INTL_ResolveTBC(XRCM_CONFLICT_HANDLE conflict_handle,JOB_HANDLE_INFO job_handle_info);


extern XCLIENT_ID    g_crcm_epg_client_id; /*defined in basic_tests.c */

XRCM_JOB_HANDLE      job_handle[5];
XRCM_JOB_HANDLE      gConflict_handle[MAX_CONFLICT_HANDLES];
XRCM_JOB_HANDLE      non_conflict_handle[MAX_NON_CONFLICT_HANDLES];

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo   TBC_TestArray[] =
{

#if	(MAX_TUNERS == 2)
   { RCM_TBC_TEST_1, RCM_TEST_TBC_TwoRecordingNoConflict },
   { RCM_TBC_TEST_2, RCM_TEST_TBC_ThreeRecordingWithConflict },
   { RCM_TBC_TEST_3, RCM_TEST_TBC_ThreeRecordingWithConflictAndResolve },
   { RCM_TBC_TEST_4, RCM_TEST_TBC_3SR_1JobNotInResolution },
   { RCM_TBC_TEST_5, RCM_TEST_TBC_FiveRecordingWithConflictAndResolve },
   { RCM_TBC_TEST_9, RCM_TEST_TBC_B2BReecordingsWithConflictAndResolve },

#elif (MAX_TUNERS == 3)

   { RCM_TBC_TEST_6, RCM_TEST_TBC_1S1O_O_Booking },
   { RCM_TBC_TEST_7, RCM_TEST_TBC_1O_O_Booking },
  
   { RCM_TBC_TEST_8, RCM_TEST_TBC_2S_O_Booking },
   { RCM_TBC_TEST_9, RCM_TEST_TBC_1S1O_S_Booking },
   { RCM_TBC_TEST_34, RCM_TEST_TBC_1O1S_O_Booking },
   { RCM_TBC_TEST_35, RCM_TEST_TBC_1O1S_S_Booking },

   { RCM_TBC_TEST_36, RCM_TEST_TBC_3SR_4S2O_S_Booking_Conflict_Resolve },
 
   { RCM_TBC_TEST_10, RCM_TEST_TBC_1SR_1S_S_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_11, RCM_TEST_TBC_1SR_1T_T_Booking_Conflict_Resolve },
 
   { RCM_TBC_TEST_12, RCM_TEST_TBC_1SR_3S_S_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_13, RCM_TEST_TBC_1SR_3T_T_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_14, RCM_TEST_TBC_1SR_3T_B2B_S_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_15, RCM_TEST_TBC_1SR_2T1S_S_Booking_No_Conflict },
   { RCM_TBC_TEST_16, RCM_TEST_TBC_1SR_3S_B2B_S_Booking_No_Conflict },

   { RCM_TBC_TEST_17, RCM_TEST_TBC_2SR_1S_S_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_18, RCM_TEST_TBC_2SR_1T_T_Booking_Conflict_Resolve },

   { RCM_TBC_TEST_19, RCM_TEST_TBC_2SR_1T1S_T_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_20, RCM_TEST_TBC_2SR_3T1S_T_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_21, RCM_TEST_TBC_2SR_1T_S_Booking_No_Conflict },
   { RCM_TBC_TEST_22, RCM_TEST_TBC_2SR_3T_S_Booking_No_Conflict },

   { RCM_TBC_TEST_23, RCM_TEST_TBC_2SR_2S_S_Booking_Conflict_Resolve},

   { RCM_TBC_TEST_24, RCM_TEST_TBC_3SR_1T_T_Booking_Conflict_Resolve},
 
   { RCM_TBC_TEST_25, RCM_TEST_TBC_3SR_1T2S_S_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_26, RCM_TEST_TBC_3SR_3T2S_T_Booking_Conflict_Resolve },
   { RCM_TBC_TEST_27, RCM_TEST_TBC_3SR_1T1S_S_Booking_No_Conflict },
   { RCM_TBC_TEST_28, RCM_TEST_TBC_3SR_3T1S_S_Booking_No_Conflict },

   { RCM_TBC_TEST_29, RCM_TEST_TBC_3SR_5S_S_Booking_Conflict_Resolve },   

   { RCM_TBC_TEST_31, RCM_TEST_TBC_3SR_4S2T_S_Booking_Conflict_Resolve }, 

   { RCM_TBC_TEST_32, RCM_TEST_TBC_2SR_2S_S_Booking_Conflict_Resolve }, 

   { RCM_TBC_TEST_33, RCM_TEST_TBC_1SR_3S_S_2Jobs_Booking_Conflict_Resolve },

#elif (MAX_TUNERS == 4)
   { RCM_TBC_TEST_34, RCM_TEST_TBC_4SR_4S_S_Booking_Conflict_Resolve},
    { RCM_TBC_TEST_35,RCM_TEST_TBC_4SR_3S_S_Booking_Conflict_Resolve},

#endif

   CU_TEST_INFO_NULL
};

static CU_SuiteInfo  TBC_TestSuite[] =
{
   { "[3.0] Tune booking conflict tests", RCM_TEST_NULL, RCM_TEST_NULL, TBC_TestArray },
   CU_SUITE_INFO_NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_TunerBookConflict(void)
{
   CU_register_suites(TBC_TestSuite);
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_TwoRecordingNoConflict(void)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
   CRCM_UTIL_Init();

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_2, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XFALSE);
   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_ThreeRecordingWithConflict(void)
{

   XSTATUS              stat = X_OK;
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XRCM_CONFLICT_TYPE   conflict_type;
   XBOOL                resolved;

   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
   CRCM_UTIL_Init();

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 2, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 3, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   //stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
   RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_3, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(is_exist == XTRUE && conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_BOOKING);

      XRCM_IsResolved(conflict_handle, &resolved);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
   }

   CRCM_UTIL_Term();
}





/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_ThreeRecordingWithConflictAndResolve(void)
{
    XSTATUS              stat = X_OK;
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XRCM_CONFLICT_TYPE   conflict_type;
    XBOOL                resolved;
    JOB_HANDLE_INFO      job_handle_info;
    
    
    XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
    
    CRCM_UTIL_Init();
    
    stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;
    
    stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[1] = job_handle;
    job_handle_info.no_jobs = 2;
    job_handle_info.no_jobs_resolve = 1;
    
    stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_3, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XTRUE);
    CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    if(is_exist == XTRUE && conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
    {
       XRCM_GetConflictType(conflict_handle, &conflict_type);
    
       CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_BOOKING);
    
       stat = RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
       XRCM_IsResolved(conflict_handle, &resolved);
    
       CU_ASSERT(resolved == XTRUE);
    
       XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    }
    
    CRCM_UTIL_Term();
}
/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_FiveRecordingWithConflictAndResolve(void)
{

   XSTATUS              stat = X_OK;
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XRCM_CONFLICT_TYPE   conflict_type;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;



   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);

   CRCM_UTIL_Init();

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1]  = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[3] = job_handle;
   job_handle_info.no_jobs = 4;
   job_handle_info.no_jobs_resolve = 3;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(is_exist == XTRUE && conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_BOOKING);

      stat = RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

      XRCM_IsResolved(conflict_handle, &resolved);

      CU_ASSERT(resolved == XTRUE);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
   }

   CRCM_UTIL_Term();
}

/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_B2BReecordingsWithConflictAndResolve(void)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XRCM_CONFLICT_TYPE   conflict_type;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;



   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);

   CRCM_UTIL_Init();

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 101, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 201, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 301, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[3] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 401, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[4] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_7, CRCM_PROG_HNDL_7, CRCM_SERVICE_ID_7, 501, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[5] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_8, CRCM_PROG_HNDL_8, CRCM_SERVICE_ID_8, 601, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[6] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_9, CRCM_PROG_HNDL_9, CRCM_SERVICE_ID_9, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[7] = job_handle;
   job_handle_info.no_jobs = 8;

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_10, CRCM_PROG_HNDL_10, CRCM_SERVICE_ID_10, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   job_handle_info.no_jobs_resolve = 1;


   RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_10, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(is_exist == XTRUE && conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_BOOKING);

      stat = RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

      XRCM_IsResolved(conflict_handle, &resolved);

      CU_ASSERT(resolved == XTRUE);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
   }

   CRCM_UTIL_Term();

}

/*===========================================================================*/
PUBFUNC void RCM_TEST_TBC_3SR_1JobNotInResolution(void)
{
   XSTATUS              stat = X_OK;
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XRCM_CONFLICT_TYPE   conflict_type;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;


   XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

   CRCM_UTIL_Init();

   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 401, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.no_jobs = 2;
   stat = CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   job_handle_info.no_jobs_resolve = 1;


   RCM_TEST_TBC_INTL_CheckTBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   if(is_exist == XTRUE && conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      XRCM_GetConflictType(conflict_handle, &conflict_type);

      CU_ASSERT(conflict_type == E_XRCM_TYPE_TUNER_BOOKING);

      stat = RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

      XRCM_IsResolved(conflict_handle, &resolved);

      CU_ASSERT(resolved == XTRUE);

      XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
   }

   CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TBC_1S1O_O_Booking(void)
{
   XRCM_JOB_HANDLE      job_handle;
	XRCM_CONFLICT_HANDLE conflict_handle;
	XBOOL                is_exist;
	   XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;



	/*1S1O_O*/
	is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_TBC_1O1S_O_Booking(void)
{
   XRCM_JOB_HANDLE      job_handle;
	XRCM_CONFLICT_HANDLE conflict_handle;
	XBOOL                is_exist;
	   XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;



	/*1S1O_O*/
	is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
   
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

  

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}


PUBFUNC void RCM_TEST_TBC_1S1O_S_Booking(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;



	/*1S1O_O*/
    is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

    CRCM_UTIL_Init();
    XSETUP_SetMaxSR(2);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[1] = job_handle;
    job_handle_info.no_jobs = 2;
    job_handle_info.no_jobs_resolve = 1;

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_5, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

    RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_TBC_1O1S_S_Booking(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;



	/*1S1O_O*/
    is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

    CRCM_UTIL_Init();
    XSETUP_SetMaxSR(2);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[1] = job_handle;
    job_handle_info.no_jobs = 2;
    job_handle_info.no_jobs_resolve = 1;

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_5, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

    RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}


PUBFUNC void RCM_TEST_TBC_2S_O_Booking (void)
{
   XRCM_JOB_HANDLE      job_handle;
	XRCM_CONFLICT_HANDLE conflict_handle;
	XBOOL                is_exist;
	   XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;



	/*1S1O_O*/
	is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

    XSETUP_SetMaxSR(2);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   job_handle_info.no_jobs = 2;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_101, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TBC_1O_O_Booking(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   memset(gConflict_handle, 0, sizeof(gConflict_handle));

   /*1S1O_O*/
   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;
   
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TBC_1SR_1S_S_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_2, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_1T_T_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_3S_S_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   job_handle_info.no_jobs = 3;
   job_handle_info.no_jobs_resolve = 3;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 50, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_3T_T_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;



   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   job_handle_info.no_jobs = 3;
   job_handle_info.no_jobs_resolve = 3;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_104, CRCM_PROG_HNDL_104, CRCM_SERVICE_ID_104, 50, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_104, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_3T_B2B_S_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   job_handle_info.no_jobs = 3;
   job_handle_info.no_jobs_resolve = 3;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_1, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_2T1S_S_Booking_No_Conflict(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 301, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_5, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XFALSE);
   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_1SR_3S_B2B_S_Booking_No_Conflict(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 101, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 201, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 301, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_5, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XFALSE);
   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();

}


PUBFUNC void RCM_TEST_TBC_1SR_3S_S_2Jobs_Booking_Conflict_Resolve(void)
{
    XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(1);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   job_handle_info.no_jobs = 3;
   job_handle_info.no_jobs_resolve = 3;   
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_15_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}


PUBFUNC void RCM_TEST_TBC_2SR_1S_S_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_2, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_2SR_1T_T_Booking_Conflict_Resolve(void)
{
	XRCM_JOB_HANDLE 	 job_handle1;
	XRCM_JOB_HANDLE 	 job_handle2;
	XRCM_CONFLICT_HANDLE conflict_handle;
	XBOOL				 is_exist;
        XBOOL				resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle1);
   job_handle_info.job_handle[0] = job_handle1;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle2);

   RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_2SR_1T1S_T_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   job_handle_info.no_jobs = 1;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_2SR_3T1S_T_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;


   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;
   job_handle_info.no_jobs = 3;
   job_handle_info.no_jobs_resolve = 3;

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 30, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_104, CRCM_PROG_HNDL_104, CRCM_SERVICE_ID_104, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_104, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TBC_2SR_1T_S_Booking_No_Conflict(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_2, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XFALSE);
   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_TBC_2SR_3T_S_Booking_No_Conflict(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(2);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    RCM_Check_TBC(CRCM_PROG_ID_1, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XFALSE);
   CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

   CRCM_UTIL_Term();
}
PUBFUNC void RCM_TEST_TBC_2SR_2S_S_Booking_Conflict_Resolve(void)
{
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
   XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(2);
   XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
   XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   job_handle_info.no_jobs = 2;
   job_handle_info.no_jobs_resolve = 1;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_3, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_1T_T_Booking_Conflict_Resolve(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    JOB_HANDLE_INFO      job_handle_info;
   
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(3);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;
    job_handle_info.no_jobs = 1; 
    job_handle_info.no_jobs_resolve = 1;
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    RCM_Check_TBC(CRCM_PROG_ID_102, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XTRUE);
    CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
    XRCM_IsResolved(conflict_handle, &resolved);
    
    CU_ASSERT(resolved == XTRUE);
    XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    
    CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_3SR_1T2S_S_Booking_Conflict_Resolve(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    JOB_HANDLE_INFO      job_handle_info;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(3);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[1] = job_handle;
    job_handle_info.no_jobs = 2;
    job_handle_info.no_jobs_resolve = 1;

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);    
    
    RCM_Check_TBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XTRUE);
    CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
    XRCM_IsResolved(conflict_handle, &resolved);
    
    CU_ASSERT(resolved == XTRUE);
    XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    
    CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_3T2S_T_Booking_Conflict_Resolve(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    JOB_HANDLE_INFO      job_handle_info;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(3);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[0] = job_handle;
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[1] = job_handle;
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    job_handle_info.job_handle[2] = job_handle;
    job_handle_info.no_jobs = 3;
    job_handle_info.no_jobs_resolve = 3;
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_104, CRCM_PROG_HNDL_104, CRCM_SERVICE_ID_104, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    RCM_Check_TBC(CRCM_PROG_ID_104, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XTRUE);
    CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
    XRCM_IsResolved(conflict_handle, &resolved);
    
    CU_ASSERT(resolved == XTRUE);
    XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    
    CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_1T1S_S_Booking_No_Conflict(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
 
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(3);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_10_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    RCM_Check_TBC(CRCM_PROG_ID_3, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XFALSE);
    CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_3T1S_S_Booking_No_Conflict(void)
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
    XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(3);
    XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
    XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_101, CRCM_PROG_HNDL_101, CRCM_SERVICE_ID_101, 1, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103, CRCM_PROG_HNDL_103, CRCM_SERVICE_ID_103, 201, CRCM_DURATION_2_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

    
    RCM_Check_TBC(CRCM_PROG_ID_2, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XFALSE);
    CU_ASSERT(conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);
    
    CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_5S_S_Booking_Conflict_Resolve()
{
       XRCM_JOB_HANDLE      job_handle;
       XRCM_CONFLICT_HANDLE conflict_handle;
       XBOOL                is_exist;
       XBOOL                resolved;
       JOB_HANDLE_INFO      job_handle_info;
    
       is_exist = XFALSE;
       conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
       XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
       XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
       CRCM_UTIL_Init();
    
       XSETUP_SetMaxSR(3);
       XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
       XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[0] = job_handle;
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[1] = job_handle;
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 101, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

      
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[2] = job_handle;

       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 601, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[3] = job_handle;
      
       job_handle_info.no_jobs = 4;
       job_handle_info.no_jobs_resolve = 3;
       
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
       RCM_Check_TBC(CRCM_PROG_ID_6, &conflict_handle, &is_exist);
    
       CU_ASSERT(is_exist == XTRUE);
       CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
       RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
       XRCM_IsResolved(conflict_handle, &resolved);
    
       CU_ASSERT(resolved == XTRUE);
       XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    
       CRCM_UTIL_Term();

}

PUBFUNC void RCM_TEST_TBC_3SR_4S2T_S_Booking_Conflict_Resolve()
{
       XRCM_JOB_HANDLE      job_handle;
       XRCM_CONFLICT_HANDLE conflict_handle;
       XBOOL                is_exist;
       XBOOL                resolved;
       JOB_HANDLE_INFO      job_handle_info;
    
       is_exist = XFALSE;
       conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
       XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 2);
       XMW_SetTotalFrontendsOfType(XTERRESTRIAL_FRONTEND, 1);
    
       CRCM_UTIL_Init();
    
       XSETUP_SetMaxSR(3);
       XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
       XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);
    
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 101, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 101, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

       
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[0] = job_handle;
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
       job_handle_info.job_handle[1] = job_handle;
       job_handle_info.no_jobs = 2;
       job_handle_info.no_jobs_resolve = 1;
       CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
       RCM_Check_TBC(CRCM_PROG_ID_6, &conflict_handle, &is_exist);
    
       CU_ASSERT(is_exist == XTRUE);
       CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
    
       RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);
    
       XRCM_IsResolved(conflict_handle, &resolved);
    
       CU_ASSERT(resolved == XTRUE);
       XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);
    
       CRCM_UTIL_Term();

}
PUBFUNC void RCM_TEST_TBC_3SR_4S2O_S_Booking_Conflict_Resolve()
{
	XRCM_JOB_HANDLE      job_handle;
	XRCM_CONFLICT_HANDLE conflict_handle;
	XBOOL                is_exist;
	XBOOL                resolved;
	JOB_HANDLE_INFO      job_handle_info;

	is_exist = XFALSE;
	conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
	job_handle_info.job_handle[0] = job_handle;

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_102, CRCM_PROG_HNDL_102, CRCM_SERVICE_ID_102, 1, CRCM_DURATION_1_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
	job_handle_info.job_handle[1] = job_handle;

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 101, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
	job_handle_info.job_handle[2] = job_handle;


	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
	job_handle_info.job_handle[3] = job_handle;

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 601, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
	job_handle_info.job_handle[4] = job_handle;
	job_handle_info.no_jobs = 5;
	job_handle_info.no_jobs_resolve = 4;
	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

	RCM_Check_TBC(CRCM_PROG_ID_6, &conflict_handle, &is_exist);

	CU_ASSERT(is_exist == XTRUE);
	CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

	XRCM_IsResolved(conflict_handle, &resolved);

	CU_ASSERT(resolved == XTRUE);
	XRCM_ReleaseConflictHandle (conflict_handle, g_crcm_epg_client_id);

	CRCM_UTIL_Term();
}

/*****************************************************************************/
/***********************		Private functions       ***********************/

/*****************************************************************************/
static XSTATUS RCM_TEST_TBC_INTL_CheckTBC(XPROGRAM_ID             prog_id,
                                          XRCM_CONFLICT_HANDLE*   p_conflict_hadnle,
                                          XBOOL*                  p_is_exist)
{
   XSTATUS                       stat = X_OK;
   XRCM_CONFLICT_PARAMS_HANDLE   param_bag;

   stat = XRCM_CreateConflictParams(&param_bag);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetConflictType(param_bag, E_XRCM_TYPE_TUNER_BOOKING);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_SetProgramId(param_bag, prog_id);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_GetConflictHandle(param_bag, g_crcm_epg_client_id, p_conflict_hadnle, p_is_exist);

   stat = XRCM_ReleaseConflictParams(param_bag);
   CU_ASSERT(stat == XSTATUS_OK);;

   return stat;
}

static XSTATUS RCM_TEST_TBC_INTL_ResolveTBC(XRCM_CONFLICT_HANDLE conflict_handle,JOB_HANDLE_INFO job_handle_info)
{
   XSTATUS              stat = X_OK;
   XRCM_SESSION_HANDLE  sessionHandle;
   XRCM_QUERY_HANDLE    initiatingQueryHandle;
   XRCM_QUERY_HANDLE    bookingQueryHandle;
   XRCM_JOB_HANDLE      initiatingJobHandle;
   XRCM_JOB_HANDLE      pJobHandle[MAX_CONFLICT_HANDLES];
   XRCM_JOB_SET         jobs;
   XSHORT               loop = 0;
   XSHORT               j = 0;
   XBOOL                is_resolved = XFALSE;
   XBOOL                is_job_found = XFALSE;
   XUSHORT              no_of_jobs_resolved;
   XRCM_JOB_HANDLE      temp_job_handle;

   jobs.p_jobs = pJobHandle;
   jobs.max_jobs = MAX_CONFLICT_HANDLES;

   stat = XRCM_BeginConflictSession(conflict_handle, g_crcm_epg_client_id, &sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK && sessionHandle != XRCM_SESSION_HANDLE_ILLEGAL);

   stat = XRCM_OpenQuery(conflict_handle,
                         sessionHandle,
                         E_XRCM_QUERY_TYPE_INITIATING_JOBS,
                         XTRUE,
                         &initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && initiatingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, initiatingQueryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   if(jobs.actual_num_jobs > 0)
   {
      initiatingJobHandle = jobs.p_jobs[0];
   }

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, initiatingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_OpenQuery(conflict_handle,
                         sessionHandle,
                         E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING,
                         XTRUE,
                         &bookingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK && bookingQueryHandle != XRCM_QUERY_HANDLE_ILLEGAL);

   stat = XRCM_QueryGetNextJobs(conflict_handle, sessionHandle, bookingQueryHandle, &jobs);
   CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_CloseQuery(conflict_handle, sessionHandle, bookingQueryHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   for(loop = 0; loop < jobs.actual_num_jobs; loop++)
   {
      is_job_found = XFALSE;

      for(j = 0; j < job_handle_info.no_jobs; j++)
      {
         if(jobs.p_jobs[loop] == job_handle_info.job_handle[j])
         {
            is_job_found = XTRUE;
            break;
         }
      }

      if(is_job_found != XTRUE)
      {
         printf("job not found \n");
      }

      CU_ASSERT((is_job_found == XTRUE));
   }

   for(loop = 0; loop < job_handle_info.no_jobs; loop++)
   {
     
         is_job_found = XFALSE;

         for(j = 0; j < jobs.actual_num_jobs; j++)
         {
            if(job_handle_info.job_handle[loop] == jobs.p_jobs[j])
            {
               is_job_found = XTRUE;
               break;
            }
         }

         if(is_job_found != XTRUE)
         {
            printf("job not found \n");
         }

         CU_ASSERT((is_job_found == XTRUE));
   }

   no_of_jobs_resolved = 0;

   for(loop = 0; loop < jobs.actual_num_jobs; loop++)
   {
      temp_job_handle = jobs.p_jobs[loop];
     
      stat = XRCM_AddJobToResolution(conflict_handle, sessionHandle, jobs.p_jobs[loop], 0);
      CU_ASSERT(stat == XSTATUS_OK);

   stat = XRCM_TestResolution(conflict_handle, sessionHandle, &is_resolved);
      
      no_of_jobs_resolved++;

      if(is_resolved)
      {
         break;
      }
     
   }

   CU_ASSERT(no_of_jobs_resolved == job_handle_info.no_jobs_resolve);

   CU_ASSERT(is_resolved == XTRUE);

   if(jobs.actual_num_jobs > 0)
   {
      stat = XRCM_CommitResolution(conflict_handle, sessionHandle, XTRUE, &is_resolved);
      CU_ASSERT(stat == XSTATUS_OK);
   }

   stat = XRCM_EndConflictSession(conflict_handle, g_crcm_epg_client_id, sessionHandle);
   CU_ASSERT(stat == XSTATUS_OK);

   return stat;

}

PUBFUNC void RCM_TEST_TBC_4SR_4S_S_Booking_Conflict_Resolve()
{
       
   XRCM_JOB_HANDLE      job_handle;
   XRCM_CONFLICT_HANDLE conflict_handle;
   XBOOL                is_exist;
   XBOOL                resolved;
   JOB_HANDLE_INFO      job_handle_info;

   is_exist = XFALSE;
   conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

   XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 4);

   CRCM_UTIL_Init();

   XSETUP_SetMaxSR(4);

   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[0] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[1] = job_handle;
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[2] = job_handle;

  
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
   job_handle_info.job_handle[3] = job_handle;

   job_handle_info.no_jobs = 4;
   job_handle_info.no_jobs_resolve = 1;
   
   CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_6, CRCM_PROG_HNDL_6, CRCM_SERVICE_ID_6, 1, CRCM_DURATION_30_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);

   RCM_Check_TBC(CRCM_PROG_ID_6, &conflict_handle, &is_exist);

   CU_ASSERT(is_exist == XTRUE);
   CU_ASSERT(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

   RCM_TEST_TBC_INTL_ResolveTBC(conflict_handle,job_handle_info);

   XRCM_IsResolved(conflict_handle, &resolved);

   CU_ASSERT(resolved == XTRUE);
   XRCM_ReleaseConflictHandle(conflict_handle, g_crcm_epg_client_id);

   CRCM_UTIL_Term();
   

}

PUBFUNC void RCM_TEST_TBC_4SR_3S_S_Booking_Conflict_Resolve()
{
    XRCM_JOB_HANDLE      job_handle;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XBOOL                is_exist;
    XBOOL                resolved;
    JOB_HANDLE_INFO      job_handle_info;
    
    is_exist = XFALSE;
    conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    
    XMW_SetTotalFrontendsOfType(XSATELLITE_FRONTEND, 4);
    
    CRCM_UTIL_Init();
    
    XSETUP_SetMaxSR(4);
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);

    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XFALSE, XFALSE, &job_handle);
    
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1, CRCM_DURATION_5_MIN, E_RECORD_STATE_BODY, XTRUE, XFALSE, &job_handle);
    
    
    RCM_Check_TBC(CRCM_PROG_ID_4, &conflict_handle, &is_exist);
    
    CU_ASSERT(is_exist == XFALSE);
    
    CRCM_UTIL_Term();
}




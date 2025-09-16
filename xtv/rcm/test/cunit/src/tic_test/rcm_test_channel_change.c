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


/* project include files */
/* project include files */
#include "CUnit.h"
#include "xdebug_ng.h"
#include "xporting.h"
#include "rcm.h"
#include "rcm_common.h"
#include "xtvser_used_by_rcm.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "manual_sized_xquota_test_support.h"
#include "rcm_test_common.h"
#include "rcm_test_basic_steps.h"
#include "x37_rcm.h"
#include "tdate_mtu_test_support.h"
#include "xclient_cdu_test_support.h"
#include "xtv_stubs.h"
#include "rcm_test_description.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCLIENT_ID          g_crcm_epg_client_id; /*defined in basic_tests.c */
extern RCM_CLIENT_HANDLE   g_crcm_psc_handle;    /*defined in basic_tests.c */
extern XRCM_CONFLICT_HANDLE   client_conflict_handle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void CRCM_CHANNEL_CHANGE_MainAndRec_Rec_CC(void);
PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1R1_SatR2_Resolve(void);
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_SatR2_Resolve(void);
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_SatR2_Resolve(void);
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1_TerR2_Resolve(void);
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_TerR2_Resolve ( void );
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_1SR_SatL1R1_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_1SR_SatL1R1_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_1SR_TerL1R1_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_1SR_TerL1R1_Resolve( void );


PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R2_TerR3_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R2_TerR3_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_SatR3_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_TerL1R2_SatR3_Resolve( void );

PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_TerR3_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_SatR2_TerR3_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_TerR2_Resolve( void );
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_TerL1R1_Resolve( void );



PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R1_Resolve(void);
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_TerR2_Resolve(void);


PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1(void);
PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1_SatR2( void );

PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_SL_OR1_Resolve(void);
PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_SL_SR1_Resolve(void);
PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_TL_SR1_Resolve(void);
PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_TL_SR1_Resolve(void);
PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_SL_SR1_Resolve(void);
PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_SL_OR1_Resolve(void);

PUBFUNC void RCM_TEST_ChannelChange2Sat_4SR_SatL1R1_SatR2R3R4(void);
PUBFUNC void RCM_TEST_ChannelChange2Sat_4SR_SatL1_SatR2R3R4(void);
PUBFUNC void RCM_TEST_5th_rec_in_Sat_4SR_SL_SR1R2R3_Resolve(void);

	
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestsArray_channel_change_tests[] = {

#if	( MAX_TUNERS == 3 )

	{ "a", RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_SatR2_Resolve},
	{ "b", RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R1_Resolve},
	{ "c", RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_TerR2_Resolve},
	{ "d", RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_SatR2_Resolve},
	{ "e", RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1_TerR2_Resolve},
	{ "f", RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_TerR2_Resolve},



	{ "g", RCM_TEST_ChannelChange2Sat_3T_1SR_SatL1R1_Resolve},
	{ "h", RCM_TEST_ChannelChange2Ter_3T_1SR_SatL1R1_Resolve},
    { "i", RCM_TEST_ChannelChange2Ter_3T_1SR_TerL1R1_Resolve},
    { "j", RCM_TEST_ChannelChange2Sat_3T_1SR_TerL1R1_Resolve},


    { "k", RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_Resolve},
    { "l", RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R2_TerR3_Resolve},
    { "m", RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R2_TerR3_Resolve},
    { "n", RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_Resolve},    
    { "o", RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_SatR3_Resolve},  

    { "p", RCM_TEST_ChannelChange2Sat_3T_2SR_TerL1R2_SatR3_Resolve},    

    { "q", RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_Resolve},    
    { "r", RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_TerR3_Resolve},    
    { "s", RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_SatR2_TerR3_Resolve},    
    { "t", RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_TerR2_Resolve},

    { "u", RCM_TEST_ChannelChange2Ter_3T_3SR_TerL1R1_Resolve},    

	{ "v", RCM_TEST_3rd_rec_in_Sat_2SR_SL_OR1_Resolve },
	{ "w", RCM_TEST_3rd_rec_in_Ter_2SR_SL_SR1_Resolve },

	{ "x", RCM_TEST_3rd_rec_in_Ter_2SR_TL_SR1_Resolve },
	{ "y", RCM_TEST_3rd_rec_in_Sat_2SR_TL_SR1_Resolve },
	{ "z", RCM_TEST_3rd_rec_in_Sat_2SR_SL_SR1_Resolve },
	{ "aa",RCM_TEST_3rd_rec_in_Ter_2SR_SL_OR1_Resolve },
			        		
#elif ( MAX_TUNERS == 2 )
	//{ "g", RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1 },
	//{ "h", RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1_SatR2 },
	{ "i", RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1R1_SatR2_Resolve},
#elif ( MAX_TUNERS == 4 )
{ "4SR a", RCM_TEST_ChannelChange2Sat_4SR_SatL1R1_SatR2R3R4},
{ "4SR b", RCM_TEST_ChannelChange2Sat_4SR_SatL1_SatR2R3R4},
{ "4SR c", RCM_TEST_5th_rec_in_Sat_4SR_SL_SR1R2R3_Resolve},
#endif

	CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
  { "[3] Channel change tests",		RCM_TEST_NULL,     RCM_TEST_NULL,   TestsArray_channel_change_tests},
  CU_SUITE_INFO_NULL
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void RCM_TEST_AddSuite_channel_change(void)
{
	CU_register_suites(SuitesArray);
}
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_1SR_SatL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(1);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}


		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_2, CRCM_SERVICE_ID_2, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_1SR_SatL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;
	
	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;


    XBOOL bIsExist;
    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(1);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Create Second recording on other channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;



		RCM_Check_TIC(CRCM_PROG_ID_101, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}



		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_101, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101, CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_1SR_TerL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(1);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Create Second recording on other channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);


	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		

	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_1SR_TerL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(1);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Create Second recording on other channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


		RCM_Check_TIC(CRCM_PROG_ID_1, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);


	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}


		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_1, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}

PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_2,CRCM_SERVICE_ID_2, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
    
}

/*failed not showing the conflict*/
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R2_TerR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    RCM_JOB *p_job;
    RCM_JOB_INFO job_info;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
		XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


        {
            JOBS_GetJobByHandle(job_handle2, &p_job );
            JOB_GetInfo( p_job, &job_info);
        }
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

        {
            JOBS_GetJobByHandle(job_handle2, &p_job );
            JOB_GetInfo( p_job, &job_info);
        }

		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);
	if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
		

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_2,CRCM_SERVICE_ID_2, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R2_TerR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	
    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		
	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}


		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	
    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;
	

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}
PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R2_SatR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

		XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
                    &job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_102,CRCM_PROG_HNDL_102,CRCM_SERVICE_ID_102,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;
	

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1,CRCM_PROG_HNDL_1,CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);


		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}
PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_TerL1R2_SatR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(2);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 1);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1,CRCM_PROG_HNDL_1,CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		affecting_job_handle_array[0] = job_handle2;
		affecting_num_of_jobs++;


		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_2, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_2,CRCM_SERVICE_ID_2, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}

PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(3);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);
	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}

PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_3SR_SatL1R1_SatR2_TerR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
  	XRCM_JOB_HANDLE 					job_handle4;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
		XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(3);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);
		affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);
		affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;


		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle4,&job_assignment, &result);
		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
	

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}

PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_SatR2_TerR3_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
   	XRCM_JOB_HANDLE 					job_handle4;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	
    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(3);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle4,&job_assignment, &result);
		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		affecting_job_handle_array[0] = job_handle4;
		affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);
		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
	

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle4);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle4 );
		CRCM_UTIL_ReleaseTuner ( job_handle4 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}

}

PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_SatL1R1_TerR2_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(3);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++;

		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);


		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
	
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle3);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle3 );
		CRCM_UTIL_ReleaseTuner ( job_handle3 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}

PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_3SR_TerL1R1_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
   	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

    XRCM_CONFLICT_HANDLE conflictHadnle;

    XBOOL bIsExist;
		XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;

    if ( MAX_TUNERS == 3 )
    {
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

        XSETUP_SetMaxSR(3);
        XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
        XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);


		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create recording on same channel */
        CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
                    &job_handle2,&job_assignment, &result);
        CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
        CU_ASSERT(2 == job_assignment.num_assignments);


	affecting_job_handle_array[0] = job_handle2;
	affecting_num_of_jobs++;


		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		if(conflictHadnle != XRCM_CONFLICT_HANDLE_ILLEGAL)
		{
			XRCM_JOB_HANDLE  job_handle_array[5];
			XUSHORT num_of_jobs = 5;
			XUSHORT i;
			XUSHORT j;
			XBOOL	bJob_found = XFALSE;
			
			CRCM_UTIL_GetAffectingJobs (conflictHadnle, job_handle_array, &num_of_jobs);
			CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

			for(i=0;i<affecting_num_of_jobs;i++)
			{
				bJob_found = XFALSE;
				
				for(j=0;j<num_of_jobs;j++)
				{
					if(job_handle_array[j] == affecting_job_handle_array[i])
					{
						bJob_found = XTRUE;
						break;
					}
				}
				CU_ASSERT(bJob_found == XTRUE);
			}
		}
	
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_102, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_102,CRCM_SERVICE_ID_102, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}


PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_TerR2_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
	XRCM_JOB_HANDLE 					job_handle3;
	XRCM_JOB_HANDLE 					job_handle4;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Start Recording on live channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		/* Create Second recording on other channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle3);

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_103,CRCM_SERVICE_ID_103, /* channel */ XTRUE,
			&job_handle4,&job_assignment, &result);
		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}



PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1_TerR2_Resolve ( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
	XRCM_JOB_HANDLE 					job_handle3;
	XRCM_JOB_HANDLE 					job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Create Second recording on other channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_102,CRCM_PROG_HNDL_102,CRCM_SERVICE_ID_102,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_102, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in 102 */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_103,CRCM_SERVICE_ID_103, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}


PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_SatL1R1_SatR2_Resolve (void)
{
	XRCM_JOB_HANDLE 					job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Start Recording on live channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		/* Create Second recording on other channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle);

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_103,CRCM_SERVICE_ID_103, /* channel */ XTRUE,
			&job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}



/*===========================================================================*/

PUBFUNC void RCM_TEST_ChannelChange2Ter_3T_2SR_TerL1R1_Resolve (void)
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle2;
	XRCM_JOB_HANDLE 					job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_INFO                     p_info;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Start Recording on live channel */
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_101, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in live */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_103, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);

		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_103,CRCM_SERVICE_ID_103, /* channel */ XTRUE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();
	}
}


PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_SatR2_Resolve(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

	/* Create Live job */
	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(1 == job_assignment.num_assignments);


	/* Start Recording on live channel */

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

	/* Create Second recording on other channel */

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


	RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
	CU_ASSERT(XTRUE==bIsExist);

	/* Resolve the Conflict */
	RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in live */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );


	/* Is Conflict resolved ? */
	RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
	CU_ASSERT(XFALSE==bIsExist);


	/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
			&job_handle4,&job_assignment, &result);
		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}

PUBFUNC void RCM_TEST_ChannelChange2Sat_3T_2SR_SatL1R1_TerR2_Resolve(void)
{
	XRCM_JOB_HANDLE						job_handle1;
  	XRCM_JOB_HANDLE						job_handle2;
   	XRCM_JOB_HANDLE						job_handle3;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 3 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
		XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

		CRCM_UTIL_Init();

		XSETUP_SetMaxSR (2);

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Start Recording on live channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		/* Create Second recording on other channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);


		/* Change Channel now */
	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
	CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();

	}
}


/*===========================================================================*/
PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1R1_SatR2_Resolve(void)
{
	XRCM_JOB_HANDLE						job_handle1;
	XRCM_JOB_HANDLE						job_handle2;
	XRCM_JOB_HANDLE						job_handle3;
	XRCM_JOB_HANDLE						job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 2 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

		CRCM_UTIL_Init();

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Start Recording on live channel */

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle2,&job_assignment, &result);
		CU_ASSERT(job_handle2 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		/* Create Second recording on other channel */
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);


		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle2);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in live */
		CRCM_UTIL_BeginReleaseResource ( job_handle2 );
		CRCM_UTIL_ReleaseTuner ( job_handle2 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);

		/* Change Channel now */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
                    &job_handle4,&job_assignment, &result);

		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_Term();
	}
}

PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1_SatR2( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle3;
	XRCM_JOB_HANDLE 					job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 2 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

		CRCM_UTIL_Init();

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create Second recording on other channel */
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_3, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );

		/* Change Channel now */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_3,CRCM_SERVICE_ID_3, /* channel */ XTRUE,
			&job_handle4,&job_assignment, &result);
		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

	CRCM_UTIL_Term();
	}
}


PUBFUNC void RCM_TEST_ChannelChange2Sat_2T_2SR_SatL1(void)
{
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;

	if ( MAX_TUNERS == 2 )
	{
	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );

	CRCM_UTIL_Init();

	/* Create Live job */
	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(1 == job_assignment.num_assignments);

	/* Create Live job */
	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle,&job_assignment, &result);
	CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create Live job */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
                    &job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create Live job */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
                    &job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		/* Create Live job */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
                    &job_handle,&job_assignment, &result);
		CU_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


	CRCM_UTIL_Term();
	}
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/





/*
|----------------------M+R1--------------------|
|----------------------R2----------------------|
                 |----------CC-----------------|
*/
PRVFUNC void CRCM_CHANNEL_CHANGE_MainAndRec_Rec_CC(void)
{
   XRCM_JOB_HANDLE                  job_handle1;
   XRCM_JOB_HANDLE                  job_handle2;
   XRCM_JOB_HANDLE                  job_handle3;

   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
   RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

   RCM_ASSIGNMENT_REQUEST_STATUS    result1;
   RCM_ASSIGNMENT_REQUEST_STATUS    result2;
   RCM_ASSIGNMENT_REQUEST_STATUS    result3;

   XRCM_CONFLICT_HANDLE             conflictHandle;
   XBOOL                            bIsExist;

   CRCM_UTIL_Init();

   /*Create a Live Job in service 1*/
   CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1, CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

   /*Create a recording job in Live service*/
   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1, 10, CRCM_DURATION_5_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle2, &job_assignment2, &result2);

   /*Create a BG recording on another service*/
   CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2, 10, CRCM_DURATION_5_MIN, E_RECORD_STATE_PRE_TUNE, XFALSE, XFALSE, &job_handle3, &job_assignment3, &result3);

   /*Check for the Channel change conflict*/
   CRCM_UTIL_GetConflictHandle(CRCM_DECODER_ID_1, CRCM_SERVICE_ID_3, &conflictHandle, &bIsExist);
   CU_ASSERT(XTRUE == bIsExist);
   CU_ASSERT(XRCM_CONFLICT_HANDLE_ILLEGAL != conflictHandle);

   if(conflictHandle != XRCM_CONFLICT_HANDLE_ILLEGAL)
   {
      CRCM_UTIL_CheckConflictQueries(conflictHandle);
   }

   CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_SL_OR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;
	XRCM_JOB_HANDLE			job_handle4;
	XRCM_JOB_HANDLE			job_handle5;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	

	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_101,CRCM_PROG_HNDL_101,CRCM_SERVICE_ID_101,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);
	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++; 

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++; 
	
	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle4);
	affecting_job_handle_array[2] = job_handle4;
	affecting_num_of_jobs++; 

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_104,CRCM_PROG_HNDL_104,CRCM_SERVICE_ID_104, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle5);
	affecting_job_handle_array[3] = job_handle5;
	affecting_num_of_jobs++; 
	
	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_104, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);
	
	//RCM_RESOLVE_TIC_CONFLICT(client_conflict_handle ,job_handle4);

	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}
	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_SL_SR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;


	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);
	
	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++; 


	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103,CRCM_PROG_HNDL_103,CRCM_SERVICE_ID_103, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);

	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++; 

	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_103, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}
	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_TL_SR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;
	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	

	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);
	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++; 

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_103,CRCM_PROG_HNDL_103,CRCM_SERVICE_ID_103, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;
	
	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
	affecting_job_handle_array[2] = job_handle3;
	affecting_num_of_jobs++;

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
	affecting_job_handle_array[3] = job_handle3;
	affecting_num_of_jobs++;

	
	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_103, E_XCATALOG_PROP_KEEP, XFALSE);
	/*to conclude that our logic is correct , need to get confirmation from engine that 
	what is the initiating job considered*/

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}
	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_TL_SR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;
	

	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_101,CRCM_SERVICE_ID_101, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);

	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++;


	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);

	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;

	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
	
	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}

	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Sat_2SR_SL_SR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[5];
	XUSHORT 			affecting_num_of_jobs = 0;


	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);
	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++;


	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;

	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_4, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}

	
	CRCM_UTIL_Term();
}

PUBFUNC void RCM_TEST_3rd_rec_in_Ter_2SR_SL_OR1_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;
	
	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 2 );
	XMW_SetTotalFrontendsOfType ( XTERRESTRIAL_FRONTEND, 1 );

	CRCM_UTIL_Init();

	XSETUP_SetMaxSR(2);
	XSETUP_SetMaxSRforFrontEnd(XSATELLITE_FRONTEND, 2);
	XSETUP_SetMaxSRforFrontEnd(XTERRESTRIAL_FRONTEND, 1);

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_102,CRCM_PROG_HNDL_102,CRCM_SERVICE_ID_102,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);

	CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_104,CRCM_PROG_HNDL_104,CRCM_SERVICE_ID_104, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);

	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_104, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL);

	CRCM_UTIL_Term();
}


PUBFUNC void RCM_TEST_ChannelChange2Sat_4SR_SatL1R1_SatR2R3R4( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle3;
	XRCM_JOB_HANDLE 					job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 4 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 4 );

		CRCM_UTIL_Init();

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_1, CRCM_PROG_HNDL_1, CRCM_SERVICE_ID_1,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle4,&job_assignment, &result);

		/* Create Second recording on other channel */
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);

        
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
        
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);

        
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_5, &conflictHadnle, &bIsExist);
		CU_ASSERT(XTRUE==bIsExist);

		/* Release resource for live job and destroy the job */
		/* Resolve the Conflict */
		RCM_RESOLVE_TIC_CONFLICT(conflictHadnle,job_handle4);

		/* Need to update the below property for the recording that is stopped */
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
		MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_1, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);

		/* Release resource assigned to recording job in live */
		CRCM_UTIL_BeginReleaseResource ( job_handle4 );
		CRCM_UTIL_ReleaseTuner ( job_handle4 );

		/* Release resource for live job and destroy the job */
		CRCM_UTIL_BeginReleaseResource ( job_handle1 );
		CRCM_UTIL_ReleaseTuner ( job_handle1 );
		RCM_DestroyJob ( job_handle1 );

		/* Is Conflict resolved ? */
		RCM_Check_TIC(CRCM_PROG_ID_5, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);

		/* Change Channel now */
        CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_5,CRCM_PROG_ID_5, /* channel */ XTRUE,
                    &job_handle4,&job_assignment, &result);

		CU_ASSERT(job_handle4 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);

	CRCM_UTIL_Term();
	}
}


PUBFUNC void RCM_TEST_ChannelChange2Sat_4SR_SatL1_SatR2R3R4( void )
{
	XRCM_JOB_HANDLE 					job_handle1;
	XRCM_JOB_HANDLE 					job_handle3;
	XRCM_JOB_HANDLE 					job_handle4;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	job_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	XRCM_CONFLICT_HANDLE conflictHadnle;

	XBOOL bIsExist;

	if ( MAX_TUNERS == 4 )
	{
		XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 4 );

		CRCM_UTIL_Init();

		/* Create Live job */
		CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1,CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, /* channel */ XTRUE,
			&job_handle1,&job_assignment, &result);
		CU_ASSERT(job_handle1 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(1 == job_assignment.num_assignments);


		/* Create Second recording on other channel */
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);

        
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);
        
		CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4,10,CRCM_DURATION_5_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,
			&job_handle3,&job_assignment, &result);

        
		CU_ASSERT(job_handle3 != XRCM_JOB_HANDLE_ILLEGAL);
		CU_ASSERT(2 == job_assignment.num_assignments);

		RCM_Check_TIC(CRCM_PROG_ID_5, &conflictHadnle, &bIsExist);
		CU_ASSERT(XFALSE==bIsExist);

	CRCM_UTIL_Term();
	}
}



PUBFUNC void RCM_TEST_5th_rec_in_Sat_4SR_SL_SR1R2R3_Resolve(void)
{
	XRCM_JOB_HANDLE			job_handle1;
	XRCM_JOB_HANDLE			job_handle2;
	XRCM_JOB_HANDLE			job_handle3;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment1;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment2;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment3;

	RCM_ASSIGNMENT_REQUEST_STATUS    result1;
	RCM_ASSIGNMENT_REQUEST_STATUS    result2;

	XRCM_JOB_HANDLE 	 affecting_job_handle_array[10];
	XUSHORT 			affecting_num_of_jobs = 0;


	client_conflict_handle = 0;

	XMW_SetTotalFrontendsOfType ( XSATELLITE_FRONTEND, 4 );

	CRCM_UTIL_Init();

	TIME_MTU_SetClock(540);

	CRCM_UTIL_CreateAssignLiveJob(CRCM_DECODER_ID_1, CRCM_PROG_ID_1,CRCM_SERVICE_ID_1, XTRUE, &job_handle1, &job_assignment1, &result1);

	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_2, CRCM_PROG_HNDL_2, CRCM_SERVICE_ID_2,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);
	affecting_job_handle_array[0] = job_handle3;
	affecting_num_of_jobs++;


	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_3, CRCM_PROG_HNDL_3, CRCM_SERVICE_ID_3,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);

	affecting_job_handle_array[1] = job_handle3;
	affecting_num_of_jobs++;

    
	CRCM_UTIL_CreateAssignRecordingJob(CRCM_PROG_ID_4, CRCM_PROG_HNDL_4, CRCM_SERVICE_ID_4,600,CRCM_DURATION_30_MIN,E_RECORD_STATE_BODY,XFALSE,XFALSE,&job_handle3,&job_assignment1, &result1);

	affecting_job_handle_array[2] = job_handle3;	
    affecting_num_of_jobs++;
    
    CRCM_UTIL_CreateRecordingJob(CRCM_PROG_ID_5, CRCM_PROG_HNDL_5, CRCM_SERVICE_ID_5, 1500, CRCM_DURATION_15_MIN, E_RECORD_STATE_UNDEF, XFALSE, XFALSE, &job_handle3);
    affecting_job_handle_array[3] = job_handle3;
    affecting_num_of_jobs++;


	MY_XCATALOG_SetPropNumber_UpdateJob(CRCM_PROG_HNDL_5, E_XCATALOG_PROP_KEEP, XFALSE);

	TIME_MTU_SetClock(1440);

	CU_ASSERT(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);

	if(client_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XRCM_JOB_HANDLE  job_handle_array[5];
		XUSHORT num_of_jobs = 5;
		XUSHORT i;
		XUSHORT j;
		XBOOL	bJob_found = XFALSE;
		
		CRCM_UTIL_GetAffectingJobs (client_conflict_handle, job_handle_array, &num_of_jobs);
		CU_ASSERT(num_of_jobs == affecting_num_of_jobs);

		for(i=0;i<affecting_num_of_jobs;i++)
		{
			bJob_found = XFALSE;
			
			for(j=0;j<num_of_jobs;j++)
			{
				if(job_handle_array[j] == affecting_job_handle_array[i])
				{
					bJob_found = XTRUE;
					break;
				}
			}
			CU_ASSERT(bJob_found == XTRUE);
		}
	}

	
	CRCM_UTIL_Term();
}


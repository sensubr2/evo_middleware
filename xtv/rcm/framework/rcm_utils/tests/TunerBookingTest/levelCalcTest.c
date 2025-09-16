/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  Tests tuner booking conflict refresh and retest sceanrios.


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>

/* project include files */
#include "xtvtypes.h"
#include "rcm.h"
#include "jobs_api.h"
#include "job.h"
#include "xdebug.h"
#include "recording_job.h"
#include "..\xtvser_stubs\xcatalog_stubs.h"



/*****************************************************************************\
\Constants
\*****************************************************************************/
#define MAX_LINE_SIZE				(100)


/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(500, "main");


/*****************************************************************************\
\Variables
\*****************************************************************************/
extern CATALOG_ENTRY catalogDB[50]; /* defined in xcatalog_stubs */
extern int	maxProgId;				/* defined in xcatalog_stubs */

static RCM_CLIENT callbacks;
static RCM_CLIENT_HANDLE clientHandle;

static char line[MAX_LINE_SIZE];
static char seps[]   = " \t";


/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
void CheckBooking (XRCM_JOB_HANDLE jobHandle);
void checkExpectedLevels(void);

XSTATUS JobData_GetLevel (_in_   RCM_JOB   *p_job,
                          _in_   int       dataHandle,
                          _out_  XUSHORT   *p_level);
/* RCM client callbacks */
void RetryAssignFunc (XRCM_JOB_HANDLE jobHandle);
void PerformInstrucFunc (
                    _in_        XRCM_JOB_HANDLE                 job,
                    _in_        RCM_CLIENT_INSTRUCTION_TYPE     instruction,
                    _in_        RCM_RESOURCE_ASSIGNMENT_SET     *p_resources_to_release,
                    _in_        RCM_CLIENT_INSTRUCTION_INFO     *p_info);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void RetryAssignFunc (XRCM_JOB_HANDLE jobHandle) {
	printf("notified about retry for %d\n", jobHandle);

}


void PerformInstrucFunc (
                    _in_        XRCM_JOB_HANDLE                 job,
                    _in_        RCM_CLIENT_INSTRUCTION_TYPE     instruction,
                    _in_        RCM_RESOURCE_ASSIGNMENT_SET     *p_resources_to_release,
                    _in_        RCM_CLIENT_INSTRUCTION_INFO     *p_info)
{
	printf("notified about instruction for %d\n", job);

}





/***********************************************************/

/* read list of jobs from file:
 - create job object
 - open booking conflict and check for conflict */

void feedAndBookJobs(char *file_name)
{

	FILE* file;
	int						num_test =0;
	RCM_BATCH_UPDATE_HANDLE	batchHandle;
	RCM_JOB_UPDATE_INFO		updateInfo;
	JOB_PARAMS				jobParams;
	XRCM_JOB_HANDLE			jobHandle;


	/* for update of new booked event */
	updateInfo.type = E_RCM_JOB_UPDATE_TYPE_PROPERTY_CHANGED;
	updateInfo.update_info.xcatalog_prop = E_XCATALOG_PROP_TEMP;

	jobParams.type = E_RCM_JOB_TYPE_RECORDING;

	file = fopen(file_name, "rb");

	while(fgets(line, MAX_LINE_SIZE, file))
	{
		switch(line[0])
		{
		case 'T': //Begin new test - means new view

			num_test++;
			printf("loading test number %d \n", num_test);
			maxProgId = 0;
			break;

		case 'J':
			printf("Adding job...\n");
			jobParams.specific.recording.prog_id = ++maxProgId;
			RCM_CreateJob (&jobParams, clientHandle, &jobHandle);
			CATALOG_STUB_ReadProgProperties (line, seps, maxProgId, jobHandle);
			break;

		case 'P':
			jobParams.specific.recording.prog_id = ++maxProgId;
			printf("Adding job...\n");
			RCM_CreateJob (&jobParams, clientHandle, &jobHandle);
			CATALOG_STUB_ReadProgProperties (line, seps, maxProgId, jobHandle);

			printf("Checking Tuner booking clash\n");

			/* set temp flag */
			catalogDB[maxProgId].isTemp = XTRUE;
			RCM_BeginBatchUpdate(&batchHandle);
			RCM_UpdateJob(batchHandle, jobHandle, &updateInfo);
			RCM_EndBatchUpdate(batchHandle);

			/* check for booking conflict and reslove if required */
			CheckBooking (jobHandle);

			/* unset temp flag */
			catalogDB[maxProgId].isTemp = XFALSE;
			RCM_BeginBatchUpdate(&batchHandle);
			RCM_UpdateJob(batchHandle, jobHandle, &updateInfo);
			RCM_EndBatchUpdate(batchHandle);
			break;

		default:
			break;

		}
	}


	fclose(file);

}

/***********************************************************/

void CheckBooking (XRCM_JOB_HANDLE jobHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("CheckBooking");

	XSTATUS stat = X_OK;
	XRCM_CONFLICT_INFO		conflict_info;
	XRCM_CONFLICT_HANDLE	conflict_handle;
	XBOOL					conflictExist, is_resolved;
	XRCM_SESSION_HANDLE		conflictSession;
	XRCM_QUERY_HANDLE		queryBasic;
	XRCM_QUERY_HANDLE		queryAdvanced;
	XRCM_JOB_SET			basicJobSet;
	XRCM_JOB_HANDLE			basicJobs[10];
	XRCM_JOB_SET			advancedJobSet;
	XRCM_JOB_HANDLE			advancedJobs[10];
	XRCM_CANCEL_INFO		cancelInfo;
	int						i;


	conflict_info.type = E_XRCM_TYPE_TUNER_BOOKING;
	conflict_info.info.job_handle = jobHandle;

	cancelInfo.info_type = E_XRCM_CANCEL_INFO_TYPE_DEFAULT;

	stat = XRCM_GetConflictHandle(conflict_info, &conflict_handle, &conflictExist);
	XERR_OK_GO(stat);

	if (conflictExist == XTRUE) {

		stat = XRCM_BeginConflictSession(conflict_handle, &conflictSession);

		/*stat = XRCM_SetSessionResolver(conflict_handle, conflictSession, resolver);*/

		/**************/
		/* basic query */
		/**************/
		stat = XRCM_OpenQuery(conflict_handle, conflictSession,
							 E_XRCM_QUERY_TYPE_BOOKING_TUNER_BASIC,
							 XFALSE, &queryBasic);

		basicJobSet.p_jobs = basicJobs;
		basicJobSet.max_jobs = 10;

		stat = XRCM_QueryGetNextJobs(conflict_handle, conflictSession, queryBasic, &basicJobSet);
		if (basicJobSet.actual_num_jobs == basicJobSet.max_jobs && basicJobSet.is_all == XFALSE){
			/* not enough jobs allocated */
			assert(0);
		}

		stat = XRCM_CloseQuery(conflict_handle, conflictSession, queryBasic);

		/**************/
		/* advanced query */
		/**************/
		stat = XRCM_OpenQuery(conflict_handle, conflictSession,
							 E_XRCM_QUERY_TYPE_BOOKING_TUNER_ADVANCED,
							 XFALSE, &queryAdvanced);

		advancedJobSet.p_jobs = advancedJobs;
		advancedJobSet.max_jobs = 10;

		stat = XRCM_QueryGetNextJobs(conflict_handle, conflictSession,
										queryAdvanced, &advancedJobSet);
		if (advancedJobSet.actual_num_jobs == advancedJobSet.max_jobs && advancedJobSet.is_all == XFALSE){
			/* not enough jobs allocated */
			assert(0);
		}


		/* check that the calculated levels match the expected result */
		checkExpectedLevels ();

		/*******************************/
		/* try resolving the conflict */

		for (i=0; i<basicJobSet.actual_num_jobs; i++) {
			stat = XRCM_UpdateResolution(conflict_handle, conflictSession,
										basicJobs[i],
										E_XRCM_RES_ACTION_CANCEL,&cancelInfo);
		}

		/* commit the resolution */
		stat = XRCM_CommitResolution(conflict_handle, conflictSession, XFALSE, &is_resolved);

		/* close query and session */
		stat = XRCM_CloseQuery(conflict_handle, conflictSession, queryAdvanced);

		stat = XRCM_EndConflictSession(conflict_handle, conflictSession);
	}

	stat = XRCM_ReleaseConflictHandle(conflict_handle);

    XDEBUG_EXIT_POINT;
	return;

}

/***********************************************************/

int main(int argc, char* argv[])
{
	XSTATUS stat = X_OK;

	callbacks.retry_assignment = RetryAssignFunc;
	callbacks.perform_instructions = PerformInstrucFunc;

	stat = RCM_Init();
	stat = RCM_Run();
	stat = RCM_AddClient ("BookingTest", &callbacks, &clientHandle);


	feedAndBookJobs(argv[1]);

	printf("all levels passed successfully \n");
	assert (0);



	/*getch();*/
}


/***********************************************************/

/* check if levels set by the algorithm match the expected.
 Assumption: The conflict uses data handle 1 at the job property */
void checkExpectedLevels(void)
{
	XSTATUS					stat = X_OK;
	int						progId;
	XUSHORT					resultlevel;
	XRCM_JOB_SEARCH_DATA	searchData;
	XRCM_JOB_SET			searchSet;
	XRCM_JOB_HANDLE			jobHandle;
	RCM_JOB					*p_job;

	searchData.type = E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID;
	searchSet.p_jobs = &jobHandle;
	searchSet.max_jobs = 1;

	for (progId=1; progId<=maxProgId; progId++) {


		searchData.info.program_id = progId;
		stat = XRCM_FindJobs (&searchData, &searchSet);
		if (stat == X_OK && searchSet.actual_num_jobs == 1) {

			JOBS_GetJobByHandle(jobHandle, &p_job);

			/* get the property level */
			JobData_GetLevel(p_job, 1, &resultlevel);

			/* compare with the expected level */
			if ( resultlevel != catalogDB[progId].expectedLevel ) {

				printf("\n error at job number(prog id) %d \n", progId);
				printf("level = %d, expected level %d \n",
									resultlevel,
									catalogDB[progId].expectedLevel);
				assert (0);
			}
		}
		else {
			printf("\n error at XRCM_FindJobs \n");
			assert (0);
		}
	}
	printf("\n all levels set successfully \n");
}


void OTV_memprot(void *address){};
segList OcodeApp;


/***********************************************************/



/************************************************************/
PRVFUNC XSTATUS JobData_GetLevel (_in_   RCM_JOB   *p_job,
                                  _in_   int       dataHandle,
                                  _out_  XUSHORT   *p_level)
{
    XDEBUG_DEFINE_FUNC_INFO ("JobData_GetLevel");

    XSTATUS             stat = X_OK;
    JOB_PROPERTY_VALUE  propValue;
    XULONG              dataValue;

#define LEVEL_SECTION_MASK   0x000F


    stat = JOB_GetProp (p_job, E_REC_PROP_BOOKCONF_DATA, PROP_USE_ILLEGAL, &propValue);
    XERR_OK_AB(stat);

    /* retrieve the level value from the relevant data section */
    dataValue = propValue.value.ulongVal;
    dataValue >>= (dataHandle - 1)*8;

    *p_level = (XUSHORT)(dataValue & LEVEL_SECTION_MASK);

    XDEBUG_EXIT_POINT;
    return stat;
}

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
#include <stdio.h>
#include <string.h>
#include "rcm.h"
#include "xpvr_test_common.h"
//#include "xdebug_ng.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


static RCM_CLIENT_HANDLE PscRcmClientHandleL = RCM_CLIENT_HANDLE_ILLEGAL;
static XRCM_JOB_HANDLE RcmJobHandleL = XRCM_JOB_HANDLE_ILLEGAL;
extern XBOOL startRecord;
extern XBOOL startRB;

#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
extern XBOOL isTranscodeTest;
extern XBOOL isDiskModeWarn;
#endif

extern XPROGRAM_ID	g_prog_id;





PUBFUNC XSTATUS RCM_AddClient_Ex(
	_in_	RCM_CLIENT_EX			*p_client,
	_out_	RCM_CLIENT_HANDLE	*p_handle)
{
		*p_handle=++PscRcmClientHandleL;
		return 0;
}
PUBFUNC XSTATUS PVR_TESTS_RCM_init(void)
{
	return 0;
}
PUBFUNC XSTATUS PVR_TESTS_RCM_Term(void)
{
	return 0;
}

PUBFUNC XSTATUS RCM_ReleaseJobParams(
					_in_	RCM_JOB_PARAMS_HANDLE			param_bag)
{
	return 0;
}


XRCM_JOB_HANDLE live_job_handle = 1;
XRCM_JOB_HANDLE play_job_handle = 2;
XRCM_JOB_HANDLE rec_job_handle = 3;
XRCM_JOB_HANDLE rb_job_handle = 4;
PUBFUNC XSTATUS RCM_CreateJobWithParams(
					_in_		RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_		XRCM_JOB_HANDLE			*p_handle){

					
	//*p_handle=++RcmJobHandleL;	
	*p_handle=1;
	return 0;
}

PUBFUNC XSTATUS RCM_SetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_CLIENT_HANDLE			client_handle){
		return 0;
}

				/** @brief Sets the job type parameter of the parameter bag to the
job type passed as argument.

@param[in] param_bag Handle of parameter bag to be set
@param[in] job_type Job type to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	RCM_JOB_TYPE			job_type){
		return 0;
}

/** @brief Sets the job prog id parameter of the parameter bag to the
prog id passed as argument.
Relevant only for E_RCM_JOB_TYPE_CDL and E_RCM_JOB_TYPE_RECORDING jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] prog_id Prog id to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGRAM_ID					prog_id){
		return 0;
}


/** @brief Creates a parameter bag to be used by the caller for setting parameters
for creating a job.

@param[out] p_param_bag Handle to the newly created parameter bag
@retval #XSTATUS_OK             Upon successful completion.
@retval XRCM_ERR_CANT_ALLOCATE value if an error occurred.


A parameter bag is an opaque handle that allows its recipient to associate values
to a set of predefined properties related to that parameter bag type.
Later on, the parameter bag can be passed to a function, and the function can check the
parameters set by the caller.

The advantage of using this method rather than passing the parameters through direct parameters,
is that it allows for adding parameters in the future and still keep backwards compatibility by
using default values to parameters that did not exist in previous versions.

This specific parameter bag is passed into the RCM_CreateJobWithParams() function

The caller of this function must release the parameter bag when it is no more required.

*/
PUBFUNC XSTATUS RCM_CreateJobParams(
					_out_	RCM_JOB_PARAMS_HANDLE		*p_param_bag){
		return 0;
}

					/** @brief Sets the job specific tuner physical id parameter of the parameter bag to the
specific tuner physical id passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
Relevant only if strategy included F_XPVR_LIVE_STRATEGY_USE_TUNER (TBD: check real name).

@param[in] param_bag Handle of parameter bag to be set
@param[in] specific_tuner_physical_id The specific tuner physical id to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id){
		return 0;
}

					/** @brief Sets the host id of the specific tuner which will be set in RCM_SetJobSpecificTuner
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
Relevant only if strategy included F_XPVR_LIVE_STRATEGY_USE_TUNER.

@param[in] param_bag Handle of parameter bag to be set
@param[in] host_id The host id
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_HOST_ID					host_id){
		return 0;
}

/** @brief Sets the job "priority after" parameter of the parameter bag to the
"priority after" passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] priority_after Priority after to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS RCM_SetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			post_request_priority){
		return 0;
}


/** @brief Sets the job "priority before" parameter of the parameter bag to the
"priority before" passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] priority_before Priority before to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			pre_request_priority){
		return 0;
}

/** @brief Sets the job strategy parameter of the parameter bag to the
strategy passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] strategy Strategy to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XULONG					strategy){
		return 0;
}

/** @brief Sets the job destination locator parameter of the parameter bag to the
destination locator passed as argument. The Locator is copied inside this function.
Relevant only for E_RCM_JOB_TYPE_LIVE and E_RCM_JOB_TYPE_DATA_ACQUISITION jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] p_dest Destination locator to be set
@return #XSTATUS_OK             Upon successful completion.
@return Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_dest){
		return 0;
}

/** @brief Sets the job source locator parameter of the parameter bag to the
source locator passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE and E_RCM_JOB_TYPE_DATA_ACQUISITION jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] p_source Source locator to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_source){
		return 0;
}

/** @brief Sets the rb handle id parameter of the parameter bag to the
rb handle passed as argument.
Relevant only for E_RCM_JOB_TYPE_REVIEW_BUFFER jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] rb_handle Rb handle to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPVR_RB_HANDLE				rb_handle){
		return 0;
}

/**
  @brief Destroys the job and remove it from the RCM.

  @pre Before destroying a job, its resources must be released.
  @pre The job to destroy must be registered in the RCM.
  @post After calling this function, the job handle becomes invalid.

  @param[in] job  The job to destroy
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. job cannot be created
	  because of lack of memory
*/
PUBFUNC XSTATUS RCM_DestroyJob(
					_in_		XRCM_JOB_HANDLE			job){
		return 0;
}

/**
 @brief Transfers the ownership of the job to the given client.
  Once an event is imported to disk (downloading is comlpeted)
  Its ownership must be transferred to a new client which is responsible
  of the stored events on the disk. Currently PSC is also responsible for the sorted events.
  The type of the stored job is RECORDING.

  @pre condition: Transfferd job must assign only fixed disk (or reservation)
  @post condition: The internal record status (E_XCATALOG_PROP_INTERNAL_RECORD_STATUS)
	of the new job must be updated to RECORDED.


  @param[in] orig_job_handle  The handle of the job that should be transferred.
  @param[in] client_handle       The new client of the job.
  @param[out] p_new_job_handle    The handle of new job.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_TransferOwnership(
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle){
		return 0;
}

/**
  @brief After resources were assigned to a job, this function allows
  its client to query the XCONNID that is mapped to the resources it received.
  @note It is assumed that a job can have at most one XCONNID combined by the
  resources assigned to it.

  @param[in] job  Job for which query is performed.
  @param[out] p_conid  The XCONNID that can be used by the job

  @return
		- XSTATUS_OK  Valid XCONNID returned
		- Other XSTATUS value if error occured. Possible errors might be that
		a valid XCONNID can't be figured out either because resources are
		not assigned to this job or the type of job and resources is such
		that a valid XCONNID cannot be figured out.
*/
PUBFUNC XSTATUS RCM_JobGetConId(
					_in_		XRCM_JOB_HANDLE		job,
					_out_		XCONNID				*p_conid){
		*p_conid=1;
		
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
		if(isTranscodeTest)
		{
			*p_conid=E_XCONNID_TRANSCODING;
		}
#endif
		return 0;
}

int rbStart;
int assignEntryCnt = 0;
int recordResources = 0;

/**
  @brief Request the assignment of resources for immediate use by the
  job. When this call results from a state change, this function will be called
  \b after RCM has been updated about the change. \n
  Jobs for which this function hasn't been called will have an empty requirement,
  so there will not be 'retry' or other calls resulting from the update call \n

  @param[in] job  Job that needs resources
  @param[out] p_assignment  Resource uses required by the job that are assigned to
	  it or that are pending for it. Currently releasing resource uses are also
	  returned.
  @param[out] p_result  Result of the request
  @param[out] p_info  Information returned when resource assignment request is denied.
  The information is available only when p_result is #E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_AssignJobResources(
			_in_	XRCM_JOB_HANDLE						job,
			_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
			_out_	RCM_ASSIGNMENT_REQUEST_STATUS		*p_result,
			_out_	RCM_JOB_FAIL_REASON_INFO			*p_info){
	
	
	int k=0; // in the future may be updated according to past of job handle
	static int retryValue=1;
	XSTATUS ret=XSTATUS_ERROR;
	RCM_SCENARIO_FLAGS sFlags;
	XBOOL flag=XFALSE;
	extern RecordTestCaseIndex;

	assignEntryCnt++;	
	if((rbStart) && ((assignEntryCnt==2) || (assignEntryCnt==4)))
	{
		flag = XTRUE;
	}
	if(startRecord)
	{
		recordResources++; 
	
		if ((recordResources == 2) && (RecordTestCaseIndex == 4)) {
			flag = XFALSE;
		}else if ((recordResources == 2) && (RecordTestCaseIndex == 0)) {
			flag = XTRUE;
		}else if (recordResources == 2) {
			flag = XTRUE;
		}
		
	}

	printf("Enter RCm_AssignJob resources for prog_id %d \n",g_prog_id);
	printf("\n retry value %d  flag %d recordResources %d rbStart %d startRecord %d assignEntryCnt %d \n",retryValue,flag,recordResources,rbStart,startRecord,assignEntryCnt);
	if ( PVR_TESTS_GetRCMCurrentScenarioFlags(&sFlags) == X_OK)
		{
			if(!flag)
				{
				
					if(sFlags.rcm_tuner_assigned)
						{
							if((!sFlags.rcm_tuner_isPending)||(retryValue==0))
								{
									
								   *p_result=E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;	
									p_assignment->num_assignments=1;
									p_assignment->resource_assignments[k].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
									p_assignment->resource_assignments[k].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
									p_assignment->resource_assignments[k].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
									p_assignment->resource_assignments[k].resource_identifier.instance_id=1; // need to track in future
									ret=XSTATUS_OK;
									flag=XTRUE;
									printf("\n FIRST CASE \n");
									}
							else
								{
							 		*p_result=E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING;	
									p_assignment->num_assignments=1;
									p_assignment->resource_assignments[k].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
									p_assignment->resource_assignments[k].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
									p_assignment->resource_assignments[k].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
									p_assignment->resource_assignments[k].resource_identifier.instance_id=1; // need to track in future
									retryValue--;
									ret=XSTATUS_OK;
									flag=XTRUE;
									printf("\n SECOND CASE \n");
									
								}
						}
					else
						printf("\nUnknown scenario\n");

					if(sFlags.rcm_tuner_isConflict)
						{
							*p_result=E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL;	
							p_assignment->num_assignments=1;
							p_assignment->resource_assignments[k].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
							p_assignment->resource_assignments[k].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
							p_assignment->resource_assignments[k].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
							p_assignment->resource_assignments[k].resource_identifier.instance_id=1; // need to track in future
							p_info->reason= E_RCM_JOB_FAIL_REASON_TUNER_BOOK_CONFLICT_USER_CANCELLED;
							ret=XSTATUS_OK;	
							recordResources = 0;

							printf("\n THIRD CASE \n");
						}
				}

			else
			{
				if(sFlags.rcm_disk_isAssigned)
					{
					
				*p_result=E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;	
				p_assignment->num_assignments=1;
				p_assignment->resource_assignments[k].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
				p_assignment->resource_assignments[k].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
				p_assignment->resource_assignments[k].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
				p_assignment->resource_assignments[k].resource_identifier.instance_id=1; // need to track in future
				p_assignment->resource_assignments[k].num_uses = 1;
				ret=XSTATUS_OK;
						recordResources = 0;

						printf("\n FOURTH CASE \n");
					}
				else
					{
						*p_result=E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL;	
						p_assignment->num_assignments=1;
						p_assignment->resource_assignments[k].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
						p_assignment->resource_assignments[k].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
						p_assignment->resource_assignments[k].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
						p_assignment->resource_assignments[k].resource_identifier.instance_id=1; // need to track in future
						p_info->reason= E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
						ret=XSTATUS_OK;	
						recordResources = 0;

						printf("\n FIFTH CASE \n");
					}
			}
			
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
			if(isTranscodeTest)
			{

				if((sFlags.rcm_disk_isReserved) && (sFlags.rcm_decoder_isAssigned)) 
				{
					*p_result= E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS;
					ret=XSTATUS_OK;
					
					p_assignment->num_assignments=1;
					p_assignment->resource_assignments[0].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
					p_assignment->resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_RESERVATION;
					p_assignment->resource_assignments[0].use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
					p_assignment->resource_assignments[0].resource_identifier.instance_id=1; 
					p_assignment->resource_assignments[0].num_uses = 1;
				}
				else if(sFlags.rcm_decoder_isAssigned)
				{
					*p_result= E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL;
					if(isDiskModeWarn)
						p_info->reason= E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
					else
						p_info->reason= E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY;
					ret=XSTATUS_OK;
				}
				else
				{
					*p_result= E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL;
					p_info->reason= E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC;
					ret=XSTATUS_OK;
				}
			}
#endif
			
		}
	else
		printf("Could not retrieve scenario flags");
		

	return ret;
}

/**
  @brief Get information regarding a specific job.

  @param[in] job  Job which is queried.
  @param[out] p_info The returned information

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobInfo(_in_ XRCM_JOB_HANDLE	job,
			       _out_ RCM_JOB_INFO	*p_info){



		printf(" RCM_GetJobInfo startRecord %d startRB %d \n ",startRecord,startRB);

		if(startRB)
		{	
                        p_info->assignment.num_assignments =-1;
			p_info->job_type = E_RCM_JOB_TYPE_REVIEW_BUFFER,
			p_info->specific_info.rb_info.rb = 1;	/*Simply set to 1 ,since no where its validated*/
				
		}
		else if(startRecord)
		{       
                        p_info->assignment.num_assignments =-1;	
			p_info->job_type = E_RCM_JOB_TYPE_RECORDING;
			p_info->specific_info.recording_info.prog_id = g_prog_id;
			
		}
		else
		{
		p_info->job_type = 3;//E_RCM_JOB_TYPE_LIVE;
			p_info->assignment.num_assignments =1;
			p_info->assignment.resource_assignments[0].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
			p_info->assignment.resource_assignments[0].resource_identifier.instance_id =1;
		}

		printf(" RCM_GetJobInfo  job type %d  \n",p_info->job_type);
		//p_info->specific_info.live_info.event=(XLOCATOR_EVENT);
												//		typedef struct XLOCATOR_EVENT_
												//{
												//    XUCHAR  tag;
												//    XUCHAR  event_id[2];
												//    XUCHAR  channel_key[2];
												//    XUCHAR  service_list_id[2];
												//} XLOCATOR_EVENT;
		//p_info->specific_info.live_info.decoder=(XLOCATOR_DECODER)1;
												/*	typedef struct XLOCATOR_DECODER_
													{
														XUCHAR  tag;
														XULONG  decoder_id;
													} XLOCATOR_DECODER;*/

		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].resource_identifier.resource_type=F_RCM_RESOURCE_TYPE_NONE;//this is for first call for next F_RCM_RESOURCE_TYPE_TUNER;//can NONE,DISK OR IP
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].resource_identifier.host_id=RCM_SINGLE_HOST;//illegal is (0xFFFFFFFF)
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].resource_identifier.instance_id=1; //tuner physical id illegal is (0xFFFFFFFF)
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].use_assignments[RCM_MAX_USES_IN_RESOURCE].resource_use.use_type=E_RCM_USE_TYPE_TUNER_TRIVIAL;//or undef=0
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].use_assignments[RCM_MAX_USES_IN_RESOURCE].resource_use.use_info.tuner_trivial;
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].use_assignments[RCM_MAX_USES_IN_RESOURCE].state=E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		//							//E_RCM_USE_ASSIGNMENT_STATE_PENDING,E_RCM_USE_ASSIGNMENT_STATE_RELEASING,
		//p_info->assignment.resource_assignments[0/*RCM_MAX_RESOURCES_IN_SET*/].num_uses=1;

		//p_info->assignment.num_assignments=1;
		//sprintf("job type %d",(int)p_info->job_type);
		return 0;
}

/**
  @brief Notify the RCM when the specified live job is running.
  Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

  @param[in] job  The job that is connected

  @retval XSTATUS_OK             Upon successful completion.
  @retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_NotifyLiveRunning(_in_ XRCM_JOB_HANDLE	job){
		return 0;
}

/**
@brief After resources were assigned to a job, if one of the resources is a disk resource, this function allows
its client to query the XQUOTA_PART_HANDLE that is mapped to the disk-resource it received.

@param[in] diskInstanceId  The disk's instance-id for which query is performed.
@param[out] p_xquotaPartId  The XQUOTA_PART_HANDLE that is associated with the assigned disk instance.

@return
- XSTATUS_OK  Valid XQUOTA_PART_HANDLE returned
- Other XSTATUS value if error occurred.
*/
PUBFUNC XSTATUS RCM_GetDiskQuotaPartId(_in_ RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
				       _out_ XQUOTA_PART_HANDLE			*p_xquotaPartId){
		return 0;
}

/**
  @brief Notify RCM that the status of the job has changed. This call
  must be made within a batch update session, i.e. between RCM_BeginBatchUpdate()
  and RCM_EndBatchUpdate().

  @param[in] handle  Handle to the batch of job updates.
  @param[in] job  The job that was updated.
  @param[in] p_info  See definition of #RCM_JOB_UPDATE_INFO.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_UpdateJob(_in_ RCM_BATCH_UPDATE_HANDLE	handle,
			      _in_ XRCM_JOB_HANDLE		job,
			      _in_ RCM_JOB_UPDATE_INFO		*p_info){
		return 0;
}

/**
  @brief Release resource uses that were assigned to a job.
  The release may come either as result of a conflict and an instruction from
  the RCM, or because of reasons extrinsic to the RCM. \n
  The RCM is not aware of which case it is (although a conflict may exist that
  requested this release, there is no guarantee that the release is indeed the
  result of the instruction to release). Therefore, the RCM may not use this
  information to determine what would now happen with the request. In order to
  evaluate the new request state, it must check job state explicitly.
  E.g., a recording that was stopped in SGT due to a conflict, may resume later.
  In this case the state of the recording state machine will indicate that it is
  still running. On the other hand, if the user chose to stop a recording in SGT,
  it will not be resumed automatically by the RCM. The RCM will know this
  from the state of the recording state machine.

  @param[in] job  Job which has released its resources.
  @param[in] p_resource_uses  List of resource uses that have been freed.
	  	The #RCM_USE_ASSIGNMENT_STATE of each of the uses is irrelevant in this
		context and is ignored by the RCM.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_ResourcesReleased(_in_ XRCM_JOB_HANDLE			job,
				      _in_ RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses){
		return 0;
}

/**
  @brief Set the job priority.

  @param[in] job  The job to set the priority to.
  @param[in] priority  The priority to set to the job.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobPriority(XRCM_JOB_HANDLE	job,
				   E_JOB_PRIORITY	priority){
		return 0;
}

/**
  @brief Set the job strategy.
  Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
  
  @param[in] job  The job to set its strategy.
  @param[in] strategy  The strategy to set to the job.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_UpdateJobStrategy(_in_ XRCM_JOB_HANDLE		job,
				      _in_ XULONG			strategy){
		return 0;
}

/**
  @brief Compare jobs by their project-specific priorities.

  @param[in] compare_type  Type of comparison that is required, e.g. compare two
	  recordings that are in the specified record states.
  @param[in] job1  First job to compare.
  @param[in] p_info1  Information related to job1 that is needed for the comparison.
	  Depends on the comparison type.
  @param[in] job2  Second job to compare.
  @param[in] p_info2  Information related to job2 that is needed for the comparison.
	  Depends on the comparison type.
  @param[out] p_result  A negative integer if job1 is of \b lower priority than
	  job2, a positive integer if job1 is of \b higher priority than job2,
	  otherwise returns 0.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_CompareJobs(_in_ RCM_JOB_COMPARE_TYPE	compare_type,
				_in_ XRCM_JOB_HANDLE		job1,
				_in_ RCM_JOB_COMPARE_INFO	*p_info1,
				_in_ XRCM_JOB_HANDLE		job2,
				_in_ RCM_JOB_COMPARE_INFO	*p_info2,
				_out_ int			*p_result){
		*p_result = -1;
		return 0;
}

/**
  @brief Get information for a specific event by program id.

  @param[in] prog_id  The required progeram id.
  @param[out] p_info The returned information

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobInfoByProgId(_in_ XPROGRAM_ID		prog_id,
				       _out_ RCM_JOB_INFO	*p_info){
		return 0;
}

/**
  @brief Release a previously acquired instruction_iterator.

  @param[in] instruction_iterator The instruction iterator to release.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_ReleaseInstructionIterator (_in_ RCM_INSTRUCTION_ITERATOR	instruction_iterator){
		return 0;
}

/**
  @brief Returns the next instruction for given instruction iterator.
  @pre instruction_iterator was previously issued by RCM by calling
  #RCM_CLIENT_PERFORM_INSTRUCTIONS.

  @param[in] instruction_iterator	Iterator over the instructions
  @param[out] p_instruction 		Returned instruction
  @param[out] p_is_valid			XTRUE if an instruction was returned,
								XFALSE if there are no more instructions.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_GetNextInstruction (_in_ RCM_INSTRUCTION_ITERATOR	instruction_iterator,
					_out_ RCM_CLIENT_INSTRUCTION	*p_instruction,
					_out_ XBOOL			*p_is_valid){
		return 0;
}

/**
	@brief Notify RCM that a property of the given prog_id has been
	changed. This call must be made within a batch update session, i.e.
	between RCM_BeginBatchUpdate() and RCM_EndBatchUpdate().

	@param[in] handle  Handle to the batch of job updates.
	@param[in] prog_id  The prog_id that was updated.
	@param[in] p_info  See definition of #RCM_JOB_UPDATE_INFO.

	@return
	- XSTATUS_OK             Upon successful completion.
	- Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_UpdateJobByProgID(_in_ RCM_BATCH_UPDATE_HANDLE	handle,
				      _in_ XPROGRAM_ID			prog_id,
				      _in_ RCM_JOB_UPDATE_INFO		*p_info){
		return 0;
}

/**
  @brief Notifies RCM that the client of a job is about to release the
  resource uses specified in p_resource_uses (same format as in
  RCM_ResourcesReleased()). \n
  This allows RCM to treat this job as if an instruction to release these
  resources was sent to it. Implication is that it may assign these resources
  (in pending state) to other jobs. When and for which job types it is
  mandatory to call this function is defined per project.

  @param[in] job The job for which resources are about to be released.
  @param[in] p_resource_uses  List of resource uses that about to be freed.
	  	The #RCM_USE_ASSIGNMENT_STATE of each of the uses is irrelevant in this
		context and is ignored by the RCM.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_BeginReleasing(_in_	XRCM_JOB_HANDLE				job,
				   _in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses){
		return 0;
}

/**
  @brief Begins a series of job updates. The RCM will not perform any
  operation resulting from an update before the series ends and
  RCM_EndBatchUpdate() is called with the returned handle.

  @param[out] p_handle  Handle to the new update session.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_BeginBatchUpdate(_out_ RCM_BATCH_UPDATE_HANDLE	*p_handle){
		return 0;
}

/** @brief Retrieves the recording job identified by a give program ID.
@param[in]	prog_id			program id related to the job
@param[out] p_job_handle	Job handle of a recording job that is related to the program id
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetRecordJobByProgId(XPROGRAM_ID		prog_id,
					  XRCM_JOB_HANDLE	*p_job_handle	/* \XRPC OUT  */ ){
	*p_job_handle = prog_id;
		return 0;
}

/**
  @brief Ends a series of job updates. The RCM can now perform any
  operation resulting from the updates.

  @param[in] handle  Handle to the update session which ended.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_EndBatchUpdate(_in_ RCM_BATCH_UPDATE_HANDLE		handle){
		return 0;
}

/**
  @brief Update the RCM about a special condition regarding one of
  the system's resources, e.g. resource added/removed/near threshold.

  @param[in] p_info  Information regarding the updated resource.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_UpdateResource(_in_ RCM_RESOURCE_UPDATE_INFO	*p_info){
		return 0;
}

PUBFUNC XSTATUS RCM_SetFrontEndType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XFRONTEND_TYPE			frontend_type){
		return 0;
}

PUBFUNC XSTATUS RCM_SetLivePlayType(_in_  RCM_JOB_PARAMS_HANDLE  param_bag,
                                             _in_  E_RCM_LIVE_PLAY_TYPE   live_play_type)
{
 
  return(0);
}


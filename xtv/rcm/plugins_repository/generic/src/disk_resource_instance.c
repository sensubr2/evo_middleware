/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the disk instance.

  The disk has specific assign algorithm as described below :
  
  Disk can be assigned if there is enough disk space for the recording,
  according to its estimated size. The estimation is done in 
  XQUOTA_IsRecordingAllowed function of xquota module.
 
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "disk_resource_instance.h"
#include "job.h"
#include "recording_job.h"
#include "cdl_private.h"
#include "rb_job.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "views_manager.h"
#include "resource_uses.h"
#include "configurator.h"
#include "xsetup.h"
#include "xtv1_037.h"
#include "plg_configurator_funcs.h"
#include "rcm_proj_funcs.h"
/* For checking if E_XCATALOG_PROP_CONFLICT_MARKED_DELETED was set.*/
#include "xinfo.h"
#include "ctlg.h"
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
#include "transcode_job_private.h"
#endif

#ifdef XTVSER_FEATURE_PDL
	#ifdef LABRAT_COMPILATION
		#include "xtvser_used_by_rcm.h"
	#endif
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("disk_resource_instance.c", RCM)

/* 7 minutes of recording in KB */
#define REC_SEVEN_MIN_IN_KB	(268800)
#define SAVE_TO_QUOTA_SAFE_RANGE  (38400*2) /* 2 minute of estimated bitrate */

/* Nurit - TEMP! */
#undef XDEBUG_TRACE2_0
#undef XDEBUG_TRACE2_1
#undef XDEBUG_TRACE2_2
#undef XDEBUG_TRACE2_3
#undef XDEBUG_TRACE2_4

#define XDEBUG_TRACE2_0 XDEBUG_TRACE1_0
#define XDEBUG_TRACE2_1 XDEBUG_TRACE1_1
#define XDEBUG_TRACE2_2 XDEBUG_TRACE1_2
#define XDEBUG_TRACE2_3 XDEBUG_TRACE1_3
#define XDEBUG_TRACE2_4 XDEBUG_TRACE1_4

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

#ifdef RCM_PATCHES
/* Boolean denoting whether this resource instance is in "blind assign"
mode. In this mode disk is always granted regardless of the system state */
static XBOOL blind_assign = XFALSE;
#endif /* RCM_PATCHES*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/* Private static functions
\*===========================================================================*/
PRVFUNC XBOOL DISK_INSTANCE_CanAssign(
             _in_    RESOURCE_INSTANCE					*p_resource,
			 _in_	 XRCM_JOB_HANDLE					job_handle,
             _in_    RCM_RESOURCE_USES_ASSIGNMENT	   *p_resource_request,
             _out_   RM_RESOURCE_ASSIGNMENT				*p_resource_assignment);

PRVFUNC XSTATUS	DISK_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);

PRVFUNC XSTATUS IsConflictResolvedByJobRelease(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
PRVFUNC XSTATUS CollectReleasingJobs (
                        _in_    RESOURCE_INSTANCE       *p_resource,
                        _out_   XULONG                  *p_active_release_size,
                        _out_   XULONG                  *p_stored_release_size);
PRVFUNC XSTATUS ExtractQueryJobs(
                        _in_    RESOURCE_INSTANCE       *p_resource,
                        _in_    QUERY_RELEASE_OFFER     *p_release_offer,
                        _out_   XULONG                  *p_active_release_size,
                        _out_   XULONG                  *p_stored_release_size);
PRVFUNC XSTATUS IsThresholdPassed(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
PRVFUNC XSTATUS IsEnoughSpaceForBooking(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
PRVFUNC XSTATUS IsEnoughSpaceForReservation(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);

PRVFUNC XSTATUS IsEnoughSpaceForSave(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
PRVFUNC XSTATUS IsSFRB(
				_in_		RCM_JOB						*p_rb_job, 
				_out_		XBOOL						*p_is_sfrb);
PRVFUNC XSTATUS GetActiveRecordings(
				_in_		int							max_active_recordings,
                _in_        RCM_RESOURCE_IDENTIFIER		*p_res_instance_id,
				_out_		XRCM_JOB_HANDLE				active_recordings[],
				_out_       int							*num_of_recordings);

PRVFUNC	XBOOL RecTypeIteratorFilter(
	_in_	OBC_OBJECT	obj,
	_in_	void		*p_view_data,
	_in_	void		*p_specific_data);


PRVFUNC	XSTATUS GetLongerActiveRecordingSize(
				_in_		RCM_RESOURCE_IDENTIFIER	*p_res_instance_id,
				_out_		XULONG					*p_longer_active_size);

PRVFUNC	XSTATUS IsEnoughFreeSpaceInInstance(
	_in_		XULONG					size,
	_in_		RESOURCE_INSTANCE		*p_resource,
	_out_		XBOOL					*p_enough_free_space);

PUBFUNC	XSTATUS GetJobSize(
				_in_		XRCM_JOB_HANDLE			job_handle,
				_out_		XULONG					*p_job_size);

PRVFUNC XSTATUS WillRecordingComplete(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DISK_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT			*p_disk,
					_out_	DISK_INSTANCE							*p_resource)
{
	XDEBUG_DEFINE_FUNC(DISK_INSTANCE_Init)

	XSTATUS		stat;
	XQUOTA_ID	quota_id;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO		device_info;
	XDATA							value;

	/* assign the virtual functions to their implementation	*/
	p_resource->generic_info.canAssign			= DISK_INSTANCE_CanAssign;
	p_resource->generic_info.getResourceInfo	= DISK_INSTANCE_GetResourceInfo;

		/* Initiate the resource data fields	*/
	p_resource->generic_info.is_enable			= XTRUE;

	p_resource->generic_info.resource_data.resource_identifier = p_disk->resource_identifier;

	//get quota_id and disk_label - according to quota_part_handle - which is currently stored in the resource_identifier
	stat = XQUOTA_GetPartQuotaID(p_disk->resource_identifier.instance_id, &quota_id);
	XERR_AB(stat == X_OK);

	stat = XQUOTA_GetPartDeviceHandle(p_disk->resource_identifier.instance_id, &device_handle);
	XERR_AB(stat == X_OK);

	stat = XDEVMAN_GetDeviceInfo(device_handle, &device_info);
	XERR_AB(stat == X_OK);

	/*EHDD chages the below change is done for EHDD,the below API should be called to get 
	the disk label, device man internally has to handle to give disk label for DVR LITE 
	and disk unique id for EHDD*/	
	value.data = p_resource->diskLabel;
	value.length = sizeof(p_resource->diskLabel);
	
	stat = XDEVMAN_GetLogicalDeviceProp(device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL,&value);
	XERR_AB(stat == X_OK);
	/*EHDD changes end*/
	
	p_resource->quota_id = quota_id;
	p_resource->deviceType = device_info.deviceType;
	p_resource->quota_part_id = p_disk->resource_identifier.instance_id;

	/*if the device capability is PVR then set it as INERNAL disk*/
	if(device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)
	{
		p_resource->capability_flag = E_DISK_CAPABILITY_FLAG_INTERNAL;
	}
	/*if the device capability is Content storage then set it as EXTERNAL disk*/
	else if(device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)
	{
		p_resource->capability_flag = E_DISK_CAPABILITY_FLAG_STORAGE_DEVICE;
	}
	else
	{
		p_resource->capability_flag = E_DISK_CAPABILITY_FLAG_INVALID;
	}

	//leaving the instance_id within the resource_identifier empty for now. it will be set with a unique serial number
	//upon adding this instance to the factory's list.
	p_resource->generic_info.resource_data.resource_identifier.instance_id = 0;

	XDEBUG_EXIT_POINT;
	return X_OK;
}

PUBFUNC XSTATUS DISK_INSTANCE_SemiInit(
								   _in_	XQUOTA_ID					quota_type,
								   _in_	XUCHAR						*disk_label,
								   _out_	DISK_INSTANCE			*p_resource)
{
	XDEBUG_DEFINE_FUNC(DISK_INSTANCE_SemiInit)

	/* assign the virtual functions to their implementation	*/
	p_resource->generic_info.canAssign			= DISK_INSTANCE_CanAssign;
	p_resource->generic_info.getResourceInfo	= DISK_INSTANCE_GetResourceInfo;

	/* Initiate the resource data fields	*/
	p_resource->generic_info.is_enable			= XFALSE;

	p_resource->generic_info.resource_data.resource_identifier.host_id = RCM_SINGLE_HOST;
	p_resource->generic_info.resource_data.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	p_resource->generic_info.resource_data.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

	p_resource->quota_id = quota_type;
	strcpy((char*)p_resource->diskLabel, (char*)disk_label);
	/* must be external disk, because for internal we use the other DISK_INSTANCE_Init function*/
	p_resource->deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
	p_resource->quota_part_id = XQUOTA_PART_ILLEGAL;

	//leaving the instance_id within the resource_identifier empty for now. it will be set with a unique serial number
	//upon adding this instance to the factory's list.
	p_resource->generic_info.resource_data.resource_identifier.instance_id = 0;

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XBOOL DISK_FilterByQuota(
                        _in_    OBC_OBJECT  obj,
                        _in_    void        *p_view_data,
                        _in_    void        *p_specific_data)
{
    XDEBUG_DEFINE_FUNC(DISK_FilterByQuota)
    XSTATUS        stat = X_OK;
    RCM_JOB        *p_job = (RCM_JOB *)obj;
    XQUOTA_ID      associated_quota = XQUOTA_ID_ILLEGAL;
    XQUOTA_ID      *p_quota_id = (XQUOTA_ID*)p_specific_data;

		
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_view_data	;

    if ( *p_quota_id != XQUOTA_ID_ILLEGAL ) {
        /* filter out jobs which are not associated with required quota */
        /* TBD: open issue for directTV where RB exist for pVOD events but is not
           necessarily on same quota as the recording */

        stat = JOB_GetAssociatedStorage (p_job, (void*)&associated_quota);
        XERR_OK_AB(stat);

        if ( associated_quota != *p_quota_id ) {
            return XFALSE;
        }
    }

	XDEBUG_EXIT_POINT;
    return XTRUE;
}
/*===========================================================================*/
PUBFUNC XBOOL DISK_FilterActiveRecordingsByInstanceId(
								 _in_    OBC_OBJECT  obj,
								 _in_    void        *p_view_data,
								 _in_    void        *p_specific_data)
{
	XDEBUG_DEFINE_FUNC(DISK_FilterActiveRecordingsByInstanceId)
	XSTATUS						     stat = X_OK;
	RCM_JOB							 *p_job = (RCM_JOB *)obj;
	RCM_RESOURCE_IDENTIFIER			*p_res_id = (RCM_RESOURCE_IDENTIFIER*)p_specific_data;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_uses;
	RCM_USE_ASSIGNMENT				*p_use;
	XBOOL							bResult = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_view_data;

	if ( p_res_id ) {
		/* Check if the job is now recording on the specified disk-instance id */ 
		stat = JOB_GetCurrentAssignment (p_job, &job_assignment);
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_FindResource(&job_assignment, 
				p_res_id, &p_resource_uses);

		if (p_resource_uses != XNULL)
		{
			stat = RESOURCE_FindUse(p_resource_uses, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
			XERR_OK_AB(stat);
			if (p_use != XNULL)
			{
				bResult = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	return bResult;
}

#ifdef RCM_PATCHES
/*===========================================================================*/
PUBFUNC XSTATUS DISK_EnableBlindAssignment(void)
{
	if (blind_assign == XTRUE)
	{
		return X_ERROR;
	}

	blind_assign = XTRUE;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DISK_DisableBlindAssignment(void)
{
	if (blind_assign == XFALSE)
	{
		return X_ERROR;
	}

	blind_assign = XFALSE;
	return X_OK;
}
#endif /* RCM_PATCHES */

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL DISK_INSTANCE_CanAssign(
             _in_    RESOURCE_INSTANCE					*p_resource,
			 _in_	 XRCM_JOB_HANDLE					job_handle,
             _in_    RCM_RESOURCE_USES_ASSIGNMENT	    *p_resource_request,
             _out_   RM_RESOURCE_ASSIGNMENT				*p_resource_assignment)
{

	XDEBUG_DEFINE_FUNC(DISK_INSTANCE_CanAssign)
	
	XSTATUS								stat = X_OK;
	XBOOL								can_assign = XTRUE;
	RCM_JOB								*p_requesting_job = XNULL;
    XQUOTA_ID                           quota_id = XQUOTA_ID_ILLEGAL;
	int									i = 0;
	DISK_ASSIGNMENT_STRATEGY			assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_UNDEF;
	XULONG								longer_recording_size = 0;
	XULONG								job_size = 0;
	PLG_CONFIG_FUNCS					*p_cfg_funcs = XNULL;
	DISK_INSTANCE						*p_disk;
	XBOOL								is_quota_part_present = XTRUE;
	CDL_JOB                              *p_cdl_job = XNULL;
	XBOOL                                  is_reserved = XFALSE;
    XCATALOG_CONTENT_MOVE_STATE         content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;  

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
	TRANSCODE_JOB						*p_transcode_job = XNULL;
#endif
	
	XDEBUG_ASSERT(p_resource->resource_data.resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_DISK);
	XDEBUG_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_resource_request != XNULL);
		
	/* Init the number of uses */
	p_resource_assignment->resource.num_uses = 0;
	p_disk = (DISK_INSTANCE*)p_resource;

	XDEBUG_HIGH_REPORT_2(0u, "checking resource type %d, instance %d " ,
		p_resource->resource_data.resource_identifier.resource_type,
		p_resource->resource_data.resource_identifier.instance_id);

	//check if this disk instance is available
	stat = XQUOTA_IsPresent(p_disk->quota_part_id, &is_quota_part_present);
	/* XERR_OK_AB(stat); currently, ignore returned value. should be fixed by XQuota */

	if ((!p_disk->generic_info.is_enable) || (!is_quota_part_present))
	{
		/* If the job is a stored recording, it is possible that the disk it was recorded on is not connected (i.e. after reboot).
		In this case - the required disk-instance should be assigned, although it is disabled */
		if ((p_resource_request->num_uses == 1)&&(p_resource_request->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_DISK_SPACE)&&
			(p_resource_request->resource_identifier.instance_id == p_disk->generic_info.resource_data.resource_identifier.instance_id)) {
			XDEBUG_LOW_REPORT_1(0u, "Disk instance id 0x%x is currently disabled but can be used for this stored event", p_disk->generic_info.resource_data.resource_identifier.instance_id);
			can_assign = XTRUE;
		}
		else {
			XDEBUG_LOW_REPORT_1(0u, "Disk instance id 0x%x is currently disabled. can not be assigned.", p_disk->generic_info.resource_data.resource_identifier.instance_id);
			can_assign = XFALSE;
		}
	}
	else 
	{
		/* Get Quota id of requesting job. */
		stat = JOBS_GetJobByHandle(job_handle, &p_requesting_job);
		XERR_OK_AB(stat);

		stat = JOB_GetAssociatedStorage(p_requesting_job, &quota_id);
		XERR_OK_AB(stat);

        /*get the transfer state for the job*/
        stat = JOB_GetContentMoveState(p_requesting_job,(void*)&content_move_state);
        XERR_OK_AB(stat);

        /*changes for ehdd supprot,change is to select the correct disk
        instnace for the jobs, i.e,external disk for the transferred jobs,
        internal disk for non transferred jobs*/
        if(((content_move_state == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)
            && (p_disk->capability_flag != E_DISK_CAPABILITY_FLAG_STORAGE_DEVICE)) ||
            ((content_move_state != E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE) &&
            (p_disk->capability_flag != E_DISK_CAPABILITY_FLAG_INTERNAL)))
            {
                can_assign = XFALSE;
                XJMP_GO(can_assign);
            }
                
		if (p_disk->quota_id != quota_id) 
		{
			XDEBUG_LOW_REPORT_2(0u, "Disk instance id 0x%x is not on the job's required quota-id (%d)", p_disk->generic_info.resource_data.resource_identifier.instance_id, 
				quota_id);
			can_assign = XFALSE;
		}
		else 
		{
			/* In "blind assign" mode disk is always granted regardless of the system state */
			if (XTRUE == blind_assign) 
			{
				XDEBUG_LOW_REPORT_1(0u, "Disk blind assign is activated for job 0x%x", job_handle);
				can_assign = XTRUE;
			}
			else 
			{
				/* Check what is the assignment strategy for each use type. */
				for ( i = 0; i < p_resource_request->num_uses; ++i)
				{
					/* Get project-specific disk assignment strategy */
					stat = PLG_CFG_FUNCS_Get(&p_cfg_funcs);
					XERR_OK_AB(stat);
					stat = p_cfg_funcs->get_disk_assignment_strategy(job_handle, 
						p_resource_request->use_assignments[i].resource_use.use_type,
						&assignment_strategy);
					XERR_OK_AB(stat);

					switch (assignment_strategy)
					{
					case E_DISK_ASSIGNMENT_STRATEGY_NO_RESTRCIRTION:
						can_assign = XTRUE;
						break;

					case E_DISK_ASSIGNMENT_STRATEGY_ABOVE_DISK_LIMIT:
						stat = XQUOTA_IsRecordingAllowed(p_disk->quota_part_id, &can_assign);
						XERR_OK_AB(stat);

						break;

					case E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_CONSIDER_LONGER_ACTIVE_RECORDING:
						stat = GetLongerActiveRecordingSize(&(p_disk->generic_info.resource_data.resource_identifier), &longer_recording_size);
						XERR_OK_AB(stat);

						stat = GetJobSize(job_handle, &job_size);
						XERR_OK_AB(stat);

						stat = IsEnoughFreeSpaceInInstance((job_size + longer_recording_size),
							p_resource, &can_assign);
						XERR_OK_AB(stat);

						break;

					case E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_IGNORE_CURRENT_RECORDING:
						/* check if job has already reserved disk. In reboot scenario, jobs are recreated
						and reassigned in RCM, if such a jbo got reserved disk before teh reboot, then 
						IS_RESERVED property should be true and trying to reassign reserved disk may leaad to incorrect results
						so RCM just skip the assignment checking and assign ("again") the reserved disk*/
						
						/*CQ659584: type cast issue from RCM job to CDL job*/
						/*stat = JOBS_GetJobByHandle(job_handle, &p_cdl_job);
						XERR_OK_AB(stat);*/
						
						p_cdl_job = CDL_DOWNCAST(p_requesting_job);
						
						stat = RCM_DB_PROVIDER_GetBool(p_requesting_job->db_handle, p_cdl_job->prog_handle,
                                    E_XCATALOG_PROP_IS_QUOTA_RESERVED,&is_reserved);
						XERR_OK_AB(stat);

						if ( is_reserved )
						{	
							can_assign = XTRUE;
							XDEBUG_HIGH_REPORT_1(0u,"Job 0x%x has already reserved disk", job_handle);
						}
						else
						{
							stat = GetJobSize(job_handle, &job_size);
							XERR_OK_AB(stat);

							stat = IsEnoughFreeSpaceInInstance(job_size, p_resource, &can_assign);
							XERR_OK_AB(stat);
						}

						break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
					case E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_FOR_TRANSCODING_JOB:
						{
                            /*transcoding job needs the reserved disk, once the disk is resreved, there are many cases
                            that reassign request can come, in such cases check the catalog property and if the disk
                            is reserved do not check ahead, setting the catalog property will happen from RCM in end assignment update*/
							RCM_JOB_PROPERTY_VALUE		prop_val;
												
							p_transcode_job = TRANSCODE_JOB_DOWNCAST(p_requesting_job);
							
							stat = JOB_GetProp ((RCM_JOB*)p_transcode_job, E_TRANSCODE_JOB_PROP_PROG_HANDLE, PROP_USE_ILLEGAL, &prop_val);

							stat = RCM_DB_PROVIDER_GetBool(p_requesting_job->db_handle, prop_val.value.ushortVal,
			                                    E_XCATALOG_PROP_IS_QUOTA_RESERVED,&is_reserved);
							XERR_OK_AB(stat);
                            /*if it is reserved return this instance can be assigned*/    
							if (is_reserved)
							{	
								can_assign = XTRUE;
								XDEBUG_HIGH_REPORT_1(0u,"Job 0x%x has already reserved disk", job_handle);
							}
							else
							{   /*get the job's program size*/
								stat = GetJobSize(job_handle, &job_size);
								XERR_OK_AB(stat);
                                /*compare the job size and available free size and return if the instnace can be assigned*/
								stat = IsEnoughFreeSpaceInInstance(job_size, p_resource, &can_assign);
								XERR_OK_AB(stat);
							}
						}
						
						break;
#endif						
					default:
						XDEBUG_ERROR_1(0u, "Unexpected assignment strategy %d", assignment_strategy);
						XDEBUG_ASSERT_ZERO("Unexpected assignment strategy ");
						break;
					} /* switch */

					if (can_assign == XFALSE )
					{
						/* If one of the uses can not be assigned, then the whole assignment is failed. */
						p_resource_assignment->assign_result = F_ASSIGN_METHOD_UNDEF;
						break;
					} /* if */
				} /* for */
			}
		}
	}

	/* if all uses can be assigned */
	if (can_assign == XTRUE )
	{
		p_resource_assignment->resource.resource_identifier = 
			p_resource->resource_data.resource_identifier;

		for ( i = 0; i < p_resource_request->num_uses; ++i)
		{
			p_resource_assignment->resource.use_assignments[i].state =
				E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
			p_resource_assignment->resource.use_assignments[i].resource_use.use_type = 
				p_resource_request->use_assignments[i].resource_use.use_type;
		}
		p_resource_assignment->resource.num_uses = p_resource_request->num_uses;
		p_resource_assignment->assign_result = F_ASSIGN_METHOD_ASSIGNED;
		XDEBUG_LOW_REPORT_2(0u, "Disk instance id 0x%x is available for job 0x%x", p_disk->generic_info.resource_data.resource_identifier.instance_id, 
			job_handle);
	}/* if */


	XDEBUG_EXIT_POINT;
	
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		int	j;

		XDEBUG_ASSERT(p_resource_assignment->resource.num_uses <= RCM_MAX_USES_IN_RESOURCE);
		for ( j = 0; j < p_resource_assignment->resource.num_uses; ++j)
		{
			MIL_LOG_4(stat,
				DISK_CAN_BE_ASSIGNED__JOB_x_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_TYPE_d_RESOURCE_USE_STATE_d,
				job_handle, 
				p_resource_assignment->resource.resource_identifier.instance_id,
				p_resource_assignment->resource.use_assignments[j].resource_use.use_type,
				p_resource_assignment->resource.use_assignments[j].state);
		}
	}
#endif
	return can_assign;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	DISK_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
{
	XDEBUG_DEFINE_FUNC(DISK_INSTANCE_GetResourceInfo)

	XSTATUS				stat = X_OK;

	XDEBUG_ASSERT( (p_resource != XNULL) && (p_resource_query != XNULL) );

	switch (p_resource_query->query_type)
	{
		case E_RM_RESOURCE_QUERY_TYPE_IS_CONFLICT_RESOLVED_BY_JOB_RELEASE:
			
			XDEBUG_HIGH_REPORT_0(0u, "IS_CONFLICT_RESOLVED_BY_JOB_RELEASE");
			
			stat = IsConflictResolvedByJobRelease(p_resource, p_resource_query);
			XERR_OK_AB(stat);
			
			XDEBUG_HIGH_REPORT_1(0u, "is_conflicted %d", 
				p_resource_query->result.is_conflicted);

			break;

		case E_RM_RESOURCE_QUERY_TYPE_IS_THRESHOLD_PASSED:
			
			XDEBUG_HIGH_REPORT_0(0u, "IS_THRESHOLD_PASSED");

			stat = IsThresholdPassed(p_resource, p_resource_query);
			XERR_OK_AB(stat);

			break;

		case E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_BOOKING:
			XDEBUG_HIGH_REPORT_0(0u, "IS_ENOUGH_SPACE_FOR_BOOKING");

			stat = IsEnoughSpaceForBooking(p_resource, p_resource_query);
			XERR_OK_AB(stat);
			break;

		case E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_RESERVATION:
			XDEBUG_HIGH_REPORT_0(0u, "IS_ENOUGH_SPACE_FOR_RESERVATION");

			stat = IsEnoughSpaceForReservation(p_resource, p_resource_query);
			XERR_OK_AB(stat);
			break;

        case E_RM_RESOURCE_QUERY_TYPE_IS_ENOUGH_SPACE_FOR_SAVE:
            XDEBUG_HIGH_REPORT_0(0u, "IS_ENOUGH_SPACE_FOR_SAVE");

            stat = IsEnoughSpaceForSave(p_resource, p_resource_query);
			XERR_OK_AB(stat);
			break;

		case E_RM_RESOURCE_QUERY_TYPE_WILL_RECORDING_COMPLETE:
            XDEBUG_HIGH_REPORT_0(0u, "E_RM_RESOURCE_QUERY_TYPE_WILL_RECORDING_COMPLETE");

            stat = WillRecordingComplete(p_resource, p_resource_query);
			XERR_OK_AB(stat);
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown query type\n");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
			
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsConflictResolvedByJobRelease(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
/*!<
  \Description: Check if releasing given jobs in set frees enough disk 
				space. Result part of p_resource_query will indicate if a 
				conflict still exists or not.
  \Parameters: 
      \- p_resource : Disk Resource Instance.
      \- p_resource_query : Set of releasing jobs and placeholder for result.
							Assumes that if there are no releasing jobs then
							set size is 0, otherwise assumes all job handles
							are valid and represent recording jobs which are
							either stored or active recordings.
  \Returns: X_OK or X_ERROR if some error occured.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsConflictResolvedByJobRelease)

	XSTATUS				stat = X_OK;

    /* quota sizes and limits in KB */
    XULONG      stored_release_size = 0;
    XULONG      active_released_size = 0;
    XULONG      quota_limit = 0;
    XULONG      quota_free_size = 0;
	DISK_INSTANCE* p_disk = (DISK_INSTANCE*)p_resource;

	/* Safe init */
	p_resource_query->result.is_conflicted = XFALSE;

    XDEBUG_LOW_REPORT_1(0u, "check for quota id %d", p_resource_query->quota_id);

    /* get the jobs which are already releasing */
    stat  = CollectReleasingJobs (p_resource,
                                &active_released_size,
                                &stored_release_size);
	XERR_OK_AB(stat);

    /* if available extract jobs which are requested to be released */
    if ( p_resource_query->query_info.p_offer != XNULL ) {
        stat = ExtractQueryJobs(p_resource,
                                p_resource_query->query_info.p_offer,
                                &active_released_size,
                                &stored_release_size);
        XERR_OK_AB(stat);
    }

    /* Get quota size upper (warning) limit */
    stat = XQUOTA_GetWarningLimit(p_disk->quota_part_id, &quota_limit);
	XERR_OK_AB(stat);

    /* Get quota free size */
    stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
	XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_4(0u, "total: released active %d, released stored %d,free_size = %d, quota_limit = %d",
                    active_released_size, stored_release_size,
                    quota_free_size, quota_limit);

    /* Update warning limit with releasing active recordings */
	quota_limit = (quota_limit > active_released_size) ? 
		(quota_limit - active_released_size) : 0;

	/* Check for conflict */
    if ( (quota_free_size + stored_release_size) < quota_limit) {
        p_resource_query->result.is_conflicted = XTRUE;
    }

    XDEBUG_LOW_REPORT_1(0u, "is conflicted %d",p_resource_query->result.is_conflicted);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*
Description: Returns how many active recording are requested to be released
        and what is the size of the stored recordings requested to be deleted.
        When called for first assigning a job will return 0 for both.
----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ExtractQueryJobs(
                        _in_    RESOURCE_INSTANCE       *p_resource,
                        _in_    QUERY_RELEASE_OFFER     *p_release_offer,
                        _out_   XULONG                  *p_active_release_size,
                        _out_   XULONG                  *p_stored_release_size)
	{
    XDEBUG_DEFINE_FUNC(ExtractQueryJobs)

    XSTATUS                 stat = X_OK;
    int                     i;
    RCM_JOB                 *p_job = XNULL;
	XBOOL				is_sfrb = XFALSE;
    RCM_JOB_TYPE            job_type = E_RCM_JOB_TYPE_UNDEF;
    RCM_JOB_PROPERTY_VALUE  prop_value;
    RCM_JOB_HANDLE_SET      *p_releasing_jobs;
    XULONG                  job_limit;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_uses;
	RCM_USE_ASSIGNMENT				*p_use;

    /* shorthand */
    p_releasing_jobs = &p_release_offer->releasing_jobs;

    XDEBUG_LOW_REPORT_1(0u, "Number of releasing jobs %d", p_releasing_jobs->size);

    for ( i = 0; i < p_releasing_jobs->size; ++i)
	{
        XDEBUG_LOW_REPORT_1(0u, "check job 0x%x", p_releasing_jobs->handles_arr[i]);

        stat = JOBS_GetJobByHandle(p_releasing_jobs->handles_arr[i],
                                   &p_job);
        XERR_OK_AB(stat);

        /* Make sure cancelled job is a recording or RB job */
        stat = JOB_GetType(p_job, &job_type);
		XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING || 
			job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER);

		if (job_type == E_RCM_JOB_TYPE_RECORDING)
		{
            stat = JOB_GetCurrentAssignment (p_job, &job_assignment);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_FindResource(&job_assignment, 
				&p_resource->resource_data.resource_identifier, &p_resource_uses);
			
			if (p_resource_uses != XNULL)
			{
				stat = RESOURCE_FindUse(p_resource_uses, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
                XERR_OK_AB(stat);
				if (p_use != XNULL)
				{
                    if (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
                    {
					/* Job is releasing its OC disk - update number of 
					active recordings that are releasing their resources. */

                        stat = RECORDING_JOB_GetApproxDiskLimit(p_job, &job_limit);
                        XERR_OK_AB(stat);
                        XDEBUG_LOW_REPORT_1(0u, "releasing rec limit %d", job_limit);

                        (*p_active_release_size) += job_limit;
                    }
				} /* Job is releasing OC disk */

				stat = RESOURCE_FindUse(p_resource_uses, E_RCM_USE_TYPE_DISK_SPACE, &p_use);
                XERR_OK_AB(stat);
				if (p_use != XNULL)
				{
                    /* if job has stored disk space and is about to be deleted */
                    if (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED &&
                        p_release_offer->release_type_arr[i] == XTRUE)
					{
						/* Job is about to be deleted from disk - calculate
						size that is going to be freed */
                        stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE,
                                          PROP_USE_ILLEGAL, &prop_value);
						XERR_OK_AB(stat);
                        XDEBUG_LOW_REPORT_1(0u, "job size %d", prop_value.value.ulongVal);

                        (*p_stored_release_size) += prop_value.value.ulongVal;
			}
				} /* Job is releasing fixed disk */	
			} /* Job has disk assigned */
		}
		else
		{
			/* Job is RB. Update limit only current event is not in SFRB -
			When stopping a RB job, then the on-going recording is stopped 
			only if current event is not SFRBed.
			Therefore, the limit should be updated only if recording was 
			actually stopped */
            stat = IsSFRB(p_job, &is_sfrb);
			XERR_OK_AB(stat);

			if (is_sfrb == XFALSE)
			{
                stat = RB_JOB_GetApproxDiskLimit(p_job, &job_limit);
                XERR_OK_AB(stat);
                XDEBUG_LOW_REPORT_1(0u, "releasing rb limit %d", job_limit);

                (*p_active_release_size) += job_limit;
			}
		}
	}/* for loop */

    XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*
Description: Checks whether there are recordings which are now releasing disk
          resource and returns how many active recording are now releasing
          in the system and what is the size of the releasing stored recording.
----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CollectReleasingJobs (
                        _in_    RESOURCE_INSTANCE       *p_resource,
                        _out_   XULONG                  *p_active_release_size,
                        _out_   XULONG                  *p_stored_release_size)
{
    XDEBUG_DEFINE_FUNC(CollectReleasingJobs)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_releasing_job;
    XULONG                  rec_limit;
    XRCM_JOB_HANDLE         releasing_jobs[MAX_JOBS_RELEASING_RESOURCE];
    int                     num_releasing_jobs;
    int                     ids_num = 2;
    void                    *views_data[2];
    RCM_VIEW_ID             views_ids[] = {E_RCM_DEFAULT_VIEW_ID,
                                           E_RCM_VIEW_RELEASING_RESOURCE_ID};
    int                     tail_size;
    RCM_JOB_PROPERTY_VALUE  prop_value;
    int                     i;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	data;
	XPROGHANDLE							prog_handle;
	XBOOL								is_deleted = XFALSE;

	/* set views data array */
	views_data[0] = XNULL;
	views_data[1] = &data;

    /* now add all the releasing jobs */
    data.resource_id = p_resource->resource_data.resource_identifier;

    /* first add releasing active recordings */
    data.res_data_check_type = RESOURCE_DATA_CHECK_TYPE_PARTICULAR;
    data.use_type = E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
	data.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
	data.num_of_uses = 1;
    data.job_types[0] = E_RCM_JOB_TYPE_RECORDING;
    data.num_of_types = 1;

	stat = VIEWS_MANAGER_GetViewsChainContents(
		ids_num									/* chain size */,
		views_ids								/* ids list */,
		views_data								/* views' data */,
		XFALSE									/* tail size only */,
		MAX_JOBS_RELEASING_SPECIFIC_RESOURCE	/* handles list size */,
		releasing_jobs							/* handles list */,
		&num_releasing_jobs						/* actual returned number */,
		&tail_size								/* tail view size */);
	XERR_OK_AB(stat);

    for ( i = 0; i < num_releasing_jobs; i++ )
	{
        stat = JOBS_GetJobByHandle(releasing_jobs[i], &p_releasing_job);
        XERR_OK_AB(stat);
		
		stat = RECORDING_JOB_GetApproxDiskLimit(p_releasing_job, &rec_limit);
		XERR_OK_AB(stat);
		
		XDEBUG_LOW_REPORT_2(0u, "job 0x%x, active limit size %d",
							releasing_jobs[i], rec_limit);

		(*p_active_release_size) += rec_limit;
	}

    /* now add releasing stored recordings */
    data.use_type = E_RCM_USE_TYPE_DISK_SPACE;

	stat = VIEWS_MANAGER_GetViewsChainContents(
		ids_num									/* chain size */,
		views_ids								/* ids list */,
		views_data								/* views' data */,
		XFALSE									/* tail size only */,
		MAX_JOBS_RELEASING_SPECIFIC_RESOURCE	/* handles list size */,
		releasing_jobs							/* handles list */,
		&num_releasing_jobs						/* actual returned number */,
		&tail_size								/* tail view size */);
	XERR_OK_AB(stat);

    for ( i = 0; i < num_releasing_jobs; i++ ) {
        stat = JOBS_GetJobByHandle(releasing_jobs[i], &p_releasing_job);
        XERR_OK_AB(stat);
		
		prog_handle = REC_GetProgHandle(p_releasing_job);

        /* Check if the job is set to be deleted by RCM.
		The checking is done directly with xcatalog, 
		since this checking may occured in 'close context' 
		in other words: right after RCM has set this property see implementation notes in CQ135560 */
        stat = RCM_DB_PROVIDER_GetBool(p_releasing_job->db_handle, prog_handle,
                                    E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,
                                    &is_deleted);
        XERR_OK_AB(stat);
		
		if ( XFALSE == is_deleted)
		{
			stat = JOB_GetProp(p_releasing_job, E_REC_PROP_PROG_SIZE,
							   PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_2(0u, "job 0x%x, released stored size %d",
							releasing_jobs[i], prop_value.value.ulongVal);

			(*p_stored_release_size) += prop_value.value.ulongVal;
		}
		else
		{
			 XDEBUG_LOW_REPORT_2(0u, "job 0x%x prog_handle %d was marked to be deleted. ", releasing_jobs[i], prog_handle);
		}		
    }
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsThresholdPassed(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
/*!<
  \Description: Checks if disk threshold was passed. Result part of 
				p_resource_query will indicate whether threshold was passed.
  \Parameters: 
      \- p_resource : Disk Resource Instance.
      \- p_resource_query : The query and its result.
  \Returns: X_OK or X_ERROR if some error occured.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsThresholdPassed)

	XSTATUS				stat = X_OK;
	DISK_INSTANCE*		p_disk = (DISK_INSTANCE*)p_resource;
	
    /* Job size + Disk sizes and limits in KB */
    XULONG              minimum_recording_size = 0;
    XULONG              quota_free_size = 0;

		
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_resource;

    XDEBUG_LOW_REPORT_2(0u, "check for quota id %d on disk instance id %d", p_resource_query->quota_id, p_disk->generic_info.resource_data.resource_identifier.instance_id);

	/* Get lower disk threshold */
    stat = XSETUP_GetMinimumRecordingDiskSize (&minimum_recording_size);
	XERR_OK_AB(stat);

    /* Get quota free size */
    stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
	XERR_OK_AB(stat);

    XDEBUG_HIGH_REPORT_2(0u, "free_size = %d, min_recording_size = %d",
                        quota_free_size, minimum_recording_size);

	p_resource_query->result.is_threshold_passed = 
            CAST2BOOL(quota_free_size < minimum_recording_size);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsEnoughSpaceForBooking(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
/*!<
  \Description: Is there enough disk space to allow the booking of job in 
				resource query. Job's size estimation is done by PSC.
				There is enough space if at booking time the current disk 
				space occupied (no future estimations) + estimated size of 
				program > disk space - 7 min. 
				Assumes booked job is a recording job.
  \Parameters: 
      \- p_resource : Disk Resource Instance.
      \- p_resource_query : The resource query and its result.
  \Returns: X_OK or X_ERROR if some error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsEnoughSpaceForBooking)

	XSTATUS				stat = X_OK;
	DISK_INSTANCE*		p_disk = (DISK_INSTANCE*)p_resource;
   
    /* Job size + Disk sizes and limits in KB */
    XULONG              minimum_recording_size = 0;
    XULONG              quota_free_size = 0;
    XULONG              estimated_job_size = 0;

	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_resource;

    XDEBUG_LOW_REPORT_1(0u, "check for quota id %d", p_resource_query->quota_id);

#ifndef XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT 
	/* Get disk threshold */
    stat = XSETUP_GetMinimumRecordingDiskSize(&minimum_recording_size);
	XERR_OK_AB(stat);
#endif	//XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT

    /* Get quota free size */
    stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
	XERR_GO(stat == X_OK);

	stat = GetJobSize(p_resource_query->query_info.booking_job, &estimated_job_size);
	XERR_OK_AB(stat);
	
    XDEBUG_LOW_REPORT_3(0u, "quota_free_size = %d, min_rec_size = %d booking size %d",
                     quota_free_size, minimum_recording_size, estimated_job_size);

	/* Calculate return value */
    if ( (int)((int)quota_free_size - (int)estimated_job_size) < 0 )
	{
		/* There is not enough disk space for new recording. 
		Checked separately because all values are unsigned. */
		p_resource_query->result.is_enough_space_for_booking = XFALSE;
        XDEBUG_LOW_REPORT_0(0u, "free size smaller than estimated rec size");
	}
	else
	{
		p_resource_query->result.is_enough_space_for_booking = 
         CAST2BOOL((quota_free_size - estimated_job_size) > minimum_recording_size);

        XDEBUG_LOW_REPORT_1(0u, "enough for minimum required size? %d",
                         p_resource_query->result.is_enough_space_for_booking);
	}
   
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsEnoughSpaceForReservation(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
/*!<
  \Description: Is there enough disk space to reserve the required size for the job. 
		This differs from IsEnoughSpaceForBooking at this consider Warning Limit
		instead minimum_recording_size(7 min).Written for CQ1253795.
		(curretn free disk space - job size) > Warning Limit.
		Assumes booked job is a CDL job.
  \Parameters: 
      \- p_resource : Disk Resource Instance.
      \- p_resource_query : The resource query and its result.
  \Returns: X_OK or X_ERROR if some error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsEnoughSpaceForReservation)

	XSTATUS				stat = X_OK;
	DISK_INSTANCE*		p_disk = (DISK_INSTANCE*)p_resource;
   
    /* Job size + Disk sizes and limits in KB */
    XULONG		quota_limit = 0;

    XULONG              quota_free_size = 0;
    XULONG              estimated_job_size = 0;

	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_resource;

    XDEBUG_LOW_REPORT_1(0u, "check for quota id %d", p_resource_query->quota_id);

#ifndef XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT 
	/* Get disk threshold */
    stat = XQUOTA_GetWarningLimit(p_disk->quota_part_id, &quota_limit);
    XERR_OK_AB(stat);
#endif	//XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT

    /* Get quota free size */
    stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
	XERR_GO(stat == X_OK);

	stat = GetJobSize(p_resource_query->query_info.booking_job, &estimated_job_size);
	XERR_OK_AB(stat);
	
    XDEBUG_LOW_REPORT_3(0u, "quota_free_size = %d, current_warning_limit = %d booking size %d",
                     quota_free_size, quota_limit, estimated_job_size);

	/* Calculate return value */
    if ( (int)((int)quota_free_size - (int)estimated_job_size) < 0 )
	{
		/* There is not enough disk space for new recording. 
		Checked separately because all values are unsigned. */
		p_resource_query->result.is_enough_space_for_booking = XFALSE;
        XDEBUG_LOW_REPORT_0(0u, "free size smaller than estimated rec size");
	}
	else
	{
		p_resource_query->result.is_enough_space_for_booking = 
         CAST2BOOL((quota_free_size - estimated_job_size) > quota_limit);

        XDEBUG_LOW_REPORT_1(0u, "enough for minimum required size? %d",
                         p_resource_query->result.is_enough_space_for_booking);
	}
   
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*
Description: Is there enough space on target quota to save the requested job
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsEnoughSpaceForSave(
				_in_		RESOURCE_INSTANCE           *p_resource,
                _in_out_    RM_RESOURCE_QUERY           *p_resource_query)
{
    XDEBUG_DEFINE_FUNC(IsEnoughSpaceForSave)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_job = XNULL;
    RCM_JOB_PROPERTY_VALUE   prop_value;
    XLONG                    prog_size;
    XLONG                    quota_free_size = 0;
    XLONG                    quota_limit = 0;
    XULONG                   stored_deleted_size = 0;
    XULONG                   active_released_size = 0;
	DISK_INSTANCE			*p_disk = (DISK_INSTANCE*)p_resource;

    p_resource_query->result.is_conflicted = XFALSE;

    /* get the jobs which are already releasing */
    stat  = CollectReleasingJobs (p_resource,
                                &active_released_size,
                                &stored_deleted_size);
	XERR_OK_AB(stat);

    /* if available extract jobs which are requested to be released */
    if ( p_resource_query->query_info.p_offer != XNULL ) {
        stat = ExtractQueryJobs(p_resource,
                                p_resource_query->query_info.p_offer,
                                &active_released_size,
                                &stored_deleted_size);
        XERR_OK_AB(stat);
    }

    /* get target quota free space */
    stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, (XULONG*)&quota_free_size);
	XERR_OK_AB(stat);

    /* get quota warning limit */
    stat = XQUOTA_GetWarningLimit(p_disk->quota_part_id, (XULONG*)&quota_limit);
	XERR_OK_AB(stat);

    /* get size of job */
    stat = JOBS_GetJobByHandle(p_resource_query->job_to_check, &p_job);
    XERR_OK_AB(stat);
    stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE, PROP_USE_ILLEGAL, &prop_value);
    XERR_OK_AB(stat);
    prog_size = prop_value.value.ulongVal;


    XDEBUG_LOW_REPORT_6(0u, "\n prog size %d, free size %d, limit size %d,\n\
                    release active %d, release stored %d, safe range %d",
                    prog_size, quota_free_size, quota_limit,
                    active_released_size, stored_deleted_size,
                    SAVE_TO_QUOTA_SAFE_RANGE);

    /* Update warning limit with releasing active recordings */
    quota_limit -= active_released_size;

    if (quota_limit < 0) {
        quota_limit = 0;
	}

    /* released stored size will be 0 when first checking for conflict */
    quota_free_size += stored_deleted_size;
    prog_size += SAVE_TO_QUOTA_SAFE_RANGE;

    if ( quota_free_size - prog_size <= quota_limit ) {
        p_resource_query->result.is_conflicted = XTRUE;
    }
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsSFRB(
	_in_			RCM_JOB		*p_rb_job, 
	_out_			XBOOL		*p_is_sfrb)
/*!<
  \Description: Returns true if there is an active recording sharing a tuner
  with given RB job.
  \Parameters: 
      \- p_rb_job : RB job to check
      \- p_is_sfrb : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsSFRB)

	XSTATUS				stat = X_OK;

	/* Variables to extract relevant tuner. */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_RESOURCE_IDENTIFIER				tuner_id;

	/* Variables for OBC access */
	XSTATUS				enable_stat = X_ERROR;
	XSTATUS				itr_stat = X_ERROR;
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;

	/* Variables for iteration */
	XRCM_JOB_HANDLE	current_job;
	int				num_returned;
	XBOOL			is_dirty;

	/* return value init */
	*p_is_sfrb = XFALSE;

	tuner_id.host_id = RCM_HOST_ID_ILLEGAL;
	tuner_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	tuner_id.resource_type = F_RCM_RESOURCE_TYPE_TUNER;

	stat = JOB_GetCurrentAssignment(p_rb_job, &assignment);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(&assignment, &tuner_id, &p_resource);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(p_resource);
	XDEBUG_ASSERT(p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED);

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, p_resource);
	stat = enable_stat;
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view,
		XNULL, RecTypeIteratorFilter, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
	XERR_OK_AB(stat);

	if(num_returned > 0)
	{
		/* There is a recording sharing a tuner with given RB job */
		*p_is_sfrb = XTRUE;
	}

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


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetActiveRecordings(
				_in_			int					max_active_recordings,
                _in_            RCM_RESOURCE_IDENTIFIER	*p_res_instance_id,
				_out_			XRCM_JOB_HANDLE		active_recordings[],
                _out_           int                 *p_num_of_recordings)
/*!<
  \Description: Returns array of handles for the active recordings on the
  quota-part.
  \Parameters: 
	  \- max_active_recordings : Maximum jobs that may be active recordings.
	  \- res_instance_id:	disk instance id, on which active recordings are checked.
	  \- active_recordings : Array of active recording's handles.
	  \- num_of_recordings : Actual number of active recordings.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetActiveRecordings)
	
	XSTATUS					stat = X_OK;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
    XBOOL               is_dirty;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
	XERR_OK_AB(stat);
	/* the view is shared therefore doesn't need to be enabled */

    stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view,
                                        (void*)p_res_instance_id,
                                        DISK_FilterActiveRecordingsByInstanceId, &itr);
	XERR_OK_AB(stat);

	/* Get job from jobs query */
    stat = OBC_Iterator_GetNext(itr,
                                max_active_recordings,
                                active_recordings,
                                p_num_of_recordings,
                                &is_dirty);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

    if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}
    if (p_view_ref != XNULL)
	{
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL RecTypeIteratorFilter(
			_in_	OBC_OBJECT		obj,
			_in_	void			*p_view_data,
			_in_	void			*p_specific_data)
{
	XDEBUG_DEFINE_FUNC(RecTypeIteratorFilter)

	XSTATUS			stat = X_OK;
	RCM_JOB_TYPE	type;

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_view_data;
	p_rcm_un_used_var = (char*)p_specific_data;


	stat = JOB_GetType((RCM_JOB*)obj, &type);
	XERR_OK_AB(stat);

	if(type == E_RCM_JOB_TYPE_RECORDING)
	{
		return XTRUE;
	}

	XDEBUG_EXIT_POINT;

	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS IsEnoughFreeSpaceInInstance(
	_in_		XULONG					size,
	_in_		RESOURCE_INSTANCE       *p_resource,
	_out_		XBOOL					*p_enough_free_space)
	/*!<
	\Description: Checks if current free space in given quota part + given size will 
	cause quota to exceed its limit.
	\Parameters: 
	\- size : The given size to be checked.
	\- p_resource : The disk instance (each instance is associated with a specific quota part).
	\- p_enough_free_space : True if free-space-in-quota+size <= quota-limit.

	\Returns: X_OK or X_ERROR.
	\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsEnoughFreeSpaceInInstance)

	XSTATUS					stat = X_OK;

	/* quota sizes and limits in KB */
	XULONG					quota_limit = 0;
	XULONG					quota_free_size = 0;
	DISK_INSTANCE*			p_disk = (DISK_INSTANCE*)p_resource;

	/* Initialize return parameter. */
	*p_enough_free_space = XFALSE;

	#ifndef	XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT 
	/* Get quota size upper (warning) limit */
	stat = XQUOTA_GetWarningLimit(p_disk->quota_part_id, &quota_limit);
	XERR_OK_AB(stat);
	#endif	//XTVSER_FEATURE_PDL_REMOVE_WARNING_LIMIT 

	/* Get quota free size */
	stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
	XERR_OK_AB(stat);

	/* If free-space < given size + quota-limit, then there isn't enough free space */
	*p_enough_free_space = CAST2BOOL( quota_free_size >= size + quota_limit);

	XDEBUG_LOW_REPORT_5(0u, "quota_part_id = %d quota free size = %d quota_limit = %d size = %d, enough-free-space = %d",
		p_disk->quota_part_id, quota_free_size, quota_limit,  size, *p_enough_free_space);

	XDEBUG_EXIT_POINT;

	return stat;

}	

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS GetLongerActiveRecordingSize(
				_in_		RCM_RESOURCE_IDENTIFIER	*p_res_instance_id,
				_out_		XULONG					*p_longer_active_size)
/*!<
  \Description: Returns the estimated size of the longer active recording on the specified resource-instance-id.
  In case there is no active recording returns 0. In case that there is only one active
  recordnig returns its size.
  \Parameters: 
	  \- p_res_instance_id : The id of the resource-instance to be checked.
	  \- p_longer_active_size : The size of the longer acive recording.
	  
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetLongerActiveRecordingSize)

	XSTATUS					stat = X_OK;
	int						num_active_recs = 0;
	XRCM_JOB_HANDLE			active_recordings[2];
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	int						i = 0;
	 /* sizes of active recordings on quota. */
    XULONG					active_size[] = {0,0};

	/* Check is there active recordings on this quota. If so, the required disk
	for the longest event is subtracted from the quota-free-size. */

	stat = GetActiveRecordings(2, p_res_instance_id, active_recordings, &num_active_recs);
	XERR_OK_AB(stat);

	for ( i = 0; i < num_active_recs; ++i )
	{
		stat = JOBS_GetJobByHandle(active_recordings[i], &p_job);
		XERR_OK_AB(stat);
		
		/* Get the estimated size of the active job. */
		stat = JOB_GetProp(p_job, E_REC_PROP_ESTIMATED_SIZE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
			
		active_size[i] = prop_val.value.ulongVal;
		XDEBUG_LOW_REPORT_2(0u, " job 0x%x size is %d ", active_recordings[i], active_size[i]);
	}

	*p_longer_active_size = (active_size[0] > active_size[1]) ?
		active_size[0] : active_size[1] ;
	    
	XDEBUG_LOW_REPORT_1(0u, "longer active recording size = %d",*p_longer_active_size);

	XDEBUG_EXIT_POINT;
    
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC	XSTATUS GetJobSize(
				_in_		XRCM_JOB_HANDLE			job_handle,
				_out_		XULONG					*p_job_size)
/*!<
  \Description: Returns the size of the job. If exact job size is not available 
  an estimation of the job size is returned.
  \Parameters: 
	  \- job_handle : The handle to the job.
	  \- p_job_size : The size of the job. 0 if the function returns with error 
	  status.
	  
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetJobSize)

	XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
	RCM_JOB_TYPE			job_type;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;

	*p_job_size = 0;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

   	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		/* Get estimated size of booked program */
		stat = JOB_GetProp(p_job, E_REC_PROP_ESTIMATED_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
		if (stat != X_OK)
			{
				/* Set the size of the job to 0. */
				*p_job_size = 0;
				stat = X_OK;
			}
			else
		/* Set the size of the job. */
		*p_job_size = job_prop_val.value.ulongVal;
	}
#ifdef XTVSER_FEATURE_PDL /* To be removed when ctlg.h will have E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB in its main branch */
	else if(job_type == E_RCM_JOB_TYPE_CDL)
	{
		CDL_JOB					*p_cdl_job;

		p_cdl_job = (CDL_JOB*)p_job;

		stat = RCM_DB_PROVIDER_GetNumber(p_job->db_handle, p_cdl_job->prog_handle, 
			E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, p_job_size);
		if (stat != X_OK)
		{
			/* Set the size of the job to 0. */
			*p_job_size = 0;
			stat = X_OK;
		}
	}
#endif /* PDL only */
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
	else if(job_type == E_RCM_JOB_TYPE_TRANSCODE)
	{
		TRANSCODE_JOB					*p_transcode_job;

        /*get the program size of the transcode job*/
		p_transcode_job = (TRANSCODE_JOB*)p_job;

        /*get the program handle of the job*/
		stat = JOB_GetProp ((RCM_JOB*)p_transcode_job, E_TRANSCODE_JOB_PROP_PROG_HANDLE, PROP_USE_ILLEGAL, &job_prop_val);
		
		XERR_OK_AB(stat);
        /*get the program size*/
		stat = RCM_DB_PROVIDER_GetNumber(p_job->db_handle, job_prop_val.value.ulongVal,
			E_XCATALOG_PROP_PROGRAM_SIZE_KB, p_job_size);
		if (stat != X_OK)
		{
			/* Set the size of the job to 0. */
			*p_job_size = 0;
			stat = X_OK;
		}
	}
#endif
	else
	{
		XDEBUG_ERROR_1(0u, "Unexpected job type %d", job_type);
		XDEBUG_ASSERT_ZERO("Unexpected job type");
	}
	

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_3(0u, "job 0x%x type %d size = %d",job_handle, job_type, *p_job_size);

	return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS WillRecordingComplete(
				_in_		RESOURCE_INSTANCE           *p_resource,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
/*!<
  \Description: Re-calculate the limit and free disk space -
  RCM treats releasing jobs as jobs that have released their resources, 
  and calculates the disk limit and free space under these assumptions. 
  For example, if an ongoing recording is releasing its OC disk then XQUOTA 
  limit calculations still take it under consideration, but RCM re-calculates 
  that limit as if that recording has already stopped. The free disk space is 
  re-calculated by the RCM in the same way, adding the size of jobs that are 
  releasing their FIXED disk to the total free disk space.
  
  The function will indicate that a recording is expected to complete successfully if
  (re-calculated free quota size) - (estimated size required for recording) > (re-calculated limit) 
  Otherwise it will return that recording will not be able to complete successfully.

  If the job_handle in the query is invalid then this function will return that 
  it is complete-able, assuming that the recording was removed from the catalog.

  If the job_handle in the query is of a job that is releasing its open-credit disk
  then it is regarded as complete-able, because it is in the process of stopping.
 
  If the job_handle in the query also appears in the release offer 
  then it is regarded as complete-able, because it is in the process of stopping.

  \Parameters: 
      \- p_resource : Disk Resource Instance.
      \- p_resource_query : Placeholder for result.
  \Returns: X_OK or X_ERROR if some error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WillRecordingComplete)

	XSTATUS				stat = X_OK;

    /* quota sizes and limits in KB */
    XULONG      stored_release_size = 0;
    XULONG      active_released_size = 0;
    XULONG      quota_limit = 0;
    XULONG      quota_free_size = 0;
	XULONG		estimated_size_required = 0;
	RCM_JOB		*p_job = XNULL;
	XBOOL		is_valid_job_to_check = XTRUE;
	XBOOL		is_job_to_check_releasing_open_credit_disk = XFALSE;
	XBOOL		is_job_to_check_canceled_in_offer = XFALSE;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_uses = XNULL;
	RCM_USE_ASSIGNMENT				*p_use = XNULL;

	int								i = 0;
	DISK_INSTANCE					*p_disk = (DISK_INSTANCE*)p_resource;

	/* Safe init */
	p_resource_query->result.is_conflicted = XFALSE;

    XDEBUG_LOW_REPORT_1(0u, "check for quota id %d", p_resource_query->quota_id);


	/* Check if job handle is valid */
	stat = JOBS_GetJobByHandle(p_resource_query->job_to_check, &p_job);
	if (stat != X_OK)
	{
		is_valid_job_to_check = XFALSE;
		stat = X_OK; /* Restore valid status value because this is not an error - 
		job might have been removed from catalog before this call. */
	}

	/* Avoid unnecessary checks */
	if (XTRUE == is_valid_job_to_check)
	{
		/* Check if job is releasing its OC disk */
        stat = JOB_GetCurrentAssignment (p_job, &job_assignment);
		XERR_OK_AB(stat);

		stat = RESOURCES_SET_FindResource(&job_assignment, 
			&p_resource->resource_data.resource_identifier, &p_resource_uses);
		
		if (p_resource_uses != XNULL)
		{
			stat = RESOURCE_FindUse(p_resource_uses, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
            XERR_OK_AB(stat);
			if ( (p_use != XNULL) && (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_RELEASING) )
            {
				/* Job is releasing its OC disk */
				is_job_to_check_releasing_open_credit_disk = XTRUE;
			}
		}
	}

	/* Avoid unnecessary checks */
	if ( (XTRUE == is_valid_job_to_check) && (XFALSE == is_job_to_check_releasing_open_credit_disk) )
	{
		if (p_resource_query->query_info.p_offer != XNULL)
		{
			/* Check if job_to_check is part of the release offer */
			for (i = 0; i < p_resource_query->query_info.p_offer->releasing_jobs.size; ++i)
			{
				if (p_resource_query->query_info.p_offer->releasing_jobs.handles_arr[i] == p_resource_query->job_to_check)
				{
					is_job_to_check_canceled_in_offer = XTRUE;
				}
			} /* for */
		}
	}

    XDEBUG_LOW_REPORT_3(0u, "is_valid %d releasing_oc %d in_offer %d", is_valid_job_to_check,
		is_job_to_check_releasing_open_credit_disk, is_job_to_check_canceled_in_offer);

	if ( (XTRUE == is_valid_job_to_check) &&
		 (XFALSE == is_job_to_check_releasing_open_credit_disk) && 
		 (XFALSE == is_job_to_check_canceled_in_offer) )
	{
		
		/* get the jobs which are already releasing */
		stat  = CollectReleasingJobs (p_resource,
			&active_released_size,
			&stored_release_size);
		XERR_OK_AB(stat);

		/* if available extract jobs which are requested to be released */
		if ( p_resource_query->query_info.p_offer != XNULL ) 
		{
			stat = ExtractQueryJobs(p_resource,
									p_resource_query->query_info.p_offer,
									&active_released_size,
									&stored_release_size);
			XERR_OK_AB(stat);
		}
		
		/* Get quota size upper (warning) limit */
		stat = XQUOTA_GetWarningLimit(p_disk->quota_part_id, &quota_limit);
		XERR_OK_AB(stat);
		
		/* Get quota free size */
		stat = XQUOTA_GetFreeSizeInKB(p_disk->quota_part_id, &quota_free_size);
		XERR_OK_AB(stat);
		
		XDEBUG_LOW_REPORT_4(0u, "total: released active %d, released stored %d, \
			free_size = %d, quota_limit = %d",
			active_released_size, stored_release_size,
			quota_free_size, quota_limit);
		
		/* Update warning limit with releasing active recordings.
		We cannot simply decrease active_released_size from quota_limit 
		because both primitives are unsigned */
		if (quota_limit < active_released_size)
		{
			quota_limit = 0;
		}
		else
		{
			quota_limit -= active_released_size;
		}
		
		/* Get estimated size required for recording */
		stat = GetJobSize (p_resource_query->job_to_check, &estimated_size_required);
		XERR_OK_AB(stat);
		
		/* A conflict exists if 

		quota_free_size + stored_release_size - estimated_size_required < quota_limit

		However this condition is re-written because the left side might be negative
		which is a problem because all primitives are XULONG */
		if ( (quota_free_size + stored_release_size) < (quota_limit + estimated_size_required) ) 
		{
			p_resource_query->result.is_conflicted = XTRUE;
		}	
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_2(0u, "is conflicted %d stat %d",p_resource_query->result.is_conflicted, stat);
	return stat;
}

/*============================  E   O    F  =================================*/


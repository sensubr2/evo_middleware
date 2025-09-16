/*  ==============================================================================
  \Implementation Details:
	Implemenatation of interfaces exposed by URCM.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* project include files */
#include "urcm_common.h"
#include "urcm_rcm.h"
#include "xdebug_ng.h"
#include "urcm_xtv_wrap.h"
#include "urcm_defines.h"
#include "apirtc.h"
#include "apisienq.h"

#ifdef FEATURE_EMD_SUPPORT
#include "locator.h"
#include "appbase.h"
#include "device.h"
#include "apisvm.h"
#include "service_common.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/

extern LONG CLIENT_GetLivePriority(void); /*Live priority configuration reader*/

extern XSTATUS
	ENGAPIXtvEimGetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,
	_out_ LOCATOR *scheduler_locator);

/* debug definitions */
XDEBUG_DEFINE_FILE("urcm_rcm", URCM)

#define	URCM_RCM_CONFLICT_CACHE_SIZE	4			/*Size of conflict cache */

/*Is immediate conflict*/
#define isImmediateConflict(conflict) ((conflict == URCM_CONFLICT_MASK_TUNER_IMMEDIATE) || (conflict == URCM_CONFLICT_MASK_DISK_IMMEDIATE) || (conflict == URCM_CONFLICT_MASK_DECODER_IMMEDIATE) || (conflict == URCM_CONFLICT_MASK_DISK_SAVE))

/*is disk booking to be checked*/
#define isDiskBookToCheck(mode) DISK_BOOKING_CHECK_MASK & DISK_MODE_MASK(mode)

/* Structure to hold information of cached conflict*/
typedef struct URCM_RCM_CONFLICT_CACHE_
{
	BOOLEAN			  			isUsed;			/* Is the object used*/
	ULONG 						conflct;		/*Type of the conflict*/
	XRCM_CONFLICT_HANDLE        conflict_hndl;  /*Conflict handle*/
	URCM_INT_CONFLICT_INITIATOR initiator; 		/*Conflict initiator info*/
	ULONG						cacheVal;		/*Last touched cache value*/

}URCM_RCM_CONFLICT_CACHE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/
static URCM_STATUS URCM_RCM_GetTunerPredictedConflict (URCM_REQUEST_INDEX reqIndex, BOOLEAN isStartTime, XRCM_CONFLICT_HANDLE *conf_hndl);

static URCM_STATUS URCM_RCM_GetDiskPredictedConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl);

static URCM_STATUS URCM_RCM_GetTunerImmediateConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl);

static URCM_STATUS URCM_RCM_GetDiskSaveConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl);

static URCM_STATUS URCM_RCM_ReleaseConflict (XRCM_CONFLICT_HANDLE conf_hndl);

static URCM_STATUS URCM_RCM_BuildSuggestionSets(XRCM_CONFLICT_HANDLE conf_hndl, URCM_INT_CONFLICTED_SET *sug_sets, USHORT *num_of_sets);

static URCM_STATUS URCM_RCM_BuildConflictItems(XRCM_CONFLICT_HANDLE conf_hndl,XRCM_QUERY_TYPE query_type,ULONG conflict_mask,URCM_REQUEST_TYPE init_type,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items);

static URCM_STATUS URCM_RCM_ResolveConflict(URCM_RESOLVE_CONFLICT_REQUEST* interface_data,XRCM_CONFLICT_HANDLE conf_hndl,URCM_CONFLICT_STATUS *conf_status);

static URCM_STATUS URCM_RCM_GetLiveJobs(XRCM_CONFLICT_HANDLE conf_hndl,XRCM_JOB_HANDLE *live_job_hndls,USHORT *num_of_live_jobs,XRCM_JOB_HANDLE *dep_job_hndls,USHORT *num_of_dep_jobs);

static URCM_STATUS URCM_RCM_InsertConlfictItems(XRCM_JOB_SET *job_set,XRCM_JOB_HANDLE *job_hndls,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items, URCM_CONFLICT_ITEM_TYPE type);

static URCM_STATUS URCM_RCM_GetContentIDFromJob (XRCM_JOB_HANDLE	job, UBYTE* content_id, URCM_REQUEST_TYPE *request_type);

static URCM_STATUS URCM_RCM_GetJobFromContentID (UBYTE* content_id, URCM_REQUEST_TYPE request_type, XRCM_JOB_HANDLE *job);

static URCM_STATUS URCM_RCM_ConvertContentIDtoLocator (UBYTE* content_id, XLOCATOR* locator);

static URCM_STATUS URCM_RCM_ConvertLocatortoContentID (XLOCATOR	*locator, UBYTE* content_id);

static URCM_STATUS URCM_RCM_ConvertContentIDtoProgID (UBYTE* content_id, XPROGRAM_ID*	 prog_id);

static URCM_STATUS URCM_RCM_ConvertProgIDtoContentID (XPROGRAM_ID	 prog_id, UBYTE* content_id);

static URCM_STATUS URCM_RCM_ConvertConflictType(XRCM_CONFLICT_TYPE conflict_type, ULONG* conflict_mask);

static URCM_STATUS URCM_RCM_ConvertJobToRequestType(RCM_JOB_TYPE job_type, URCM_REQUEST_TYPE *request_type);

static URCM_STATUS URCM_RCM_ConvertRequestToJobType(URCM_REQUEST_TYPE request_type,RCM_JOB_TYPE *job_type);

static URCM_STATUS URCM_RCM_ConvertConflictNotification(ULONG notification,URCM_CONFLICT_NOTIFICATION *conflict_notification);

static URCM_STATUS URCM_RCM_GetStartTimeAndDuration (XLOCATOR* locator, ULONG* start_time, ULONG* duration);

static URCM_STATUS URCM_RCM_CacheAdd (URCM_INT_CONFLICT_INITIATOR *initiator, ULONG conflict, XRCM_CONFLICT_HANDLE conflict_hndl);

static URCM_STATUS URCM_RCM_CacheFindByHndl (XRCM_CONFLICT_HANDLE conflict_hndl, URCM_INT_CONFLICT_INITIATOR *initiator, ULONG *conflict);

static URCM_STATUS URCM_RCM_CacheFindByType (URCM_INT_CONFLICT_INITIATOR *initiator, ULONG conflict, XRCM_CONFLICT_HANDLE *conflict_hndl);

static URCM_STATUS URCM_RCM_CacheDel (XRCM_CONFLICT_HANDLE conflict_hndl);

static URCM_STATUS URCM_InternalCacheDel(XRCM_CONFLICT_HANDLE conflict_hndl);

static URCM_STATUS URCM_RCM_GetQuerySets(XRCM_CONFLICT_HANDLE conflict_hndl,XRCM_QUERY_TYPE query,USHORT max_sets,XRCM_QUERY_PARAMETERS*  query_param,
																											XRCM_JOB_SET *job_sets, USHORT* num_sets);
XSTATUS	URCM_RCM_NotifyCallback(ULONG notification, ULONG payload);

static BOOLEAN URCM_isInitiatorSame (URCM_INT_CONFLICT_INITIATOR *initiator1, URCM_INT_CONFLICT_INITIATOR *initiator2);

static URCM_STATUS URCM_RCM_ConvertToContentID(UBYTE* in_content_id, UBYTE* out_content_id, CU_CONTENT_TYPE out_cont_type);

/******************************************************************************\
  \Variables
\******************************************************************************/
static URCM_RCM_CONFLICT_CACHE conflictCache[URCM_RCM_CONFLICT_CACHE_SIZE];  /*Conflict cache*/

static ULONG cacheVal = 0;

XCLIENT_ID rcm_client_id = XCLIENT_ILLEGAL_ID; /*RCM client ID*/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*============================================================================*/
URCM_STATUS URCM_RCM_Init (void)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_Init")

	URCM_STATUS stat = URCM_STATUS_OK;

	//Initialize URCM XTV wrapper
	stat = URCM_XWrap_Init();

	if(URCM_STATUS_OK == stat)
	{
		memset((void*)conflictCache,0,sizeof(conflictCache));
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_RCM_Term (void)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_Term")

	URCM_STATUS stat = URCM_STATUS_OK;

	//Terminate URCM XTV wrapper
	stat = URCM_XWrap_Term();

	if(URCM_STATUS_OK == stat)
	{
		rcm_client_id = XCLIENT_ILLEGAL_ID;
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
void URCM_RCM_HandleMsg (URCM_MSG* msg)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_HandleMsg")

	URCM_STATUS stat = URCM_STATUS_OK;
	XRCM_CONFLICT_TYPE conflict_type = E_XRCM_TYPE_UNDEF;
	ULONG  notification = 0;
	XRCM_CONFLICT_HANDLE conflict_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE	 job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_SET  job_set;
	USHORT		  num_of_sets = 0;
	ULONG	conflict_mask = URCM_CONFLICT_MASK_START;
	URCM_INT_CONFLICT_INITIATOR initiator = {0};
	URCM_CONFLICT_NOTIFICATION conflict_notification = URCM_CONFLICT_NOTIFICATION_START;

	stat = URCM_CheckInitialized();

	if(URCM_STATUS_OK == stat)
	{
		if(URCM_MSG_TYPE_RCM_NOTIFICATION == (URCM_MSG_TYPE)msg->type)
		{
			notification = msg->data;
			conflict_hndl = (XRCM_CONFLICT_HANDLE)msg->data1;

			XDEBUG_LOW_REPORT_2(0u,"Called for notification: %d, conf handle [%d]",notification, conflict_hndl);

			if(E_XRCM_NOTIFY_CONFLICT_OPENED == notification)
			{
				//Get the conflict type
				stat = (URCM_STATUS)URCM_XWrap_GetConflictType(conflict_hndl,&conflict_type);

				if(URCM_STATUS_OK == stat)
				{
					job_set.p_jobs = &job_hndl;
					job_set.max_jobs = 1;
					job_set.actual_num_jobs = 0;

					//Get the initiating job
					stat = URCM_RCM_GetQuerySets(conflict_hndl,E_XRCM_QUERY_TYPE_INITIATING_JOBS,1,NULL,&job_set,&num_of_sets);

					if(URCM_STATUS_OK == stat)
					{
						if ((1 != num_of_sets) || (1 > job_set.actual_num_jobs))
							stat = URCM_STATUS_ERROR;
					}

				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}

				if(URCM_STATUS_OK == stat)
				{
					//Create content identifier from job handle
					stat = URCM_RCM_GetContentIDFromJob(job_hndl,initiator.content_identifier,&initiator.request_type);
					XDEBUG_LOW_REPORT_1(0u,"Queried intiator.content_identifier: [%s] . ",initiator.content_identifier );
				}

				if(URCM_STATUS_OK == stat)
				{
					//Convert RCM conflict type to URCM conflict mask
					stat = URCM_RCM_ConvertConflictType(conflict_type,&conflict_mask);
				}

				if(URCM_STATUS_OK == stat)
				{
#ifdef ENABLE_INFINITE_UX_SUPPORT
					initiator.content_identifier_len =
						strnlen_s((const char *)initiator.content_identifier,
						MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
#else
					initiator.content_identifier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
#endif
					XDEBUG_LOW_REPORT_1(0u,"From queried initiator, content_identifier_len : %d",initiator.content_identifier_len);
					initiator.target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
					initiator.target.target_identifier_len = 0;

					//Add the new immediate conflict to cache
					stat = URCM_RCM_CacheAdd(&initiator,conflict_mask,conflict_hndl);
				}
			}
			else if (E_XRCM_NOTIFY_CONFLICT_UPDATED == notification)
			{
				//Find the conflict info by conflict handle
				stat = URCM_RCM_CacheFindByHndl(conflict_hndl,&initiator,&conflict_mask);
			}
			else if (E_XRCM_NOTIFY_CONFLICT_RESOLVED == notification)
			{
				//Find the conflict info by conflict handle
				stat = URCM_RCM_CacheFindByHndl(conflict_hndl,&initiator,&conflict_mask);

				if(URCM_STATUS_OK == stat)
				{
					stat = URCM_RCM_CacheDel(conflict_hndl);//Detele the item from cache
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}

			if(URCM_STATUS_OK == stat)
			{
				//Convert RCM notification to URCM notification
				stat = URCM_RCM_ConvertConflictNotification(notification,&conflict_notification);
			}

			if(URCM_STATUS_OK == stat)
			{
				//Send the immediate conflict notification to listeners
				stat = URCM_HandleImmConflictNotification(&initiator,conflict_mask,conflict_notification);
			}
		}
		else
		{
			//Handle URCM XTV wrapper messages
			URCM_XWrap_HandleMsg(msg);
		}
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

}

/*============================================================================*/
URCM_STATUS URCM_RCM_HandleCheckConflictRequest (URCM_REQUEST_INDEX reqIndex,ULONG *conflict_mask)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_HandleCheckConflictRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST_TYPE request_type = URCM_REQUEST_TYPE_START;
	XRCM_CONFLICT_HANDLE conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
	URCM_REQUEST request;
	XDEL_MODE disk_mode = E_XDEL_MODE_LAST;

	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		request_type = request.initiator.request_type;

		//Validate the request
		stat = URCM_XWrap_ValidateRequest(request_type);
	}

	if(URCM_STATUS_OK == stat)
	{
		if((URCM_REQUEST_TYPE_RECORD == request_type) || (URCM_REQUEST_TYPE_TBR == request_type))
		{
			//Get the tuner predicted conflict
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,FALSE,&conf_hndl);

			if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				//Updtae the mask if conflict exists
				*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_TUNER_PREDICTED;

				stat = URCM_RCM_ReleaseConflict(conf_hndl); //Release the conflict
			}

			if(URCM_STATUS_OK == stat)
			{
				stat = (XSTATUS)XSETUP_GetDeletionMode(&disk_mode);

				if (URCM_STATUS_OK == stat)
				{
					if(isDiskBookToCheck(disk_mode)) //Check whether disk prected conflict to be checked or not
					{
						//Get the disk predicted conflict
						stat = URCM_RCM_GetDiskPredictedConflict(reqIndex,&conf_hndl);

						if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
						{
							*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_DISK_PREDICTED;

							stat = URCM_RCM_ReleaseConflict(conf_hndl);
						}
					}
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}
			}

		}
		else if(URCM_REQUEST_TYPE_REMIND == request_type)
		{
			//Get the tuner predicted start time conflict
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,TRUE,&conf_hndl);

			if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME;

				stat = URCM_RCM_ReleaseConflict(conf_hndl);
			}

			if ((URCM_STATUS_OK == stat) && (CHECK_OVERLAP_REMINDER))
			{
				//Get the tuner predicted(overlap) conflict
				stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,FALSE,&conf_hndl);

				if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
				{
					*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_TUNER_PREDICTED;

					stat = URCM_RCM_ReleaseConflict(conf_hndl);
				}
			}

		}
		else if(URCM_REQUEST_TYPE_LIVE == request_type)
		{
			//Get the tuner immediate(LTC) conflict
			stat = URCM_RCM_GetTunerImmediateConflict(reqIndex,&conf_hndl);

			if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_TUNER_IMMEDIATE;

				//Add LTC handle to cache
				stat = URCM_RCM_CacheAdd(&(request.initiator),URCM_CONFLICT_MASK_TUNER_IMMEDIATE,conf_hndl);

			}

		}
		else if(URCM_REQUEST_TYPE_PDL == request_type)
		{
			//Get the disk predicted conflict
			stat = URCM_RCM_GetDiskPredictedConflict(reqIndex,&conf_hndl);

			if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_DISK_PREDICTED;

				stat = URCM_RCM_ReleaseConflict(conf_hndl);
			}
		}
		else if(URCM_REQUEST_TYPE_QUOTA_TRANSFER == request_type)
		{
			//Get the disk save conflict fro quota transfer
			stat = URCM_RCM_GetDiskSaveConflict(reqIndex,&conf_hndl);

			if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				*conflict_mask = *conflict_mask | URCM_CONFLICT_MASK_DISK_SAVE;

				stat = URCM_RCM_ReleaseConflict(conf_hndl);
			}

		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_RCM_HandleGetConflictSetsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_SET *sug_sets,USHORT *num_of_sets)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_HandleGetConflictSetsRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_GET_CONFLICT_SETS_REQUEST interface_data;
	ULONG conflict_mask = URCM_CONFLICT_MASK_START;
	XRCM_CONFLICT_HANDLE conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
	URCM_REQUEST request;
	BOOLEAN	is_resolved = FALSE;

	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		//Validate the request
		stat = URCM_XWrap_ValidateRequest(request.initiator.request_type);
	}

	if(URCM_STATUS_OK == stat)
	{
		//Get the interface specific data
		stat = URCM_GetInterfaceData(reqIndex,request.interface_type,(void*)&interface_data);
	}

	if(URCM_STATUS_OK == stat)
	{
		conflict_mask = interface_data.conflict_mask;

		//Generate the non cached conflicts
		if(URCM_CONFLICT_MASK_TUNER_PREDICTED == conflict_mask)
		{
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,FALSE,&conf_hndl);
		}
		else if(URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME == conflict_mask)
		{
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,TRUE,&conf_hndl);
		}
		else if(URCM_CONFLICT_MASK_DISK_PREDICTED == conflict_mask)
		{
			stat = URCM_RCM_GetDiskPredictedConflict(reqIndex,&conf_hndl);
		}
		else if((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type))
		{
			stat = URCM_RCM_GetDiskSaveConflict(reqIndex,&conf_hndl);
		}
		else if (isImmediateConflict(conflict_mask))
		{
			//Check for the conflict in cache
			stat = URCM_RCM_CacheFindByType(&(request.initiator),conflict_mask,&conf_hndl);

			if((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				//Check if the confltc is already resolved
				stat = (URCM_STATUS)URCM_XWrap_IsResolved(conf_hndl,(XBOOL*)&is_resolved);

				if(URCM_STATUS_OK == stat)
				{
					if(TRUE == is_resolved)
					{
						//If resolved, Delete from cache.
						stat = URCM_RCM_CacheDel(conf_hndl);

						conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL; //Set conflict handle as illegal to send the no of sets as 0.
					}
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL == conf_hndl) && (URCM_REQUEST_TYPE_LIVE == request.initiator.request_type))
			{
				/*There will be LTC handle in cache if check conflict is called. But this is added to support calling
				Getconflictsets with out calling check conflict*/
				stat = URCM_RCM_GetTunerImmediateConflict(reqIndex,&conf_hndl);

				if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
				{
					//Add LTC handle to cache
					stat = URCM_RCM_CacheAdd(&(request.initiator),URCM_CONFLICT_MASK_TUNER_IMMEDIATE,conf_hndl);
				}
			}
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		if(XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl)
		{
			//Build suggestion sets if conflict exists
			stat = URCM_RCM_BuildSuggestionSets(conf_hndl,sug_sets,num_of_sets);

			if( (!isImmediateConflict(conflict_mask)) || ((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type)))
			{
				URCM_RCM_ReleaseConflict(conf_hndl); //Release the non cached conflict handles
			}
		}
		else
		{
			*num_of_sets = 0; //Set number of sets as 0 if the conflict is not exists or if it is resolved
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_RCM_HandleGetConflictItemsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_HandleGetConflictItemsRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_GET_CONFLICT_ITEMS_REQUEST interface_data;
	ULONG conflict_mask = URCM_CONFLICT_MASK_START;
	XRCM_CONFLICT_HANDLE conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
	XRCM_QUERY_TYPE query_type = E_XRCM_QUERY_TYPE_UNDEF;
	URCM_REQUEST request;
	BOOLEAN	is_resolved = FALSE;

	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		//Validate the request
		stat = URCM_XWrap_ValidateRequest(request.initiator.request_type);
	}

	if(URCM_STATUS_OK == stat)
	{
		//Get the interface specific data
		stat = URCM_GetInterfaceData(reqIndex,request.interface_type,(void*)&interface_data);
	}

	if(URCM_STATUS_OK == stat)
	{
		conflict_mask = interface_data.conflict_mask;

		if(URCM_CONFLICT_MASK_TUNER_PREDICTED == conflict_mask)
		{
			//Set the query type according to conflct type and generate non cached conflicts
			if(URCM_REQUEST_TYPE_REMIND == request.initiator.request_type)
			{
				query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER;
			}
			else if((URCM_REQUEST_TYPE_RECORD == request.initiator.request_type) || (URCM_REQUEST_TYPE_TBR == request.initiator.request_type))
			{
				query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING;
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}

			if(URCM_STATUS_OK == stat)
			{
				stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,FALSE,&conf_hndl);
			}

		}
		else if(URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME == conflict_mask)
		{
			query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER;

			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,TRUE,&conf_hndl);
		}
		else if(URCM_CONFLICT_MASK_DISK_PREDICTED == conflict_mask)
		{
			query_type = E_XRCM_QUERY_TYPE_INITIATING_JOBS; //There is no affecting items query for disk predicted conflict

			stat = URCM_RCM_GetDiskPredictedConflict(reqIndex,&conf_hndl);
		}
		else if((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type))
		{
			query_type = E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER;

			stat = URCM_RCM_GetDiskSaveConflict(reqIndex,&conf_hndl);
		}
		else if (isImmediateConflict(conflict_mask))
		{
			if(URCM_CONFLICT_MASK_TUNER_IMMEDIATE == conflict_mask)
			{
				query_type = E_XRCM_QUERY_TYPE_MONITORING_AFFECTING;
			}
			else if (URCM_CONFLICT_MASK_DISK_IMMEDIATE == conflict_mask)
			{
				query_type = E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET;
			}
			else if (URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask)
			{
				query_type = E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER;
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}

			if(URCM_STATUS_OK == stat)
			{
				//Check for the conflict in cache
				stat = URCM_RCM_CacheFindByType(&(request.initiator),conflict_mask,&conf_hndl);

				if((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
				{
					//Check if the confltc is already resolved
					stat = (URCM_STATUS)URCM_XWrap_IsResolved(conf_hndl,(XBOOL*)&is_resolved);

					if(URCM_STATUS_OK == stat)
					{
						if(TRUE == is_resolved)
						{
							//If resolved, Delete from cache.
							stat = URCM_RCM_CacheDel(conf_hndl);

							conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL; //Set conflict handle as illegal to send the no of items as 0.
						}
					}
					else
					{
						stat = URCM_STATUS_ERROR;
					}
				}
				else if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL == conf_hndl) && (URCM_REQUEST_TYPE_LIVE == request.initiator.request_type))
				{
					/*There will be LTC handle in cache if check conflict is called. But this is added to support calling
					GetconflictItems with out calling check conflict*/
					stat = URCM_RCM_GetTunerImmediateConflict(reqIndex,&conf_hndl);

					if ((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
					{
						//Add LTC handle to cache
						stat = URCM_RCM_CacheAdd(&(request.initiator),URCM_CONFLICT_MASK_TUNER_IMMEDIATE,conf_hndl);
					}
				}

			}
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		if(XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl)
		{
			//Build conflict items if conflict exists
			stat = URCM_RCM_BuildConflictItems(conf_hndl,query_type,conflict_mask,request.initiator.request_type,conf_items,num_of_items);

			if( (!isImmediateConflict(conflict_mask)) || ((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type)))
			{
				URCM_RCM_ReleaseConflict(conf_hndl); //Release the non cached conflict handles
			}
		}
		else
		{
			*num_of_items = 0; //Set number of items as 0 if the conflict is not exists or if it is resolved
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_RCM_HandleResolveConflictRequest (URCM_REQUEST_INDEX reqIndex,URCM_CONFLICT_STATUS *conf_status)
{
	XDEBUG_DEFINE_FUNC("URCM_RCM_HandleResolveConflictRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_RESOLVE_CONFLICT_REQUEST interface_data;
	ULONG conflict_mask = URCM_CONFLICT_MASK_START;
	XRCM_CONFLICT_HANDLE conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
	BOOLEAN	is_resolved = FALSE;
	URCM_REQUEST request;

	XDEBUG_LOW_REPORT_2(0u,"Called with reqIndex: %d, conflict_mask: %d",reqIndex, conflict_mask);

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	XDEBUG_LOW_REPORT_1(0u,"Recovered content identifier id: %s",request.initiator.content_identifier);
	if(URCM_STATUS_OK == stat)
	{
		//Validate the request
		stat = URCM_XWrap_ValidateRequest(request.initiator.request_type);
	}

	if(URCM_STATUS_OK == stat)
	{
		//Get the interface specific data
		stat = URCM_GetInterfaceData(reqIndex,request.interface_type,(void*)&interface_data);
	}

	if(URCM_STATUS_OK == stat)
	{
		conflict_mask = interface_data.conflict_mask;

		//Generate the non cached conflicts
		if(URCM_CONFLICT_MASK_TUNER_PREDICTED == conflict_mask)
		{
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,FALSE,&conf_hndl);
		}
		else if(URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME == conflict_mask)
		{
			stat = URCM_RCM_GetTunerPredictedConflict(reqIndex,TRUE,&conf_hndl);
		}
		else if(URCM_CONFLICT_MASK_DISK_PREDICTED == conflict_mask)
		{
			stat = URCM_RCM_GetDiskPredictedConflict(reqIndex,&conf_hndl);
		}
		else if ((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type))
		{
			stat = URCM_RCM_GetDiskSaveConflict(reqIndex,&conf_hndl);
		}
		else if (isImmediateConflict(conflict_mask))
		{
			//Check for the conflict in cache
			stat = URCM_RCM_CacheFindByType(&(request.initiator),conflict_mask,&conf_hndl);

			if((URCM_STATUS_OK == stat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl))
			{
				//Check if the confltc is already resolved
				stat = (URCM_STATUS)URCM_XWrap_IsResolved(conf_hndl,(XBOOL*)&is_resolved);

				if(URCM_STATUS_OK == stat)
				{
					if(TRUE == is_resolved)
					{
						//If resolved, Delete from cache.
						stat = URCM_RCM_CacheDel(conf_hndl);

						conf_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL; //Set conflict handle as illegal to send that conflict is already resolved
					}
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}
			}
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		if(XRCM_CONFLICT_HANDLE_ILLEGAL != conf_hndl)
		{
			//Resolve conflict if conflict exists
			stat = URCM_RCM_ResolveConflict(&interface_data,conf_hndl,conf_status);

			if( (!isImmediateConflict(conflict_mask)) || ((URCM_CONFLICT_MASK_DISK_SAVE == conflict_mask) && (URCM_REQUEST_TYPE_QUOTA_TRANSFER == request.initiator.request_type)))
			{
				URCM_RCM_ReleaseConflict(conf_hndl); //Release non cached conflicts
			}
			else
			{
#ifdef ENABLE_INFINITE_UX_SUPPORT
				if((URCM_CONFLICT_STATUS_NOT_RESOLVED == *conf_status) && (URCM_CONFLICT_MASK_TUNER_IMMEDIATE == conflict_mask)){
					stat = URCM_InternalCacheDel(conf_hndl);
					XDEBUG_LOW_REPORT_0(0u,"Conflict not resolved for RIC. Posting internal msg to get conflict info again.");
					stat = URCM_RCM_NotifyCallback(E_XRCM_NOTIFY_CONFLICT_OPENED, conf_hndl);
				}
				else
#endif
				if((URCM_STATUS_OK == stat) && (TRUE == interface_data.is_commit))
				{
					stat = URCM_RCM_CacheDel(conf_hndl); //If resolved, Delete from cache.
				}
			}
		}
		else
		{
			*conf_status = URCM_CONFLICT_STATUS_ALREADY_RESOLVED; //Set the status as already resolved  if the conflict is not exists
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetTunerPredictedConflict (URCM_REQUEST_INDEX reqIndex, BOOLEAN isStartTime, XRCM_CONFLICT_HANDLE *conf_hndl)
{
	//Generates tuner prediced conflcts (overlap/start time) for remind,record and TBR

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetTunerPredictedConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	URCM_REQUEST_TYPE request_type = URCM_REQUEST_TYPE_START;
	XRCM_STRATEGY_VAL rem_statergy = E_XRCM_STRATEGY_VAL_UNDEF;
	XRCM_REC_JOB_STRATEGY statergy = E_XRCM_REC_JOB_STRATEGY_UNDEF;
	ULONG	start_time = 0;
	ULONG	duration = 0;
	XRCM_CONFLICT_PARAMS_HANDLE param_hndl = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
	BOOLEAN isConflict = FALSE;
	XLOCATOR	locator;
	URCM_REQUEST request;
	XDATA		conflict_data;
	CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
	UBYTE dvb_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		//Get the content type
		stat = (URCM_STATUS)CU_GetContentType(request.initiator.content_identifier,&content_type);

		XDEBUG_LOW_REPORT_1(0u,"request.initiator.content_identifier %s",request.initiator.content_identifier);

		if(URCM_STATUS_OK == stat)
		{
			if(CU_CONTENT_TYPE_PVR == content_type) //Convert content identifier to prog id
			{
				/*
				 * XRCM_SetProgramId() is not supported via URCM.
				 *
				 * URCM sets start time, duration, adds dummy entry... and checks for conflict
				 * with RCM existing events before adding to xcat. In case of existing event
				 * URCM doesnt do ChangeStrategy xcatalog and check for conflict.
				 *
				 * To overcome changestrategy scenario xtv locator is converted to dvb locator
				 * and checked with RCM for conflict by adding dummy entry.
				 * YTD:Same for disk predicted conflict and IP events out of bound
				 */
				stat = URCM_RCM_ConvertToContentID(request.initiator.content_identifier, dvb_content_id, CU_CONTENT_TYPE_LINEAR);

				//Get the content type
				stat |= (URCM_STATUS)CU_GetContentType(dvb_content_id,&content_type);
				stat |= URCM_RCM_ConvertContentIDtoLocator(dvb_content_id, &locator);
			}
			else //Convert content identifier to xlocator
			{
				stat = URCM_RCM_ConvertContentIDtoLocator(request.initiator.content_identifier, &locator);
			}
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		request_type = request.initiator.request_type;

		if(URCM_REQUEST_TYPE_RECORD == request_type)
		{
			statergy = E_XRCM_REC_JOB_STRATEGY_RECORD;

			if(CU_CONTENT_TYPE_PVR != content_type)
			{
				//Get the start time and duration from MW.
				stat = URCM_RCM_GetStartTimeAndDuration(&locator,&start_time,&duration);
			}

		}
		else if(URCM_REQUEST_TYPE_REMIND == request_type)
		{
			statergy = E_XRCM_REC_JOB_STRATEGY_REMINDER;

			//Set the statergy accordingly
			if(TRUE == isStartTime)
			{
				rem_statergy = E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS;
			}
			else
			{
				rem_statergy = E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS;
			}

			//Get the start time and duration from MW.
			if(CU_CONTENT_TYPE_PVR != content_type)
			{
				stat = URCM_RCM_GetStartTimeAndDuration(&locator,&start_time,&duration);
			}

		}
		else if(URCM_REQUEST_TYPE_TBR == request_type)
		{
			//Take the start time and duration from initiator for TBR.
			statergy = E_XRCM_REC_JOB_STRATEGY_RECORD;
			start_time = request.initiator.request_info.tbr_info.start_time;
			duration = request.initiator.request_info.tbr_info.duration;
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}

		if(URCM_STATUS_OK == stat)
		{
			//Create conflict params
			xstat = URCM_XWrap_CreateConflictParams(&param_hndl);

			if(XSTATUS_OK == xstat)
			{
				//Set conflict type
				xstat = URCM_XWrap_SetConflictType(param_hndl, E_XRCM_TYPE_TUNER_BOOKING);
			}

			if ((XSTATUS_OK == xstat) && (URCM_REQUEST_TYPE_REMIND == request_type))
			{
				//Set the reminder statergy(overlap or start time)
				xstat = URCM_XWrap_SetConflictStrategy(param_hndl, rem_statergy);
			}

			//Set locator,start time and duration.
			if(XSTATUS_OK == xstat)
			{
				conflict_data.data = (XUCHAR*)&locator;
				conflict_data.length = sizeof(XLOCATOR);
				xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_LOCATOR,&conflict_data);
			}

			if(XSTATUS_OK == xstat)
			{
				conflict_data.data = (XUCHAR*)&start_time;
				conflict_data.length = sizeof(ULONG);
				xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_START_TIME,&conflict_data);
			}

			if(XSTATUS_OK == xstat)
			{
				conflict_data.data = (XUCHAR*)&duration;
				conflict_data.length = sizeof(ULONG);
				xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_DURATION,&conflict_data);
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the subtype ( remind or record)
				conflict_data.data = (XUCHAR*)&statergy;
				conflict_data.length = sizeof(XRCM_REC_JOB_STRATEGY);
				xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_SUBTYPE,&conflict_data);
			}

			if(XSTATUS_OK == xstat)
			{
				//Generate conflict handle
				xstat = URCM_XWrap_GetConflictHandle(param_hndl, rcm_client_id, conf_hndl, (XBOOL*)&isConflict);
			}

			if(XSTATUS_OK == xstat)
			{
				//Release conflict params
				xstat = URCM_XWrap_ReleaseConflictParams(param_hndl);
			}

			if(XSTATUS_OK == xstat)
			{
				stat = URCM_STATUS_OK;
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}

	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for reqIndex:%d with conf_hndl: %d with stat: %d",reqIndex,*conf_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetDiskPredictedConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl)
{
	//Generate disk prediced conflcts (overlap/start time) for PDL,record and TBR

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetDiskPredictedConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	URCM_REQUEST_TYPE request_type = URCM_REQUEST_TYPE_START;
	ULONG	start_time = 0;
	ULONG	duration = 0;
	XRCM_CONFLICT_PARAMS_HANDLE param_hndl = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
	BOOLEAN isConflict = FALSE;
	XLOCATOR	locator;
	URCM_REQUEST request;
	XDATA		conflict_data;
	XBOOL		isCIMP = XFALSE;
	CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
	XPROGRAM_ID	 prog_id = XPROGRAM_ID_ILLEGAL;

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
			//Get the content type
		stat = (URCM_STATUS)CU_GetContentType(request.initiator.content_identifier,&content_type);

		if(URCM_STATUS_OK == stat)
		{
			if(CU_CONTENT_TYPE_PVR == content_type) //Convert content identifier to prog id
			{
				stat = URCM_RCM_ConvertContentIDtoProgID(request.initiator.content_identifier, &prog_id);
			}
			else //Convert content identifier to xlocator
			{
				stat = URCM_RCM_ConvertContentIDtoLocator(request.initiator.content_identifier, &locator);
			}
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		request_type = request.initiator.request_type;

		if(URCM_REQUEST_TYPE_RECORD == request_type)
		{
			if(CU_CONTENT_TYPE_PVR != content_type)
			{
				stat = URCM_RCM_GetStartTimeAndDuration(&locator,&start_time,&duration);
			}
		}
		else if (URCM_REQUEST_TYPE_TBR == request_type)
		{
			start_time = request.initiator.request_info.tbr_info.start_time;
			duration = request.initiator.request_info.tbr_info.duration;
		}
		else if (URCM_REQUEST_TYPE_PDL != request_type)
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}

		if(URCM_STATUS_OK == stat)
		{
			//Create conflict params
			xstat = URCM_XWrap_CreateConflictParams(&param_hndl);

			if(XSTATUS_OK == xstat)
			{
				//Set the conflict type
				xstat = URCM_XWrap_SetConflictType(param_hndl, E_XRCM_TYPE_DISK_BOOKING);
			}

			if(CU_CONTENT_TYPE_PVR == content_type)
			{
				if(XSTATUS_OK == xstat)//Set the program id
				{
					xstat = URCM_XWrap_SetProgramId(param_hndl, prog_id);
				}
			}
			else
			{
				if(XSTATUS_OK == xstat)
				{
					//set the locator
					conflict_data.data = (XUCHAR*)&locator;
					conflict_data.length = sizeof(XLOCATOR);
				xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_LOCATOR,&conflict_data);
				}

				if(XSTATUS_OK == xstat)
				{
					if(URCM_REQUEST_TYPE_PDL == request_type)
					{
						isCIMP = XTRUE; //Set as CIMP for PDL

						//Set the expected size for PDL
						conflict_data.data = (XUCHAR*)&(request.initiator.request_info.exp_size);
						conflict_data.length = sizeof(ULONG);
						xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_EXPECTED_PROG_SIZE_KB,&conflict_data);
					}
					else
					{
						isCIMP = XFALSE;

						//Set the duration or record and TBR
						conflict_data.data = (XUCHAR*)&duration;
						conflict_data.length = sizeof(ULONG);
						xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_DURATION,&conflict_data);
					}
				}

				if(XSTATUS_OK == xstat)
				{
					//Set the CIMP statergy
					conflict_data.data = (XUCHAR*)(&isCIMP);
					conflict_data.length = sizeof(XBOOL);
					xstat = URCM_XWrap_SetConflictInfo(param_hndl,E_XRCM_CONFLICT_IS_CIMP,&conflict_data);
				}
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the target quota
				xstat = URCM_XWrap_SetTargetQuota(param_hndl, XQUOTA_ID_USER);
			}

			if(XSTATUS_OK == xstat)
			{
				//Generate conflict handle
				xstat = URCM_XWrap_GetConflictHandle(param_hndl, rcm_client_id, conf_hndl, (XBOOL*)&isConflict);
			}

			if(XSTATUS_OK == xstat)
			{
				//Release conflict params
				xstat = URCM_XWrap_ReleaseConflictParams(param_hndl);
			}

			if(XSTATUS_OK == xstat)
			{
				stat = URCM_STATUS_OK;
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}

	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for reqIndex:%d with conf_hndl: %d with stat: %d",reqIndex,*conf_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetTunerImmediateConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl)
{
	//Generate Live tuner immediate conflict

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetTunerImmediateConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	URCM_REQUEST_TYPE request_type = URCM_REQUEST_TYPE_START;
	XRCM_CONFLICT_PARAMS_HANDLE param_hndl = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
	BOOLEAN isConflict = FALSE;
	XLOCATOR	srcLocator,destLocator;
	URCM_REQUEST request;

	//Get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		//Convert content identifier to xlocator
		stat = URCM_RCM_ConvertContentIDtoLocator(request.initiator.content_identifier, &srcLocator);
	}

	if(URCM_STATUS_OK == stat)
	{
		request_type = request.initiator.request_type;

		if(URCM_REQUEST_TYPE_LIVE == request_type)
		{
			//Create conflict params
			xstat = URCM_XWrap_CreateConflictParams(&param_hndl);

			if(XSTATUS_OK == xstat)
			{
			   //Set the conflict type
				xstat = URCM_XWrap_SetConflictType(param_hndl, E_XRCM_TYPE_TUNER_IMMEDIATE);
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the live statergy
				xstat = URCM_XWrap_SetLiveStrategy(param_hndl, F_XPVR_LIVE_STRATEGY_MONITOR);
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the live priority
				xstat = URCM_XWrap_SetLivePriority(param_hndl, (XULONG)CLIENT_GetLivePriority());
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the conflict statergy
				xstat = URCM_XWrap_SetConflictStrategy(param_hndl, E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD);
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the source locator
				xstat = URCM_XWrap_SetLiveSource(param_hndl, &srcLocator);
			}

			if(XSTATUS_OK == xstat)
			{
				//Make destination locator from context passsed in initiator
				xstat = XMW_LOCATOR_CONTEXT_Make(request.initiator.request_info.context_id, &(destLocator.type.context));
			}

			if(XSTATUS_OK == xstat)
			{
				//Set the destination locator
				xstat = URCM_XWrap_SetLiveDestination(param_hndl, &destLocator);
			}

			if(XSTATUS_OK == xstat)
			{
				//Generate conflict handle
				xstat = URCM_XWrap_GetConflictHandle(param_hndl, rcm_client_id, conf_hndl, (XBOOL*)&isConflict);
			}

			if(XSTATUS_OK == xstat)
			{
				//Release conflict params
				xstat = URCM_XWrap_ReleaseConflictParams(param_hndl);
			}

			if(XSTATUS_OK == xstat)
			{
				stat = URCM_STATUS_OK;
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}

		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for reqIndex:%d with conf_hndl: %d with stat: %d",reqIndex,*conf_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetDiskSaveConflict (URCM_REQUEST_INDEX reqIndex, XRCM_CONFLICT_HANDLE *conf_hndl)
{
	//Generates the disk save conflict for quota transfer.

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetDiskSaveConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	XRCM_CONFLICT_PARAMS_HANDLE param_hndl = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
	BOOLEAN isConflict = FALSE;
	XPROGRAM_ID	 prog_id = XPROGRAM_ID_ILLEGAL;
	URCM_REQUEST request;

	//get the request
	stat = URCM_GetRequest(reqIndex,&request);

	if(URCM_STATUS_OK == stat)
	{
		//Convert the content identifier to program ID
		stat = URCM_RCM_ConvertContentIDtoProgID(request.initiator.content_identifier, &prog_id);
	}

	if(URCM_STATUS_OK == stat)
	{
		//Create conflict params
		xstat = URCM_XWrap_CreateConflictParams(&param_hndl);

		if(XSTATUS_OK == xstat)
		{
			//Set the conflict type
			xstat = URCM_XWrap_SetConflictType(param_hndl, E_XRCM_TYPE_DISK_SAVE);
		}

		if(XSTATUS_OK == xstat)
		{
			//Set the program ID.
			xstat = URCM_XWrap_SetProgramId(param_hndl, prog_id);
		}

		if(XSTATUS_OK == xstat)
		{
			//Set the target quota
			xstat = URCM_XWrap_SetTargetQuota(param_hndl, request.initiator.request_info.quota_id);
		}

		if(XSTATUS_OK == xstat)
		{
			//Generate conflict handle
			xstat = URCM_XWrap_GetConflictHandle(param_hndl, rcm_client_id, conf_hndl, (XBOOL*)&isConflict);
		}

		if(XSTATUS_OK == xstat)
		{
			//Release conflict params
			xstat = URCM_XWrap_ReleaseConflictParams(param_hndl);
		}

		if(XSTATUS_OK == xstat)
		{
			stat = URCM_STATUS_OK;
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}

	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for reqIndex: %d with conf_hndl: %d with stat: %d",reqIndex,*conf_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ReleaseConflict (XRCM_CONFLICT_HANDLE conf_hndl)
{
	//Release the conflict

	XDEBUG_DEFINE_FUNC("URCM_RCM_ReleaseConflict")

	URCM_STATUS stat = URCM_STATUS_OK;

	//Release the conflct
    stat = (URCM_STATUS)URCM_XWrap_ReleaseConflictHandle(conf_hndl, rcm_client_id);

	if(URCM_STATUS_OK != stat)
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_BuildSuggestionSets(XRCM_CONFLICT_HANDLE conf_hndl, URCM_INT_CONFLICTED_SET *sug_sets, USHORT *num_of_sets)
{
	//Build suggestion sets for resolving the given conflict

	XDEBUG_DEFINE_FUNC("URCM_RCM_BuildSuggestionSets")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT i=0,j=0;
	XRCM_JOB_HANDLE	 job_hndls[URCM_MAX_SUGGESTION_SETS][URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_SET  job_sets[URCM_MAX_SUGGESTION_SETS];

	for(i=0; i<URCM_MAX_SUGGESTION_SETS; i++)
	{
		job_sets[i].p_jobs = &job_hndls[i][0];
		job_sets[i].max_jobs = URCM_MAX_ITEMS_PER_SET;
		job_sets[i].actual_num_jobs = 0;
	}

	//Gets the sufficient set from RCM
	stat = URCM_RCM_GetQuerySets(conf_hndl,E_XRCM_QUERY_TYPE_SUFFICIENT_SET,URCM_MAX_SUGGESTION_SETS,NULL,job_sets,num_of_sets);

	for(i=0; (i < *num_of_sets) && (URCM_STATUS_OK == stat); i++) //Loop through all the sets
	{
		for(j=0; (j < job_sets[i].actual_num_jobs) && (URCM_STATUS_OK == stat); j++) //loop throgh all the items in each set
		{
			//Convert the job handle to content identifier
			stat = URCM_RCM_GetContentIDFromJob(job_sets[i].p_jobs[j],sug_sets[i].conflict_items[j].content_identifier,&sug_sets[i].conflict_items[j].item_type);

			if(URCM_STATUS_OK == stat)
			{
				sug_sets[i].conflict_items[j].content_identifier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
			}
		}

		if(URCM_STATUS_OK == stat)
		{
			//Set the number of items in each set
			sug_sets[i].no_of_items = job_sets[i].actual_num_jobs;

			//Set the target of each set
			sug_sets[i].target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
			sug_sets[i].target.target_identifier_len = 0;

			if(0 == i) //Set the set type
				sug_sets[i].type = URCM_CONFLICT_SET_TYPE_INITIATING;
			else
				sug_sets[i].type = URCM_CONFLICT_SET_TYPE_SUFFICIENT;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_BuildConflictItems(XRCM_CONFLICT_HANDLE conf_hndl,XRCM_QUERY_TYPE query_type,ULONG conflict_mask,URCM_REQUEST_TYPE init_type,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items)
{
	//Build conflicing items of the given conflict

	XDEBUG_DEFINE_FUNC("URCM_RCM_BuildConflictItems")

	URCM_STATUS stat = URCM_STATUS_OK;
	XRCM_JOB_HANDLE	 job_hndls[URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_HANDLE	 tot_job_hndls[URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_HANDLE	 dep_job_hndls[URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_SET  job_set;
	XUSHORT num_of_sets = 0;
	XUSHORT num_of_live_jobs = 0;
	XUSHORT num_of_dep_jobs = 0;

	job_set.p_jobs = job_hndls;
	job_set.max_jobs = URCM_MAX_ITEMS_PER_SET;
	job_set.actual_num_jobs = 0;

	//Query the affecting items depending on conflict
	stat = URCM_RCM_GetQuerySets(conf_hndl,query_type,1,NULL,&job_set,&num_of_sets);

	if(URCM_STATUS_OK == stat)
	{
		if(1 < num_of_sets)
			stat = URCM_STATUS_ERROR;
	}

	if(URCM_STATUS_OK == stat)
	{
		*num_of_items = 0;
		//Insert the queried affecting items into the conflcting items array.
		stat = URCM_RCM_InsertConlfictItems(&job_set,tot_job_hndls,conf_items,num_of_items,URCM_CONFLICT_ITEM_TYPE_AFFECTING);
	}

	if ((URCM_STATUS_OK == stat) && (URCM_CONFLICT_MASK_TUNER_IMMEDIATE == conflict_mask) && (URCM_REQUEST_TYPE_RECORD == init_type))
	{
		//Get live jobs and jobs dependent on live if the conflict is tuner immdiate
		stat = URCM_RCM_GetLiveJobs(conf_hndl,job_hndls,&num_of_live_jobs,dep_job_hndls,&num_of_dep_jobs);

		if(URCM_STATUS_OK == stat)
		{
			job_set.p_jobs = job_hndls;
			job_set.actual_num_jobs = num_of_live_jobs;

			//Insert live jobs into the conflcting items array
			stat = URCM_RCM_InsertConlfictItems(&job_set,tot_job_hndls,conf_items,num_of_items,URCM_CONFLICT_ITEM_TYPE_MONITORING);
		}

		if(URCM_STATUS_OK == stat)
		{
			job_set.p_jobs = dep_job_hndls;
			job_set.actual_num_jobs = num_of_dep_jobs;

			//Insert dependent jobs into the conflcting items array
			stat = URCM_RCM_InsertConlfictItems(&job_set,tot_job_hndls,conf_items,num_of_items,URCM_CONFLICT_ITEM_TYPE_MONITORING_DEPENDENT);
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		job_set.p_jobs = job_hndls;
		job_set.max_jobs = URCM_MAX_ITEMS_PER_SET;
		job_set.actual_num_jobs = 0;

		//Query initiating jobs of the conflict

		if((URCM_CONFLICT_MASK_TUNER_IMMEDIATE == conflict_mask) && (URCM_REQUEST_TYPE_LIVE == init_type))
			query_type = E_XRCM_QUERY_TYPE_MONITORING_MONITORED;
		else
			query_type = E_XRCM_QUERY_TYPE_INITIATING_JOBS;

		stat = URCM_RCM_GetQuerySets(conf_hndl,query_type,1,NULL,&job_set,&num_of_sets);
	}

	if(URCM_STATUS_OK == stat)
	{
		if(1 < num_of_sets)
			stat = URCM_STATUS_ERROR;
	}

	if(URCM_STATUS_OK == stat)
	{
		//Insert the initiating jobs into the conflcting items array
		job_set.actual_num_jobs = 1; //Only one initiating job is returned EPG
		stat = URCM_RCM_InsertConlfictItems(&job_set,tot_job_hndls,conf_items,num_of_items,URCM_CONFLICT_ITEM_TYPE_INITIATING);
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ResolveConflict(URCM_RESOLVE_CONFLICT_REQUEST* interface_data,XRCM_CONFLICT_HANDLE conf_hndl,URCM_CONFLICT_STATUS *conf_status)
{
	//Resolves/Tests the conflict by taking action on the set provided.

	XDEBUG_DEFINE_FUNC("URCM_RCM_ResolveConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT i=0;
	XRCM_JOB_HANDLE	 job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_SESSION_HANDLE session_hndl = XRCM_SESSION_HANDLE_ILLEGAL;
	BOOLEAN	is_resolved = TRUE;

	//Start the conflict session with RCM
	stat = (URCM_STATUS)URCM_XWrap_BeginConflictSession(conf_hndl,rcm_client_id,&session_hndl);

	if ((URCM_STATUS_OK == stat) && (XRCM_SESSION_HANDLE_ILLEGAL != session_hndl))
	{
		//Loopogh all the items in the provided set
		for(i=0; (i < interface_data->sel_conflict_set.no_of_items) && (URCM_STATUS_OK == stat); i++)
		{
			//Get job handle from content identifier
			stat = URCM_RCM_GetJobFromContentID(interface_data->sel_conflict_set.conflict_items[i].content_identifier,interface_data->sel_conflict_set.conflict_items[i].item_type,&job_hndl);

			if(URCM_STATUS_OK == stat)
			{
				if(XRCM_JOB_HANDLE_ILLEGAL == job_hndl)//skip the job if it is already deleted
					continue;

				//Add the job to resolution
				stat = (URCM_STATUS)URCM_XWrap_AddJobToResolution(conf_hndl,session_hndl,job_hndl,XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL);

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				stat = URCM_STATUS_OK;
			}
		}

		if(URCM_STATUS_OK == stat)
		{
			if(FALSE == interface_data->is_commit)
			{
				//Test the resolution
				stat = (URCM_STATUS)URCM_XWrap_TestResolution(conf_hndl,session_hndl,(XBOOL*)&is_resolved);

				if(URCM_STATUS_OK == stat)
				{
					if(TRUE == is_resolved)//Set the status accordingly
					{
						*conf_status = URCM_CONFLICT_STATUS_RESOLVED;
					}
					else
					{
						*conf_status = URCM_CONFLICT_STATUS_NOT_RESOLVED;
					}
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				//Commit resolution
				stat = (URCM_STATUS)URCM_XWrap_CommitResolution(conf_hndl,session_hndl,FALSE,(XBOOL*)&is_resolved);

				if(URCM_STATUS_OK == stat)
				{
					if(TRUE == is_resolved)//Set the status accordingly
					{
						XDEBUG_LOW_REPORT_0(0u,"Conflict resolved !!!");
						*conf_status = URCM_CONFLICT_STATUS_RESOLVED;
					}
					else
					{
						XDEBUG_LOW_REPORT_0(0u,"Conflict NOT YET resolved !!!");
						*conf_status = URCM_CONFLICT_STATUS_NOT_RESOLVED;
					}
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}
			}
		}

		if(URCM_STATUS_OK == stat)
		{
			//End the conflict session
			stat = (URCM_STATUS)URCM_XWrap_EndConflictSession(conf_hndl,rcm_client_id,session_hndl);

			if(URCM_STATUS_OK != stat)
			{
				stat = URCM_STATUS_ERROR;
			}
		}
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for conf_hndl: %d with conf_status: %d with stat: %d",conf_hndl,*conf_status,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetLiveJobs(XRCM_CONFLICT_HANDLE conf_hndl,XRCM_JOB_HANDLE *live_job_hndls,USHORT *num_of_live_jobs,XRCM_JOB_HANDLE *dep_job_hndls,USHORT *num_of_dep_jobs)
{
	//Get live jobs and jobs dependent on live

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetLiveJobs")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT i=0,j=0;
	XRCM_JOB_HANDLE	 temp_live_job_hndls[URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_HANDLE	 temp_dep_job_hndls[URCM_MAX_ITEMS_PER_SET];
	XRCM_JOB_SET  live_job_set;
	XRCM_JOB_SET  dep_job_set;
	XUSHORT num_of_sets = 0;
	XRCM_QUERY_PARAMETERS  query_param;

	*num_of_live_jobs = 0;
	*num_of_dep_jobs = 0;

	live_job_set.p_jobs = temp_live_job_hndls;
	live_job_set.max_jobs = URCM_MAX_ITEMS_PER_SET;
	live_job_set.actual_num_jobs = 0;

	//Query the monitoring jobs
	stat = URCM_RCM_GetQuerySets(conf_hndl,E_XRCM_QUERY_TYPE_MONITORING_MONITORED,1,NULL,&live_job_set,&num_of_sets);

	if(URCM_STATUS_OK == stat)
	{
		if(1 < num_of_sets)
			stat = URCM_STATUS_ERROR;
	}

	if(URCM_STATUS_OK == stat)
	{
		for(i=0; i < live_job_set.actual_num_jobs; i++)//Loop through all monitoring jobs
		{
			query_param.params.tuner_imm_param.job_handle = temp_live_job_hndls[i];

			dep_job_set.p_jobs = temp_dep_job_hndls;
			dep_job_set.max_jobs = URCM_MAX_ITEMS_PER_SET;
			dep_job_set.actual_num_jobs = 0;

			//Query the jobs dependent on monitoring job
			stat = URCM_RCM_GetQuerySets(conf_hndl,E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE,1,&query_param,&dep_job_set,&num_of_sets);

			if(URCM_STATUS_OK == stat)
			{
				if(1 < num_of_sets)
					stat = URCM_STATUS_ERROR;
			}

			if(URCM_STATUS_OK == stat)
			{
				if(0 != dep_job_set.actual_num_jobs)//Add dependent jobs to dependent array
				{
					for(j=0; j < dep_job_set.actual_num_jobs; j++)
					{
						dep_job_hndls[*num_of_dep_jobs] = temp_dep_job_hndls[j];

						(*num_of_dep_jobs)++;
					}
				}
				else //Add monitoring job to live jobs array only if there is no monitoring job on it.
				{
					live_job_hndls[*num_of_live_jobs] = temp_live_job_hndls[i];

					(*num_of_live_jobs)++;
				}
			}
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_InsertConlfictItems(XRCM_JOB_SET *job_set,XRCM_JOB_HANDLE *job_hndls,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items, URCM_CONFLICT_ITEM_TYPE type)
{
	//Inserts the items in the set into the conflicting items array avoiding duplicates.

	XDEBUG_DEFINE_FUNC("URCM_RCM_InsertConlfictItems")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT i=0,j=0;
	USHORT num_of_jobs = 0;

	num_of_jobs = *num_of_items;

	//Loop through all the items in the set
	for(i=0; (i < job_set->actual_num_jobs) && (URCM_STATUS_OK == stat);i++)
	{
		for(j=0; j < num_of_jobs; j++)//Loop through all the existing items in the job handles array
		{
			if(job_set->p_jobs[i] == job_hndls[j])
				break;
		}

		if(j == num_of_jobs)//If item doesn`t exist in the job handles array
		{
			//Conver the job to content identifier
			stat = URCM_RCM_GetContentIDFromJob(job_set->p_jobs[i],conf_items[*num_of_items].content_identifier,&conf_items[*num_of_items].item_type);

			if(URCM_STATUS_OK == stat)
			{
				//Add the job into the  job handles array
				job_hndls[*num_of_items] = job_set->p_jobs[i];

				//Add the item to conflicting items array
				conf_items[*num_of_items].content_identifier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;

				//Set the item type
				conf_items[*num_of_items].conflicting_type = type;

				(*num_of_items)++;

			}
		}
		else //If item exists in the job handles array
		{
			conf_items[j].conflicting_type = type; //Update the item type
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"Ended for item_type: %d with stat: %d",type,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetContentIDFromJob (XRCM_JOB_HANDLE	job, UBYTE* content_id, URCM_REQUEST_TYPE *request_type)
{
	//Creates content identifier from job handle

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetContentIDFromJob")

	URCM_STATUS stat = URCM_STATUS_OK;
	XRCM_JOB_SPECIFIC_INFO job_info;

	//Get the job info
	stat = (URCM_STATUS)URCM_XWrap_GetJobSpecificInfo(job,&job_info);

	if(URCM_STATUS_OK == stat)
	{
		//Convert RCM job type to URCM request type
		stat = URCM_RCM_ConvertJobToRequestType(job_info.job_type,request_type);

		if(URCM_STATUS_OK == stat)
		{
			if(URCM_REQUEST_TYPE_RECORD == *request_type)
			{
				if(E_XRCM_REC_JOB_STRATEGY_REMINDER == job_info.rec_job_strategy)
				{
					//Update the request type to reminder if statergy is reminder
					*request_type = URCM_REQUEST_TYPE_REMIND;
				}
			}

			if(XPROGRAM_ID_ILLEGAL != job_info.prog_id)
			{
				//If job info has valid prog ID, Convert prog ID to content identifier
				stat = URCM_RCM_ConvertProgIDtoContentID(job_info.prog_id,content_id);
			}
			else
			{
				//If job info has no valid prog ID, Convert xlocator to content identifier
				stat = URCM_RCM_ConvertLocatortoContentID(&(job_info.locator),content_id);
			}
		}
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for job_hndl: %d with request_type: %d with stat: %d",job,*request_type,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetJobFromContentID (UBYTE* content_id, URCM_REQUEST_TYPE request_type, XRCM_JOB_HANDLE *job)
{
	//Gets job handle from content identifier

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetJobFromContentID")

	URCM_STATUS stat = URCM_STATUS_OK;
	CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
	XLOCATOR locator;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;
	XPROGRAM_ID	 prog_id = XPROGRAM_ID_ILLEGAL;
	XRCM_REC_JOB_STRATEGY statergy = E_XRCM_REC_JOB_STRATEGY_UNDEF;

	//Get the tpe of content
	stat = (URCM_STATUS)CU_GetContentType(content_id,&content_type);

	if(URCM_STATUS_OK == stat)
	{
		//If content type s linear or service
		if((CU_CONTENT_TYPE_LINEAR == content_type) || (CU_CONTENT_TYPE_SERVICE == content_type) || (CU_CONTENT_TYPE_VOD == content_type))
		{
			//Convert content identifier into locator
			stat = URCM_RCM_ConvertContentIDtoLocator(content_id,&locator);

			if(URCM_STATUS_OK == stat)
			{
				//Convert URCM request type to RCM job type
				stat = URCM_RCM_ConvertRequestToJobType(request_type,&job_type);
			}

			if(URCM_STATUS_OK == stat)
			{
				//Get the RCM job using the locator
				stat = (URCM_STATUS)URCM_XWrap_GetJobByLocator(&locator,job_type,job);

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
		}
		else if(CU_CONTENT_TYPE_PVR == content_type) //If content type is PVR
		{
			//Convert content identifier into prog ID
			stat = URCM_RCM_ConvertContentIDtoProgID(content_id,&prog_id);

			if(URCM_STATUS_OK == stat)
			{
				if(URCM_REQUEST_TYPE_RECORD == request_type)
				{
					statergy = E_XRCM_REC_JOB_STRATEGY_RECORD;
				}
				else if(URCM_REQUEST_TYPE_REMIND == request_type)
				{
					statergy = E_XRCM_REC_JOB_STRATEGY_REMINDER;
				}
				else
				{
					stat = URCM_STATUS_ERROR;
				}

				if(URCM_STATUS_OK == stat)
				{
					//Get the RCM job using prog ID
					stat = (URCM_STATUS)URCM_XWrap_GetRecordJobByProgId(prog_id,job);

					if(URCM_STATUS_OK != stat)
					{
						stat = URCM_STATUS_ERROR;
					}
				}
			}
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for request_type: %d with job_hndl: %d with stat: %d",request_type,*job,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertContentIDtoLocator (UBYTE* content_id, XLOCATOR* locator)
{
	//Converts the content identifier into locator

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertContentIDtoLocator")

	URCM_STATUS stat = URCM_STATUS_OK;
	CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;
	CU_DVB_EVENT_REF cu_event_ref = {0};
	SERVICE_REF service_ref = {0};
	MW_EVENT_REF mw_event_ref = {0};
	MW_IP_PROGRAM_REF mw_ip_ref = {0};
	UBYTE		 uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

	//Get the content type
	stat = (URCM_STATUS)CU_GetContentType(content_id,&content_type);

	if(URCM_STATUS_OK == stat)
	{
		if(CU_CONTENT_TYPE_LINEAR == content_type)//If content type in linear
		{
			//Get the event reference fron content identifier
			stat = (URCM_STATUS)CU_GetContentReference(content_id,CU_GET_REF_TYPE_EVENT_REF,(void*)&cu_event_ref,sizeof(cu_event_ref));

			if(URCM_STATUS_OK == stat)
			{
				mw_event_ref.event_id = cu_event_ref.event_id;
				mw_event_ref.service_id = cu_event_ref.service_id;
				mw_event_ref.original_network_id = cu_event_ref.original_network_id;
				mw_event_ref.transport_stream_id = cu_event_ref.transport_stream_id;

				//Create locator from event reference
				stat = (URCM_STATUS)XMW_LOCATOR_EVENT_Make(XTRUE,mw_event_ref,&(locator->type.event));

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}
		else if(CU_CONTENT_TYPE_SERVICE == content_type)//If content type in service
		{
			//Get the service reference fron content identifier
			stat = (URCM_STATUS)CU_GetContentReference(content_id,CU_GET_REF_TYPE_SERVICE_REF,(void*)&service_ref,sizeof(service_ref));

			if(URCM_STATUS_OK == stat)
			{
				mw_event_ref.event_id = 0;
				mw_event_ref.service_id = service_ref.service_id;
				mw_event_ref.original_network_id = service_ref.original_network_id;
				mw_event_ref.transport_stream_id = service_ref.transport_stream_id;

				//Create locator from service reference
				stat = (URCM_STATUS)XMW_LOCATOR_EVENT_Make(XFALSE,mw_event_ref,&(locator->type.event));

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}
		else if(CU_CONTENT_TYPE_VOD == content_type)//If content type in VOD
		{
			//Get the uri from content identifier
			stat = (URCM_STATUS)CU_GetContentReference(content_id,CU_GET_REF_TYPE_CONTENT_INST_ID,(void*)uri,sizeof(uri));

			if(URCM_STATUS_OK == stat)
			{
				mw_ip_ref.tag = XLOCATOR_TYPE_IP_PROGRAM_URI;
				memcpy((void*)(mw_ip_ref.data.uri),(void*)uri,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

				//Create locator from uri
				stat = (URCM_STATUS)XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_ref,&(locator->type.ip_program));

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertLocatortoContentID (XLOCATOR	*locator, UBYTE* content_id)
{
	//Converts locator into content identifier

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertLocatortoContentID")

	URCM_STATUS stat = URCM_STATUS_OK;
	CU_DVB_EVENT_REF cu_event_ref = {0};
	SERVICE_REF service_ref = {0};
	MW_EVENT_REF mw_event_ref = {0};
	MW_IP_PROGRAM_REF mw_ip_ref = {0};
	CU_CONTENT_REFERENCE cu_content_ref = {0};
	BOOLEAN isValid = FALSE;
	XUCHAR  loc_type = XLOCATOR_TYPE_UNSPECIFIED;

	//Get the locator type
	stat = (URCM_STATUS)XMW_LOCATOR_GetType (locator,&loc_type);

	if(URCM_STATUS_OK == stat)
	{
		if(XLOCATOR_TYPE_EVENT_DVB_SI == loc_type)//If the locator type is DVB SI
		{
			//Get the event/service reference from locator
			stat = (URCM_STATUS)XMW_LOCATOR_EVENT_Read (&(locator->type.event),(XBOOL*)&isValid,&mw_event_ref);

			if(URCM_STATUS_OK == stat)
			{
				if(TRUE == isValid)
				{
				    cu_event_ref.event_id = mw_event_ref.event_id;
					cu_event_ref.service_id = mw_event_ref.service_id;
					cu_event_ref.original_network_id = mw_event_ref.original_network_id;
					cu_event_ref.transport_stream_id = mw_event_ref.transport_stream_id;

					//Create conetnt identifier from event ref
					stat = (URCM_STATUS)CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_LINEAR,(void*)&cu_event_ref,content_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

					if(URCM_STATUS_OK != stat)
					{
						stat = URCM_STATUS_ERROR;
					}
				}
				else
				{
					service_ref.service_id = mw_event_ref.service_id;
					service_ref.original_network_id = mw_event_ref.original_network_id;
					service_ref.transport_stream_id = mw_event_ref.transport_stream_id;

					//Create conetnt identifier from service ref
					stat = (URCM_STATUS)CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_SERVICE,(void*)&service_ref,content_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

					if(URCM_STATUS_OK != stat)
					{
						stat = URCM_STATUS_ERROR;
					}
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}
		else if(XLOCATOR_TYPE_IP_PROGRAM == loc_type)//If the locator type is IP
		{
			//Get uri from locator
			stat = (URCM_STATUS)XMW_LOCATOR_IP_PROGRAM_Read(&(locator->type.ip_program),&mw_ip_ref);

			if(URCM_STATUS_OK == stat)
			{
			    cu_content_ref.content_id = mw_ip_ref.data.uri;
			    cu_content_ref.content_instance_id = mw_ip_ref.data.uri;

				//Create conetnt identifier from content ref
				stat = (URCM_STATUS)CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,CU_CONTENT_TYPE_VOD,(void*)&cu_event_ref,content_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

				if(URCM_STATUS_OK != stat)
				{
					stat = URCM_STATUS_ERROR;
				}
			}
			else
			{
				stat = URCM_STATUS_ERROR;
			}
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertContentIDtoProgID (UBYTE* content_id, XPROGRAM_ID*	 prog_id)
{
	//Converts the content identifier into locator

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertContentIDtoProgID")

	URCM_STATUS stat = URCM_STATUS_OK;

	//Get the prog ID from content identifier
	stat = (URCM_STATUS)CU_GetContentReference(content_id,CU_GET_REF_TYPE_PROGRAM_ID,(void*)prog_id,sizeof(XPROGRAM_ID));

	if(URCM_STATUS_OK != stat)
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertProgIDtoContentID (XPROGRAM_ID	 prog_id, UBYTE* content_id)
{
	//Converts prog ID into content identifier

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertProgIDtoContentID")

	URCM_STATUS stat = URCM_STATUS_OK;

	//Create conetnt identifier from prog Id
	stat = (URCM_STATUS)CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_PVR,(void*)&prog_id,content_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

	if(URCM_STATUS_OK != stat)
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertConflictType(XRCM_CONFLICT_TYPE conflict_type, ULONG* conflict_mask)
{
	//Convert RCM conflict type to URCM conflict mask

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertConflictType")

	URCM_STATUS stat = URCM_STATUS_OK;

	switch(conflict_type)
	{
		case E_XRCM_TYPE_TUNER_IMMEDIATE:
						*conflict_mask = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
						break;

		case E_XRCM_TYPE_DISK_IMMEDIATE:
						*conflict_mask = URCM_CONFLICT_MASK_DISK_IMMEDIATE;
						break;
		default:
						*conflict_mask = URCM_CONFLICT_MASK_START;
						stat = URCM_STATUS_ERROR;
						break;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertJobToRequestType(RCM_JOB_TYPE job_type, URCM_REQUEST_TYPE *request_type)
{
	//Convert RCM job type to URCM request type

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertJobToRequestType")

	URCM_STATUS stat = URCM_STATUS_OK;

	switch(job_type)
	{
		case E_RCM_JOB_TYPE_RECORDING:
						*request_type = URCM_REQUEST_TYPE_RECORD;
						break;

		case E_RCM_JOB_TYPE_LIVE:
						*request_type = URCM_REQUEST_TYPE_LIVE;
						break;

		case E_RCM_JOB_TYPE_CDL:
						*request_type = URCM_REQUEST_TYPE_PDL;
						break;
		default:
						*request_type = URCM_REQUEST_TYPE_START;
						stat = URCM_STATUS_ERROR;
						break;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertRequestToJobType(URCM_REQUEST_TYPE request_type,RCM_JOB_TYPE *job_type)
{
	//Convert URCM request type to RCM job type

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertRequestToJobType")

	URCM_STATUS stat = URCM_STATUS_OK;

	switch(request_type)
	{
		case URCM_REQUEST_TYPE_RECORD:
		case URCM_REQUEST_TYPE_REMIND:
						*job_type = E_RCM_JOB_TYPE_RECORDING;
						break;

		case URCM_REQUEST_TYPE_LIVE:
						*job_type = E_RCM_JOB_TYPE_LIVE;
						break;

		case URCM_REQUEST_TYPE_PDL:
						*job_type = E_RCM_JOB_TYPE_CDL;
						break;
		default:
						*job_type = E_RCM_JOB_TYPE_UNDEF;
						stat = URCM_STATUS_ERROR;
						break;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertConflictNotification(ULONG notification,URCM_CONFLICT_NOTIFICATION *conflict_notification)
{
	//Convert RCM notification to URCM notification

	XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertConflictNotification")

	URCM_STATUS stat = URCM_STATUS_OK;

	switch(notification)
	{
		case E_XRCM_NOTIFY_CONFLICT_OPENED:
						*conflict_notification = URCM_CONFLICT_NOTIFICATION_OPENED;
						break;

		case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
						*conflict_notification = URCM_CONFLICT_NOTIFICATION_RESOLVED;
						break;

		case E_XRCM_NOTIFY_CONFLICT_UPDATED:
						*conflict_notification = URCM_CONFLICT_NOTIFICATION_UPDATED;
						break;
		default:
						*conflict_notification = URCM_CONFLICT_NOTIFICATION_START;
						stat = URCM_STATUS_ERROR;
						break;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_GetStartTimeAndDuration (XLOCATOR* locator, ULONG* start_time, ULONG* duration)
{
	//Gets start time and duration from

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetStartTimeAndDuration")

	URCM_STATUS stat = URCM_STATUS_OK;
	STATUS api_stat = OK;
	MW_EVENT_REF mw_event_ref;
	BOOLEAN isValid = FALSE;
	GENRE_SCH_GRID_EVENT event_info = {0};
	NDS_TIME	Pftime;

#ifndef FEATURE_EMD_SUPPORT
	SERVICE_REF service_ref;
	DVB_EVENT_REF event_ref;
	BOOLEAN isFound = FALSE;
	USHORT		Pfev_id = 0;
#else
	LOCATOR     loc;
#endif

	//Get service reference from locator
	stat = (URCM_STATUS)XMW_LOCATOR_EVENT_Read (&(locator->type.event),(XBOOL*)&isValid,&mw_event_ref);

	if(URCM_STATUS_OK == stat)
	{
#ifndef FEATURE_EMD_SUPPORT
		service_ref.service_id = mw_event_ref.service_id;
		service_ref.original_network_id = mw_event_ref.original_network_id;
		service_ref.transport_stream_id = mw_event_ref.transport_stream_id;

		//Start PF event query
		api_stat = APIPfCommenceEventPFEnquiry();

		if(OK == api_stat)
		{
			//Get the present event on the service
			api_stat = APIPfEvent(&service_ref, 0,&Pftime,&event_info.event_duration,&Pfev_id);

			if ((OK == api_stat) && (Pfev_id == mw_event_ref.event_id))//If the event id is same
			{
				//Store times from present event
				event_info.event_start_day = Pftime.mjd;
				event_info.event_start_time = Pftime.mutc;
				isFound = TRUE;
			}
			else
			{

				//Get the following event on the service
				api_stat = APIPfEvent(&service_ref, 1,&Pftime,&event_info.event_duration,&Pfev_id);

				if ((OK == api_stat) && (Pfev_id == mw_event_ref.event_id))//If the event id is same
				{
					//Store times from following event
					event_info.event_start_day = Pftime.mjd;
					event_info.event_start_time = Pftime.mutc;
					isFound = TRUE;
				}
			}

			//Stop PF event query
			api_stat = APIPfFinishEventPFEnquiry();
		}

		if(FALSE == isFound) //If not found in PF
		{
			event_ref.event_id = mw_event_ref.event_id;
			event_ref.service_id = mw_event_ref.service_id;
			event_ref.original_network_id = mw_event_ref.original_network_id;
			event_ref.transport_stream_id = mw_event_ref.transport_stream_id;

			//Get event info from schedule
			api_stat = APISchGetEventInfoByEventId(&event_ref, &event_info,0);
		}
#else
		loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
		loc.loc.evt_ref.event_id = mw_event_ref.event_id;
		loc.loc.evt_ref.service_id = mw_event_ref.service_id;
		loc.loc.evt_ref.original_network_id = mw_event_ref.original_network_id;
		loc.loc.evt_ref.transport_stream_id = mw_event_ref.transport_stream_id;


		api_stat = DVBEIM_GetSchGridEventInfo(&loc, &event_info);
#endif

		if(OK == api_stat)
		{
			*duration = event_info.event_duration * 1000;

			Pftime.mjd = event_info.event_start_day;
			Pftime.mutc = event_info.event_start_time;

			//Convert NDS time to ANSI time
			api_stat = APINdsTimeToAnsiTimeType(&Pftime,start_time);
		}

		if(OK == api_stat)
		{
			stat = URCM_STATUS_OK;
		}
		else
		{
#ifdef FEATURE_EMD_SUPPORT
            if(api_stat == WARN_NOT_AVAILABLE)
            {
                stat = URCM_STATUS_METADATA_NOT_AVAILABLE;
            }
#else
			stat = URCM_STATUS_ERROR;
#endif
		}

	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_CacheAdd (URCM_INT_CONFLICT_INITIATOR *initiator, ULONG conflict, XRCM_CONFLICT_HANDLE conflict_hndl)
{
	//Add a item into conflict cache

	XDEBUG_DEFINE_FUNC("URCM_RCM_CacheAdd")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT oldIndex = 0;
	USHORT newIndex = URCM_RCM_CONFLICT_CACHE_SIZE;
	USHORT oldestCachIndex = URCM_RCM_CONFLICT_CACHE_SIZE;
	USHORT oldLiveIndex = URCM_RCM_CONFLICT_CACHE_SIZE;
	ULONG  oldestCachVal = 0xFFFFFFFF;
	BOOLEAN isSame = FALSE;

	for(oldIndex = 0; oldIndex < URCM_RCM_CONFLICT_CACHE_SIZE; oldIndex++)//Loop through all the cache
	{
		if(TRUE  == conflictCache[oldIndex].isUsed)//Check for empty slot in cache
		{
			isSame = URCM_isInitiatorSame(initiator,&(conflictCache[oldIndex].initiator));

			if ((TRUE == isSame) && (conflictCache[oldIndex].conflct == conflict)) //If matching item found
			{
				break;
			}
			else
			{
				//Find oldest deletable item
				if ((URCM_CONFLICT_MASK_DISK_SAVE == conflictCache[oldIndex].conflct) && (oldestCachVal > conflictCache[oldIndex].cacheVal))
				{
					oldestCachIndex = oldIndex;
					oldestCachVal = conflictCache[oldIndex].cacheVal;
				}
				else if(URCM_REQUEST_TYPE_LIVE == conflictCache[oldIndex].initiator.request_type)//Find old live cache item
				{
					oldLiveIndex = oldIndex;
				}
			}
		}
		else if(URCM_RCM_CONFLICT_CACHE_SIZE == newIndex)//Empty cache found
		{
			newIndex = oldIndex;
		}
	}

	if(URCM_RCM_CONFLICT_CACHE_SIZE == oldIndex) //Match is not found
	{
		if(URCM_REQUEST_TYPE_LIVE == initiator->request_type)//If the new item is live
		{
			if(URCM_RCM_CONFLICT_CACHE_SIZE != oldLiveIndex)//Delete old live cache item
			{
				stat = URCM_RCM_ReleaseConflict(conflictCache[oldLiveIndex].conflict_hndl);

				newIndex = oldLiveIndex;
			}
		}
		else if(URCM_CONFLICT_MASK_DISK_SAVE == conflict)//If the new conflict is disk save
		{
			if(URCM_RCM_CONFLICT_CACHE_SIZE != oldestCachIndex)//Delete oldest disk save conflict
			{
				stat = URCM_RCM_ReleaseConflict(conflictCache[oldestCachIndex].conflict_hndl);

				newIndex = oldestCachIndex;
			}
		}
		else if(URCM_RCM_CONFLICT_CACHE_SIZE == newIndex)//No empty slot in cache
		{
			/*if(URCM_RCM_CONFLICT_CACHE_SIZE != oldestCachIndex)//Delete oldest deletable cache item
			{
				stat = URCM_RCM_ReleaseConflict(conflictCache[oldestCachIndex].conflict_hndl);

				newIndex = oldestCachIndex;
			}
			else*/
			{
				stat = URCM_STATUS_ERROR;  //No deletable cache item (disk save is not a delatable cache item) and the above code shall be uncommented when we have a deletable type of cache items
			}
		}

		if(URCM_STATUS_OK == stat)
		{
			conflictCache[newIndex].isUsed = TRUE;
			conflictCache[newIndex].conflct = conflict;
			conflictCache[newIndex].conflict_hndl = conflict_hndl;
			conflictCache[newIndex].cacheVal = ++cacheVal;
			memcpy((void*)&(conflictCache[newIndex].initiator),(void*)initiator,sizeof(URCM_INT_CONFLICT_INITIATOR));
		}
	}
	else //Match found
	{
		if ((URCM_REQUEST_TYPE_LIVE == conflictCache[oldIndex].initiator.request_type) || (URCM_CONFLICT_MASK_DISK_SAVE == conflictCache[oldIndex].conflct))//LTC  and disk save can have matching cache entry
		{
			if(conflictCache[oldIndex].conflict_hndl != conflict_hndl)//Update cache with new conflict handle
			{
				stat = URCM_RCM_ReleaseConflict(conflictCache[oldIndex].conflict_hndl);
				conflictCache[oldIndex].conflict_hndl = conflict_hndl;
			}
			conflictCache[oldIndex].cacheVal = ++cacheVal;
		}
		else //RTC,DIC can not have a maching item
		{
			stat = URCM_STATUS_ERROR;
		}
	}

	XDEBUG_LOW_REPORT_4(0u,"Ended for request_type: %d and conflict_type: %d and conflict_hndl: %d with stat: %d",initiator->request_type,conflict,conflict_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_CacheFindByType (URCM_INT_CONFLICT_INITIATOR *initiator, ULONG conflict, XRCM_CONFLICT_HANDLE *conflict_hndl)
{
	//Find a conflict item from cache by type and initiator

	XDEBUG_DEFINE_FUNC("URCM_RCM_CacheFindByType")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT indx = 0;
	BOOLEAN isSame = FALSE;

	*conflict_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;

	//Loop though all items in cache
	for(indx = 0; indx < URCM_RCM_CONFLICT_CACHE_SIZE; indx++)
	{
		if(TRUE  == conflictCache[indx].isUsed)
		{
			//Match for initiator and type
			isSame = URCM_isInitiatorSame(initiator,&(conflictCache[indx].initiator));

			if ((TRUE == isSame) && (conflictCache[indx].conflct == conflict))
			{
				*conflict_hndl = conflictCache[indx].conflict_hndl;
				conflictCache[indx].cacheVal = ++cacheVal;
				break;
			}
		}
	}

	XDEBUG_LOW_REPORT_4(0u,"Ended for request_type: %d and conflict_type: %d with conflict_hndl: %d and stat: %d",initiator->request_type,conflict,*conflict_hndl,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_CacheFindByHndl (XRCM_CONFLICT_HANDLE conflict_hndl, URCM_INT_CONFLICT_INITIATOR *initiator, ULONG *conflict)
{
	//Find a conflict item from cache by conflict handle

	XDEBUG_DEFINE_FUNC("URCM_RCM_CacheFindByHndl")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT indx = 0;

	//Loop though all items in cache
	for(indx = 0; indx < URCM_RCM_CONFLICT_CACHE_SIZE; indx++)
	{
		if(TRUE  == conflictCache[indx].isUsed)
		{
			if (conflictCache[indx].conflict_hndl == conflict_hndl)//Match for conflict handle
			{
				memcpy((void*)initiator,(void*)&(conflictCache[indx].initiator),sizeof(URCM_INT_CONFLICT_INITIATOR));
				*conflict = conflictCache[indx].conflct;
				conflictCache[indx].cacheVal = ++cacheVal;
				break;
			}
		}
	}

	if(URCM_RCM_CONFLICT_CACHE_SIZE == indx)
	{
		stat = URCM_STATUS_ERROR;//Error if handle not found
	}

	XDEBUG_LOW_REPORT_4(0u,"Ended for conflict_hndl: %d with request_type: %d and conflict_type: %d and stat: %d",conflict_hndl,initiator->request_type,*conflict,stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_CacheDel (XRCM_CONFLICT_HANDLE conflict_hndl)
{
	//Delete a item into conflict cache

	XDEBUG_DEFINE_FUNC("URCM_RCM_CacheDel")
	URCM_STATUS stat = URCM_STATUS_OK;

	stat = URCM_InternalCacheDel(conflict_hndl);
	if (stat == URCM_STATUS_OK){
		stat = URCM_RCM_ReleaseConflict(conflict_hndl); //Release conflict handle
	}

	return stat;
}

static URCM_STATUS URCM_InternalCacheDel(XRCM_CONFLICT_HANDLE conflict_hndl)
{
	//Delete a conflict item from urcm local cache

	XDEBUG_DEFINE_FUNC("URCM_InternalCacheDel")
	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT indx = 0;

	//Loop though all items in cache
	for(indx = 0; indx < URCM_RCM_CONFLICT_CACHE_SIZE; indx++)
	{
		if(TRUE  == conflictCache[indx].isUsed)
		{
			if (conflictCache[indx].conflict_hndl == conflict_hndl)//Match for conflict handle
			{
				conflictCache[indx].isUsed = FALSE;
				conflictCache[indx].conflct = URCM_CONFLICT_MASK_START;
				conflictCache[indx].conflict_hndl = XRCM_CONFLICT_HANDLE_ILLEGAL;
				conflictCache[indx].cacheVal = 0;
				memset((void*)&(conflictCache[indx].initiator),0,sizeof(URCM_INT_CONFLICT_INITIATOR));
				break;
			}
		}
	}

	if(URCM_RCM_CONFLICT_CACHE_SIZE == indx)
	{
		stat = URCM_STATUS_ERROR;//Error if handle not found
	}

	XDEBUG_LOW_REPORT_2(0u,"Ended for conflict_hndl: %d with stat: %d",conflict_hndl,stat);

	return stat;
}

static URCM_STATUS URCM_RCM_GetQuerySets(XRCM_CONFLICT_HANDLE conflict_hndl,XRCM_QUERY_TYPE query,USHORT max_sets,XRCM_QUERY_PARAMETERS*  query_param,
																															 XRCM_JOB_SET *job_sets, USHORT* num_sets)
{
	//Queries the items/sets from RCM

	XDEBUG_DEFINE_FUNC("URCM_RCM_GetQuerySets")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	XRCM_SESSION_HANDLE session_hndl = XRCM_SESSION_HANDLE_ILLEGAL;
	XRCM_QUERY_HANDLE   query_hndl = XRCM_QUERY_HANDLE_ILLEGAL;
	int num_of_sets = 0;

	if ((XSTATUS_OK == xstat) && (XRCM_CONFLICT_HANDLE_ILLEGAL != conflict_hndl))
	{
		//Begin conflict session
		xstat = URCM_XWrap_BeginConflictSession(conflict_hndl,rcm_client_id,&session_hndl);
	}

	if ((XSTATUS_OK == xstat) && (XRCM_SESSION_HANDLE_ILLEGAL != session_hndl))
	{
		//Open the query
		xstat = URCM_XWrap_OpenQueryWithParams(conflict_hndl,session_hndl,query,XFALSE,query_param,&query_hndl);
	}

	if ((XSTATUS_OK == xstat) && (XRCM_QUERY_HANDLE_ILLEGAL != query_hndl))
	{
		if(E_XRCM_QUERY_TYPE_SUFFICIENT_SET == query)
		{
			//Query the next sets for sufficient set query
			xstat = URCM_XWrap_QueryGetNextSets(conflict_hndl,session_hndl,query_hndl,max_sets,job_sets,&num_of_sets);
		}
		else
		{
			//Query the next jobs for all other quries
			num_of_sets = 1;
			xstat = URCM_XWrap_QueryGetNextJobs(conflict_hndl,session_hndl,query_hndl,job_sets);
		}
	}

	if(XSTATUS_OK == xstat)
	{
		//Close the query
		*num_sets = (USHORT)num_of_sets;
		xstat = URCM_XWrap_CloseQuery(conflict_hndl,session_hndl,query_hndl);
	}

	if(XSTATUS_OK == xstat)
	{
		//End the conflict session
		xstat = URCM_XWrap_EndConflictSession(conflict_hndl,rcm_client_id,session_hndl);
	}

	if(XSTATUS_OK == xstat)
	{
		stat = URCM_STATUS_OK;
	}
	else
	{
		stat = URCM_STATUS_ERROR;
	}

	XDEBUG_LOW_REPORT_3(0u,"Ended for conflict_hndl: %d and query_type: %d with stat: %d",conflict_hndl,query,stat);

	return stat;
}

/*============================================================================*/
XSTATUS URCM_RCM_NotifyCallback(ULONG notification, ULONG payload)
{
	//Callback function to notify immediate conflict status

	XDEBUG_DEFINE_FUNC("URCM_RCM_NotifyCallback")

	URCM_STATUS stat = URCM_STATUS_OK;
	XSTATUS		xstat = XSTATUS_OK;
	URCM_MSG 	msg;

	XDEBUG_LOW_REPORT_1(0u,"Called for notification: %d",notification);

	msg.module = URCM_RCM_MODULE;
	msg.type   = URCM_MSG_TYPE_RCM_NOTIFICATION;
	msg.data   = notification;
	msg.data1  = payload;

	//Self post the message
	stat = URCM_SendMsg(&msg);

	if(URCM_STATUS_OK == stat)
		xstat = XSTATUS_OK;
	else
		xstat = XSTATUS_ERROR;

	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);

	return xstat;
}

/*============================================================================*/
static BOOLEAN URCM_isInitiatorSame (URCM_INT_CONFLICT_INITIATOR *initiator1, URCM_INT_CONFLICT_INITIATOR *initiator2)
{
	//Matches the two initiators

	BOOLEAN isSame = FALSE;

	//Match request type and content ID length
	if ((initiator1->request_type == initiator2->request_type) && (initiator1->content_identifier_len == initiator2->content_identifier_len))
	{
		//Match the content IDs
		if(!(memcmp((void*)(initiator1->content_identifier),(void*)(initiator2->content_identifier),initiator1->content_identifier_len)))
		{
			//Match the target type and target ID lengths
			if((initiator1->target.target_type == initiator2->target.target_type) && (initiator1->target.target_identifier_len == initiator2->target.target_identifier_len))
			{
				//Match target IDs
				if(!(memcmp((void*)(initiator1->target.target_identifier),(void*)(initiator2->target.target_identifier),initiator1->target.target_identifier_len)))
				{
					//Match request specific data
					switch(initiator1->request_type)
					{
						case URCM_REQUEST_TYPE_TBR:

										if((initiator1->request_info.tbr_info.start_time == initiator2->request_info.tbr_info.start_time) && (initiator1->request_info.tbr_info.duration == initiator2->request_info.tbr_info.duration))
											isSame = TRUE;
										break;

						case URCM_REQUEST_TYPE_LIVE:

										if(initiator1->request_info.context_id == initiator2->request_info.context_id)
												isSame = TRUE;
											break;

						case URCM_REQUEST_TYPE_QUOTA_TRANSFER:

										if(initiator1->request_info.quota_id  == initiator2->request_info.quota_id)
												isSame = TRUE;
											break;
						default:
								isSame = TRUE;
								break;
					}
				}
			}
		}
	}

	return isSame;
}

/*============================================================================*/

ULONG URCM_GetXClientID(void)
{
    return (ULONG)(rcm_client_id);
}

/*============================================================================*/
static URCM_STATUS URCM_RCM_ConvertToContentID(UBYTE* in_content_id, UBYTE* out_content_id, CU_CONTENT_TYPE out_cont_type)
{
    XDEBUG_DEFINE_FUNC("URCM_RCM_ConvertToContentID")
	URCM_STATUS stat = URCM_STATUS_ERROR;
	XPROGRAM_ID	prog_id = XPROGRAM_ID_ILLEGAL;
	STATUS api_stat = OK;
	LOCATOR xtv_locator = {0};
	LOCATOR dvb_locator = {0};
	CU_CONTENT_TYPE in_cont_type = CU_CONTENT_TYPE_INVALID;
	CU_CONTENT_SOURCE source = CU_CONTENT_SOURCE_INVALID;
	void *content_data = NULL;

	do
	{
		//Get the content type
		stat = (URCM_STATUS)CU_GetContentType(in_content_id, &in_cont_type);

		if(URCM_STATUS_OK != stat)
			break;

		if (in_cont_type == out_cont_type)
		{
			memcpy(out_content_id, in_content_id, strlen((const char *)in_content_id) + 1);
			stat = URCM_STATUS_OK;
			break;
		}

		if (CU_CONTENT_TYPE_PVR == in_cont_type)
		{
			stat = URCM_RCM_ConvertContentIDtoProgID(in_content_id, &prog_id);
			xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
			xtv_locator.loc.xtv_prog_id = prog_id;
		}
		/* Extend for other cont_type */

		switch(out_cont_type)
		{
			case CU_CONTENT_TYPE_LINEAR:
				api_stat = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&xtv_locator, &dvb_locator);

				if(OK != api_stat)
				{
					stat = URCM_STATUS_ERROR;
					break;
				}

				content_data = &dvb_locator.loc.evt_ref;
				source = CU_CONTENT_SOURCE_LOCAL;
				in_cont_type = CU_CONTENT_TYPE_LINEAR;
				break;

			default:
				stat = URCM_STATUS_ERROR;
				break;
		}

		if(URCM_STATUS_OK != stat)
			break;

		//Create content identifier from event ref
		stat = (URCM_STATUS) CU_CreateContentIdentifier(
								source, in_cont_type, (void*)content_data,
								out_content_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
	}while(XFALSE);

	XDEBUG_LOW_REPORT_3(0u,"in_content_id[%s] out_content_id[%s] stat=%d", in_content_id, out_content_id, stat);
	return stat;
}


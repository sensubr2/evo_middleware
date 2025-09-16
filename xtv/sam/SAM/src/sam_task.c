/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "sam.h"
#include "xtvtypes_new_xi64.h"
#include "xtvfsapi.h"
#include "sam_task.h"
#include "sam_fs.h"
#include "sam_config.h"
#include "sam_session.h"
#include "sam_pq.h"
#include "sam_2_lnx.h"
#include "xporting.h"
#include "x37_xdevman.h"
#include "xstring.h"
#include <stdlib.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include "xtvser_common.h"
#include "alarm.h"
#ifdef IRIS_EXTERNAL_FS_SUPPORT
#define IRIS_SAM_CLIENT_ID          16
#endif


#if defined(WIN32) || defined(WIN64)
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#endif /* Def WIN32 or Def WIN64 */

/*This should have been defined in 'fcntl.h'.
 * Once the definition is available in all project tool-chains
 * this should be removed.*/
#ifndef O_TMPFILE

#ifndef __O_DIRECTORY
#define __O_DIRECTORY  0200000
#endif

#ifndef __O_TMPFILE
#define __O_TMPFILE   (020000000 | __O_DIRECTORY)
#endif

#define O_TMPFILE   __O_TMPFILE

#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("sam_task.c",SAM);

/* Sizes of data structures*/
#define SAM_STACK_SIZE			4096
#define SAM_QUEUE_SIZE			204
#define SAM_QUEUE_ITEM_SIZE		sizeof(SAM_TASK_MESSAGE)
#define MAX_OPEN_HANDLES		32
#define samroot 				"\\sam"
#define clustersize 			( 32*1024 )
#define ADIRENT 				( 0x10 )


#define PATH_LENGTH  			256

/* FILE_DELETION_THRESHOLD value would be defined in defines.mk based on project.
 * So that, project can decide the no.of files deletion per iteration based on performance */
#ifndef FILE_DELETION_THRESHOLD
#define FILE_DELETION_THRESHOLD 8
#endif /* FILE_DELETION_THRESHOLD */
#define SAM_MAX_DEVICE_WAIT_TIME	60000


/*****************************************************************************\
\Constants
\*****************************************************************************/

extern SAM_CLIENT_DATA client_master[MAX_CLIENTS];
extern SAM_QUOTA_LIST SamqQuotaList[MAX_QUOTA_PARTITION];
extern SAM_CONFIGURATION_DATA SamQuotaConfiguration;



XI64 currentusage;


static _SAM_TASK_STATE s_sam_task_current_state = SAM_TASK_STATE_UNINITIALIZED ;
XULONG sam_task_handle;

void *s_ClientSem[MAX_CLIENTS + 1] ;
static XBOOL is_sam_initialised = XFALSE;

XBOOL sam_task_initialised = XFALSE;
XBOOL sam_quota_initialised = XFALSE;


static void *sam_critical_sem;
static XLONG SAM_MSG_QUEUE_LENGTH = 0;

static XULONG samdevmanhandle;

extern int GetUserContext();


XCHAR TempBuffer[MAX_WRITE_CHUNK_SIZE];




char g_currentDir[PATH_LENGTH];

typedef struct _rmdata
{
	XCHAR recname[PATH_LENGTH];
	XBOOL isdir;
}rmdata;

rmdata filelist[FILE_DELETION_THRESHOLD];


static XULONG PathCount;

static SAM_TASK_MESSAGE g_Message;

#ifdef SAM_DELETION_TIMER_IN_MILLI

static ALARM_REL del_alarm;

#endif



/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/

XLONG SamChangeState(SAM_TASK_EVENT event);
void Sammaintask(void *v);
XLONG SamHandleNewReq(SAM_TASK_MESSAGE * message);
XLONG SamHandleOpen (SAM_OPEN_DATA * data, XLONG client_id);
XLONG handleclose (SAM_CLOSE_DATA * data, XLONG client_id);
XLONG handlewrite (SAM_WRITE_DATA * data, XLONG * bytesrdwr, XLONG client_id);
XLONG handlerename (SAM_RENAME_DATA * data, XLONG client_id);
XLONG handlemkdir(SAM_MKDIR_DATA * data, XLONG client_id);
XLONG handlermdir (SAM_RMDIR_DATA * data, XLONG client_id);
XLONG handlermdirasync (SAM_RMDIR_ASYNC_DATA * data, XLONG client_id);
XLONG handlermdironly (SAM_RMDIR_DATA * data, XLONG client_id);
XLONG rmdirsync (SAM_RMDIR_DATA * data, XLONG client_id, XBOOL is_enumerate_req);

XLONG handleisdir(SAM_ISDIR_DATA * data, XLONG client_id);
XLONG handleread (SAM_READ_DATA * data, XLONG * bytesrdwr, XLONG client_id);
XLONG handlegetsize(SAM_GETSIZE_DATA * data, XLONG client_id);
XLONG handleseek(SAM_SEEK_DATA * data, XLONG client_id);
XLONG handlepseek(SAM_SEEK_DATA * data, XLONG client_id);

XLONG handletell(SAM_TELL_DATA * data, XLONG client_id);
XLONG handletruncate(SAM_TRUNCATE_DATA * data, XLONG client_id);
XLONG handleflush(SAM_FILE_FLUSH * data, XLONG client_id);

#if 0
XLONG handlefileflush(SAM_FILE_FLUSH *data, XLONG client_id);
XLONG handlefiledivide(SAM_FILE_DIVIDE *data, XLONG client_id);
XLONG handlesetsize(SAM_SET_SIZE * data, XLONG client_id);
#endif
XLONG handledelete(SAM_DELETE_DATA * data, XLONG client_id);
XLONG handledeleteall(SAM_DELETE_ALL_DATA * data, XLONG client_id);
XLONG handlestat(SAM_STAT_DATA * data, XLONG client_id);
SAM_STATUS CreateClientSems(void);
XLONG QuotaSizeLimitCheck(XLONG client_id, XLONG file_handle, XLONG bytes_to_write, int flags);
XLONG CheckClientDirectories(SAM_CLIENT_DATA client_info[], XLONG num_clients);
XLONG UnInitialiseSam(void);
XLONG UnInitialiseSamTask(void);
XLONG UnInitialiseSamQuota(void);


XLONG InitialiseSam(void);
XLONG InitialiseSamTask(void);
XLONG InitialiseSamQuota(void);

XLONG IsInitialised_SamTask(void);
XLONG IsInitialised_SamQuota(void);



XLONG SamGetMessageFromTaskMessageQueue(SAM_TASK_MESSAGE *message);
XLONG SamTaskQueuePeek(void);
void PopulateClientQuota(void);
XLONG SamDirEnumcb(XCHAR * path,xtvfsStatusObject * pstat);
XLONG SamRmDirEnumcb(XCHAR * path,xtvfsStatusObject * pstat);
XLONG SamXTVFSRecDel(XLONG count );
XLONG getxtvfsfilename( XCHAR * path, XLONG client_id, const XCHAR * samfilename, XLONG is_dir);
XSTATUS RegisterSamDevman(void);
SAM_STATUS SAMTaskTerminate(void);
XLONG SamTaskInit(void);
XBOOL isInDepth(const char * path);


#ifdef SAM_DELETION_TIMER_IN_MILLI
PRVFUNC XSTATUS Sam_DelAlarmCallback (struct _ALARM_REL *pTimer);
#endif


PRVFUNC XLONG GetLnxMode( XLONG mode );
PRVFUNC XLONG GetLinuxOpenFlag(XLONG flags );
XLONG SamLinuxDirEnumcb(SAMSTAT *pstat);
XLONG SamLnxRmDirEnumcb(SAMSTAT * pstat);
XLONG SamLnxRecDel(XLONG count );



/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


XLONG InitialiseSam(void)
{
	if(!is_sam_initialised){
		is_sam_initialised=XTRUE;
	}
	return 0;
}
/*=========================================================================*/

XLONG InitialiseSamTask(void)
{
	if(!sam_task_initialised){
		sam_task_initialised=XTRUE;
	}
	return 0;
}
/*=========================================================================*/
XLONG InitialiseSamQuota(void)
{
	if(!sam_quota_initialised){
		sam_quota_initialised=XTRUE;
	}
	return 0;
}
/*=========================================================================*/
XLONG UnInitialiseSamTask(void)
{
	if(sam_task_initialised){
		sam_task_initialised=XFALSE;
	}
	return 0;
}
/*=========================================================================*/

XLONG UnInitialiseSamQuota(void)
{
	if(sam_quota_initialised){
		sam_quota_initialised=XFALSE;
	}
	return 0;
}
/*=========================================================================*/



XLONG UnInitialiseSam(void)
{
	if(is_sam_initialised){
		is_sam_initialised=XFALSE;
	}
	return 0;
}
/*=========================================================================*/

XLONG IsInitialised_Sam(void)
{
	return (SAM_STATUS)is_sam_initialised;
}
/*=========================================================================*/

XLONG SamTaskInit(void)
{
	XDEBUG_DEFINE_FUNC(SamTaskInit)
	XLONG status = X_ERROR ;
	XDEBUG_APIENTER_0(0u,"SamTaskInit");

	status = SamChangeState(SAM_TASK_EVENT_INIT);
	//XERR_GO_P(X_OK,stat);

	return status;
}
/*=========================================================================*/

SAM_STATUS SAMTaskTerminate(void)
{
	XDEBUG_DEFINE_FUNC(SAMTaskTerminate)
	SAM_STATUS 			status = X_ERROR;
	status = UnInitialiseSam();
	status = SamChangeState(SAM_TASK_EVENT_TERM);
	return status;
}
/*=========================================================================*/

XLONG SamChangeState(SAM_TASK_EVENT sam_task_current_event){
	XDEBUG_DEFINE_FUNC(SamChangeState)
	XSTATUS 			status = X_ERROR;

	XDEBUG_APIENTER_2(0u,"SamChangeState.state = %d Event = %d",s_sam_task_current_state,sam_task_current_event);

	switch (s_sam_task_current_state)
	{
		case SAM_TASK_STATE_UNINITIALIZED:
		{
			switch (sam_task_current_event)
			{
				case SAM_TASK_EVENT_INIT:
				{
					status = X_NDS_OS_CreateProcess( 	"SAM",
														Sammaintask,
														X_NDS_OS_PRIORITY_81,
														SAM_STACK_SIZE,
														SAM_QUEUE_SIZE,
														sizeof(SAM_TASK_MESSAGE),
														&sam_task_handle );

					XDEBUG_LOW_REPORT_1(0u,"X_NDS_OS_CreateProcess stat = %d ",status);

					if(!status)
					{
						s_sam_task_current_state = SAM_TASK_STATE_ACTIVE;
					}
				}
					break;

				case SAM_TASK_EVENT_TERM:
				case SAM_TASK_EVENT_UNDEF:
				{
					XDEBUG_LOW_REPORT_0(0u,"SAM_TASK Event term/undef");
				}
					break;
				default :
					XDEBUG_ASSERT_ZERO("This should  not occur");
			}
		}
			break;
		case SAM_TASK_STATE_ACTIVE:
		{
			switch ( sam_task_current_event )
			{
				case SAM_TASK_EVENT_TERM :
				{
					s_sam_task_current_state = SAM_TASK_STATE_UNINITIALIZED;
					status = XSTATUS_OK;
				}
					break;
				case SAM_TASK_EVENT_INIT:
				case SAM_TASK_EVENT_UNDEF:
				{
					XDEBUG_LOW_REPORT_0(0u,"SAM_TASK Event term/undef");
				}
						break;
				default:
					XDEBUG_ASSERT_ZERO("This should  not occur");
			}
		}
			break;
	}
	return status;
}

/*=========================================================================*/
SAM_STATUS CreateClientSems(void){

	XLONG 					counter = 0;
	XLONG 					status = 0;

	XDEBUG_DEFINE_FUNC(CreateClientSems)

	X_NDS_OS_CreateSemaphore(&sam_critical_sem,1);

	for(;counter<MAX_CLIENTS;counter++)
	{
		/*TODO:Check the  the below condtion*/
		XDEBUG_LOW_REPORT_1(0u,"CLIENT ID %d ",client_master[counter].clientid);

		if( SAM_PVR_CLIENT != client_master[counter].clientClass )
		{
			status = X_NDS_OS_CreateSemaphore (&s_ClientSem[client_master[counter].clientid], 0);/*Create semaphore as locked*/

			XDEBUG_LOW_REPORT_1(0u,"CLIENT CLASS %d Semaphore Created",client_master[counter].clientClass);
		}

		if(status)
			break;
	}
return status;

}
/*=========================================================================*/

XLONG SamGetMessageFromTaskMessageQueue(SAM_TASK_MESSAGE *message)
{
	XLONG 					m_stat = 0;
	XLONG 					q_length = 0;
	XDEBUG_DEFINE_FUNC(SamGetMessageFromTaskMessageQueue)

	m_stat = X_NDS_OS_Get_MessageEx(sam_task_handle, message, sizeof(SAM_TASK_MESSAGE));

	XDEBUG_LOW_REPORT_1(0u,"X_NDS_OS_Get_MessageEx stat = %d ",m_stat);

	if(!m_stat){
		X_NDS_OS_RequestSemaphore(sam_critical_sem);
			q_length = --SAM_MSG_QUEUE_LENGTH;
		X_NDS_OS_ReleaseSemaphore(sam_critical_sem);
		XDEBUG_LOW_REPORT_1(0u,"SAM_MSG_QUEUE_LENGTH = %d", q_length);
	}
	return m_stat;
}
/*=========================================================================*/

XLONG SamTaskQueuePeek(void)
{
	XLONG q_length;
	X_NDS_OS_RequestSemaphore(sam_critical_sem);
		q_length = SAM_MSG_QUEUE_LENGTH;
	X_NDS_OS_ReleaseSemaphore(sam_critical_sem);
	return q_length;
}
/*=========================================================================*/

#if 0
SAM_STATUS SamInit(void)
{
	XDEBUG_DEFINE_FUNC(SamInit)
	XLONG 			status;

	SAM_QuotaInit();
	status = CheckClientDirectories(client_master, MAX_CLIENTS);
	PopulateClientQuota();
	status = CreateClientSems();/*check*/
	if(status)
	{
		XDEBUG_LOW_REPORT_1(0u,"Semaphore creation failed. status = %d",status);
		return SAM_ERROR;
	}
	status = SamInitSessions();
	status = SamPreparePQ();

	status = RegisterSamDevman(); /*check*/
	if(status)
	{
		XDEBUG_LOW_REPORT_1(0u,"Deviceman registration failed. status = %d",status);
		return SAM_ERROR;
	}
	status = InitialiseSam();
	status = InitialiseSamTask();
	return SAM_OK;
}
#endif /* 0 */
/*=========================================================================*/
/*
Both function below are added for doing INIT multiple time, when SAM is Intilize from LIVe to PVR mode more than once.
In this Init we are just moving samtask state to intilize and resetting the pripority queue.

TO DO: In future if there is requirement we can destroy all the semaphore and thread, to be
created again moving to PVR mode from Live second time.

*/
SAM_STATUS SamQuotaOnlyExit(void)
{
	XDEBUG_DEFINE_FUNC(SamQuotaOnlyExit)

	XLONG 			status = SAM_ERROR;

	status = UnInitialiseSamQuota();
	if (SAM_OK == status)
	{
		status = UnInitialiseSamTask();
	}

	return status;
}

SAM_STATUS SamTaskLimitedInit(void)
{
	XDEBUG_DEFINE_FUNC(SamTaskLimitedInit)

	XLONG 			status = SAM_ERROR;
	status = SamPreparePQ();
	if (SAM_OK == status)
	{
		status = InitialiseSamTask();
	}

	return status;
}
/*=========================================================================*/

SAM_STATUS SamQuotaOnlyInit(void)
{
	XDEBUG_DEFINE_FUNC(SamQuotaOnlyInit)
#if 0
	SAM_QuotaInit();
#endif
	CheckClientDirectories(client_master, MAX_CLIENTS);
	PopulateClientQuota();

	return SAM_OK;
}
/*=========================================================================*/
SAM_STATUS SamTaskSpecificInit(void)
{
	XDEBUG_DEFINE_FUNC(SamTaskSpecificInit)
	XLONG 			status;

	status = CreateClientSems();/*check*/
	if(status)
	{
		XDEBUG_LOW_REPORT_1(0u,"Semaphore creation failed. status = %d",status);
		return SAM_ERROR;
	}
	/*status = SamInitSessions();*//*Removed. Is part of LIVE init*/
	status = SamPreparePQ();

	/*status = RegisterSamDevman(); Removed. Is part of LIVE init*/
	if(status)
	{
		XDEBUG_LOW_REPORT_1(0u,"Deviceman registration failed. status = %d",status);
		return SAM_ERROR;
	}

	status = InitialiseSamTask();

	return SAM_OK;
}
/*=========================================================================*/

void Sammaintask(void *v){
	XDEBUG_DEFINE_FUNC(Sammaintask)
	XLONG				 	x_stat;
	SAM_STATUS				status;
	SAM_TASK_MESSAGE 		message;
	SAM_TASK_MESSAGE 		message2;

	XLONG msg_q_length = 0;
	XDEBUG_LOW_REPORT_0(0u,"Sam main task running");
	/* Wait until a the message queue is ready */
	while (SAM_TASK_STATE_ACTIVE != s_sam_task_current_state) {
		XDEBUG_CAUTION_0(0u, "task is running but CreateProcess did not return");
		X_NDS_OS_Time_Delay((X_NDS_OS_Time_Tick_Per_Sec()/2));
	}
	/*call sam_init or post message to init sam.
	check status returned from each*/

	status = InitialiseSamTask();

	if(status != SAM_OK)
	{
		XDEBUG_CAUTION_0(0u,"Sam Init Failed");
		SAMTaskTerminate();
	}
	else{
		/**/
		/* Queue is working. Now wait until a message will be received, and than go to process it */
			/* Get a message from the queue. If there isn't a message in the queue, the task will
			   be suspended until a message will received */

		while (SAM_TASK_STATE_UNINITIALIZED != s_sam_task_current_state) {
			/*XDEVMAN_SetDeviceNeed()*/
			x_stat = SamGetMessageFromTaskMessageQueue(&message);
			XDEBUG_LOW_REPORT_1(0u,"X_NDS_OS_Get_MessageEx stat = %d ",x_stat );
			if(!x_stat){
					msg_q_length = SamTaskQueuePeek();
				SamPqAddElem(&message,client_master[(message.client_id)-1].priority);
				XDEBUG_LOW_REPORT_1(0u,"Adding message to priority queue  priority = %d",1);
				XDEBUG_LOW_REPORT_2(0u,"Messages in priority queue = %d, Message Q Length = %d",SamPqPeek(), msg_q_length);
				while(SamPqPeek()){
					while(msg_q_length > 0)
					 {
					 	x_stat = SamGetMessageFromTaskMessageQueue(&message);
							msg_q_length = SamTaskQueuePeek();
						if(!x_stat)
						{
							XDEBUG_LOW_REPORT_2(0u,"Adding message to priority queue  priority = %d, msg_q_length = %d",client_master[message.client_id - 1].priority,msg_q_length);
							if(SamPqAddElem(&message,client_master[message.client_id - 1].priority))
							{
								if(SamPqPeek() == MAX_ELEMENTS)
								{
									SamPqGetTopElem(&message2);
									XDEBUG_LOW_REPORT_2(0u,"Got message from Priority Queue client_id = %d, priority = %d", message2.client_id,client_master[message.client_id - 1].priority );
									x_stat = SamHandleNewReq(&message2);
									SamPqAddElem(&message,client_master[message.client_id - 1].priority);
									break;
								}
							}
						}
					}
					SamPqGetTopElem(&message);
					XDEBUG_LOW_REPORT_2(0u,"Got message from Priority Queue client_id = %d, priority = %d", message.client_id,client_master[message.client_id - 1].priority );
					x_stat = SamHandleNewReq(&message);
				}
			}
		}
	}
}
/*=========================================================================*/
XSTATUS SamInternalCallTask(SAM_TASK_MESSAGE message){
	XDEBUG_DEFINE_FUNC(SamInternalCallTask)
	XSTATUS 			x_stat;
	XLONG 				length;

	/* Incrementing message queue size before inserting as send_message is a system call and invokes the scheduler.
	We want message queue size to be updated for the sam_task
	This may cause problems when the message queue is full(we can check SAM_MSG_QUEUE_LENGTH to see if the queue is actually full)
	and the SAM_MSG_QUEUE_LENGTH is not updated.*/

	X_NDS_OS_RequestSemaphore(sam_critical_sem);
		length = ++SAM_MSG_QUEUE_LENGTH ;
	X_NDS_OS_ReleaseSemaphore(sam_critical_sem);

	x_stat = X_NDS_OS_Send_MessageEx (sam_task_handle, &message, sizeof(SAM_TASK_MESSAGE));/*check if message is copied .. look for memcpy*/
	if(x_stat)
	{
		X_NDS_OS_RequestSemaphore(sam_critical_sem);
			length = --SAM_MSG_QUEUE_LENGTH;
		X_NDS_OS_ReleaseSemaphore(sam_critical_sem);
	}
	XDEBUG_LOW_REPORT_2(0u,"SamInternalCallTask stat = %d SAM_MSG_QUEUE_LENGTH = %d",x_stat, length );
	return x_stat;
}
/*=========================================================================*/

XLONG SamHandleNewReq (SAM_TASK_MESSAGE  * message){

	XDEBUG_DEFINE_FUNC(SamHandleNewReq)
	XLONG 					status = 0;
	SAM_TASK_REQUEST_TYPE 	messagetype = message->type;


	status = SamHandleReq(message);
	if(status){
		XDEBUG_LOW_REPORT_1(0u,"SamHandleReq = %d", status);
	}

	if( messagetype != SAM_TASK_REQUEST_RMDIR_ASYNC )
	{
		status = X_NDS_OS_ReleaseSemaphore(s_ClientSem[message->client_id]);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"SAM_TASK_REQUEST_RMDIR_ASYNC received", status);

	}

	if(status){
		XDEBUG_LOW_REPORT_1(0u,"X_NDS_OS_ReleaseSemaphore = %d", status);
	}
	return SAM_OK;

}
/*=========================================================================*/
XLONG SamHandleReq (SAM_TASK_MESSAGE  * message)
{
	XDEBUG_DEFINE_FUNC(SamHandleReq)
	XLONG status = 0;
	XLONG bytesrdwr = 0;
	XLONG client_id;

	SAM_TASK_REQUEST_TYPE messagetype = message->type;
	client_id = message->client_id;
	XDEBUG_APIENTER_1(0u,"SamHandleNewReq. message type = %d",message->type);
	switch (messagetype){
		case SAM_TASK_REQUEST_OPEN : status = SamHandleOpen(&(message->opendata),client_id);
									*(message->opendata.status)= (SAM_STATUS)status;
									 XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_OPEN = %d", status);

			break;
		case SAM_TASK_REQUEST_READ : status = handleread(&(message->readdata), &bytesrdwr,client_id);
									   *(message->readdata.bytes_read) = bytesrdwr;
									   *(message->readdata.status) = status;
									   XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_READ = %d", status);
			break;
		case SAM_TASK_REQUEST_WRITE : status = handlewrite(&(message->writedata),&bytesrdwr,client_id);
									   *(message->writedata.bytes_written) = bytesrdwr;
									   *(message->writedata.status) = status;
									XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_WRITE = %d", status);
			break;
		case SAM_TASK_REQUEST_CLOSE : status = handleclose(&(message->closedata),client_id);
										*(message->closedata.status)= (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_CLOSE = %d", status);
			break;
		case SAM_TASK_REQUEST_RENAME : status = handlerename(&(message->renamedata),client_id);
										*(message->renamedata.status)= (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_RENAME = %d", status);
			break;
		case SAM_TASK_REQUEST_MKDIR : status = handlemkdir(&(message->mkdirdata),client_id);
										*(message->mkdirdata.status)= (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_MKDIR = %d", status);
			break;

		case SAM_TASK_REQUEST_RMDIR : status = handlermdir(&(message->rmdirdata),client_id);
										*(message->rmdirdata.status)= (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_RMDIR = %d", status);
			break;
		case SAM_TASK_REQUEST_ONLY_RMDIR: status = handlermdironly(&(message->rmdirdata),client_id);
										*(message->rmdirdata.status)= (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_RMDIR = %d", status);
			break;
		case SAM_TASK_REQUEST_RMDIR_ASYNC :
				 						status = handlermdirasync(&(message->rmdirasyncdata),client_id);
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_RMDIR_ASYNC = %d", status);

			break;
		case SAM_TASK_REQUEST_ISDIR : status = handleisdir(&(message->isdirdata),client_id);
										*(message->isdirdata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_ISDIR = %d", status);
			break;
		case SAM_TASK_REQUEST_GETSIZE: status = handlegetsize(&(message->getsizedata),client_id);
										*(message->getsizedata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_GETSIZE = %d", status);
			break;
		case SAM_TASK_REQUEST_SEEK: status = handleseek(&(message->seekdata),client_id);
										*(message->seekdata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_SEEK = %d", status);
			break;

		case SAM_TASK_REQUEST_PSEEK: status = handlepseek(&(message->seekdata),client_id);
											*(message->seekdata.status) = (SAM_STATUS)status;
											XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_PSEEK = %d", status);
				break;
		case SAM_TASK_REQUEST_TELL: status = handletell(&(message->telldata),client_id);
										*(message->telldata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_TELL = %d", status);
			break;
		case SAM_TASK_REQUEST_TRUNCATE: status = handletruncate(&(message->truncdata),client_id);
										*(message->truncdata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_TRUNCATE = %d", status);
			break;
		case SAM_TASK_REQUEST_DELETE: status = handledelete(&(message->deletedata),client_id);
										*(message->deletedata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_DELETE = %d", status);
			break;
		case SAM_TASK_REQUEST_DELETEALL: status = handledeleteall(&(message->deletealldata),client_id);
										*(message->deletealldata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_DELETE_ALL = %d", status);
			break;
		case SAM_TASK_REQUEST_STAT: status = handlestat(&(message->statdata),client_id);
										*(message->statdata.status) = (SAM_STATUS)status;
										XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_STAT = %d", status);
			break;
		case SAM_TASK_REQUEST_FILEFLUSH: status = handleflush(&(message->fileflush),client_id);
									   *(message->fileflush.status) = status;
									XDEBUG_LOW_REPORT_1(0u,"status from SAM_TASK_REQUEST_FILEFLUSH = %d", status);
			break;
		default : XDEBUG_CAUTION_1(0u,"Invalid message type = %d",message->type);
			status = SAM_ERROR;
		}

	return status;
}

/*=========================================================================*/
XLONG handlerename (SAM_RENAME_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlerename)
	XLONG 				status = 0;
	XCHAR 				old_name[200];
	XCHAR 				new_name[200];

	getxtvfsfilename(old_name,client_id,data->old_samname,0);
	XDEBUG_LOW_REPORT_1(0u,"Path from getxtvfsfilename = %s",old_name);

	getxtvfsfilename(new_name,client_id,data->new_samname,0);
	XDEBUG_LOW_REPORT_1(0u,"Path from getxtvfsfilename = %s",new_name);

	if( XTVFS_PARTITION== client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsRename(old_name, new_name);
	}

	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsRename(old_name, new_name);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}

	return status;
}
/*=========================================================================*/

#define XSTRING_strcpy strcpy
#define XSTRING_strcat strcat


XLONG getxtvfsfilename( XCHAR * path, XLONG client_id, const XCHAR * samfilename, XLONG is_dir)
{
	XDEBUG_DEFINE_FUNC(getxtvfsfilename)
	XCHAR 				clientiddir[9];
	if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT)
	{
		IntegertoChar((XULONG)client_id,(XUCHAR*)clientiddir);


		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
#if 0
		XSTRING_strcpy((XUCHAR*)path,samroot);
		XSTRING_strcat((XUCHAR*)path,"\\");
		XSTRING_strcat( (XUCHAR*)path,(XUCHAR*)clientiddir);
#else

		strcpy((char*)path,samroot);
		strcat((char*)path,"\\");
		strcat( (char*)path,(char*)clientiddir);
#endif /* 0 */

		if(!is_dir)
		{
#if 0
			XSTRING_strcat( (XUCHAR*)path,"\\");
			XSTRING_strcat( (XUCHAR*)path,(XUCHAR*)samfilename);
#else
			strcat( (char*)path,"\\");
			strcat( (char*)path,(char*)samfilename);
#endif /* 0 */
		}
	}


		if( EXT2_PARTITION == client_master[client_id-1].client_filesystem )
		{
			strcpy((char*)path,(char*)SamqQuotaList[EXT2_PARTITION].mountPath);
			strcat((char*)path,"/");
			strcat((char*)path,"sam");
			strcat((char*)path,"/");
			strcat( (char*)path,(char*)clientiddir);

            /*file name can be NULL when file open flags contain
              SAM_MODE_TEMPORARY.*/
			if(!is_dir && samfilename)
			{
				strcat( (char*)path,"/");
				strcat( (char*)path,(char*)samfilename);
			}
		}
#ifdef XTVSER_FEATURE_USE_TMPFS
		if( TMPFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
			strcpy((char*)path,(char*)SamqQuotaList[TMPFS_PARTITION].mountPath);
			strcat((char*)path,"/");
			strcat((char*)path,"sam");
			strcat((char*)path,"/");
			strcat( (char*)path,(char*)clientiddir);

            /*file name can be NULL when file open flags contain
              SAM_MODE_TEMPORARY.*/
			if(!is_dir && samfilename)
			{
				strcat( (char*)path,"/");
				strcat( (char*)path,(char*)samfilename);
			}
		}
#endif
	}
	else
	{
#if 0
		XSTRING_strcpy(path,samfilename);
#else
        strcpy((char*)path,(char*)samfilename);
#endif /* 0 */
	}
	return 0;
}


/*=========================================================================*/
XLONG SamHandleOpen (SAM_OPEN_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(SamHandleOpen)
	XLONG 				status;
	XCHAR 				path[200] = "\0";
	XLONG 				session_handle;
	SAM_OPEN_SESSION * 	session;
	XI64 				openedfilesize,filesize,fileoffset,filePos,reqSize,total;
	XLONG 				open_file_handle,Cluster_size=0,LnxFlag;
	SAMXTVFSFileStatus  fileStat;
	XLONG 				updatequota;
	XULONG				filesize32;
	XBOOL				is_dir;
	XCHAR				isCreated;
	isCreated = XFALSE;

	if(SamGetSession(&session,&session_handle,client_id))
	{
		XDEBUG_LOW_REPORT_0(0u,"No Free sessions ");
		return SAM_NO_FREE_SESSIONS;
	}

	XDEBUG_LOW_REPORT_3(0u,"Session Allocated. Handle = %d, session = %d client_id = %ld",session_handle,session,client_id);

	getxtvfsfilename(path,client_id,data->samname,0);


	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
		status = SamXtvfsIsdir(path,&is_dir);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsIsdir( path,&is_dir);

		if( SAM_NOENT == status)
		{
			status =XTVFS_E_NOENT;
		}
	}
	else
	{
		SamReleaseSession(session_handle);
		return SAM_NOT_SUPPORTED;
	}



	if(XTVFS_E_NOENT == status) /* if file does not exist it is probably being created*/
	{
		isCreated = XTRUE;

		XI64SetLong(&reqSize,0,clustersize);
		XI64Add(&total,&reqSize,&client_master[client_id-1].quota_size_used);

		if(XI64GE(&total,&client_master[client_id-1].max_quota_size)&&( !(XI64Equal(&total,&client_master[client_id-1].max_quota_size)))) /*problem in returning the equal value*/
		{
			XDEBUG_LOW_REPORT_2(0u,"SAM operation exceeds the quuota Max %s Required %s",XI64ToChar(&client_master[client_id-1].max_quota_size),XI64ToChar(&total));

			SamReleaseSession(session_handle);
			return SAM_OPERATION_EXCEEDS_QUOTA;
		}
	}
	else
	{
		if( data->flags & SAM_MODE_TRUNCATE )
		{
			getxtvfsfilename(path,client_id,data->samname,0);


			if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
			{
			status = SamXtvfsStat(path, &fileStat);
			}
			else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
			{
				status = SamLnxfsStat( path,&fileStat);
			}
			if(status)
			{
				SamReleaseSession(session_handle);
				return status;
			}

			XI64Set(&filesize,&fileStat.st_size);
			XI64GetLong(&filesize,&updatequota,&filesize32);
			filesize32 = getsizeinclusters(filesize32);

			XDEBUG_LOW_REPORT_1(0u,"Size = %d",filesize32);
		}
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsOpen(path,(data->flags|XFS_MODE_DFS),&filesize,&open_file_handle);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		LnxFlag = GetLinuxOpenFlag( data->flags);
		status = SamLnxfsOpen(path,LnxFlag,&filesize,&open_file_handle);
	}
	/*if open fails release session. else update session data*/
	if(status)
	{
		SamReleaseSession(session_handle);
		return status;
	}
	else if(isCreated) /*if file is created, update the quota with the new size*/
	{
		Cluster_size = getsizeinclusters(0);
		XI64SetLong( &reqSize,0,Cluster_size );

		XI64Add(&client_master[client_id-1].quota_size_used,&client_master[client_id-1].quota_size_used,&reqSize );
	}
	/*Add flags to structure*/
	session->flags = data->flags;


	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
		status = SamXtvfsGetSize(open_file_handle, &openedfilesize);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsGetSize(open_file_handle,&openedfilesize);
	}
	if(status)
	{
		/*This should not occur. if it does should we close file and release session? */
		return status;
	}

	if( data->flags & SAM_MODE_TRUNCATE )
	{
		/*This is the truncated file*/

		XDEBUG_LOW_REPORT_1(0u,"Size = %d",openedfilesize);

		XI64SetLong( &reqSize,0,filesize32);
		XI64Sub(&client_master[client_id-1].quota_size_used,&client_master[client_id-1].quota_size_used,&reqSize);

		Cluster_size = getsizeinclusters(0);
		XI64SetLong( &reqSize,0,Cluster_size );

		XI64Add(&client_master[client_id-1].quota_size_used,&client_master[client_id-1].quota_size_used,&reqSize );
	}


	SamSetSessionFileSize(session_handle, openedfilesize);


	XI64SetLong(&filePos,0,0);
	SamSetSessionFilePosition(session_handle,filePos);

	SamSetSessionFileHandle(session_handle, open_file_handle,0);

	XI64SetLong(&fileoffset,0,0);
	SamSetSessionFileOffset(session_handle,fileoffset);


	XDEBUG_LOW_REPORT_1(0u,"FileOffset %s",XI64ToChar(&fileoffset));

	*data->sam_handle = session_handle;
	if(XFS_MODE_APPEND & data->flags)
	{
		XI64Set(&(session->add_offset), &openedfilesize);
	}
	else
	{
		XI64SetLong(&(session->add_offset), 0,0);
	}
	XI64SetLong(&(session->curr_offset), 0,0);

	return status;
}
/*=========================================================================*/

XLONG handleclose (SAM_CLOSE_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handleclose)
	SAM_OPEN_SESSION*	client_session;
	/*
	1. check if clientid,sam_handle pair are good
	*/
	XLONG status = 0;
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsClose(client_session->file_handle);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsClose(client_session->file_handle);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}

	XDEBUG_LOW_REPORT_1(0u,"Session handle = %d",client_session->file_handle);
	if(!status)
		{
			SamReleaseSession(data->sam_handle);
		}
	return status;
}
/*=========================================================================*/
XLONG handledelete(SAM_DELETE_DATA * data, XLONG client_id)
{
    XDEBUG_DEFINE_FUNC(handledelete)
    XLONG               status = 0;/*update client_session*/
    XCHAR               path[200];
    XI64                filesize,reqSize;
    SAMXTVFSFileStatus  fileStat;
    XLONG               updatequota;
    XULONG              filesize32;

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    int str_operation_ret_status = SAM_OK;
    if(
        (SAM_OK == strcmp_s((const char*)data->samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
      )
    {
        GetFusionFullFileName(data->samname,path);
    }
    else
#endif
    {
        getxtvfsfilename(path,client_id,data->samname,0);
    }

    if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
    {
    status = SamXtvfsStat(path, &fileStat);
    }

    else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
    {
        status = SamLnxfsStat(path, &fileStat);
    }
    else
    {
        status =  SAM_NOT_SUPPORTED;
    }


    if(status)
    {
        return status;
    }

    XI64Set(&filesize,&fileStat.st_size);
    XI64GetLong(&filesize,&updatequota,&filesize32);
    filesize32 = getsizeinclusters(filesize32);

    if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
    {
    status= SamXtvfsDelete(path);
    }
    else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
    {
        status= SamLnxfsDelete( path);
    }
    if(status)
    {
        return status;
    }
    XDEBUG_LOW_REPORT_1(0u,"Size = %d",filesize32);

    XI64SetLong( &reqSize,0,filesize32);
    XI64Sub(&client_master[client_id-1].quota_size_used,&client_master[client_id-1].quota_size_used,&reqSize);
#if 0
    client_master[client_id-1].quota_size_used -= filesize32;
#endif /* 0 */
    return status;
}
/*=========================================================================*/

XLONG handledeleteall(SAM_DELETE_ALL_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handledeleteall)
	XLONG 				status = 0;
	XCHAR 				path[200];
	XLONG 				context;

#ifndef XTVSER_DISABLE_XTVFS
	context = GetUserContext();
#endif

	getxtvfsfilename(path,client_id,(XCHAR*)"",1);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsRmdir(path);
	}
#ifdef IRIS_EXTERNAL_FS_SUPPORT
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) && (client_id== IRIS_SAM_CLIENT_ID) )
	{
		status = SamLnxfsDeleteAll( path);
	}
#else
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsDelete( path);
	}
#endif
	else
	{
		status = SAM_NOT_SUPPORTED;
	}


	if(status)
		{
			XDEBUG_LOW_REPORT_1(0u,"Deleting Directory failed. Dir = %s",path);
			/*We do not return from here as we do not know if the directory deletion has completely succeded.
			Instead we try to recreate the directory and update the quota*/
		}
	else
	{
		/*First we remove the client directory completely and then create the same directory.
		This is the easiest way to delete all data of a client
		ex client id = 1.
		remove dir \\sam\\1
		cerate dir \\sam\\1 - but now the dir is empty.*/

		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
		status = SamXtvfsMkdir(path);
		}
		else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			status = SamLnxfsMkdir(path);
		}
		if(status)
		{
			XDEBUG_LOW_REPORT_1(0u,"Creating Directory failed. Dir = %s",path);
		}
	}

	XI64SetLong(&currentusage,0,0);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
#ifndef XTVSER_DISABLE_XTVFS
	XTVFS_EnumerateEx((char*)path, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , "*",6, context,(XTVENUMCB)SamDirEnumcb);
#else
      XDEBUG_ERROR_0(0u,"XTVFS not supported");
#endif
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		SamLnxfsEnumerateEx((XCHAR*)path, SAM_MATCH_DIR | SAM_MATCH_FILES,(XCHAR*) "*",6,(SAMENUMCB)SamLinuxDirEnumcb);
	}
	XI64Set(&client_master[client_id-1].quota_size_used,&currentusage );
	return status;
}
/*=========================================================================*/

XLONG handlewrite (SAM_WRITE_DATA * data, XLONG * bytesrdwr, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlewrite)
	XLONG 				status = SAM_ERROR;/*TODO:Check the error assigned was right*/
	XLONG 				updatequota = 0;
	XCHAR * 			buffer_ptr;
	XLONG 				bytes_remaining_to_write,fileCurPos = 0;
	XLONG 				bytes_to_write;
	XLONG 				bytes_written,Sizehigh,tempLen;
	XULONG 				Sizelow;
	XI64 				updatequota64,fileoffset,filePos;
	SAM_OPEN_SESSION*	client_session;

	bytes_remaining_to_write = data->length_bytes;
	buffer_ptr = data->writebuffer;
	/*
	check if clientid,sam_handle pair are good
	*/
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}
	updatequota = QuotaSizeLimitCheck( client_id, client_session->file_handle,data->length_bytes, client_session->flags);
	XDEBUG_LOW_REPORT_1(0u,"Update quota = %d",updatequota);
	if(updatequota < 0)
	{
		XDEBUG_LOW_REPORT_2(0u,"Write exceeds quota limit. LIMIT = %s CURRENT USAGE = %s",XI64ToChar(&client_master[client_id-1].max_quota_size),XI64ToChar(&client_master[client_id-1].quota_size_used) );
		return SAM_OPERATION_EXCEEDS_QUOTA;
	}

	SamGetSessionFileOffset(data->sam_handle,&fileoffset);
	XI64GetLong(&fileoffset,&Sizehigh,&Sizelow);

	XDEBUG_LOW_REPORT_3(0u,"FIleOffset %s high:%d Low:%d",XI64ToChar(&fileoffset),Sizehigh,Sizelow);


	if( Sizelow != 0)
	{
		/*Dummy write*/
		while ( 0 < Sizelow )
		{
			if ( MAX_WRITE_CHUNK_SIZE  < Sizelow	)
			{
				tempLen = MAX_WRITE_CHUNK_SIZE;
			}
			else
			{
				tempLen = Sizelow;
			}

			if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
			{
			status= SamXtvfsWrite( client_session->file_handle,
									TempBuffer,
									tempLen,
									&bytes_written );
			}
			else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
			{
				status= SamLnxfsWrite( client_session->file_handle,
										TempBuffer,
										tempLen,
										&bytes_written );
			}
			else
			{

				status = SAM_NOT_SUPPORTED;
			}

			if ( SAM_OK == status  )
			{
				XDEBUG_LOW_REPORT_3(0u,"Write Success:%d Sizelow:%d tempLen:%d",bytes_written,Sizelow,tempLen );
				Sizelow -=tempLen;
				XDEBUG_LOW_REPORT_2(0u,"Write Success:%d Sizelow:%d",bytes_written,Sizelow );
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u,"Write failed:%d",bytes_written );
				break;
			}
		}
		if ( 0 == Sizelow )
		{
			XDEBUG_LOW_REPORT_0(0u,"Size became zero Success" );

			XI64SetLong(&fileoffset,0,0);
			SamSetSessionFileOffset(data->sam_handle,fileoffset);
		}
	}

	bytes_written = 0;
	while(bytes_remaining_to_write > 0)
	{/*Write data in small chunks*/
		if(bytes_remaining_to_write < MAX_WRITE_CHUNK_SIZE)
		{
			bytes_to_write = bytes_remaining_to_write;
			bytes_remaining_to_write = 0;
		}
		else
		{
			bytes_to_write = MAX_WRITE_CHUNK_SIZE;
			bytes_remaining_to_write -= MAX_WRITE_CHUNK_SIZE;
		}

		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
		status = SamXtvfsWrite(client_session->file_handle, buffer_ptr,bytes_to_write,bytesrdwr);
		}
		else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			status = SamLnxfsWrite(client_session->file_handle, buffer_ptr,bytes_to_write,bytesrdwr);
		}
		else
		{

			status = SAM_NOT_SUPPORTED;
		}

		if(status)
		{
			*bytesrdwr = bytes_written;/*update bytes written before returning*/
			return status;
		}

		fileCurPos += *bytesrdwr;
		buffer_ptr += *bytesrdwr;
		bytes_written += *bytesrdwr;
		XDEBUG_LOW_REPORT_1(0u,"Bytes remaining to write = %d",bytes_to_write);

		if (bytes_remaining_to_write)
			X_NDS_OS_Time_Delay(1);		/*Make this Configureable*/
	}
	*bytesrdwr = bytes_written;
	XDEBUG_LOW_REPORT_2(0u,"Client quota updated  = %d status = %d",updatequota, status);
	if(updatequota && !status)
	{
		XI64SetLong(&updatequota64,0,updatequota);
		XI64Add(&client_master[client_id-1].quota_size_used,&client_master[client_id-1].quota_size_used,&updatequota64);/*move this inside the loop*/
		XDEBUG_LOW_REPORT_1(0u,"Client quota updated  = %d",updatequota);
	}

	XDEBUG_LOW_REPORT_1(0u,"Client quota used  = %s",XI64ToChar(&client_master[client_id-1].quota_size_used) );

	XI64SetLong(&updatequota64,0,updatequota);
	XI64Add(&(client_session->filesize),&(client_session->filesize),&updatequota64);

	XI64SetLong(&filePos,0,fileCurPos);
	SamUpdateSessionFilePosition( data->sam_handle,filePos );

	XDEBUG_LOW_REPORT_2(0u,"File size = %ld, %ld",client_session->filesize.DontUseIt[0],client_session->filesize.DontUseIt[1]);
	return status;
}
/*=========================================================================*/

XLONG handlegetsize(SAM_GETSIZE_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlegetsize)
	XLONG 				status;
	SAM_OPEN_SESSION* 	client_session;
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsGetSize(client_session->file_handle,data->sam_size);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsGetSize(client_session->file_handle,data->sam_size);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}

	return status;
}
/*=========================================================================*/

 XLONG handleread (SAM_READ_DATA * data, XLONG * bytesrdwr, XLONG client_id)
 {

	XDEBUG_DEFINE_FUNC(handleread)
	XLONG status;
	SAM_OPEN_SESSION* 	client_session;
	XI64 filepos;

	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}
	XDEBUG_LOW_REPORT_4(0u,"handleread length_bytes = %d readbuffer = %d handle = %d bytesrdwr = %d",data->length_bytes,data->readbuffer,client_session->file_handle,bytesrdwr);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsRead(client_session->file_handle, data->readbuffer,data->length_bytes,bytesrdwr);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsRead(client_session->file_handle, data->readbuffer,data->length_bytes,bytesrdwr);
	}
	else
	{

		status = SAM_NOT_SUPPORTED;
	}


	XI64SetLong(&filepos,0,*bytesrdwr);
	SamUpdateSessionFilePosition( data->sam_handle,filepos );

	return status;
}
/*=========================================================================*/

XLONG handlemkdir(SAM_MKDIR_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlemkdir)
	XLONG status;
	XCHAR path[200];


	getxtvfsfilename(path,client_id,data->dirname,0);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsMkdir(path);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsMkdir(path);
	}
	else
	{

		status = SAM_NOT_SUPPORTED;
	}

	return status;
}

XLONG handlermdironly (SAM_RMDIR_DATA * data, XLONG client_id)
{
	return rmdirsync(data, client_id, XFALSE);
}

/*=========================================================================*/
XLONG handlermdir (SAM_RMDIR_DATA * data, XLONG client_id)
{
    XDEBUG_DEFINE_FUNC(handlermdir)
	return rmdirsync(data, client_id, XTRUE);
}

XLONG rmdirsync(SAM_RMDIR_DATA * data, XLONG client_id, XBOOL is_enumerate_req)
{
	XDEBUG_DEFINE_FUNC(rmdirsync)
	XLONG status;
	XCHAR path[200];
	XLONG 				context ;

#ifndef XTVSER_DISABLE_XTVFS
	context = GetUserContext();
#endif

	/*Update quota size after removal of directory.
	Calculate quota again.*/

	XI64SetLong(&currentusage,0,0);


	getxtvfsfilename(path,client_id,data->dirname,0);
	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
#ifndef XTVSER_DISABLE_XTVFS
		status = SamXtvfsRmdir(path);

        getxtvfsfilename(path,client_id,(XCHAR*)"",1);

        if (is_enumerate_req)
        {
            XTVFS_EnumerateEx((char*)path, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , "*",6, context, (XTVENUMCB)SamDirEnumcb);
        }
#else
      XDEBUG_ERROR_0(0u,"XTVFS not supported");
#endif

	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsDelete(path);
		getxtvfsfilename(path,client_id,(XCHAR*)"",1);
		SamLnxfsEnumerateEx((XCHAR*)path, SAM_MATCH_DIR | SAM_MATCH_FILES,(XCHAR*) "*",6,(SAMENUMCB)SamLinuxDirEnumcb);
	}
	else
	{

		status = SAM_NOT_SUPPORTED;
	}


	XI64Set(&client_master[client_id-1].quota_size_used,&currentusage );

	return status;
}
/*=========================================================================*/
XLONG handleisdir(SAM_ISDIR_DATA * data, XLONG client_id)
{
    XDEBUG_DEFINE_FUNC(handleisdir)
    XLONG                   status;
    XCHAR               path[200];
    XBOOL               is_dir = XFALSE;

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    int str_operation_ret_status = SAM_OK;
    if(
        (SAM_OK == strcmp_s((const char*)data->dirname, SAM_TEMP_STRING_LENGTH_16B, (const char*)PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->dirname, SAM_TEMP_STRING_LENGTH_16B, (const char*)MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->dirname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)data->dirname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
      )
    {
        GetFusionFullFileName(data->dirname,path);
    }
    else
#endif
    {
        getxtvfsfilename(path,client_id,data->dirname,0);
    }

    if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
    {
    status = SamXtvfsIsdir(path, &is_dir);
    }
    else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
    {
        status = SamLnxfsIsdir(path, &is_dir);
    }
    else
    {

        status = SAM_NOT_SUPPORTED;
    }

    *data->isdir = is_dir;

    return status;
}
/*=========================================================================*/
XLONG handleseek(SAM_SEEK_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handleseek)
	XLONG				 	status;
	SAM_OPEN_SESSION* 	client_session;
	XLONG 				highsize,highoffset,seek_mode;
	XULONG 				lowoffset,lowsize;
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsSeek(client_session->file_handle, data->offset, data->seek_mode,data->new_offset);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		seek_mode= GetLnxMode(data->seek_mode);
		status = SamLnxfsSeek(client_session->file_handle, data->offset,seek_mode,data->new_offset);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}


	XI64GetLong(data->offset,&highsize,&lowsize);
	XI64GetLong(data->new_offset,&highoffset,&lowoffset);
	XI64Set(&client_session->curr_offset,data->new_offset);
	XDEBUG_LOW_REPORT_4(0u,"offset = %d %d new_offset = %d %d",highsize,lowsize,highoffset,lowoffset);

	if ( SAM_OK == status )
	{
		SamSetSessionFilePosition( data->sam_handle,*data->new_offset );
	}

	return status;
}
/*=========================================================================*/
XLONG handlepseek(SAM_SEEK_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handleseek)
	SAM_OPEN_SESSION*	client_session;
	XI64				filesize,
						dummySize,
						fileCurPos,
						newpos;
	XLONG				status,seek_mode,
						highsize,
						highoffset;
	XULONG				lowoffset,lowsize;

	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsSeek(client_session->file_handle, data->offset, data->seek_mode,data->new_offset);
	}

	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		seek_mode= GetLnxMode(data->seek_mode);
		status = SamLnxfsSeek(client_session->file_handle, data->offset,seek_mode,data->new_offset);
	}
	else
	{

		status = SAM_NOT_SUPPORTED;
	}



	if ( SAM_EOF == status	 )
	{
		XDEBUG_LOW_REPORT_0(0u,"SAM EOF reached");

		SamGetSessionFilePosition( data->sam_handle,&fileCurPos);

		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
		status = SamXtvfsGetSize(client_session->file_handle,&filesize);
		}
		else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			status = SamLnxfsGetSize(client_session->file_handle,&filesize);
		}
		XDEBUG_LOW_REPORT_1(0u,"File size = %s",XI64ToChar(&filesize));


		XI64SetLong(&newpos,0,0);

		switch( data->seek_mode )
		{
			case XFS_SEEK_MODE_SET:
			{
				XI64Add(&newpos,&newpos,data->offset);
			}
				break;
			case XFS_SEEK_MODE_CUR:
			{
				SamGetSessionFilePosition( data->sam_handle,&fileCurPos);
				XI64Add(&newpos,&fileCurPos,data->offset);
			}
				break;
			case XFS_SEEK_MODE_END:
			{
				SamGetSessionFilePosition( data->sam_handle,&fileCurPos);

				if( XI64GE(&filesize,&fileCurPos) )/*File size is greater*/
				{
					XI64Add(&newpos,&filesize,data->offset);
				}
				else /*file position is greater*/
				{
					XI64Add(&newpos,&fileCurPos,data->offset);
				}
			}
				break;
			default:
			{
				XDEBUG_LOW_REPORT_1(0u,"Invalid Inputfailed %d",data->seek_mode  );
				status = SAM_ERROR;
			}
		}

		if ( SAM_OK == status  )
		{
			XDEBUG_LOW_REPORT_1(0u,"New Position size = %s",XI64ToChar(&newpos));

			if(XI64GE(&filesize,&newpos)) /*Filesize is greater*/
			{
				/*No need of dummy write*/
				XI64SetLong(&dummySize,0,0);
			}
			else
			{
				/*Dummy write needed*/
				XI64Sub(&dummySize,&newpos,&filesize);
			}

			XDEBUG_LOW_REPORT_1(0u,"Dummy Position size = %s",XI64ToChar(&dummySize));

			SamSetSessionFileOffset( data->sam_handle,dummySize);
			SamSetSessionFilePosition( data->sam_handle,newpos );
			XI64Set( data->new_offset,&newpos);
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u,"SamXtvfsGetSize filesize:%s failed %d",XI64ToChar(&filesize),status );
		}
	}
	else if( status == SAM_OK)
	{
		/*ULive02385357: Reset if any dummy offset was created in previous pseek*/
		XI64SetLong(&dummySize,0,0);
		SamSetSessionFileOffset( data->sam_handle,dummySize);
		XI64Set(&newpos,data->new_offset);
		SamSetSessionFilePosition( data->sam_handle,*data->new_offset );
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Handlepseek failed %d",status );
	}

	XI64GetLong(data->offset,&highsize,&lowsize);
	XI64GetLong(&newpos,&highoffset,&lowoffset);
	XI64Set(&client_session->curr_offset,&newpos);
	XDEBUG_LOW_REPORT_4(0u,"offset = %d %d new_offset = %d %d",highsize,lowsize,highoffset,lowoffset);

	return status;
}
/*=========================================================================*/
XLONG handletell(SAM_TELL_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handletell)
	XLONG 				status;
	SAM_OPEN_SESSION*	client_session;
	XI64				offset;
	XLONG				highoffset,seek_mode;
	XULONG				lowoffset;

	highoffset = 0;
	lowoffset = 0;
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}
	XI64SetLong(&offset,highoffset,lowoffset);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsSeek(client_session->file_handle, &offset, XFS_SEEK_MODE_CUR,data->new_offset);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		seek_mode= GetLnxMode(SAM_SEEK_MODE_CUR);
		status = SamLnxfsSeek(client_session->file_handle, &offset, seek_mode,data->new_offset);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}

	XI64GetLong(data->new_offset,&highoffset,&lowoffset);

	XDEBUG_LOW_REPORT_2(0u,"new_offset = %d %d",highoffset,lowoffset);
	return status;
}
/*=========================================================================*/

XLONG handletruncate(SAM_TRUNCATE_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handletruncate)
	XLONG 				status;
	SAM_OPEN_SESSION*	client_session;
	XI64				sizebeforetruncate,updatequota64;
	XULONG				sizeaftertruncate32;
	XULONG				sizebeforetruncate32;
	XLONG				dummy;
	XULONG				updatequota;
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		return SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d",data->sam_handle);
		return SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsGetSize(client_session->file_handle,&sizebeforetruncate);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsGetSize(client_session->file_handle,&sizebeforetruncate);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}


	if(XI64GE(data->new_size,&sizebeforetruncate))
	{
		XDEBUG_LOW_REPORT_0(0u,"New size is greater than current size. Operation not permitted");
		return SAM_OP_NOT_ALLOWED;
	}
	XI64GetLong(&sizebeforetruncate,&dummy,&sizebeforetruncate32);
	XI64GetLong(data->new_size,&dummy,&sizeaftertruncate32);

	sizeaftertruncate32 = getsizeinclusters(sizeaftertruncate32);
	sizebeforetruncate32 = getsizeinclusters(sizebeforetruncate32);
	updatequota = sizebeforetruncate32 - sizeaftertruncate32 ;

	XDEBUG_LOW_REPORT_1(0u,"Updatequota = %d", updatequota);

	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsTruncate(client_session->file_handle, data->new_size);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsTruncate(client_session->file_handle, data->new_size);
	}
	if(!status)
	{
		XI64SetLong(&updatequota64,0,updatequota);
		XI64Sub(&client_master[client_id-1].quota_size_used ,&client_master[client_id-1].quota_size_used,&updatequota64);
	}
	return status;
}

XLONG handlestat(SAM_STAT_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlestat)
	XLONG 				status;
	XCHAR 				path[200];

	getxtvfsfilename(path, client_id, data->samname,0);
	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsStat(path, data->fileStat);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsStat(path, data->fileStat);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}


	return status;
}

XLONG handleflush(SAM_FILE_FLUSH * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handleflush)
	XLONG 				status = SAM_OK;
	SAM_OPEN_SESSION*	client_session;

    XDEBUG_LOW_REPORT_1(0u,"handle flush entry: client_id %d\n ",client_id);
	/*
	check if clientid,sam_handle pair are good
	*/
	client_session = SamGetSessionHandle(data->sam_handle);
	if(client_session == NULL)
	{
		status = SAM_INVALID_HANDLE;/*invalid session handle*/
	}
	if(client_session->client_id != client_id )
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Handle = %d\n",data->sam_handle);
		status = SAM_INVALID_HANDLE; /*invalid handle*/
	}

	if(SAM_OK == status)
	{
		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
			status = SamXtvfsFileFlush(client_session->file_handle);
		}
		else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			status = SamLnxfsFileFlush(client_session->file_handle);
		}
		else
		{
			status = SAM_NOT_SUPPORTED;
		}
	}

    XDEBUG_LOW_REPORT_2(0u,"handleflush returns %d for filesystem %d\n ",status,client_master[client_id-1].client_filesystem);

	return status;

}
/*=========================================================================*/

XLONG QuotaSizeLimitCheck(XLONG client_id, XLONG file_handle, XLONG bytes_to_write,  int flags)

{
	XDEBUG_DEFINE_FUNC(QuotaSizeLimitCheck)
	XI64 					filesize;
	XLONG		 			status;
	XI64 					offset,newoffset,reqSize,total;
	XLONG 					highsize,lowsize,highoffset,lowoffset;
	XLONG 					modsize = 0,mode;
	XLONG 					modsizeincluster = 0;
	XLONG 					filesizeincluster = 0;
	XLONG 					newfilesizeincluster = 0;
	XI64SetLong(&offset,0,0);


	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
	status = SamXtvfsGetSize(file_handle,&filesize);
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsGetSize(file_handle,&filesize);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;
	}


	if(status)
	{
		XDEBUG_LOW_REPORT_2(0u,"fs_getsize failed.handle = %d, Status = %d",file_handle, status);
		return -1;
	}

	XDEBUG_LOW_REPORT_2(0u,"fs_getsize handle = %d, Status = %d",file_handle, status);


	if(flags & SAM_MODE_APPEND)/*When in apend mode, adta is always written to end of file. so fool the api and move offset to eof. */
	{
		XI64Set(&newoffset,&filesize);
	}else
	{

		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
		status = SamXtvfsSeek(file_handle,&offset,XFS_SEEK_MODE_CUR,&newoffset);
		}
		else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			mode = GetLnxMode(XFS_SEEK_MODE_CUR);
			status = SamLnxfsSeek(file_handle,&offset,mode,&newoffset);
		}
		if(status)
		{
			XDEBUG_LOW_REPORT_2(0u,"fs_Seek failed.handle = %d, Status = %d",file_handle, status);
			return -1;
		}
	}
	//XI64Add(&newoffset,&newoffset,add_offset); not needed as it is append mode handling
	XI64GetLong(&filesize,&highsize,(XULONG*)&lowsize);
	XI64GetLong(&newoffset,&highoffset,(XULONG*)&lowoffset);

	XDEBUG_LOW_REPORT_4(0u,"File size = %d %d Offset = %d %d",highsize,lowsize,highoffset,lowoffset);

	filesizeincluster = getsizeinclusters(lowsize);
	/*if (lowoffset == 0 )
		lowoffset = lowsize;*//*Check how to implement for appended mode file handling*/
	modsize = lowoffset+bytes_to_write - lowsize ;
	modsize = (modsize < 0) ? 0 : modsize;
	newfilesizeincluster = getsizeinclusters(modsize+lowsize);
	modsizeincluster = newfilesizeincluster - filesizeincluster;
	XI64SetLong(&reqSize,0,modsizeincluster);
	XI64Add(&total,&reqSize,&client_master[client_id-1].quota_size_used);
	if(XI64GE(&total,&client_master[client_id-1].max_quota_size) &&( !(XI64Equal(&total,&client_master[client_id-1].max_quota_size))))

	{
		XDEBUG_LOW_REPORT_2(0u,"Quota Exceeded for sam_handle. currentusage = %s . quotalimit = %s",XI64ToChar(&client_master[client_id-1].quota_size_used),XI64ToChar(&client_master[client_id-1].max_quota_size) );
		if(modsizeincluster > 0)
		{
			return -2;
		}
	}
	return modsizeincluster;
}

/*=========================================================================*/
XLONG CheckClientDirectories(SAM_CLIENT_DATA client_info[], XLONG num_clients)
{
	XDEBUG_DEFINE_FUNC(CheckClientDirectories)
	XLONG count = num_clients,
		client_id;
	XCHAR path[100];
	XLONG status = 0;

#ifndef XTVSER_DISABLE_XTVFS
	if( SamQuotaConfiguration.quota_type & XTVFS_QUOTA)
	{

	status = XTVFS_MkDir(samroot);
	XDEBUG_LOW_REPORT_2(0u,"Status returned from XTVFS_MkDir = %d path = %s",status,samroot);
	while(count != 0)
	{
		count--;

		client_id = client_info[count].clientid;

		if( XTVFS_PARTITION == client_master[client_id - 1].client_filesystem )
		{
		getxtvfsfilename(path,client_info[count].clientid,(XCHAR*)"",1);
		status = XTVFS_MkDir((char*)path);
		}
		XDEBUG_LOW_REPORT_2(0u,"Status returned from XTVFS_MkDir = %d path = %s",status,path);
	}

	}
#endif
	if( SamQuotaConfiguration.quota_type & EXT2_QUOTA)
	{
		/*Initialze EXT2 quota list*/

		strcpy((char*)path,(char*)SamqQuotaList[EXT2_PARTITION].mountPath);
		strcat((char*)path,"/");
		strcat((char*)path,"sam");

		status = SamLnxfsMkdir(path);

		XDEBUG_LOW_REPORT_2(0u,"Status returned from SamLnxfsMkdir = %d path = %s",status,path);

		count = num_clients;

		while(count != 0)
		{
			count--;

			client_id = client_info[count].clientid;

			if( EXT2_PARTITION == client_master[client_id - 1].client_filesystem )
			{
			getxtvfsfilename(path,client_info[count].clientid,(XCHAR*)"",1);
			status = SamLnxfsMkdir((XCHAR*)path);
			}
			XDEBUG_LOW_REPORT_2(0u,"Status returned from XTVFS_MkDir = %d path = %s",status,path);
		}
	}
#ifdef XTVSER_FEATURE_USE_TMPFS
	if( SamQuotaConfiguration.quota_type & TMPFS_QUOTA)
	{
		/*Initialze TMPFS quota list*/

		strcpy((char*)path,(char*)SamqQuotaList[TMPFS_PARTITION].mountPath);
		strcat((char*)path,"/");
		strcat((char*)path,"sam");

		status = SamLnxfsMkdir(path);

		XDEBUG_LOW_REPORT_2(0u,"Status returned from SamLnxfsMkdir = %d path = %s",status,path);

		count = num_clients;

		while(count != 0)
		{
			count--;

			client_id = client_info[count].clientid;

			if( TMPFS_PARTITION == client_master[client_id - 1].client_filesystem )
			{
			    getxtvfsfilename(path,client_info[count].clientid,(XCHAR*)"",1);
			    status = SamLnxfsMkdir((XCHAR*)path);
			}
			XDEBUG_LOW_REPORT_2(0u,"Status returned from XTVFS_MkDir = %d path = %s",status,path);
		}
	}
#endif
	return status;
}

/*=========================================================================*/

XLONG getsizeinclusters (XLONG size)
{
	XLONG			mult = 0;
	if (size == 0 ){		/*this is to include size for directories where size is returned as zero*/
		return clustersize;
	}
	mult = (size/clustersize);
	mult = (size%(clustersize)>0? (mult+1) : (mult)) ;
	return mult*clustersize;
}

/*=========================================================================*/

XLONG SamDirEnumcb(XCHAR * path,xtvfsStatusObject * pstat)
{
	XDEBUG_DEFINE_FUNC(SamDirEnumcb)
	long			high;
	XULONG	low,UsageSize = 0;
	XI64 ReqSize;
	XI64GetLong(&pstat->fsize, &high, &low);

	if( !( pstat->fattribute & ADIRENT ) )
	{
		UsageSize = getsizeinclusters(low);

		XI64SetLong(&ReqSize,0,UsageSize);

		XI64Add(&currentusage,&currentusage,&ReqSize);
	}
	return SAM_OK;
}

/*=========================================================================*/


XLONG SamLinuxDirEnumcb(SAMSTAT *pstat)
{
	XDEBUG_DEFINE_FUNC(SamDirEnumcb)
	long			high;
	XULONG	low,UsageSize = 0;
	XI64 ReqSize;

	XI64GetLong(&pstat->fsize, &high, &low);

	if( !( pstat->IsDir ) )
	{
		UsageSize = getsizeinclusters(low);

		XI64SetLong(&ReqSize,0,UsageSize);

		XI64Add(&currentusage,&currentusage,&ReqSize);
	}
	return SAM_OK;
}

/*=========================================================================*/

void PopulateClientQuota(void)
{
	XDEBUG_DEFINE_FUNC(PopulateClientQuota)
	XCHAR 			client_dir[100];
	XLONG 			context ;
	XLONG 			counter = 0;

	XDEBUG_LOW_REPORT_0(0u,"client_id quota_size used_size ");
#if 0
	GetMaxQuotaSize();
#endif


#ifndef XTVSER_DISABLE_XTVFS
	if( SamQuotaConfiguration.quota_type & XTVFS_QUOTA)
    {
        context = GetUserContext();

        for (counter=0;counter<MAX_CLIENTS;counter++)
        {
            XI64SetLong(&currentusage,0,0);

            getxtvfsfilename(client_dir,client_master[counter].clientid,(XCHAR*)"",1);

            XTVFS_EnumerateEx((char*)client_dir, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , "*",6, context, (XTVENUMCB)SamDirEnumcb);

            XI64Set(&client_master[counter].quota_size_used, &currentusage);

            XDEBUG_LOW_REPORT_2(0u,"%d \t%s ",counter,XI64ToChar(&client_master[counter].max_quota_size) );
        }
    }
#endif

	if( (SamQuotaConfiguration.quota_type & EXT2_QUOTA) || (SamQuotaConfiguration.quota_type & TMPFS_QUOTA) )
	{
		for (counter=0;counter<MAX_CLIENTS;counter++)
		{
			XI64SetLong(&currentusage,0,0);

			getxtvfsfilename(client_dir,client_master[counter].clientid,(XCHAR*)"",1);

			SamLnxfsEnumerateEx((XCHAR*)client_dir, SAM_MATCH_DIR | SAM_MATCH_FILES,(XCHAR*) "*",6,(SAMENUMCB)SamLinuxDirEnumcb);

			XI64Set(&client_master[counter].quota_size_used, &currentusage);

			XDEBUG_LOW_REPORT_2(0u,"%d \t%s ",counter,XI64ToChar(&client_master[counter].max_quota_size) );
		}
	}

	InitialiseSamQuota();
}
/*=========================================================================*/
void IntegertoChar(XULONG value, XUCHAR *result)
{
		unsigned char *ptr = result;
		unsigned char *ptr1 = result;
		unsigned char tmp_char;
		unsigned long int tmp_value;
		do
		{
			tmp_value = value;
			value /= 16;
			*ptr++ = "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxyz" [35 + (tmp_value - value * 16)];
		} while ( value );
		*ptr-- = '\0';
		while(ptr1 < ptr)
		{
			tmp_char = *ptr;
			*ptr--= *ptr1;
			*ptr1++ = tmp_char;
		}
	return;
}

/*=========================================================================*/

XSTATUS RegisterSamDevman (void)
{
	XDEBUG_DEFINE_FUNC(RegisterSamDevman)
	XCHAR 			sampsername[] = "SAM";
	XSTATUS 		status;
	status = 0;

/*TODO:Need to remove the below comment*/
#if 1
#ifdef XTVSER_FEATURE_USE_TMPFS
	status = XDEVMAN_AddDevicesUser(sampsername,E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM,&samdevmanhandle);
#else /* XTVSER_FEATURE_USE_TMPFS */
	status = XDEVMAN_AddDevicesUser(sampsername,E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,&samdevmanhandle);
#endif /* XTVSER_FEATURE_USE_TMPFS */

#endif /* 0 */
	XDEBUG_LOW_REPORT_1(0u,"Deviceman registration returned status %d",status);
	return status;
}

XULONG GetSamDevmanHandle (void)
{
	XDEBUG_DEFINE_FUNC( GetSamDevmanHandle )

	return samdevmanhandle;
}


XSTATUS SetDevPowerState(XULONG samdevmanhndl,XBOOL powerstate )
{
	XDEBUG_DEFINE_FUNC( SetDevPowerState )

	XSTATUS 						status = SAM_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE 	phLDevices[XDEVMAN_MAX_DEVICES];
	XLONG 							DeviceNumber = 0U;
	XUSHORT 						nReturnedDevicesNum = 0U;
	XDEVMAN_DEVICE_NEED 			deviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;
	XBOOL  							pIsReady;

#ifndef SAM_CUNIT_SUPPORT
	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
							 			phLDevices,
							 			&nReturnedDevicesNum);
	XERR_GO(XSTATUS_OK == status);

	if ( powerstate == XTRUE )
	{
		deviceNeed = XDEVMAN_DEVICE_NEED_SHARE;
	}
	else
	{
		deviceNeed = XDEVMAN_DEVICE_NEED_NONE;
	}

	for(DeviceNumber = 0; DeviceNumber<nReturnedDevicesNum && status == XSTATUS_OK; DeviceNumber++)
	{
	    status	= XDEVMAN_DeviceIsReadyForUser(samdevmanhndl,phLDevices[DeviceNumber],&pIsReady);
		if( XSTATUS_OK == status  )
		{
			if ( pIsReady != powerstate )
			{
				status = XDEVMAN_SetDeviceNeed(samdevmanhndl, phLDevices[DeviceNumber], deviceNeed);

				if( XSTATUS_OK == status  )
				{
					status = XDEVMAN_WaitForDeviceIsReadyForUser (
									samdevmanhndl,
									phLDevices[DeviceNumber],
									SAM_MAX_DEVICE_WAIT_TIME );

					if(status != XSTATUS_OK)
					{
						XDEBUG_LOW_REPORT_3(0u,"XDEVMAN_WaitForDeviceIsReadyForUser fail client:%d, device_handle:%d, status:%d",
								samdevmanhndl,phLDevices[DeviceNumber],status);
						break;
					}

				}
				else
				{
					XERR_GO(XSTATUS_OK == status);
				}
			}
			else
			{
			    /*Do nothing*/
			}
		}
		else
		{
		    XERR_GO(XSTATUS_OK == status);
		}
	}
#endif

XDEBUG_EXIT_POINT;
	return status;
}


void GetMaxQuotaSize(void)
{
	XDEBUG_DEFINE_FUNC( GetMaxQuotaSize )

	char 			PartPath[SAM_DEVICE_PATH_LENGTH];
	XI64 			Mask64,RemDiskSize,additional64,percent,additionalMask;
	XTVFSSpaceInfo  diskInfo;
	XLONG 			counter = 0,
					pAadditionalConstSize,
					status,
					SizeHigh = 0,
					Count = 0;
	XULONG   		SizeLow = 0;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevman;


	status = SamGetDeviceInfo(PartPath,XTVFS_PARTITION,&hDevman);

	if ( SAM_OK == status )
	{
	status = SamXtvfsGetDPtnSize(	PartPath,
									&diskInfo,
									&pAadditionalConstSize );

	if ( status == SAM_OK )
	{
		XI64GetLong(&diskInfo.disktotalspace,&SizeHigh,&SizeLow);

		XDEBUG_LOW_REPORT_3(0u,"GetMaxQuotaSize DiskSize low:%d high:%d pAadditionalConstSize:%d",SizeLow,SizeHigh,pAadditionalConstSize);

		for (counter=0;counter<MAX_CLIENTS;counter++)
		{
			if ( client_master[counter].quota_Percent )
			{
				XI64SetLong(&Mask64,0,100);
				XI64SetLong(&additional64,0,pAadditionalConstSize);
				XI64SetLong(&additionalMask,0,980000);

				XI64Mul(&additional64,&additional64,&additionalMask);

				XI64Sub(&RemDiskSize,&diskInfo.disktotalspace,&additional64);

				XI64SetLong(&percent,0,client_master[counter].quota_Percent);

				XI64Mul(&client_master[counter].max_quota_size,&RemDiskSize,&percent );

				XI64Div(&client_master[counter].max_quota_size,
						&client_master[counter].max_quota_size,
						&Mask64);

				XI64Add(&client_master[counter].max_quota_size,&client_master[counter].max_quota_size,&additional64);

				XDEBUG_LOW_REPORT_2(0u,"Before Aligned max_quota_size %s Percent:%d",XI64ToChar(&client_master[counter].max_quota_size),client_master[counter].quota_Percent );

				XI64GetLong(&client_master[counter].max_quota_size,&SizeHigh,&SizeLow);

				Count  = SizeLow/clustersize;
				SizeLow = Count * clustersize;

				XI64SetLong(&client_master[counter].max_quota_size,SizeHigh,SizeLow);

				XDEBUG_LOW_REPORT_2(0u,"After Aligned max_quota_size %s Percent:%d",XI64ToChar(&client_master[counter].max_quota_size),client_master[counter].quota_Percent );
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u,"Quota not requited %d",counter);
			}
		}
	}
}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"SamGetdeviceInfo failed %d",status);
	}
}



XLONG handlermdirasync(SAM_RMDIR_ASYNC_DATA * data, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(handlermdirasync)
	XLONG CBstatus = SAM_OK,DelStatus,status;
	XCHAR path[PATH_LENGTH];
	XLONG				context ;
	XBOOL 			is_dir;
	char* p_backSlash;


#ifndef XTVSER_DISABLE_XTVFS
	context = GetUserContext();
#endif

	/*Update quota size after removal of directory.
	Calculate quota again.*/

	XDEBUG_LOW_REPORT_0(0u,"handlermdirasync Started");

	getxtvfsfilename(path,client_id,data->dirname,0);

	XDEBUG_LOW_REPORT_1(0u,"PATH %s",path);

	strcpy( (char*)g_currentDir,(char*)path);


	/*Check the directory is present or not*/
	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
        if(!strcmp(data->dirname, "."))
        {
            status = SamXtvfsIsdir(data->dirname, &is_dir);
        }
        else
        {
            status = SamXtvfsIsdir(path, &is_dir);
        }
	}

	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
		status = SamLnxfsIsdir(path, &is_dir);
	}
	else
	{
		status = SAM_NOT_SUPPORTED;

	}

	if( ( is_dir == XTRUE ) && (status == SAM_OK ))
	{
	if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
	{
#ifndef XTVSER_DISABLE_XTVFS
		CBstatus = XTVFS_EnumerateEx((char*)path, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , "*",6, context, (XTVENUMCB)SamRmDirEnumcb);
		DelStatus = SamXTVFSRecDel(PathCount);
#else
      XDEBUG_ERROR_0(0u,"XTVFS not supported");
#endif
	}
	else if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
	{
			p_backSlash = strrchr(g_currentDir,'/');

			if( NULL != p_backSlash )
			{
				*p_backSlash = '\0'; /*Go back one level in current directory*/
			}

		CBstatus = SamLnxfsEnumerateEx((XCHAR*)path, SAM_MATCH_DIR | SAM_MATCH_FILES ,(XCHAR*) "*",6, (SAMENUMCB)SamLnxRmDirEnumcb);
		DelStatus = SamLnxRecDel(PathCount);
	}
	else
	{
		DelStatus = SAM_NOT_SUPPORTED;
	}


	XDEBUG_LOW_REPORT_1(0u,"XTVFS_EnumerateEx %d",CBstatus);
	PathCount = 0;


	if ( XSTATUS_OK != DelStatus )
	{
		XDEBUG_LOW_REPORT_0(0u,"RMDIRAsync Failed");
		PopulateClientQuota();
		data->callback( DelStatus,data->payload);
	}
	else if(  SAM_OK == CBstatus  )
	{
		/*Delete directory in  stack and then delete the parent directory*/

		if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
		{
		SamXtvfsRmdir((XCHAR*)g_currentDir);
		}

		if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
		{
			SamLnxfsDelete((XCHAR*)g_currentDir);
		}

		if(	strcasecmp((char*)g_currentDir,(char*)path ) != 0)
		{
			if( XTVFS_PARTITION == client_master[client_id-1].client_filesystem )
			{
		 	SamXtvfsRmdir(path);
		}

			if( (EXT2_PARTITION== client_master[client_id-1].client_filesystem) || (TMPFS_PARTITION== client_master[client_id-1].client_filesystem) )
			{
				SamLnxfsDelete(path);
			}
		}

		if( data->payload->dirPath != NULL )
			strcpy( (char*)data->payload->dirPath,(char*)data->dirname);

		PopulateClientQuota();
		data->callback( SAM_OK,data->payload);
	}
	else
	{

		memset(&g_Message,0,sizeof(SAM_TASK_MESSAGE));
		g_Message.client_id = client_id;
		g_Message.type = SAM_TASK_REQUEST_RMDIR_ASYNC;
		memcpy(&g_Message.rmdirasyncdata,data,sizeof(SAM_RMDIR_ASYNC_DATA));


#ifdef SAM_DELETION_TIMER_IN_MILLI

	if(SAM_DELETION_TIMER_IN_MILLI > 0){

		/*ALARM*/
		del_alarm.milli = SAM_DELETION_TIMER_IN_MILLI;
		del_alarm.repeat = XFALSE;
		del_alarm.timer_proc = Sam_DelAlarmCallback;
		del_alarm.userdata = (void*)(&g_Message);

		CBstatus = ALARM_SetREL(&del_alarm);


		XDEBUG_LOW_REPORT_0(0u,"Delete timer was set up");
	}
	else{
		CBstatus = SamInternalCallTask(g_Message);
	}

#else

		CBstatus = SamInternalCallTask(g_Message);
#endif
	}

	XDEBUG_LOW_REPORT_0(0u,"handlermdirasync End");
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"PATH %s ststus %d is dir %d",path,status,is_dir);
		data->callback( SAM_OK,data->payload);
	}

	return CBstatus;
}

#ifdef SAM_DELETION_TIMER_IN_MILLI


PRVFUNC XSTATUS Sam_DelAlarmCallback (struct _ALARM_REL *pTimer)
{

	XDEBUG_DEFINE_FUNC(Sam_DelAlarmCallback)

	XLONG CBstatus = SAM_OK;

	XDEBUG_LOW_REPORT_0(0u,"Delete timer returned");


	CBstatus = SamInternalCallTask(*(SAM_TASK_MESSAGE*)(pTimer->userdata));

	if(CBstatus)
	{
		XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",CBstatus);
		XDEBUG_ASSERT_ZERO("Message posting failed!!!");

	}

	return SAM_OK;


}


#endif


XLONG SamXTVFSRecDel(XLONG count )
{
	XLONG Loop,status = SAM_OK;

	XDEBUG_DEFINE_FUNC(SamXTVFSRecDel)

	XDEBUG_LOW_REPORT_1(0u,"Enter SamXTVFSRecDel %d",count);


	for(Loop = 0;Loop < count;++Loop)
	{

		if( XTRUE == filelist[Loop].isdir )
		{
			status = SamXtvfsRmdir(filelist[Loop].recname);
		}
		else
		{
			status = SamXtvfsDelete(filelist[Loop].recname);
		}

		XDEBUG_HIGH_REPORT_1(0u,"RecName %s",filelist[Loop].recname );


		if( SAM_OK != status)
		{
			XDEBUG_LOW_REPORT_1(0u,"Deletion failed %s",filelist[Loop].recname );
			break;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Exit SamXTVFSRecDel %d",count);

	return status;
}

XLONG SamLnxRecDel(XLONG count )
{
	XLONG Loop,status = SAM_OK;

	XDEBUG_DEFINE_FUNC(SamLnxRecDel)

	XDEBUG_LOW_REPORT_1(0u,"Enter SamLnxRecDel %d",count);


	for(Loop = 0;Loop < count;++Loop)
	{
		status = SamLnxfsDelete(filelist[Loop].recname);

		XDEBUG_HIGH_REPORT_1(0u,"RecName %s",filelist[Loop].recname );


		if( SAM_OK != status)
		{
			XDEBUG_LOW_REPORT_1(0u,"Deletion failed %s",filelist[Loop].recname );
			break;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"Exit SamLnxRecDel %d",count);

	return status;
}




XBOOL isInDepth(const char * path)
{
    #ifdef ENABLE_LP64_SUPPORT
    size_t curr_depth;
    size_t new_depth;
    #else
    int curr_depth;
    int new_depth;
    #endif
    curr_depth = strlen(g_currentDir);
    new_depth = strlen(path);
    /*If the new path is shorter than the current path then it is not in depth. */
    if(new_depth >= curr_depth)
    {
        if(strncasecmp(path,g_currentDir,curr_depth) == 0)/*We only need to check for the current path in the new path.*/
        {
           return XTRUE;
        }
    }
    return XFALSE;
}

XLONG SamRmDirEnumcb(XCHAR * path,xtvfsStatusObject * pstat)
{
    XLONG status  = XTVFS_SUCCEED;
    char* p_backSlash;

	XDEBUG_DEFINE_FUNC(SamDirEnumcb)

	XDEBUG_LOW_REPORT_0(0u,"SamRmDirEnumcb Callback Reached");


	if( PathCount < FILE_DELETION_THRESHOLD  )
	{
        if( !( pstat->fattribute & ADIRENT ) )
        {
             /*Add file to the fileList*/
			strcpy( (char*)filelist[PathCount].recname,(char*)path);
			filelist[PathCount].isdir = XFALSE;
			++PathCount;
        }
		else
        {
            while(!(isInDepth((char*)path)))
            /*	Add the directories back to the list to be deleted.
				loop until you arrive at current directories parent.
				Exit this loop as soon as the fileList has FILE_DELETION_THRESHOLD entries. */
            {
                strcpy( (char*)filelist[PathCount].recname,g_currentDir);
				filelist[PathCount].isdir = XTRUE;


                p_backSlash = strrchr(g_currentDir,'\\');

				if( NULL != p_backSlash )
				{
					*p_backSlash = '\0'; /*Go back one level in current directory*/
				}
				else
				{
					XDEBUG_ASSERT_ZERO("This should not occur");
					return XTVFS_ERROR;
				}

                PathCount++;

                if( PathCount == FILE_DELETION_THRESHOLD )/*FILE_DELETION_THRESHOLD reached, exit enumeration.*/
                {
					XDEBUG_HIGH_REPORT_0(0u,"SamRmDirEnumcb Reached FILE_DELETION_THRESHOLD");
                    status = XTVFS_ERROR;
					break;
                }

            }/*If it is in depth, add to the current dir path and continue*/
            strcpy((char*)g_currentDir,(char*)path);
        }
        if( PathCount == FILE_DELETION_THRESHOLD )/*FILE_DELETION_THRESHOLD reached, exit enumeration.*/
        {
			XDEBUG_HIGH_REPORT_0(0u,"SamRmDirEnumcb Reached FILE_DELETION_THRESHOLD");
            status = XTVFS_ERROR;
        }
	}
    return status;
}

XLONG SamLnxRmDirEnumcb(SAMSTAT * pstat)
{
    XLONG status  = SAM_OK;
    char* p_backSlash;

	XDEBUG_DEFINE_FUNC(SamLnxRmDirEnumcb)

	XDEBUG_LOW_REPORT_0(0u,"SamRmDirEnumcb Callback Reached");


	if( PathCount < FILE_DELETION_THRESHOLD  )
	{
        if( !( pstat->IsDir ) )
        {
             /*Add file to the fileList*/

			strcpy( (char*)filelist[PathCount].recname,(char*)pstat->path);
			strcat( (char*)filelist[PathCount].recname,"/");
			/*Append File name */
			strcat( (char*)filelist[PathCount].recname,pstat->filename);

			filelist[PathCount].isdir = XFALSE;
			++PathCount;
        }
		else
        {
            while(!(isInDepth((char*)pstat->path)))
            /*	Add the directories back to the list to be deleted.
				loop until you arrive at current directories parent.
				Exit this loop as soon as the fileList has FILE_DELETION_THRESHOLD entries. */
            {
                strcpy( (char*)filelist[PathCount].recname,g_currentDir);
				filelist[PathCount].isdir = XTRUE;


                p_backSlash = strrchr(g_currentDir,'/');

				if( NULL != p_backSlash )
				{
					*p_backSlash = '\0'; /*Go back one level in current directory*/
				}
				else
				{
					XDEBUG_ASSERT_ZERO("This should not occur");
					return SAM_ERROR;
				}

                PathCount++;

                if( PathCount == FILE_DELETION_THRESHOLD )/*FILE_DELETION_THRESHOLD reached, exit enumeration.*/
                {
					XDEBUG_HIGH_REPORT_0(0u,"SamRmDirEnumcb Reached FILE_DELETION_THRESHOLD");
                    status = SAM_ERROR;
					break;
                }

            }/*If it is in depth, add to the current dir path and continue*/

            strcpy((char*)g_currentDir,(char*)pstat->path);


        }
        if( PathCount == FILE_DELETION_THRESHOLD )/*FILE_DELETION_THRESHOLD reached, exit enumeration.*/
        {
			XDEBUG_HIGH_REPORT_0(0u,"SamRmDirEnumcb Reached FILE_DELETION_THRESHOLD");
            status = SAM_ERROR;
        }
	}
    return status;
}



XSTATUS SamGetDeviceInfo(char *partpath,SAM_QUOTA_PARTITION quotatype,XDEVMAN_LOGICAL_DEVICE_HANDLE *hDevman)
{
    XDEBUG_DEFINE_FUNC(SamGetDeviceInfo)

	XSTATUS 						status = SAM_ERROR,retval;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	phLDevices[XDEVMAN_MAX_DEVICES];
	XLONG							DeviceNumber,DeviceFS,length;
	XUSHORT 						nReturnedDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO 	deviceInfo;

#ifndef SAM_CUNIT_SUPPORT

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
							 			phLDevices,
							 			&nReturnedDevicesNum);
	XERR_GO(XSTATUS_OK == status);


	for(DeviceNumber = 0; DeviceNumber<nReturnedDevicesNum && status == XSTATUS_OK; DeviceNumber++)
	{
		retval = XDEVMAN_GetDeviceInfo(phLDevices[DeviceNumber], &deviceInfo);


		if((retval == XSTATUS_OK) && ( ((deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0)
			|| ( deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_DATABASE)))
		{
			length = strlen((char*)deviceInfo.deviceSpec.diskInfo.driveLetter);

			if( length < SAM_DEVICE_PATH_LENGTH )
			{
			/*
			* Following code will be replaced once storage manager for 
			* android is ready
			*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
				DeviceFS = EXT2_PARTITION;
#else
				if( 0 == strncmp( (char*)deviceInfo.deviceSpec.diskInfo.driveLetter,"/mnt",4))
				{
					DeviceFS = EXT2_PARTITION;
				}
				else
				{
					DeviceFS = XTVFS_PARTITION;

				}

#ifdef XTVSER_FEATURE_USE_TMPFS
				if( 0 == strncmp( (char*)deviceInfo.deviceSpec.diskInfo.diskLabel,"RAM",3))
				{
					DeviceFS = TMPFS_PARTITION;
				}
#endif
#endif

				if( quotatype  ==  DeviceFS )
				{
					strncpy(	partpath,
								(char*)deviceInfo.deviceSpec.diskInfo.driveLetter,
								length );

					partpath[length]='\0';
					*hDevman  = phLDevices[DeviceNumber];
			status = SAM_OK;
			break;
		}
	}

		}
	}

#else
	status = SAM_OK;

#endif
XDEBUG_EXIT_POINT;
	return status;

}


PRVFUNC XLONG GetLinuxOpenFlag(XLONG flags )
{
	XLONG OpenMode = 0;

	if( flags& SAM_MODE_READ )
	{
		/*Not supported*/
	}
	if( flags& SAM_MODE_WRITE )
	{
		/*Not supported*/
	}
	if( flags& SAM_MODE_CREATE )
	{
		OpenMode |= O_CREAT;
	}

	if( flags& SAM_MODE_APPEND )
	{
		OpenMode |= O_APPEND;
	}
	if( flags& SAM_MODE_WR_ONLY )
	{
		OpenMode |= O_WRONLY;
	}
	if( flags& SAM_MODE_RD_ONLY )
	{
		OpenMode |= O_RDONLY;
	}
	if( flags& SAM_MODE_RDWR )
	{
		OpenMode |= O_RDWR;
	}
	if( flags& SAM_MODE_TRUNCATE )
	{
		OpenMode |= O_TRUNC;
	}

	if( flags& SAM_MODE_TEMPORARY)
	{
		OpenMode |= O_TMPFILE;
	}

	/*TODO:Need to check and add the remaining flags to support*/

	return	OpenMode;
}

PRVFUNC XLONG GetLnxMode( XLONG mode )
{
	XLONG SeekMode;

	switch( mode )
	{
		case SAM_SEEK_MODE_SET:
		{
			SeekMode = SEEK_SET;
		}
			break;
		case SAM_SEEK_MODE_CUR:
		{
			SeekMode = SEEK_CUR;
		}
			break;

		case SAM_SEEK_MODE_END:
		{
			SeekMode = SEEK_END;
		}
			break;

		case SAM_SEEK_MODE_SET_AFTER_END_NO_ALLOC:
		{
			/*Not supported*/
		}
			break;

		default:
		{
			SeekMode = -1;
		}
	}

	return SeekMode;
}




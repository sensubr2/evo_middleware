/*  ==============================================================================
  \Implementation Details:
	Implemenatation of interfaces exposed by URCM.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* project include files */

#include "urcm.h"
#include "urcm_version.h"
#include "urcm_common.h"
#include "urcm_rcm.h"
#include "urcm_gw.h"
#include "ucos.h"
#include "xdebug_ng.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
#define URCM_MAX_RESOLVERS 5 	/*Maximum number of resolvers in system*/

#define URCM_MAX_REQUESTS 20 	/*Maximum number of requests*/

#define URCM_ILLEGAL_REQUEST_INDEX URCM_MAX_REQUESTS /*Illegal request index*/

#define URCM_MAX_CHECK_CONFLICT_REQUESTS 5 	/*Maximum number of check conflict requests*/

#define URCM_MAX_GET_CONFLICT_SETS_REQUESTS 5 	/*Maximum number of get conflict set requests*/

#define URCM_MAX_GET_CONFLICT_ITEMS_REQUESTS 5 	/*Maximum number of get conflict items requests*/

#define URCM_MAX_RESOLVE_CONFLICT_REQUESTS 5 	/*Maximum number of resolve conflict requests*/

#define URCM_MAX_QUEUE_SIZE	URCM_MAX_REQUESTS + 5		/*Maximum size of URCM message queue*/

#define URCM_TASK_PRIORITY 224		/*Priority of URCM task*/

#define URCM_TASK_STACK_SIZE (32*1024)		/*Size of URCM task stack*/

/* debug definitions */
XDEBUG_DEFINE_VAR(URCM)
XDEBUG_DEFINE_FILE("urcm", URCM)

/* version string for WHAT.COM */
const char *URCM_VersionString = "URCM_"URCM_VERSION;

/*Enumeration of interface type*/
typedef enum URCM_REQUEST_PRIORITY_
{
	URCM_REQUEST_PRIORITY_REMOTE,		/*Remote target request*/
	URCM_REQUEST_PRIORITY_LOCAL,		/*Local target request*/
	URCM_REQUEST_PRIORITY_LOCAL_LIVE,	/*Local live request*/
	
}URCM_REQUEST_PRIORITY;

/*! Structures*/

/* Structure to hold information of immediate conflict resolvers*/
typedef struct URCM_RESOLVER_
{
	BOOLEAN			  isUsed;		/* Is the object used*/
	URCM_IMM_CONFLICT_NOTIFY_LISTENER listener; /*Callback to notify the immediate conflict notifications*/
	ULONG     notify_mask;	/*mask of interested conflict types*/
	
}URCM_RESOLVER;

/* Structure to hold information of request queue object*/
struct URCM_EXECUTION_QUEUE_;

typedef struct URCM_EXECUTION_QUEUE_
{
	URCM_REQUEST_INDEX reqIndex;        /*Request index in request array*/
	URCM_REQUEST_PRIORITY     priority;	/*Priority of request*/
	struct URCM_EXECUTION_QUEUE_ 	*next;			/*pointer to next item*/
	
}URCM_EXECUTION_QUEUE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/
static URCM_STATUS URCM_AllocateRequest (   URCM_INTERFACE_TYPE       interface_type, 
													URCM_CONFLICT_INITIATOR   *initiator,
													URCM_REQUEST_INDEX        *reqIndex             );

static URCM_STATUS URCM_FreeRequest (URCM_REQUEST_INDEX reqIndex);

static URCM_STATUS URCM_HandleRequest (URCM_REQUEST_INDEX reqIndex, BOOLEAN isSynch);

static URCM_STATUS URCM_GetRequestPriority (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST_PRIORITY *priority);

static void URCM_HandleCheckConflict(URCM_REQUEST_INDEX reqIndex);

static void URCM_HandleGetConflictSets(URCM_REQUEST_INDEX reqIndex);

static void URCM_HandleGetConflictItems(URCM_REQUEST_INDEX reqIndex);

static void URCM_HandleResolveConflict(URCM_REQUEST_INDEX reqIndex);

static URCM_STATUS URCM_InitExecutionQueue (void);

static URCM_STATUS URCM_InsertInExecutionQueue (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST_PRIORITY priority);

static URCM_STATUS URCM_GetExecutionQueueTop (URCM_REQUEST_INDEX *reqIndex);

static URCM_STATUS URCM_CreateSemaphore (void);

static URCM_STATUS URCM_CreateProcess (void);

static URCM_STATUS URCM_Lock (void);

static URCM_STATUS URCM_Unlock (void);

static URCM_STATUS URCM_SendMsgSynch(URCM_MSG* msg);

static void URCM_Task (void* data);

static void URCM_HandleMsg (URCM_MSG* msg);


/******************************************************************************\
  \Variables
\******************************************************************************/
static BOOLEAN isInitialized = FALSE;      /*Module initialization flag*/

static URCM_RESOLVER resolvers[URCM_MAX_RESOLVERS]; /*Immediate conflict resolvers*/

static URCM_CHECK_CONFLICT_REQUEST checkConflictRequest[URCM_MAX_CHECK_CONFLICT_REQUESTS]; /* To hold information of check conflict interface requests*/

static URCM_GET_CONFLICT_SETS_REQUEST GetConflictSetsRequest[URCM_MAX_GET_CONFLICT_SETS_REQUESTS]; /* To hold information of get conflict sets interface requests*/

static URCM_GET_CONFLICT_ITEMS_REQUEST GetConflictItemsRequest[URCM_MAX_GET_CONFLICT_ITEMS_REQUESTS]; /* To hold information of get conflict items interface requests*/

static URCM_RESOLVE_CONFLICT_REQUEST resolveConflictRequest[URCM_MAX_RESOLVE_CONFLICT_REQUESTS]; /* To hold information of resolve conflict interface requests*/

static URCM_REQUEST requests[URCM_MAX_REQUESTS];	/*To hold information of requests*/

static URCM_EXECUTION_QUEUE executionQueue[URCM_MAX_REQUESTS];	/*To hold priority of requests*/

static URCM_EXECUTION_QUEUE *queueHead = NULL;	/*Head of queue items*/

static URCM_EXECUTION_QUEUE *freeHead = NULL;		/*Head of free items*/

static OS_EVENT *urcm_semaphore = NULL;	/*URCM semaphore object*/

static OS_EVENT *urcm_queue = NULL;		/*URCM message queue object*/

static void* msg_buf[URCM_MAX_QUEUE_SIZE]; /*URCM message queue buffer*/

static ULONG task_stack_buf;	/*Stack buffer*/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/


/*============================================================================*/
URCM_STATUS URCM_Init (void)
{
	XDEBUG_DEFINE_FUNC("URCM_Init")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	
	//Register with XDEBUG for logging
#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
	stat = (URCM_STATUS)XDEBUG_REGISTER(URCM, XFALSE, NORMAL_DEBUG, URCM_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
	stat = (URCM_STATUS)XDEBUG_REGISTER(URCM, XTRUE, NORMAL_DEBUG, URCM_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif

	XDEBUG_LOW_REPORT_0(0u,"Called");

	if (URCM_STATUS_OK != stat)
	{
		XDEBUG_ERROR_1(0u, "XDEBUG_REGISTER failed (stat = %d)", stat);
		stat = URCM_STATUS_OK;
	}

	if(URCM_STATUS_OK == stat)
	{
		if(NULL != urcm_semaphore)//If semaphore already exists
		{
			lock_stat = URCM_Lock();//Lock the URCM module
			stat = lock_stat;
		}
		else
		{
			stat = URCM_CreateSemaphore(); //Create URCM data structures semaphore

			if(URCM_STATUS_OK == stat)
			{
				lock_stat = URCM_Lock(); //Lock the URCM module
				stat = lock_stat;
			}
			
			if(URCM_STATUS_OK == stat)
			{
				stat = URCM_CreateProcess(); //Create the URCM Task
			}
		}

		if(URCM_STATUS_OK == stat)
		{
			if(FALSE == isInitialized) //Check whether URCM is already initialized
			{
				stat = URCM_RCM_Init(); //Initialize URCM RCM Module

				if(URCM_STATUS_OK == stat)
				{
					stat = URCM_InitExecutionQueue(); 
				}

				if(URCM_STATUS_OK == stat)
				{
					//Set all the data structres to 0
					memset((void*)resolvers,0,sizeof(resolvers));						
				
					memset((void*)requests,0,sizeof(requests));
					
					memset((void*)checkConflictRequest,0,sizeof(checkConflictRequest));
					
					memset((void*)GetConflictSetsRequest,0,sizeof(GetConflictSetsRequest));
					
					memset((void*)GetConflictItemsRequest,0,sizeof(GetConflictItemsRequest));
					
					memset((void*)resolveConflictRequest,0,sizeof(resolveConflictRequest));

					isInitialized = TRUE;//Set as URCM initialized
				}
			}
			else
			{
				stat = URCM_STATUS_ALREADY_INITIALIZED;
			}
		}

		if(URCM_STATUS_OK == lock_stat)
		{
			lock_stat = URCM_Unlock(); //Unlock the URCM module
			
			if(URCM_STATUS_OK == stat)
			{
				stat = lock_stat;
			}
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
URCM_STATUS URCM_Term (void)
{
	XDEBUG_DEFINE_FUNC("URCM_Term")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;
	
	if(URCM_STATUS_OK == stat)
	{
		if(TRUE == isInitialized)//Check whether URCM is  initialized
		{
			stat = URCM_RCM_Term(); //Terminate URCM RCM Module
			
			if(URCM_STATUS_OK == stat)
			{
				isInitialized = FALSE; //Set as URCM not initialized
			}
		}
		else
		{
			stat = URCM_STATUS_NOT_INITIALIZED;
		}
	}

	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_CheckInitialized (void)
{
	XDEBUG_DEFINE_FUNC("URCM_CheckInitialized")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;

	
	if(URCM_STATUS_OK == stat)
	{
		lock_stat = URCM_Lock();//Lock the URCM module
		stat = lock_stat;
	}
	
	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_RegisterImmConflictListener (
						URCM_RESOLVER_ID  						   *resolver_id,
                        ULONG										notify_mask,
                        URCM_IMM_CONFLICT_NOTIFY_LISTENER           notification_listener )
{
	XDEBUG_DEFINE_FUNC("URCM_RegisterImmConflictListener")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	USHORT      i    = 0;

	XDEBUG_LOW_REPORT_1(0u,"Called with notify_mask: %d",notify_mask);

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}

	if ((URCM_STATUS_OK == stat) && (NULL == resolver_id))//Validate input params
	{
		stat = URCM_STATUS_INVALID_PARAMETER;
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if (NULL == notification_listener)//Check if the listener is being reset
		{
			if((URCM_MAX_RESOLVERS > (*resolver_id)) && (TRUE == resolvers[*resolver_id].isUsed))//Check valid resolver id is sent
			{
				memset((void*)&resolvers[*resolver_id],0,sizeof(URCM_RESOLVER));//Reset the resolver data
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
		}
		else
		{
			*resolver_id = URCM_ILLEGAL_RESOLVER_ID;
			
			for(i=0;i < URCM_MAX_RESOLVERS;i++)//Find the empty resolver slot
			{
				if(FALSE == resolvers[i].isUsed)//Set the resolver data 
				{
					resolvers[i].listener = notification_listener;
					resolvers[i].notify_mask = notify_mask;
					resolvers[i].isUsed = TRUE;
					*resolver_id = i;
					break;
				}
			}
			
			if(URCM_ILLEGAL_RESOLVER_ID == (*resolver_id))
			{
				stat = URCM_STATUS_RESOLVER_FULL; //Return error if no free slot
			}
		}
	}

	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for resolverID:%d with stat: %d",*resolver_id,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_CheckConflict( 			URCM_CONFLICT_INITIATOR      *initiator,
												URCM_CHECK_CONFLICT_CALLBACK  callback,
												URCM_USER_TAG                 user_tag      )

{
	XDEBUG_DEFINE_FUNC("URCM_CheckConflict")
		
	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX  requestIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_CHECK_CONFLICT_REQUEST *interface_data = NULL;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");
	
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;
	
	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if ((NULL == initiator) || (NULL == callback))//Validate input params
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		//Allocate a new request
		stat = URCM_AllocateRequest(URCM_INTERFACE_TYPE_CHECK_CONFLICT,initiator,&requestIndex);
	}
	
	if(URCM_STATUS_OK == stat)
	{	
		requests[requestIndex].isSynch = FALSE;//Set as a non synch api 
	
		requests[requestIndex].user_tag = user_tag;

		//Set interface specific data in request
		interface_data = (URCM_CHECK_CONFLICT_REQUEST*)(requests[requestIndex].interface_data);
		interface_data->callback = callback;

	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		stat = URCM_HandleRequest(requestIndex,FALSE);//Handle the request in async
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request:%d with stat: %d",requestIndex,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_CheckConflictSynch( 		URCM_CONFLICT_INITIATOR      *initiator,
													URCM_TARGET_CONFLICT_STATUS  *targets,
													USHORT						 *no_of_targets	   )

{
	XDEBUG_DEFINE_FUNC("URCM_CheckConflictSynch")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX  requestIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_CHECK_CONFLICT_REQUEST *interface_data = NULL;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");
		
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if ((NULL == initiator) || (NULL == targets) || (NULL == no_of_targets))//Validate input params
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
	    //Allocate a new request
		stat = URCM_AllocateRequest(URCM_INTERFACE_TYPE_CHECK_CONFLICT,initiator,&requestIndex);
	}
	
	if(URCM_STATUS_OK == stat)
	{
		requests[requestIndex].isSynch = TRUE;//Set as a synch api 
	}

	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	if(URCM_STATUS_OK == stat)
	{
		stat = URCM_HandleRequest(requestIndex,TRUE);//Handle the request in synch
	}
	
	if(URCM_STATUS_OK == stat)
	{
		lock_stat = URCM_Lock();//Lock the URCM module
		stat = lock_stat;
	}
	
	if(URCM_STATUS_OK == stat)//Synch API will update the return parameters once request is handled
	{
		interface_data = (URCM_CHECK_CONFLICT_REQUEST*)(requests[requestIndex].interface_data);
		
		*no_of_targets = 1;//it is 1 with stand alone implemenatation
		
		targets[0].conflict_mask = interface_data->conflict_mask;//Set the conflict mask
		targets[0].target_status = interface_data->status;//Set the status of request handled

		//Set the target info
		memcpy((void*)(targets[0].target->target_identifier),(void*)(requests[requestIndex].initiator.target.target_identifier),requests[requestIndex].initiator.target.target_identifier_len);
		
		targets[0].target->target_type = requests[requestIndex].initiator.target.target_type;
		targets[0].target->target_identifier_len = requests[requestIndex].initiator.target.target_identifier_len;
		
		stat = URCM_FreeRequest(requestIndex); //Free the request

		stat = targets[0].target_status;

	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request:%d with stat: %d",requestIndex,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GetConflictSets(    	URCM_CONFLICT_INITIATOR      *initiator,
												ULONG		      			  conflict_mask,
												URCM_CONFLICT_SETS_CALLBACK   callback,
												URCM_USER_TAG                 user_tag      )

{
	XDEBUG_DEFINE_FUNC("URCM_GetConflictSets")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX  requestIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_GET_CONFLICT_SETS_REQUEST *interface_data = NULL;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");
		
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;
	
	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if ((NULL == initiator) || (NULL == callback))//Validate input params
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
	    //Allocate a new request
		stat = URCM_AllocateRequest(URCM_INTERFACE_TYPE_GET_CONFLICT_SETS,initiator,&requestIndex);
	}
	
	if(URCM_STATUS_OK == stat)
	{	
		requests[requestIndex].isSynch = FALSE;//Set as a non synch api 
	
		requests[requestIndex].user_tag = user_tag;

		//Set interface specific data in request
		interface_data = (URCM_GET_CONFLICT_SETS_REQUEST*)(requests[requestIndex].interface_data);

		interface_data->callback = callback;
		interface_data->conflict_mask = conflict_mask;
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		stat = URCM_HandleRequest(requestIndex,FALSE);//Handle the request in asynch
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request:%d with stat: %d",requestIndex,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GetConflictItems(    	URCM_CONFLICT_INITIATOR       *initiator,
												ULONG		      			   conflict_mask,
												URCM_CONFLICT_ITEMS_CALLBACK   callback,
												URCM_USER_TAG                  user_tag      )

{
	XDEBUG_DEFINE_FUNC("URCM_GetConflictItems")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX  requestIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_GET_CONFLICT_ITEMS_REQUEST *interface_data = NULL;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");
		
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;
	
	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if ((NULL == initiator) || (NULL == callback))//Validate input params
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
	    //Allocate a new request
		stat = URCM_AllocateRequest(URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS,initiator,&requestIndex);
	}
	
	if(URCM_STATUS_OK == stat)
	{
		requests[requestIndex].isSynch = FALSE;//Set as a non synch api 
	
		requests[requestIndex].user_tag = user_tag;
		
		//Set interface specific data in request
		interface_data = (URCM_GET_CONFLICT_ITEMS_REQUEST*)(requests[requestIndex].interface_data);

		interface_data->callback = callback;
		interface_data->conflict_mask = conflict_mask;
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		stat = URCM_HandleRequest(requestIndex,FALSE);//Handle the request in asynch
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request:%d with stat: %d",requestIndex,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_ResolveConflict(	URCM_CONFLICT_INITIATOR       *initiator,
											ULONG						   conflict_mask,
											URCM_CONFLICTED_SET	  	      *sel_conflict_set, 
											BOOLEAN						   is_commit,			
											URCM_RESOLVE_CONFLICT_CALLBACK callback,
											URCM_USER_TAG				   user_tag      )

{
	XDEBUG_DEFINE_FUNC("URCM_ResolveConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX  requestIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_RESOLVE_CONFLICT_REQUEST *interface_data = NULL;
	USHORT				i = 0;
	
	XDEBUG_LOW_REPORT_0(0u,"Called");
		
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;
	
	if((URCM_STATUS_OK == stat) && (FALSE == isInitialized))//Check whether URCM is  initialized
	{
		stat = URCM_STATUS_NOT_INITIALIZED; 
	}
	
	if(URCM_STATUS_OK == stat)
	{
		if ((NULL == initiator) || (NULL == callback) || (URCM_MAX_ITEMS_PER_SET < sel_conflict_set->no_of_items))//Validate input params
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
	    //Allocate a new request
		stat = URCM_AllocateRequest(URCM_INTERFACE_TYPE_RESOLVE_CONFLICT,initiator,&requestIndex);
	}
	
	if(URCM_STATUS_OK == stat)
	{
		requests[requestIndex].isSynch = FALSE;//Set as a non synch api 
	
		requests[requestIndex].user_tag = user_tag;
		
		interface_data = (URCM_RESOLVE_CONFLICT_REQUEST*)(requests[requestIndex].interface_data);

		//Set interface specific data in request
		interface_data->callback = callback;
		interface_data->conflict_mask = conflict_mask;
		interface_data->is_commit = is_commit;

		//Store selected resolution items in request
		interface_data->sel_conflict_set.no_of_items = sel_conflict_set->no_of_items;
		interface_data->sel_conflict_set.type = sel_conflict_set->type;
		interface_data->sel_conflict_set.target.target_type = sel_conflict_set->target->target_type;
		memcpy((void*)(interface_data->sel_conflict_set.target.target_identifier),(void*)(sel_conflict_set->target->target_identifier),sel_conflict_set->target->target_identifier_len);
		interface_data->sel_conflict_set.target.target_identifier_len = sel_conflict_set->target->target_identifier_len;

		for(i =0; i < sel_conflict_set->no_of_items; i++)
		{
			memcpy((void*)(interface_data->sel_conflict_set.conflict_items[i].content_identifier),(void*)(sel_conflict_set->conflict_items[i].content_identifier),sel_conflict_set->conflict_items[i].content_identifier_len);
			interface_data->sel_conflict_set.conflict_items[i].content_identifier_len = sel_conflict_set->conflict_items[i].content_identifier_len;
			interface_data->sel_conflict_set.conflict_items[i].item_type = sel_conflict_set->conflict_items[i].item_type;
			interface_data->sel_conflict_set.conflict_items[i].conflicting_type = sel_conflict_set->conflict_items[i].conflicting_type;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}

	if(URCM_STATUS_OK == stat)
	{
		stat = URCM_HandleRequest(requestIndex,FALSE);//Handle the request in asynch
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request:%d with stat: %d",requestIndex,stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_SendMsg (URCM_MSG* msg)
{
	XDEBUG_DEFINE_FUNC("URCM_SendMsg")

	URCM_STATUS stat = URCM_STATUS_OK;
	UBYTE		err = OS_NO_ERR;
	OSMsg       *msg_p = NULL;

	msg_p = OSGetMsgBuffer(sizeof(URCM_MSG), &err);//Get the message buffer
	
	if ((OS_NO_ERR != err) || (NULL == msg_p))
	{
		stat = URCM_STATUS_MSGQ_ERROR;
		OSFreeMsgBuffer(msg_p);
	}
	else
	{
		memcpy(msg_p->msg_pl,(void*)msg,sizeof(URCM_MSG));//Set the message in buffer
		msg_p->msg_len = sizeof(URCM_MSG);

		err = (UBYTE)OSQPost(urcm_queue, (void*)msg_p,0,0,0);//Post the message

		if(OS_NO_ERR != err)
		{
			stat = URCM_STATUS_MSGQ_ERROR;
			OSFreeMsgBuffer(msg_p);//Free the message buffer
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_HandleImmConflictNotification (   URCM_INT_CONFLICT_INITIATOR  *initiator,
															 ULONG		    			  conflict_mask,
															 URCM_CONFLICT_NOTIFICATION   conflict_notification)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleImmConflictNotification")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_CONFLICT_INITIATOR conf_initiator;
	URCM_TARGET target;
	USHORT i =0;
	
	XDEBUG_LOW_REPORT_2(0u,"Called for conflict: 0x%x with notification: %d",conflict_mask,conflict_notification);
		
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		//Set the initiator info
		conf_initiator.content_identifier = initiator->content_identifier;
		conf_initiator.content_identifier_len = initiator->content_identifier_len;
		conf_initiator.request_type = initiator->request_type;
		target.target_type = initiator->target.target_type;
		target.target_identifier_len = initiator->target.target_identifier_len;
		target.target_identifier = initiator->target.target_identifier;
		conf_initiator.target = &target;
			
		for(i=0;i<URCM_MAX_RESOLVERS;i++)//Loop through all the resolvers
		{
			if(TRUE == resolvers[i].isUsed)
			{
				if( conflict_mask == (conflict_mask & resolvers[i].notify_mask))//Check if the resolver resistered for the conflict
				{
				    resolvers[i].listener(&conf_initiator,conflict_mask,conflict_notification);//Notify resolver
				}
			}
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_HandleCheckConflictResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, ULONG conflict_mask)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleCheckConflictResponse")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_TARGET_CONFLICT_STATUS tar_conf_stat;
	URCM_TARGET target;
	URCM_RESPONSE response;
	URCM_CHECK_CONFLICT_REQUEST *interface_data;
	
	XDEBUG_LOW_REPORT_3(0u,"Called with reqIndex: %d and status: %d and conflict_mask: 0x%x",reqIndex,status,conflict_mask);
	
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		interface_data = (URCM_CHECK_CONFLICT_REQUEST*)(requests[reqIndex].interface_data);
		
		if(URCM_STATUS_WAIT_RESPONSE != status)//If  request response is available 
		{
			if(FALSE == requests[reqIndex].isSynch)//If API is asynch
			{
				//Set the target conflict status
				tar_conf_stat.conflict_mask = conflict_mask;
				tar_conf_stat.target_status = status;
				target.target_type = requests[reqIndex].initiator.target.target_type;
				target.target_identifier_len = requests[reqIndex].initiator.target.target_identifier_len;
				target.target_identifier = requests[reqIndex].initiator.target.target_identifier;
				tar_conf_stat.target = &target;
					
				response.req_status = status;
				response.user_tag = requests[reqIndex].user_tag;

				//Notify the conflict status in callback
				stat = interface_data->callback(&response,&tar_conf_stat,1);

				//Free the request
				stat = URCM_FreeRequest(reqIndex);
			}
			else//If API is synch
			{
				//Update the conflict status in request. The same will be returned in synch API.
				interface_data->conflict_mask = conflict_mask;
				interface_data->status = status;
			}
		}
		else //If request response is not available
		{
			if(TRUE == requests[reqIndex].isSynch)
			{
				//Return error if API is synch(You can not call synch api for targets whose response can not found in synchronously).
				interface_data->status = URCM_STATUS_NO_SYNCH_RESPONSE;
			}
		}

	}
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_HandleGetConflictSetsResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, 
																		URCM_INT_CONFLICTED_SET	*sug_sets, USHORT num_of_sets)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleGetConflictSetsResponse")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_CONFLICTED_ITEM conf_items[URCM_MAX_SUGGESTION_SETS][URCM_MAX_ITEMS_PER_SET];
	URCM_CONFLICTED_SET ext_sugg_sets[URCM_MAX_SUGGESTION_SETS];
	URCM_TARGET targets[URCM_MAX_SUGGESTION_SETS];
	URCM_RESPONSE response;
	USHORT i=0,j=0;
	
	XDEBUG_LOW_REPORT_3(0u,"Called with reqIndex: %d and status: %d and num_of_sets: %d",reqIndex,status,num_of_sets);
	
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(URCM_STATUS_WAIT_RESPONSE != status)//If  request response is available 
		{
			response.req_status = status;
			response.user_tag = requests[reqIndex].user_tag;

			//Set the suggestion sets to return
			for(i=0; i < num_of_sets; i++)
			{
				for(j=0; j < sug_sets[i].no_of_items; j++)
				{
					conf_items[i][j].content_identifier_len = sug_sets[i].conflict_items[j].content_identifier_len;
					conf_items[i][j].content_identifier = sug_sets[i].conflict_items[j].content_identifier;
					conf_items[i][j].item_type = sug_sets[i].conflict_items[j].item_type;
				}
				
				ext_sugg_sets[i].conflict_items = &conf_items[i][0];
				ext_sugg_sets[i].no_of_items = sug_sets[i].no_of_items;
				ext_sugg_sets[i].type = sug_sets[i].type;
				targets[i].target_type = sug_sets[i].target.target_type;
				targets[i].target_identifier_len = sug_sets[i].target.target_identifier_len;
				targets[i].target_identifier = sug_sets[i].target.target_identifier;
				ext_sugg_sets[i].target = &targets[i];
			}

			//Return the suggestion sets in callback
			stat = ((URCM_GET_CONFLICT_SETS_REQUEST*)(requests[reqIndex].interface_data))->callback(&response,ext_sugg_sets,num_of_sets);

			//Free the request
			stat = URCM_FreeRequest(reqIndex);
		}
	}

	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_HandleGetConflictItemsResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, 
																		URCM_INT_CONFLICTED_ITEM* conf_items, USHORT num_of_items)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleGetConflictItemsResponse")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_CONFLICTED_ITEM ext_conf_items[URCM_MAX_ITEMS_PER_SET];
	URCM_RESPONSE response;
	USHORT i=0;
	
	XDEBUG_LOW_REPORT_3(0u,"Called with reqIndex: %d and status: %d and num_of_items: %d",reqIndex,status,num_of_items);
	
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(URCM_STATUS_WAIT_RESPONSE != status)//If  request response is available
		{
			response.req_status = status;
			response.user_tag = requests[reqIndex].user_tag;

			//Set the conflict items to return
			for(i=0; i < num_of_items; i++)
			{
				ext_conf_items[i].content_identifier_len = conf_items[i].content_identifier_len;
				ext_conf_items[i].content_identifier = conf_items[i].content_identifier;
				ext_conf_items[i].item_type = conf_items[i].item_type;
				ext_conf_items[i].conflicting_type = conf_items[i].conflicting_type;
			}

			//Return the conflict items in callback
			stat = ((URCM_GET_CONFLICT_ITEMS_REQUEST*)(requests[reqIndex].interface_data))->callback(&response,ext_conf_items,num_of_items);

			//Free the request
			stat = URCM_FreeRequest(reqIndex);
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_HandleResolveConflictResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, URCM_CONFLICT_STATUS conf_status)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleResolveConflictResponse")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	URCM_RESPONSE response;
	
	XDEBUG_LOW_REPORT_3(0u,"Called with reqIndex: %d and status: %d and conf_status: %d",reqIndex,status,conf_status);
	
	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(URCM_STATUS_WAIT_RESPONSE != status)//If  request response is available
		{
			response.req_status = status;
			response.user_tag = requests[reqIndex].user_tag;

			//Notify the resolution status in callback
			stat = ((URCM_RESOLVE_CONFLICT_REQUEST*)(requests[reqIndex].interface_data))->callback(&response,conf_status);

			//Free the request
			stat = URCM_FreeRequest(reqIndex);
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GetRequest (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST *request)
{
	XDEBUG_DEFINE_FUNC("URCM_GetRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(TRUE == requests[reqIndex].isUsed)//Check if the request index is valid
		{
			//Return the request data
			memcpy((void*)request,(void*)&requests[reqIndex],sizeof(URCM_REQUEST));
			request->interface_data = NULL;
		}
		else
		{
			stat = URCM_STATUS_ERROR;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
URCM_STATUS URCM_GetInterfaceData (URCM_REQUEST_INDEX reqIndex,URCM_INTERFACE_TYPE interface_type, void *interface_data)
{
	XDEBUG_DEFINE_FUNC("URCM_GetInterfaceData")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;
	void* temp_interface_data = NULL;

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		//Check if the request index is valid and interface type is matching
		if ((TRUE == requests[reqIndex].isUsed) && (requests[reqIndex].interface_type == interface_type))
		{
			temp_interface_data = requests[reqIndex].interface_data;

			//Return the interface data depending on type
			if(URCM_INTERFACE_TYPE_CHECK_CONFLICT == interface_type)
			{
				if(TRUE == ((URCM_CHECK_CONFLICT_REQUEST*)temp_interface_data)->isUsed)
				{
					memcpy(interface_data,temp_interface_data,sizeof(URCM_CHECK_CONFLICT_REQUEST));
				}
				else
				{
					stat = URCM_STATUS_INVALID_PARAMETER;
				}
			}
			else if(URCM_INTERFACE_TYPE_GET_CONFLICT_SETS == interface_type)
			{
				if(TRUE == ((URCM_GET_CONFLICT_SETS_REQUEST*)temp_interface_data)->isUsed)
				{
					memcpy(interface_data,temp_interface_data,sizeof(URCM_GET_CONFLICT_SETS_REQUEST));
				}
				else
				{
					stat = URCM_STATUS_INVALID_PARAMETER;
				}
			}
			else if(URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS == interface_type)
			{
				if(TRUE == ((URCM_GET_CONFLICT_ITEMS_REQUEST*)temp_interface_data)->isUsed)
				{
					memcpy(interface_data,temp_interface_data,sizeof(URCM_GET_CONFLICT_ITEMS_REQUEST));
				}
				else
				{
					stat = URCM_STATUS_INVALID_PARAMETER;
				}
			}
			else if(URCM_INTERFACE_TYPE_RESOLVE_CONFLICT == interface_type)
			{
				if(TRUE == ((URCM_RESOLVE_CONFLICT_REQUEST*)temp_interface_data)->isUsed)
				{
					memcpy(interface_data,temp_interface_data,sizeof(URCM_RESOLVE_CONFLICT_REQUEST));
				}
				else
				{
					stat = URCM_STATUS_INVALID_PARAMETER;
				}
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}

		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*============================================================================*/

static URCM_STATUS URCM_AllocateRequest (  URCM_INTERFACE_TYPE       interface_type, 
												   URCM_CONFLICT_INITIATOR   *initiator,
												   URCM_REQUEST_INDEX        *reqIndex             )
{
	//Allocate a new request in request array
	
	XDEBUG_DEFINE_FUNC("URCM_AllocateRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT		i	= 0;
	USHORT		j	= 0;

	*reqIndex = URCM_ILLEGAL_REQUEST_INDEX;

	for(i=0;i<URCM_MAX_REQUESTS;i++)//Loop through all the requests in array
	{
		if(FALSE == requests[i].isUsed)//Find a free slot
		{
			//Find a free slot in interface array depending on type and set interface data poniter in request  to the free slot in interface array
			if(URCM_INTERFACE_TYPE_CHECK_CONFLICT == interface_type)
			{
				for(j=0;j<URCM_MAX_CHECK_CONFLICT_REQUESTS;j++)
				{
					if(FALSE == checkConflictRequest[j].isUsed)
					{
						checkConflictRequest[j].isUsed = TRUE;
						requests[i].interface_data = (void*)(&checkConflictRequest[j]);
						*reqIndex = i;
						break;
					}
				}
			}
			else if(URCM_INTERFACE_TYPE_GET_CONFLICT_SETS == interface_type)
			{
				for(j=0;j<URCM_MAX_GET_CONFLICT_SETS_REQUESTS;j++)
				{
					if(FALSE == GetConflictSetsRequest[j].isUsed)
					{
						GetConflictSetsRequest[j].isUsed = TRUE;
						requests[i].interface_data = (void*)(&GetConflictSetsRequest[j]);
						*reqIndex = i;
						break;
					}
				}
			}
			else if(URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS == interface_type)
			{
				for(j=0;j<URCM_MAX_GET_CONFLICT_ITEMS_REQUESTS;j++)
				{
					if(FALSE == GetConflictItemsRequest[j].isUsed)
					{
						GetConflictItemsRequest[j].isUsed = TRUE;
						requests[i].interface_data = (void*)(&GetConflictItemsRequest[j]);
						*reqIndex = i;
						break;
					}
				}
			}
			else if(URCM_INTERFACE_TYPE_RESOLVE_CONFLICT == interface_type)
			{
				for(j=0;j<URCM_MAX_RESOLVE_CONFLICT_REQUESTS;j++)
				{
					if(FALSE == resolveConflictRequest[j].isUsed)
					{
						resolveConflictRequest[j].isUsed = TRUE;
						requests[i].interface_data = (void*)(&resolveConflictRequest[j]);
						*reqIndex = i;
						break;
					}
				}
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
			
			if(URCM_ILLEGAL_REQUEST_INDEX != (*reqIndex))//If free slot in request array is found
			{
				requests[*reqIndex].isUsed = TRUE;
				requests[*reqIndex].interface_type = interface_type;

				//Set the request data
				requests[*reqIndex].initiator.request_type = initiator->request_type;
				memcpy((void*)requests[*reqIndex].initiator.content_identifier,(void*)initiator->content_identifier,initiator->content_identifier_len);
				requests[*reqIndex].initiator.content_identifier_len = initiator->content_identifier_len;
				requests[*reqIndex].initiator.target.target_type = initiator->target->target_type;
				memcpy((void*)requests[*reqIndex].initiator.target.target_identifier,(void*)initiator->target->target_identifier,initiator->target->target_identifier_len);
				requests[*reqIndex].initiator.target.target_identifier_len = initiator->target->target_identifier_len;
				memcpy((void*)&(requests[*reqIndex].initiator.request_info), (void*)&(initiator->request_info), sizeof(initiator->request_info));
			}
			
			break;
		}
	}

	if(URCM_ILLEGAL_REQUEST_INDEX == (*reqIndex))
		stat = URCM_STATUS_REQUEST_FULL;//Return error if request array or interface array is full
	
	XDEBUG_LOW_REPORT_3(0u,"Ended for interface_type: %d of request: %d with stat: %d",interface_type,*reqIndex,stat);

	return stat;
}

/*============================================================================*/

static URCM_STATUS URCM_FreeRequest (URCM_REQUEST_INDEX reqIndex)
{
	//Free a request from request array
	
	XDEBUG_DEFINE_FUNC("URCM_FreeRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_INTERFACE_TYPE interface_type = 0;
	void* interface_data = NULL;

	//Check if the request index is valid
	if ((URCM_ILLEGAL_REQUEST_INDEX != reqIndex) && (TRUE == requests[reqIndex].isUsed))
	{
		interface_type = requests[reqIndex].interface_type;
		interface_data = requests[reqIndex].interface_data;

		//Free the request slot
		memset((void*)&requests[reqIndex],0,sizeof(URCM_REQUEST));

		//Free the interface data slot in interface array
		if(URCM_INTERFACE_TYPE_CHECK_CONFLICT == interface_type)
		{
			if(TRUE == ((URCM_CHECK_CONFLICT_REQUEST*)interface_data)->isUsed)
			{
				memset(interface_data,0,sizeof(URCM_CHECK_CONFLICT_REQUEST));
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
		}
		else if(URCM_INTERFACE_TYPE_GET_CONFLICT_SETS == interface_type)
		{
			if(TRUE == ((URCM_GET_CONFLICT_SETS_REQUEST*)interface_data)->isUsed)
			{
				memset(interface_data,0,sizeof(URCM_GET_CONFLICT_SETS_REQUEST));
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
		}
		else if(URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS == interface_type)
		{
			if(TRUE == ((URCM_GET_CONFLICT_ITEMS_REQUEST*)interface_data)->isUsed)
			{
				memset(interface_data,0,sizeof(URCM_GET_CONFLICT_ITEMS_REQUEST));
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
		}
		else if(URCM_INTERFACE_TYPE_RESOLVE_CONFLICT == interface_type)
		{
			if(TRUE == ((URCM_RESOLVE_CONFLICT_REQUEST*)interface_data)->isUsed)
			{
				memset(interface_data,0,sizeof(URCM_RESOLVE_CONFLICT_REQUEST));
			}
			else
			{
				stat = URCM_STATUS_INVALID_PARAMETER;
			}
		}
		else
		{
			stat = URCM_STATUS_INVALID_PARAMETER;
		}
		
	}
	else
	{
		stat = URCM_STATUS_INVALID_PARAMETER;
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request: %d with stat: %d",reqIndex,stat);
	
	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_HandleRequest (URCM_REQUEST_INDEX reqIndex, BOOLEAN isSynch)
{
	//Handle a new request
	
	XDEBUG_DEFINE_FUNC("URCM_HandleRequest")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_MSG    msg;
	URCM_REQUEST_PRIORITY priority = URCM_REQUEST_PRIORITY_REMOTE;

	//Get the request priority
	stat = URCM_GetRequestPriority(reqIndex,&priority);

	if(URCM_STATUS_OK == stat)
	{
		//Insert the request into the priority queue
	 	stat = URCM_InsertInExecutionQueue(reqIndex,priority);
	}
	
	if(URCM_STATUS_OK == stat)
	{
		msg.module = URCM_MODULE;
		msg.type = URCM_MSG_TYPE_SERVICE_REQUEST;

		if(TRUE == isSynch)
		{
			//Send message in synch
			stat = URCM_SendMsgSynch(&msg);
		}
		else
		{
			//Send message in asynch
			stat = URCM_SendMsg(&msg);
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;	
}

/*============================================================================*/
static URCM_STATUS URCM_GetRequestPriority (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST_PRIORITY *priority)
{
	//Find the priority of a request
	
	XDEBUG_DEFINE_FUNC("URCM_GetRequestPriority")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_STATUS lock_stat = URCM_STATUS_OK;

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		//Check if the target is local
		if(URCM_TARGET_TYPE_LOCAL_PVR == requests[reqIndex].initiator.target.target_type)
		{
			//Check if the request is live
			if(URCM_REQUEST_TYPE_LIVE == requests[reqIndex].initiator.request_type)
			{
				*priority = URCM_REQUEST_PRIORITY_LOCAL_LIVE;
			}
			else
			{
				*priority = URCM_REQUEST_PRIORITY_LOCAL;
			}
		}
		else
		{
			*priority = URCM_REQUEST_PRIORITY_REMOTE;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_3(0u,"Ended for request: %d and priority: %d with stat: %d",reqIndex,*priority,stat);
	
	return stat;
}

/*============================================================================*/
static void URCM_HandleCheckConflict (URCM_REQUEST_INDEX reqIndex)
{
	//handle a check conflict request
	
	XDEBUG_DEFINE_FUNC("URCM_HandleCheckConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST request;
	ULONG conflict_mask = URCM_CONFLICT_MASK_START;
	
	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);

	//Check if URCM is initialized
	stat = URCM_CheckInitialized();

	if(URCM_STATUS_OK == stat)
	{
		//Get the request
		stat = URCM_GetRequest(reqIndex,&request);

		if(URCM_STATUS_OK == stat)
		{
			switch(request.initiator.target.target_type)//Route the request depending on target type
			{
			        /* Strategy yet to be defined for ANY, hence it is treated as LOCAL target */
				case URCM_TARGET_TYPE_ANY:
				case URCM_TARGET_TYPE_LOCAL_PVR:					
												stat = URCM_RCM_HandleCheckConflictRequest(reqIndex,&conflict_mask);	
												break;
												
				case URCM_TARGET_TYPE_HOMENETWORK_PVR:					
												stat = URCM_GW_HandleCheckConflictRequest(reqIndex,&conflict_mask);	
												break;
				default:
												stat = URCM_STATUS_INVALID_PARAMETER;
												break;
			}

		}

	}

	stat = URCM_HandleCheckConflictResponse(reqIndex,stat,conflict_mask);

	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

/*============================================================================*/
static void URCM_HandleGetConflictSets (URCM_REQUEST_INDEX reqIndex)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleGetConflictSets")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST request;
	URCM_INT_CONFLICTED_SET sug_sets[URCM_MAX_SUGGESTION_SETS];
	USHORT num_of_sets = 0;
	
	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);
	
	//Check if URCM is initialized
	stat = URCM_CheckInitialized();
	
	if(URCM_STATUS_OK == stat)
	{
		//Get the request
		stat = URCM_GetRequest(reqIndex,&request);

		if(URCM_STATUS_OK == stat)
		{
			switch(request.initiator.target.target_type)//Route the request depending on target type
			{
			        /* Strategy yet to be defined for ANY, hence it is treated as LOCAL target */
				case URCM_TARGET_TYPE_ANY:
				case URCM_TARGET_TYPE_LOCAL_PVR:					
												stat = URCM_RCM_HandleGetConflictSetsRequest(reqIndex,sug_sets,&num_of_sets);	
												break;
				default:
												stat = URCM_STATUS_INVALID_PARAMETER;
												break;
			}

		}
	}

	stat = URCM_HandleGetConflictSetsResponse(reqIndex,stat,sug_sets,num_of_sets);

	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

/*============================================================================*/
static void URCM_HandleGetConflictItems (URCM_REQUEST_INDEX reqIndex)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleGetConflictItems")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST request;
	URCM_INT_CONFLICTED_ITEM conf_items[URCM_MAX_ITEMS_PER_SET];
	USHORT num_of_items = 0;
	
	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);
	
	//Check if URCM is initialized
	stat = URCM_CheckInitialized();

	if(URCM_STATUS_OK == stat)
	{
		//Get the request
		stat = URCM_GetRequest(reqIndex,&request);

		if(URCM_STATUS_OK == stat)
		{
			switch(request.initiator.target.target_type)//Route the request depending on target type
			{
			        /* Strategy yet to be defined for ANY, hence it is treated as LOCAL target */
				case URCM_TARGET_TYPE_ANY:
				case URCM_TARGET_TYPE_LOCAL_PVR:					
												stat = URCM_RCM_HandleGetConflictItemsRequest(reqIndex,conf_items,&num_of_items);	
												break;
				default:
												stat = URCM_STATUS_INVALID_PARAMETER;
												break;
			}

		}
	}

	stat = URCM_HandleGetConflictItemsResponse(reqIndex,stat,conf_items,num_of_items);

	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

/*============================================================================*/
static void URCM_HandleResolveConflict (URCM_REQUEST_INDEX reqIndex)
{
	XDEBUG_DEFINE_FUNC("URCM_HandleResolveConflict")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST request;
	URCM_CONFLICT_STATUS conf_status = URCM_CONFLICT_STATUS_START;
	
	XDEBUG_LOW_REPORT_1(0u,"Called with reqIndex: %d",reqIndex);
	
	//Check if URCM is initialized
	stat = URCM_CheckInitialized();

	if(URCM_STATUS_OK == stat)
	{
		//Get the request
		stat = URCM_GetRequest(reqIndex,&request);

		if(URCM_STATUS_OK == stat)
		{
			switch(request.initiator.target.target_type)//Route the request depending on target type
			{
			        /* Strategy yet to be defined for ANY, hence it is treated as LOCAL target */
				case URCM_TARGET_TYPE_ANY:
				case URCM_TARGET_TYPE_LOCAL_PVR:					
												stat = URCM_RCM_HandleResolveConflictRequest(reqIndex,&conf_status);	
												break;
				default:
												stat = URCM_STATUS_INVALID_PARAMETER;
												break;
			}

		}
	}

	stat = URCM_HandleResolveConflictResponse(reqIndex,stat,conf_status);

	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_LOW_REPORT_1(0u,"Ended with stat: %d",stat);
	
}

/*============================================================================*/
static URCM_STATUS URCM_InitExecutionQueue (void)
{
	//Initialize an array into the request queue(list of allocated items and list of free items).
	
	XDEBUG_DEFINE_FUNC("URCM_InitExecutionQueue")

	URCM_STATUS stat = URCM_STATUS_OK;
	USHORT i =0;
	
	XDEBUG_HIGH_REPORT_0(0u,"Called");

	//Set the whole array memory to 0
	memset((void*)executionQueue,0,sizeof(executionQueue));

	//Point the next of each item to next index item in array.
	for(i=0; i < (URCM_MAX_REQUESTS - 1); i++)
	{
		executionQueue[i].next  = &executionQueue[i+1];
	}

	//Set next of last item in array to NULL.
	executionQueue[URCM_MAX_REQUESTS - 1].next = NULL;

	//Set head of the queue to NULL.
	queueHead = NULL;

	//Set the free head to start of the array
	freeHead = &executionQueue[0];

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_InsertInExecutionQueue (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST_PRIORITY priority)
{
	//Insert a new request into the priority queue
	
	XDEBUG_DEFINE_FUNC("URCM_InsertInExecutionQueue")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_EXECUTION_QUEUE* current = NULL;
	URCM_EXECUTION_QUEUE* temp = NULL;
	URCM_EXECUTION_QUEUE* prev = NULL;
	URCM_STATUS lock_stat = URCM_STATUS_OK;

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(NULL == freeHead ) //If there is no items in free list
		{
			stat = URCM_STATUS_REQUEST_FULL;//return queue is full
		}
		else
		{
			//Remove the first item from free list and move the free head to next item.
			current = freeHead;
			freeHead = freeHead->next;

			//Update the request dat in free item.
			current->reqIndex = reqIndex;
			current->priority = priority;

			prev = NULL;
			temp = queueHead;

			//Find correct position of new request in allocated list depending on priority
			while ((NULL != temp) && (current->priority <= temp->priority))
			{
				prev = temp;
				temp = temp->next;
			}

			//Insert the free item into allocated list
			current->next = temp;
			
			if(NULL == prev)
				 queueHead = current;
			else
				 prev->next = current;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request: %d with stat: %d",reqIndex,stat);
	
	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_GetExecutionQueueTop (URCM_REQUEST_INDEX *reqIndex)
{
	//Get the top item of the request queue
	
	XDEBUG_DEFINE_FUNC("URCM_GetExecutionQueueTop")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_EXECUTION_QUEUE* current = NULL;
	URCM_STATUS lock_stat = URCM_STATUS_OK;

	lock_stat = URCM_Lock();//Lock the URCM module
	stat = lock_stat;

	if(URCM_STATUS_OK == stat)
	{
		if(NULL == queueHead)//If there is no item in queue
		{
			stat = URCM_STATUS_ERROR;//Return an error
		}
		else
		{
		
			//Remove the first item from allocated list and move the queue head to next item.
			current = queueHead;
			queueHead = queueHead->next;

			//Get the request index from first item
			*reqIndex = current->reqIndex;

			//Add the item to free list
			current->next = freeHead;
			freeHead = current;
		}
	}
	
	if(URCM_STATUS_OK == lock_stat)
	{
		lock_stat = URCM_Unlock();//Unlock the URCM module
		
		if(URCM_STATUS_OK == stat)
		{
			stat = lock_stat;
		}
	}
	
	XDEBUG_LOW_REPORT_2(0u,"Ended for request: %d with stat: %d",*reqIndex,stat);
	
	return stat;
}

/*OS resource related functions*/
/*============================================================================*/
static URCM_STATUS URCM_CreateSemaphore (void)
{
	//Create a semaphore
	
	XDEBUG_DEFINE_FUNC("URCM_CreateSemaphore")

	URCM_STATUS stat = URCM_STATUS_OK;

	urcm_semaphore = OSSemCreate(1);//Create a semaphore

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_CreateProcess (void)
{
	//Create a process
	
	XDEBUG_DEFINE_FUNC("URCM_CreateProcess")

	URCM_STATUS stat = URCM_STATUS_OK;
	OS_STATUS   os_stat = OS_NO_ERR;

	urcm_queue = OSQCreate(msg_buf, URCM_MAX_QUEUE_SIZE);//Create a message queue

	os_stat = OSAddTask(URCM_Task,URCM_TASK_PRIORITY,&task_stack_buf,URCM_TASK_STACK_SIZE);

	if(OS_NO_ERR != os_stat)
	{
		stat = URCM_STATUS_TASK_CREATE_FAIL;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_Lock (void)
{
	//Lock the URCM semaphore
	
	XDEBUG_DEFINE_FUNC("URCM_Lock")

	URCM_STATUS stat = URCM_STATUS_OK;
	UBYTE		err = OS_NO_ERR;
	
	OSSemPend(urcm_semaphore,0,&err);//Lock the URCM semaphore

	if(OS_NO_ERR != err)
	{
		stat = URCM_STATUS_SEM_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_Unlock (void)
{
	//Unlock the URCM semaphore
	
	XDEBUG_DEFINE_FUNC("URCM_Unlock")

	URCM_STATUS stat = URCM_STATUS_OK;
	OS_STATUS   os_stat = OS_NO_ERR;
	
	os_stat = OSSemPost(urcm_semaphore);//Unlock the URCM semaphore

	if(OS_NO_ERR != os_stat)
	{
		stat = URCM_STATUS_SEM_ERROR;
	}

	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);

	return stat;
}

/*============================================================================*/
static URCM_STATUS URCM_SendMsgSynch(URCM_MSG* msg)
{
	//Sends a message to URCM task queue and waits for the response
	XDEBUG_DEFINE_FUNC("URCM_SendMsgSynch")

	URCM_STATUS stat = URCM_STATUS_OK;
	OS_STATUS   os_stat = OS_NO_ERR;
	ULONG ret_ev = 0;

	//Sends a message to URCM task queue and waits for the response
	os_stat = OSQEasyPostSyncTimeout((void*)msg,sizeof(URCM_MSG),urcm_queue,0,0,0,&ret_ev,NULL,0,OS_NO_TIMEOUT);

	if(OS_NO_ERR != os_stat)
	{
		stat = URCM_STATUS_MSGQ_ERROR;
	}
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
	return stat;
}

/*============================================================================*/
static void URCM_Task(void* data)
{
	//URCM task entering function
	
	XDEBUG_DEFINE_FUNC("URCM_Task")

	URCM_STATUS stat = URCM_STATUS_OK;
	OS_STATUS   os_stat = OS_NO_ERR;
	URCM_MSG    msg = {0};
	UBYTE		err = OS_NO_ERR;
	OSMsg		*msg_p = NULL;

	XDEBUG_HIGH_REPORT_0(0u,"Started");

	while(1)
	{
		//Wait for the message in the task queue		
		msg_p = (OSMsg*)OSQPend (urcm_queue, 0, &err);
		
		if ((OS_NO_ERR != err) || (NULL == msg_p))
		{
			stat = URCM_STATUS_MSGQ_ERROR;
		}
		else
		{
			stat = URCM_STATUS_OK;
			memcpy((void*)&msg,msg_p->msg_pl,sizeof(URCM_MSG));
		}
		
		if(URCM_STATUS_OK == stat)
		{
			switch((URCM_MODULE_TYPE)msg.module) //Route the message depending module
			{
				case URCM_MODULE: 
								URCM_HandleMsg(&msg); 
								break;
								
				case URCM_RCM_MODULE:
								URCM_RCM_HandleMsg(&msg);
								break;
				default:
								stat = URCM_STATUS_INVALID_PARAMETER;
					
			}
		}
		
		XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
		
		XDEBUG_HIGH_REPORT_1(0u,"Message handled with stat: %d",stat);

		//If the message is type of synch
		if ((URCM_STATUS_MSGQ_ERROR != stat) && (NULL != msg_p->mailbox))
		{
			//Send back the response of the synch message
			os_stat = OSSyncResponse(NULL,0,msg_p->mailbox,0,0,0,msg_p->mb_count);
			
			XDEBUG_ASSERT(OS_NO_ERR == os_stat) ;
			
		}

		OSFreeMsgBuffer(msg_p);

	}
}

/*============================================================================*/
static void URCM_HandleMsg (URCM_MSG* msg)
{
	//Handles the URCM module messages
	
	XDEBUG_DEFINE_FUNC("URCM_HandleMsg")

	URCM_STATUS stat = URCM_STATUS_OK;
	URCM_REQUEST_INDEX reqIndex = URCM_ILLEGAL_REQUEST_INDEX;
	URCM_REQUEST request;

	if(URCM_MSG_TYPE_SERVICE_REQUEST == (URCM_MSG_TYPE)msg->type)
	{
		//Get the top item of the request queue
		stat = URCM_GetExecutionQueueTop(&reqIndex);

		if(URCM_STATUS_OK == stat)
		{
			//Get the request
			stat = URCM_GetRequest(reqIndex,&request);
		}
		
		if(URCM_STATUS_OK == stat)
		{
			XDEBUG_LOW_REPORT_1(0u,"Called for interface_type: %d",request.interface_type);
			
			switch(request.interface_type)//Call the interface specific handling function
			{
				case URCM_INTERFACE_TYPE_CHECK_CONFLICT:					
												URCM_HandleCheckConflict(reqIndex);	
												break;
												
				case URCM_INTERFACE_TYPE_GET_CONFLICT_SETS:					
												URCM_HandleGetConflictSets(reqIndex);	
												break;
												
				case URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS:					
												URCM_HandleGetConflictItems(reqIndex);	
												break;
												
				case URCM_INTERFACE_TYPE_RESOLVE_CONFLICT:					
												URCM_HandleResolveConflict(reqIndex);	
												break;
				default:
												stat = URCM_STATUS_INVALID_PARAMETER;
												break;
										
			}
		}
	}
	else
	{
		stat = URCM_STATUS_INVALID_PARAMETER;
	}
	
	XDEBUG_ASSERT(URCM_STATUS_OK == stat) ;
	
	XDEBUG_HIGH_REPORT_1(0u,"Ended with stat: %d",stat);
	
}




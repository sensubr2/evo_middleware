/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA
*  Task/Module Name    :
*  File Name           : gsa.h
*  Author              : Sankardas K
*  Originated          :
*
*  Description         : Dummy test Plugin
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include "time.h"

#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemutil_dlist.h"
#include "memman_api.h"
#include "systemstring.h"
#include "systemlang.h"

#include "systemconfig_common.h"
#include <stdarg.h>
#include "time.h"
#include "systemconfig.h"



/* Intramodule includes */
#include "gsa_types.h"
#include "gsa.h"
#include "gsa_plugin.h"
#include "gsa_plugin_data.h"
#include "gsa_api.h"
#include "gsa_test_header.h"

//#include "gsa_test_common.h"

#if 0
typedef void* RESULT_SET;
#endif

static MEMMAN_API_MemoryPoolHandle  *f_p_gsa_test_mem_pool_handle_plugin_1;

static char query_values_1[10] = {6,2,3,4,5,7,1,2,3,4};
static int retreival_count = 0;


#define GSA_DUMMY_PLUGIN_STASK_STACK_SIZE   (4*1024)
#define GSA_DUMMY_PLUGIN_TASK_PRIORITY		 (5)

/* Session availability state */
typedef enum _availability_state
{
    DUMMY_PLUGIN_STATE_FREE,
    DUMMY_PLUGIN_STATE_ALLOCATED,
}AVAILABILITY_STATE;


/* Global state of this plugin */
typedef enum _plugin_state
{
    PLUGIN_STATE_NOT_READY,
    PLUGIN_STATE_READY
}PLUGIN_STATE;


typedef enum _dumy_plugin_session_state
{
    DUMY_PLUGIN_SESSION_STATE_NOT_RUNNING,
    DUMY_PLUGIN_SESSION_STATE_RUNNING,
    DUMY_PLUGIN_SESSION_STATE_INTERRUPT_PENDING,
    DUMY_PLUGIN_SESSION_STATE_INTERRUPTED,
    DUMY_PLUGIN_SESSION_STATE_COMPLETE
}DUMY_PLUGIN_SEARCH_SESSION_STATE;

typedef enum _DUMY_PLUGIN_AC_SESSION_STATE
{
    DUMY_PLUGIN_AC_SESSION_STATE_NOT_RUNNING,
    DUMY_PLUGIN_AC_SESSION_STATE_RUNNING,
    DUMY_PLUGIN_AC_SESSION_STATE_INTERRUPT_PENDING,
    DUMY_PLUGIN_AC_SESSION_STATE_COMPLETE
}DUMY_PLUGIN_AC_SESSION_STATE;

typedef enum _DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP
{
    DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_SUCCESS,
    DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_FAILURE,
    DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_TIMEOUT,
    DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_API_FAILURE
}DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP;

typedef enum _gsa_dummy_plugin_work_type
{
    GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER,
    GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_CLOSE_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_START_AUTOCOMPLETE,
    GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_AUTOCOMPLETE,
    GSA_DUMMY_PLUGIN_WORK_TYPE_START_QUERY,
    GSA_DUMMY_PLUGIN_WORK_TYPE_RETREAVE_QUERY,
    GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_QUERY,
    GSA_DUMMY_PLUGIN_WORK_TYPE_SEARCH_RETRIEVAL
}GSA_DUMMY_PLUGIN_WORK_TYPE;


typedef enum _gsa_plugin_flag
{
    GSA_PLUGIN_FLAG_CONTINUE,
    GSA_PLUGIN_FLAG_STOP,
    GSA_PLUGIN_FALG_CANNOT_STOP
}GSA_PLUGIN_FLAG;


typedef struct _dummy_plugin_autocomplete_session_setting
{
    GSA_SEARCH_SOURCE source;
}DUMMY_PLUGIN_AUTOCOMPLETE_SESSION_SETTING;
/* Plugin search session */
typedef struct _dummy_plugin_session
{
    AVAILABILITY_STATE        state;
    DUMY_PLUGIN_SEARCH_SESSION_STATE session_state;
    GSA_RESULT_DATA_SET       result_set;
    GSA_RESULT_DATA_QUERY_SET result_query_set;
    uint32_t                  total_results;
    uint32_t                  partial_threshold_value;
    /* Put Result_set obtained from test_db into the session */
    GSA_PLUGIN_FLAG           flag;
    GSA_RESULT_ELEM           plugin_final_data;
    GSA_STRING_TYPE           string_type;
    uint32_t                  nb_param;
    GSA_PARAM_TYPE            *pParamlist;
    uint32_t                  num_type_param_values;
    GSA_CAROUSEL_MODE         carousel_mode;
    DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP retrieval_expected;
}DUMMY_PLUGIN_SESSION;
typedef struct _dummy_plugin_autocomplete_session
{
    AVAILABILITY_STATE        state;
    DUMY_PLUGIN_AC_SESSION_STATE session_state;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION_SETTING settings;
    GSA_PLUGIN_FLAG           flag;
}DUMMY_PLUGIN_AUTOCOMPLETE_SESSION;

typedef void (*GSA_INT_DUMMY_PLUGIN_WorkHandler) ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                   void* pHandler_param);

typedef struct _gsa_dummy_plugin_start_search_payload
{
    DUMMY_PLUGIN_SESSION                    *session;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN    status_notify_cb;
    GSA_PLUGIN_USER_CTX                      user_cntx;
    uint32_t                                 payload_result_window;
}GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD;

typedef struct _gsa_dummy_plugin_search_retrieval_payload
{
    DUMMY_PLUGIN_SESSION *session;
    uint32_t retrieval_index;
    uint32_t req_num_elements;
    GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN   retrieval_notify_cb;
    GSA_PLUGIN_USER_CTX                 retrieval_gsa_user_ctx;
}GSA_DUMMY_PLUGIN_SEARCH_RETREIVAL_PAYLOAD;

typedef struct _gsa_dummy_plugin_start_query_payload
{
    DUMMY_PLUGIN_SESSION *session;
    GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN start_query_notify_cb;
    GSA_PLUGIN_USER_CTX user_cntx;
}GSA_DUMMY_PLUGIN_START_QUERY_PAYLOAD;
typedef struct _gsa_dummy_plugin_autocomplete_start_search_payload
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    SYSTEMSTRING_Handle Autocomplete_str;
    uint32_t num_results_req;
    GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
	uint32_t str_type;
	uint32_t sys_handle;
	uint32_t reqd_str[10];
	uint32_t next_char_handle;
}GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD;
typedef struct _gsa_dummy_plugin_stop_autocomplete_payload
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctx;
}GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD;


typedef struct _gsa_dummy_plugin_stop_search_payload
{
    DUMMY_PLUGIN_SESSION *session;
    GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN client_callback;
    GSA_PLUGIN_USER_CTX user_cntx;
}GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD;

typedef struct _gsa_dummy_plugin_new_work
{
    GSA_DUMMY_PLUGIN_WORK_TYPE type;
    void* pHandler_param;
    GSA_INT_DUMMY_PLUGIN_WorkHandler handler;
}GSA_DUMMY_PLUGIN_NEW_WORK;


/* Global variables */
static struct
{
    DUMMY_PLUGIN_SESSION  *f_session;
    uint32_t              num_sessions;
}f_search_session_list;


static struct
{
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *f_session;
    uint32_t num_sessions;
}f_autocomplete_session_list;
/*-------------------------------------------------------------------------------*/

static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Start_search ( GSA_PARAMETER_BAG criteria_bag,
                                                       GSA_SEARCH_SOURCE search_source_mask,
                                                       GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                       GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                       GSA_PLUGIN_USER_CTX user_ctxt);
static void GSA_INT_DUMMY_PLUGIN_1_Stop_search_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                       void* pHandler_param );
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Stop_search( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx);

static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Close_search (GSA_PLUGIN_SEARCH_HANDLE search_handle);

static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_RetreveResultsAsync (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                                GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                                GSA_PLUGIN_USER_CTX user_ctx );

static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_RetreveResults ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list );
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_GetCapabilty( GSA_PARAM_TYPE type,
                                                 GSA_SEARCH_SOURCE *source );
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_CreateQueue(void);

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Queue(void);


static GSA_PLUGIN_STATUS GSA_PLUGIN_1_PostNewWork( GSA_DUMMY_PLUGIN_NEW_WORK *new_work, uint32_t event );


static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_CreateTask(void);


static void GSA_DUMMY_PLUGIN_1_Register_Handler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param);

static void GSA_DUMMY_PLUGIN_1_Register_HandlerEx( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param);

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_SetSearchSetting( GSA_SEARCH_CONFIGURATIONS *search_config,
                                                           DUMMY_PLUGIN_SESSION *session );

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Task(void);
//static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Queue(void);

GSA_PLUGIN_STATUS GSA_PLUGIN_1_Init( PLUGIN_CONFIG *config_info );


GSA_PLUGIN_STATUS GSA_PLUGIN_1_InitEx( PLUGIN_CONFIG *config_info );

GSA_PLUGIN_STATUS GSA_PLUGIN_1_Terminate( void );

GSA_PLUGIN_STATUS GSA_TEST_GetPluginData( uint32_t data_id,
                                         uint32_t plugin_id,
                                         GSA_RESULT_DATA_SET *result_set );

static GSA_BASIC_STATUS GSA_TEST_Plugin_1_PrepareMemory(void);





/*-----------------------------------------------------------------------------*/

//static uint8_t GSADummyPLuginStack[GSA_DUMMY_PLUGIN_STASK_STACK_SIZE];

static SYSTEMUTIL_CTX_Context plugin_ctx;

/*****************************************************************************/
/**** Payloads used internally defined here ****/
/*****************************************************************************/


static PLUGIN_CONFIG f_plugin_config;
static PLUGIN_STATE  f_plugin_state = PLUGIN_STATE_NOT_READY;    /* This will tell if the plugin is ready or not */



static void* GSA_DUMMY_PLUGIN_Task(void *pdata);

static SYSTEMITC_API_QUEUE  f_gsa_dummytask_ev_queue;
static SYSTEMUTIL_THR_Thread_t f_gsa_dummy_plugin_task_handle;
extern MEMMAN_API_MemoryPoolHandle  *f_p_gsa_test_mem_pool_handle;

static GSA_PLUGIN_HANDLE f_plugin1_handle;
static sem_t f_plugin_stop_sem;
static sem_t f_plugin_complete_sem;
/**/
static pthread_mutex_t mutex_plugin_1 = PTHREAD_MUTEX_INITIALIZER;
uint32_t final_nb_results = 0;
int param_bag_flag = 1;
int param_bag_flag1 = 1;
int param_bag_flag2 = 1;
int param_bag_flag3 = 1;
GSA_PARAMETER_BAG autocomplete_param_bag;
/******************************************************************************/

static void *GSA_TEST_Plugin_1_thread_Malloc(uint32_t size)
{
    printf("memory allocat size %d\n", size);
    printf("Inside Plugin1 GSA_TEST_Plugin_1_thread_Malloc\n");
    return MEMMAN_API_AllocStaticP(f_p_gsa_test_mem_pool_handle_plugin_1, size);
}


/**  @brief free function passed to SYSTEMUTIL for thread destruction
 *	 @param[in] ptr
 *	 @return SYSTEM_STATUS
 */
static SYSTEM_STATUS GSA_TEST_Plugin_1_thread_Free(void *ptr)
{
    printf("Inside Plugin1 GSA_TEST_Plugin_1_thread_Free\n");
   return MEMMAN_API_FreeStaticP(f_p_gsa_test_mem_pool_handle_plugin_1, ptr);
}


/**  @brief DIAG function passed to SYSTEMUTIL for thread related messages.
 *	 @param[in] msg.
 *	 @return 0
 */
static int GSA_TEST_Plugin_Thread_PrintMsg(char *msg)
{

	printf("GSETEST_Thread_PrintMsg %s\n", msg);
	return 0;

}

/**  @brief DIAG function passed to SYSTEMUTIL for thread related error messages.
*   @param[in] msg.
*   @return 0
*/
static int GSA_TEST_Plugin_Thread_PrintError(char *msg)
{
    printf("GSA_TEST_Thread_PrintError %s\n", msg);
    return 0;
}


/******************************************************************************
*
GSA_PLUGIN_1_Init
*
******************************************************************************/
/*!
  \brief This API Used to configur and initialize plugin.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
static GSA_PLUGIN_STATUS GSA_CopyPluginConfig( PLUGIN_CONFIG *to_config,
                                       PLUGIN_CONFIG *from_config )
{
	GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_NOT_OK;

	/* Will memcpy it and copy dynamic fields separately */
	memcpy( to_config,
			from_config,
			sizeof(PLUGIN_CONFIG) );
    printf("\n the plugin support is %d %d\n",to_config->plugin_support,from_config->plugin_support);
	to_config->capability.num_criteria_supported = 0;
	to_config->capability.criteria_supported = malloc( sizeof(GSA_PARAM_TYPE_AND_SOURCE) *
													   from_config->capability.num_criteria_supported );

   if( NULL != to_config->capability.criteria_supported )
   {
		printf("GSA_CopyPluginConfig 1 : Num of config  = %d\n", from_config->capability.num_criteria_supported);
		to_config->capability.num_criteria_supported = from_config->capability.num_criteria_supported;
		memcpy( to_config->capability.criteria_supported,
				from_config->capability.criteria_supported,
				sizeof(GSA_PARAM_TYPE_AND_SOURCE)*(from_config->capability.num_criteria_supported) );

		status = GSA_STATUS_OK;
   }
   return status;
}





/******************************************************************************
*
*  Function Name : GSA_PLUGIN_1_Init
*
******************************************************************************/
/*!
  \brief This API Used to configur and initialize plugin.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/

GSA_PLUGIN_STATUS GSA_PLUGIN_1_Init( PLUGIN_CONFIG *config_info )
{
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS sys_status;

    sys_status = MEMMAN_API_Init();
     if(MEMMAN_API_STATUS_OK != sys_status)
     {
        printf("GSA_PLUGIN_1_Init:-> MEMMAN_Init failed\n");
     }
	 gsa_status =  GSA_TEST_Plugin_1_PrepareMemory();
     if(GSA_STATUS_OK != gsa_status)
     {
        printf("main->GSA_TEST_PrepareMemory failed\n");
     }

    printf("Inside GSA_PLUGIN_1_Init\n");
    f_plugin_state = PLUGIN_STATE_READY;
    do
    {
        /* Copy config */
        GSA_CopyPluginConfig( &f_plugin_config,
                              config_info );

        printf("Plugin 1 source mask =0x%x\n",f_plugin_config.capability.search_source);

        /* Create sessions */
        f_search_session_list.f_session = malloc( config_info->behaviour.num_sessions *
		                                          sizeof(DUMMY_PLUGIN_SESSION) );
        if(!f_search_session_list.f_session)
        {
            printf("memmory allcoation failed\n");
            status = GSA_STATUS_OUT_OF_MEMORY;
            break;
        }
        else
        {
            printf("got memmory\n");
        }
        f_search_session_list.num_sessions = config_info->behaviour.num_sessions;
        memset( f_search_session_list.f_session,
                0,
                (f_search_session_list.num_sessions*sizeof(DUMMY_PLUGIN_SESSION)) );

        f_autocomplete_session_list.f_session = malloc( config_info->behaviour.num_sessions *
                                                         sizeof(DUMMY_PLUGIN_SESSION) );
        f_autocomplete_session_list.num_sessions = config_info->behaviour.num_sessions;
        memset( f_autocomplete_session_list.f_session,
                0,
                (f_autocomplete_session_list.num_sessions*sizeof(DUMMY_PLUGIN_AUTOCOMPLETE_SESSION)) );

       (void) sem_init(&f_plugin_stop_sem, 0, 0U);
       /* Need to provide Complete CB to client*/
       (void) sem_init(&f_plugin_complete_sem, 0, 0U);

        /* Create Queue and Task */
        plugin_status = GSA_DUMMY_PLUGIN_1_CreateQueue();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_Init -> GSA_DUMMY_PLUGIN_1_CreateQueue failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        plugin_status = GSA_DUMMY_PLUGIN_1_CreateTask();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_Init -> GSA_DUMMY_PLUGIN_1_CreateTask failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed");
            break;
        }
        /* Register  the plugin with GSA */
        work.handler        = GSA_DUMMY_PLUGIN_1_Register_Handler;
        work.pHandler_param = NULL;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER;

        plugin_status = GSA_PLUGIN_1_PostNewWork(&work, GSA_TEST_EV_NEW_WORK);
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_Init->GSA_PLUGIN_1_PostNewWork failed\n ");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(0);

    printf("Plugin_1:Printing status value :ox%x\n",status);
    printf("Plugin_1:Printing status GSA_PLUGIN_STATUS_OK value :ox%x\n",GSA_PLUGIN_STATUS_OK);

        return status;
}


GSA_PLUGIN_STATUS GSA_PLUGIN_1_InitEx( PLUGIN_CONFIG *config_info )
{
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS sys_status;

    sys_status = MEMMAN_API_Init();
     if(MEMMAN_API_STATUS_OK != sys_status)
     {
        printf("GSA_PLUGIN_1_InitEx:-> MEMMAN_Init failed\n");
     }
	 gsa_status =  GSA_TEST_Plugin_1_PrepareMemory();
     if(GSA_STATUS_OK != gsa_status)
     {
        printf("main->GSA_TEST_PrepareMemory failed\n");
     }

    printf("Inside GSA_PLUGIN_1_InitEx\n");
    f_plugin_state = PLUGIN_STATE_READY;
    do
    {
        /* Copy config */
        GSA_CopyPluginConfig( &f_plugin_config,
                              config_info );

        printf("Plugin 1 source mask =0x%x\n",f_plugin_config.capability.search_source);

        /* Create sessions */
        f_search_session_list.f_session = malloc( config_info->behaviour.num_sessions *
		                                          sizeof(DUMMY_PLUGIN_SESSION) );
        if(!f_search_session_list.f_session)
        {
            printf("memmory allcoation failed\n");
            status = GSA_STATUS_OUT_OF_MEMORY;
            break;
        }
        else
        {
            printf("got memory\n");
        }
        f_search_session_list.num_sessions = config_info->behaviour.num_sessions;
        memset( f_search_session_list.f_session,
                0,
                (f_search_session_list.num_sessions*sizeof(DUMMY_PLUGIN_SESSION)) );

        f_autocomplete_session_list.f_session = malloc( config_info->behaviour.num_sessions *
                                                         sizeof(DUMMY_PLUGIN_SESSION) );
        f_autocomplete_session_list.num_sessions = config_info->behaviour.num_sessions;
        memset( f_autocomplete_session_list.f_session,
                0,
                (f_autocomplete_session_list.num_sessions*sizeof(DUMMY_PLUGIN_AUTOCOMPLETE_SESSION)) );

       (void) sem_init(&f_plugin_stop_sem, 0, 0U);

       (void) sem_init(&f_plugin_complete_sem, 0, 0U);

        /* Create Queue and Task */
        plugin_status = GSA_DUMMY_PLUGIN_1_CreateQueue();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_InitEx -> GSA_DUMMY_PLUGIN_1_CreateQueue failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        plugin_status = GSA_DUMMY_PLUGIN_1_CreateTask();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_InitEx -> GSA_DUMMY_PLUGIN_1_CreateTask failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

        sys_status = SYSTEMLOCATOR_Init();
        if(SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            printf("SYSTEMLOCATOR_Init failed");
            break;
        }

        /* Register  the plugin with GSA */
        work.handler        = GSA_DUMMY_PLUGIN_1_Register_HandlerEx;
        work.pHandler_param = NULL;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER;

        plugin_status = GSA_PLUGIN_1_PostNewWork(&work, GSA_TEST_EV_NEW_WORK);
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_1_InitEx->GSA_PLUGIN_1_PostNewWork failed\n ");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(0);

    printf("Plugin_1:Printing status value :ox%x\n",status);
    printf("Plugin_1:Printing status GSA_PLUGIN_STATUS_OK value :ox%x\n",GSA_PLUGIN_STATUS_OK);

        return status;
}

/******************************************************************************
*
*  Function Name : GSA_PLUGIN_Terminate
*
******************************************************************************/
/*!
  \brief This API Used to terminate the  plugin.


  \param[] None.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
GSA_PLUGIN_STATUS GSA_PLUGIN_1_Terminate( void )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS ret = GSA_PLUGIN_STATUS_OK;
    GSA_DUMMY_PLUGIN_NEW_WORK newWork;
    GSA_API_STATUS api_status;
	uint32_t poolsize = 0U,poolfree = 0U;
	uint32_t * p_mainexit_value = NULL;
	int sem_value = -1;
	SYSTEM_STATUS sys_status;

	printf("\nPosting an event GSA_TEST_EV_STOP_THREAD \n");
    status = GSA_PLUGIN_1_PostNewWork(&newWork,GSA_TEST_EV_STOP_THREAD);

	if(GSA_PLUGIN_STATUS_OK == status)
	{
		printf("\nPending on semaphore\n");
		sem_value = sem_wait(&f_plugin_stop_sem);
		printf("\n semaphore posted\n");
		if(0 == sem_value)
		{
			printf("\n thread join\n");
			(void) SYSTEMUTIL_THR_Join(&f_gsa_dummy_plugin_task_handle, (void **) &p_mainexit_value);
		}
	}

    printf("GSA_PLUGIN_1_Terminate\n");
    status = GSA_DUMMY_PLUGIN_1_Destroy_Task();
    if(GSA_PLUGIN_STATUS_OK != status)
    {
        printf("GSA_DUMMY_PLUGIN_1_Destroy_Task failed\n");
        ret= GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        printf("GSA_DUMMY_PLUGIN_1_Destroy_Task succesfull\n");
    }
#if 1
    status = GSA_DUMMY_PLUGIN_1_Destroy_Queue();
    if(GSA_PLUGIN_STATUS_OK != status)
    {
        printf("GSA_DUMMY_PLUGIN_1_Destroy_Queue failed\n");
        ret= GSA_PLUGIN_STATUS_NOT_OK;
    }
#endif



    api_status = GSA_PLUGINMGR_API_Deregister(f_plugin1_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PLUGINMGR_API_Deregister failed for plugin1");
    }

    sys_status = SYSTEMLOCATOR_Term();
    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
    {
        printf("SYSTEMLOCATOR_Term failed statu = 0X%X\n",sys_status);
    }


    /* DeRegister and clean up */
    f_plugin_state = PLUGIN_STATE_NOT_READY;
    free(f_search_session_list.f_session);
    free(f_autocomplete_session_list.f_session);
    (void) sem_destroy(&f_plugin_stop_sem);
    (void) sem_destroy(&f_plugin_complete_sem);

    poolsize = MEMMAN_API_GetMemorySizeP(f_p_gsa_test_mem_pool_handle_plugin_1,MEMMAN_API_MemInfoPoolTotalSize);
	poolfree = MEMMAN_API_GetMemorySizeP(f_p_gsa_test_mem_pool_handle_plugin_1,MEMMAN_API_MemInfoPoolFreeSize);

    if (poolfree != poolsize)
    {
        printf("Failed to successfully empty memory pool (free:%d poolsize:%d)",poolfree,poolsize);

        (void)MEMMAN_API_CheckMemoryP(f_p_gsa_test_mem_pool_handle_plugin_1, (int32_t)MEMMAN_API_MEMSTATUS_USED);
    }

#if 1

       sys_status = MEMMAN_API_MemoryPoolDestroyP(f_p_gsa_test_mem_pool_handle_plugin_1);
    if(sys_status == MEMMAN_API_STATUS_OK)
    {
        printf("MEMMAN_API_MemoryPoolDestroyP Successfull\n");
    }
    else
    {
        printf("Error in MEMMAN_API_MemoryPoolDestroyP\n");
    }

    sys_status = MEMMAN_API_Term();
    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        printf("GSA_PLUGIN_1_Init:-> MEMMAN_API_Term failed\n");
    }
#endif
    return ret;
}



/******************************************************************************
*
*  Function Name : GSA_PLUGIN_1_API_ValidateCriteeria
*
******************************************************************************/
/*!
  \brief API to validate the criteria.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
static GSA_PLUGIN_STATUS  GSA_PLUGIN_1_API_ValidateCriteeria( GSA_PARAMETER_BAG criteria_bag,
                                                            GSA_SEARCH_SOURCE *sources,
                                                            GSA_VALIDATION_TYPE validdation_type )
{
    GSA_BASIC_STATUS status;
    GSA_PLUGIN_STATUS plugin_ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t numOfCriteria;
    GSA_PARAM_TYPE_AND_SOURCE *pType_sources;
    GSA_SEARCH_SOURCE source_mask = 0;
    uint8_t i;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_SEARCH_CONFIGURATIONS l_search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS l_auto_config;

    printf("Inside GSA_PLUGIN_1_API_ValidateCriteeria\n");

    do
    {
        if(true == f_plugin_config.behaviour.plugin_validation_fail_flag)
        {
            status = GSA_STATUS_FAILED;
            break;
        }
        if( PLUGIN_STATE_NOT_READY == f_plugin_state )
        {
            printf("1\n");
            status = GSA_STATUS_FAILED;
            break;
        }

        status = GSA_PARAMMGR_API_GetCriteriaCount( criteria_bag,
                                                    *sources,
                                                    &numOfCriteria );
        if(GSA_API_STATUS_OK != status)
        {
            status = GSA_STATUS_NOT_OK;
            printf("GSA_PARAMMGR_API_GetCriteriaCount failed\n");
            break;
        }

        printf("Value of numOfCriteria:%d\n",numOfCriteria);

        pType_sources = (GSA_PARAM_TYPE_AND_SOURCE *)malloc( sizeof(GSA_PARAM_TYPE_AND_SOURCE) *
                                                            numOfCriteria );
        if(NULL == pType_sources)
        {
            printf("malloc failed\n");
            status = GSA_STATUS_OUT_OF_MEMORY;
            break;
        }

        status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet( criteria_bag,
                                                              *sources,
                                                              pType_sources,
                                                              &numOfCriteria );
		printf("GSA_PLUGIN_1_API_ValidateCriteeria numOfCriteria = %d\n", numOfCriteria);
        /* Step 1- Cross check pType_sources with plugin_config info - Change Sources if rquird */
        for( i=0; i < numOfCriteria; i++)
        {
            plugin_ret_status = GSA_PLUGIN_1_GetCapabilty( pType_sources[i].type,
                                                             &source_mask );
			printf("GSA_PLUGIN_1_API_ValidateCriteeria : GSA_PLUGIN_1_GetCapabilty : (type, source) = (%d, %d)", pType_sources[i].type,
																													    source_mask );
            if(GSA_PLUGIN_STATUS_OK != plugin_ret_status)
            {
                plugin_ret_status = GSA_PLUGIN_STATUS_NOT_OK;
                break;
            }
            *sources = (*sources) & (source_mask);
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }


        param.type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_search_config;
        param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if( param.validity == GSA_PARAMETER_VALID)
        {
            printf("GSA_PARAM_TYPE_SEARCH_CONFIGURATION\n");
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }

        param.type      = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_auto_config;
        param.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if( param.validity == GSA_PARAMETER_VALID)
        {
            printf("GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION\n");
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }

        printf("param.validity :%d\n",param.validity);
    //Step 2 - Get Search Config from param_bag and vrify required setting

    }while(0);
    printf("plugin_ret_status :%d\n",plugin_ret_status);
    return plugin_ret_status ;
}

/******************************************************************************
*
*  Function Name : GSA_PLUGIN_1_API_ValidationExCriteeria
*
******************************************************************************/
/*!
  \brief API to validate the criteria.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
static GSA_PLUGIN_STATUS  GSA_PLUGIN_1_API_ValidationExCriteeria( GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                            GSA_PARAMETER_BAG criteria_bag,
                                                            GSA_SEARCH_SOURCE *sources,
                                                            GSA_VALIDATION_TYPE validdation_type )
{
    GSA_BASIC_STATUS status;
    GSA_PLUGIN_STATUS plugin_ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t numOfCriteria;
    GSA_PARAM_TYPE_AND_SOURCE *pType_sources;
    GSA_SEARCH_SOURCE source_mask = 0;
    uint8_t i;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_SEARCH_CONFIGURATIONS l_search_config;
    GSA_AUTOCOMPLETE_CONFIGURATIONS l_auto_config;

    printf("Inside GSA_PLUGIN_1_API_ValidationExCriteeria\n");

    do
    {
        if( PLUGIN_STATE_NOT_READY == f_plugin_state )
        {
            printf("1\n");
            status = GSA_STATUS_FAILED;
            break;
        }

        status = GSA_PARAMMGR_API_GetCriteriaCount( criteria_bag,
                                                    *sources,
                                                    &numOfCriteria );
        if(GSA_API_STATUS_OK != status)
        {
            status = GSA_STATUS_NOT_OK;
            printf("GSA_PARAMMGR_API_GetCriteriaCount failed\n");
            break;
        }

        printf("Value of numOfCriteria:%d\n",numOfCriteria);

        pType_sources = (GSA_PARAM_TYPE_AND_SOURCE *)malloc( sizeof(GSA_PARAM_TYPE_AND_SOURCE) *
                                                            numOfCriteria );
        if(NULL == pType_sources)
        {
            printf("malloc failed\n");
            status = GSA_STATUS_OUT_OF_MEMORY;
            break;
        }

        status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet( criteria_bag,
                                                              *sources,
                                                              pType_sources,
                                                              &numOfCriteria );
		printf("GSA_PLUGIN_1_API_ValidateCriteeria numOfCriteria = %d\n", numOfCriteria);
        /* Step 1- Cross check pType_sources with plugin_config info - Change Sources if rquird */
        for( i=0; i < numOfCriteria; i++)
        {
            plugin_ret_status = GSA_PLUGIN_1_GetCapabilty( pType_sources[i].type,
                                                             &source_mask );
			printf("GSA_PLUGIN_1_API_ValidateCriteeria : GSA_PLUGIN_1_GetCapabilty : (type, source) = (%d, %d)", pType_sources[i].type,
																													    source_mask );
            if(GSA_PLUGIN_STATUS_OK != plugin_ret_status)
            {
                plugin_ret_status = GSA_PLUGIN_STATUS_NOT_OK;
                break;
            }
            *sources = (*sources) & (source_mask);
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }


        param.type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_search_config;
        param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if( param.validity == GSA_PARAMETER_VALID)
        {
            printf("GSA_PARAM_TYPE_SEARCH_CONFIGURATION\n");
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }

        param.type      = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_auto_config;
        param.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if( param.validity == GSA_PARAMETER_VALID)
        {
            printf("GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION\n");
            plugin_ret_status = GSA_PLUGIN_STATUS_OK;
        }

        printf("param.validity :%d\n",param.validity);
    //Step 2 - Get Search Config from param_bag and vrify required setting

    }while(0);
    printf("plugin_ret_status :%d\n",plugin_ret_status);
    return plugin_ret_status ;
}


/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static void GSA_INT_DUMMY_PLUGIN_Start_search_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                        void* pHandler_param )
{


    GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD *l_payload = pHandler_param;
    DUMMY_PLUGIN_SESSION *l_session = NULL;
    int l_index;
    int loop_limit;
    int l_total_results = 0U;
    GSA_PLUGIN_SEARCH_STATUS plugin_ret_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
    int sem_value = -1;

    printf("Inside GSA_INT_DUMMY_PLUGIN_Start_search_Handler\n");

    do
    {
            printf("Plugin configured to reply partial\n");
            l_session = l_payload->session;
        if( PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE ==
            f_plugin_config.behaviour.partial_thr_support )
        {
            loop_limit = (l_session->result_set.num_data_element)/(l_session->partial_threshold_value);
            loop_limit= 3;
            for(l_index=1; l_index<loop_limit;l_index++)
            {
                printf("Value of l_session->flag:%d\n",l_session->flag);
                if( GSA_PLUGIN_FLAG_CONTINUE != l_session->flag)
                {
                    printf("Search is interupted\n");
                    break;
                }
#ifdef WIN32
f_plugin_config.behaviour.callback_delay_milli_sec = 0;
#endif
                sleep(f_plugin_config.behaviour.callback_delay_milli_sec);
                l_session->total_results = l_index*(l_session->partial_threshold_value);
                printf("Value of l_session->total_results:%d\n",l_session->total_results);

                /*Give partial callback*/
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_PARTIAL,
                                            l_index*5,
                                            l_payload->user_cntx );
            }
        }
        if(GSA_PLUGIN_FLAG_CONTINUE == l_session->flag)
        {
            sleep(f_plugin_config.behaviour.callback_delay_milli_sec);
            /*give_final_callback*/

            if(GSA_PLUGIN_FLAG_CONTINUE == l_session->flag)
            {
                l_session->total_results = (l_session->result_set.num_data_element);
                printf("GSA_INT_DUMMY_PLUGIN_Start_search_Handler l_session->total_results  = %d\n ",l_session->total_results);
                l_total_results = l_session->total_results;
                if((PLUGIN_OFFLINE_SEARCH_ENABLE == f_plugin_config.behaviour.offline_search_mode) ||
                    (PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE == f_plugin_config.behaviour.offline_search_mode))
                {
                    printf("Plugin configured to reply Status UNKNOWN\n");
                    l_total_results = l_payload->payload_result_window;
                    plugin_ret_status = GSA_PLUGIN_SEARCH_STATUS_UNKNOWN;
                }

                printf("GSA_INT_DUMMY_PLUGIN_Start_search_Handler session address = %d\n ",l_payload->session);
                printf("Plugin1_Number of resutls going to give to gsa = %d\n",l_total_results);
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            plugin_ret_status,
                                            l_total_results,
                                            l_payload->user_cntx);

                if(PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE == f_plugin_config.behaviour.offline_search_mode)
                {

                    printf("\nPending on semaphore\n");
                    sem_value = sem_wait(&f_plugin_complete_sem);
                    sleep(2);
                    printf("\n semaphore posted\n");
                    l_session->total_results = (l_session->result_set.num_data_element);
                    l_total_results = l_session->total_results;
                    printf("PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE\n");
                    printf("GSA_INT_DUMMY_PLUGIN_Start_search_Handler session address = %d\n ",l_payload->session);
                    printf("Plugin1_Number of resutls going to give to gsa = %d\n",l_total_results);
                    l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                            l_total_results,
                                            l_payload->user_cntx);
                }
            }
            else
            {
                printf("GSA_INT_DUMMY_PLUGIN_Start_search_Handler: ELSE case");
            }
        }
    }while(0);
    free(l_payload);
    return;
}



/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_SetSearchSetting( GSA_SEARCH_CONFIGURATIONS *search_config,
                                                           DUMMY_PLUGIN_SESSION *session )
{
    GSA_BASIC_STATUS status = GSA_PLUGIN_STATUS_OK;

    session->partial_threshold_value = search_config->partial_threshold;
    if( 0 == session->partial_threshold_value )
    {
        session->partial_threshold_value = 10;
    }
    session->string_type = search_config->string_type;
    return status;
}

/******************************************************************************************************/
/*Fill commn da*/
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Start_search ( GSA_PARAMETER_BAG criteria_bag,
                                                       GSA_SEARCH_SOURCE search_source_mask,
                                                       GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                       GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                       GSA_PLUGIN_USER_CTX user_ctxt)
{
    //int status;
    int l_index;
    //GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD payload;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    //uint32_t numOfCriteria;
    DUMMY_PLUGIN_SESSION  *temp_sess_ptr = NULL;
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD *l_payload;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_PARAMETER_BAG_PARAMETER param_bag;
    GSA_SEARCH_CONFIGURATIONS l_search_config;
    GSA_PARAMETER_BAG param_bag_handle;
    GSA_PARAM_TYPE query;
    GSA_API_STATUS status = GSA_API_STATUS_INVALID_PARAM;
    uint32_t        l_result_window = 0U;

    printf("\n*** Inside GSA_PLUGIN_1_API_Start_search: Entry\n");

    temp_sess_ptr = f_search_session_list.f_session;

    *pSearch_handle = 0;
    for( l_index = 0; l_index < f_search_session_list.num_sessions; l_index++ )
    {
        if(temp_sess_ptr[l_index].state == DUMMY_PLUGIN_STATE_FREE )
        {
           temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
           temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_SESSION_STATE_RUNNING;
           *pSearch_handle = (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)&(f_search_session_list.f_session[l_index]);
           temp_sess_ptr = &(f_search_session_list.f_session[l_index]);
           temp_sess_ptr->total_results = 0U;
           break;
        }
    }

    if(*pSearch_handle != 0)
    {
        param.type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_search_config;
        param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if(GSA_PARAMETER_VALID == param.validity)
        {
            GSA_DUMMY_PLUGIN_1_SetSearchSetting( &l_search_config,
                                               temp_sess_ptr );
        }
        else
        {
            /* Set default values */
        }

        temp_sess_ptr->retrieval_expected = DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_SUCCESS;

        if( PLUGIN_OFFLINE_SEARCH_ENABLE == f_plugin_config.behaviour.offline_search_mode)
        {
            printf("Plugin1: PLUGIN_OFFLINE_SEARCH_ENABLE\n");
            l_result_window = l_search_config.results_window_size;
            /* newly added*/
            printf("Value of l_result_window = %d\n",l_result_window);
        }

        if( PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE == f_plugin_config.behaviour.offline_search_mode)
        {
            printf("Plugin1: PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE\n");
            l_result_window = l_search_config.results_window_size;
            /* newly added*/
            printf("Value of l_result_window = %d\n",l_result_window);
        }

        /*get test data id*/
        param.type     = GSA_PARAM_TYPE_TEST_DATA_ID;
        param.validity = GSA_PARAMETER_INVALID;
        param.data.int_value = 0;
        param.sources  = GSA_SEARCH_SOURCE_ALL;
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                 1 );
        printf("Value of param.data.int_value:%d\n",param.data.int_value);

        if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_DATA_1)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_DATA_1,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RELEVENCY_SOURCE_DESCENDING)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RELEVENCY_SOURCE_DESCENDING,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RELEVENCY_SOURCE_ASCENDING)
        {
                if(GSA_SEARCH_SOURCE_VOD == search_source_mask)
                {
                    f_plugin_config.plugin_id = 3;
                }
                printf("\n the plugin config id is %d\n");
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RELEVENCY_SOURCE_ASCENDING,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_SPECIAL_CHRONOLOGICAL)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_SPECIAL_CHRONOLOGICAL,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_VIDEO_FORMAT)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_VIDEO_FORMAT,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_CAROUSEL_MODE)
        {
                printf("GSA_TEST_SEARCH_CAROUSEL_MODE: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_CAROUSEL_MODE: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);

        }
        else if(param.data.int_value == GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER)
        {
                printf("GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_POPULARITY_RATING)
        {
                printf("GSA_TEST_SEARCH_POPULARITY_RATING: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_POPULARITY_RATING,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_POPULARITY_RATING: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_EXHIBITION_TIME)
        {
                printf("GSA_TEST_SEARCH_EXHIBITION_TIME: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_EXHIBITION_TIME,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_EXHIBITION_TIME: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_DOWNLOAD_END_TIME)
        {
                printf("GSA_TEST_SEARCH_DOWNLOAD_END_TIME: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_DOWNLOAD_END_TIME,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_DOWNLOAD_END_TIME: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RECORDED_DURATION)
        {
                printf("GSA_TEST_SEARCH_RECORDED_DURATION: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RECORDED_DURATION,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_RECORDED_DURATION: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_TIMEOUT)
        {
                printf("GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_TIMEOUT: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                temp_sess_ptr->retrieval_expected = DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_TIMEOUT;
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE, /* 20 results */
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );

        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_FAILURE)
        {
                printf("GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_FAILURE: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                temp_sess_ptr->retrieval_expected = DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_FAILURE;
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE, /* 20 results */
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_FAILURE)
        {
                printf("GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_FAILURE: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                temp_sess_ptr->retrieval_expected = DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_API_FAILURE;
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE, /* 20 results */
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if((param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_CB_TIMEOUT) ||
                (param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_CB_FAILURE) ||
                (param.data.int_value == GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_FAILURE))
        {
                printf("RETRIEVAL_PLUGIN2_CB_TIMEOUT or RETRIEVAL_PLUGIN2_CB_FAILURE : going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                temp_sess_ptr->retrieval_expected = DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_SUCCESS;
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE,  /* 20 results */
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_SKIP_COUNT)
        {
                printf("GSA_TEST_SEARCH_SKIP_COUNT: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_SKIP_COUNT,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_SKIP_COUNT: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_SERIES_FIRST)
        {
                printf("GSA_TEST_SEARCH_SERIES_FIRST 1: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_SERIES_FIRST,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_SERIES_FIRST 1: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else
        {
            printf("invalid test ID");
            plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
        }
        /*Delete later*/
    }

    status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      *pSearch_handle,
                                      GSA_OPERATION_TYPE_SEARCH,
                                      &param_bag_handle);

    if(status == GSA_API_STATUS_OK)
    {
         printf("\n Got Parameter Bag Handle \n");
    }
    else
    {
        printf("\n Parameter Bag Handle not found \n");
    }

    param_bag.type = GSA_PARAM_TYPE_TEST_DATA_ID;
    param_bag.sources  = GSA_SEARCH_SOURCE_ALL;
    status = GSA_PARAMMGR_API_ParameterBagGetParameter(param_bag_handle,
                                               &param_bag,
                                                1 );
    do
    {
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag = 0;
            break;
        }

        if(param_bag.validity == GSA_PARAMETER_VALID )
        {
             printf("\n valid  \n");
        }
        else
        {
            printf("\n not valid \n");
            param_bag_flag = 0;
            break;
        }

        if(param.data.int_value == param_bag.data.int_value)
        {
             printf("\n values are same  \n");
        }
        else
        {
            printf("\n values are not same \n");
            param_bag_flag = 0;
            break;
        }
    }while(0);

    if(GSA_PLUGIN_STATUS_OK == plugin_status)
    {
        memset(&param,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
        param.type     = GSA_PARAM_TYPE_CAROUSEL_MODE;
        param.validity = GSA_PARAMETER_INVALID;
        param.data.int_value = 0;
        param.sources  = GSA_SEARCH_SOURCE_ALL;
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                 1 );
        temp_sess_ptr->carousel_mode = (GSA_CAROUSEL_MODE)param.data.int_value;
        printf("GSA_TEST_DummyPlugin_API_StartSearch1 carousel_mode = %d\n",temp_sess_ptr->carousel_mode);
    }

    status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      *pSearch_handle,
                                      GSA_OPERATION_TYPE_UNDEF,
                                      &param_bag_handle);

    if(status == GSA_API_STATUS_OK)
    {
         printf("\n Got Parameter Bag Handle \n");
    }
    else
    {
        printf("\n Parameter Bag Handle not found \n");
        param_bag_flag1 = 0;
    }

    status = GSA_PLUGINMGR_API_GetParameterBagHandle (f_plugin1_handle,
                                                      *pSearch_handle,
                                                      GSA_OPERATION_TYPE_SEARCH,
                                                      NULL);
    if(status == GSA_API_STATUS_OK)
    {
         printf("\n Got Parameter Bag Handle \n");
    }
    else
    {
        printf("\n Parameter Bag Handle not found \n");
        param_bag_flag2 = 0;
    }

    status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      8999999,
                                      GSA_OPERATION_TYPE_SEARCH,
                                      NULL);

    if(status == GSA_API_STATUS_OK)
    {
         printf("\n Got Parameter Bag Handle \n");
    }
    else
    {
        printf("\n Parameter Bag Handle not found \n");
        param_bag_flag3 = 0;
    }

/*****************************************************************************
Plugin behaviour depending on the requirement [To be set by client]
Plugin configurable with return values
*******************************************************************************/
    if(f_plugin_config.behaviour.api_behaviour == PLUGIN_BEHAVIOUR_INVALID_PARAM)
    {
        plugin_status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    }
    else if(f_plugin_config.behaviour.api_behaviour == PLUGIN_BEHAVIOUR_OUT_OF_MEMORY)
    {
        plugin_status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
    }
    else if(f_plugin_config.behaviour.api_behaviour == PLUGIN_BEHAVIOUR_OUT_OF_RESOURCE)
    {
        plugin_status = GSA_PLUGIN_STATUS_OUT_OF_RESOURCE;
    }
    else if(f_plugin_config.behaviour.api_behaviour == PLUGIN_BEHAVIOUR_NOT_READY)
    {
        plugin_status = GSA_PLUGIN_STATUS_NOT_READY;
    }
    else
    {
        printf("Default CASE: plugin_status = %d\n",plugin_status);
    }

    if(GSA_PLUGIN_STATUS_OK == plugin_status)
    {
        l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD));
        l_payload->session          = (DUMMY_PLUGIN_SESSION *)*pSearch_handle;
        l_payload->status_notify_cb = status_notify_cb;
        l_payload->user_cntx        = user_ctxt;
        l_payload->payload_result_window = l_result_window;
        printf("\n\nValue of l_result_window = %d\n",l_result_window);
        printf("\n\nValue of l_result_window = %d\n",l_result_window);
        /* Put data into your session */
        work.handler        = GSA_INT_DUMMY_PLUGIN_Start_search_Handler;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH;
        work.pHandler_param = (void*)l_payload;

        GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
   }

    printf("\n*** Inside GSA_PLUGIN_1_API_Start_search: Exit\n");
    printf(" Plugin 1 returns with plugin_status = %d\n",plugin_status);
    return plugin_status;
}


/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/

static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_StartEx_search ( GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                       GSA_PARAMETER_BAG criteria_bag,
                                                       GSA_SEARCH_SOURCE search_source_mask,
                                                       GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                       GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                       GSA_PLUGIN_USER_CTX user_ctxt)

{
    int l_index;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION  *temp_sess_ptr = NULL;
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD *l_payload;
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_PARAMETER_BAG_PARAMETER param_bag;
    GSA_SEARCH_CONFIGURATIONS l_search_config;
    GSA_PARAMETER_BAG param_bag_handle;
    GSA_PARAM_TYPE query;
    GSA_API_STATUS status = GSA_API_STATUS_INVALID_PARAM;
    uint32_t        l_result_window = 0U;

    printf("\n*** Inside GSA_PLUGIN_1_API_StartEx_search: Entry\n");


    temp_sess_ptr = f_search_session_list.f_session;

    *pSearch_handle = 0;
    for( l_index = 0; l_index < f_search_session_list.num_sessions; l_index++ )
    {
        if(temp_sess_ptr[l_index].state == DUMMY_PLUGIN_STATE_FREE )
        {
           temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
           temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_SESSION_STATE_RUNNING;
           *pSearch_handle = (GSA_PLUGIN_AUTOCOMPLETE_HANDLE)&(f_search_session_list.f_session[l_index]);
           temp_sess_ptr = &(f_search_session_list.f_session[l_index]);
           temp_sess_ptr->total_results = 0U;
           break;
        }
    }
    if(*pSearch_handle != 0)
    {
        param.type      = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param.validity  = GSA_PARAMETER_INVALID;
        param.sources   = GSA_SEARCH_SOURCE_ALL;
        param.data.aggr_data.pData    = &l_search_config;
        param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                   1 );
        if(GSA_PARAMETER_VALID == param.validity)
        {
            GSA_DUMMY_PLUGIN_1_SetSearchSetting( &l_search_config,
                                               temp_sess_ptr );
        }
        else
        {
            /* Set default values */
        }

        /*get test data id*/
        param.type     = GSA_PARAM_TYPE_TEST_DATA_ID;
        param.validity = GSA_PARAMETER_INVALID;
        param.data.int_value = 0;
        param.sources  = GSA_SEARCH_SOURCE_ALL;
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                 1 );
        printf("Value of param.data.int_value:%d\n",param.data.int_value);

        if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_DATA_1)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_DATA_1,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }

		else if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1)
        {
                printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RELEVENCY_SOURCE_DESCENDING)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RELEVENCY_SOURCE_DESCENDING,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
        else if(param.data.int_value == GSA_TEST_SEARCH_RELEVENCY_SOURCE_ASCENDING)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RELEVENCY_SOURCE_ASCENDING,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
		else if(param.data.int_value == GSA_TEST_SEARCH_SPECIAL_CHRONOLOGICAL)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_SPECIAL_CHRONOLOGICAL,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
                else if(param.data.int_value == GSA_TEST_SEARCH_VIDEO_FORMAT)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_VIDEO_FORMAT,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
        else if(param.data.int_value == GSA_TEST_SEARCH_CAROUSEL_MODE)
        {
                printf("GSA_TEST_SEARCH_CAROUSEL_MODE: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_CAROUSEL_MODE,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_CAROUSEL_MODE: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);

        }
        else if(param.data.int_value == GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER)
        {
                printf("GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_POPULARITY_RATING)
        {
                printf("GSA_TEST_SEARCH_POPULARITY_RATING: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_POPULARITY_RATING,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_POPULARITY_RATING: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_EXHIBITION_TIME)
        {
                printf("GSA_TEST_SEARCH_EXHIBITION_TIME: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_EXHIBITION_TIME,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_EXHIBITION_TIME: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_DOWNLOAD_END_TIME)
        {
                printf("GSA_TEST_SEARCH_DOWNLOAD_END_TIME: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_DOWNLOAD_END_TIME,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_DOWNLOAD_END_TIME: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else if(param.data.int_value == GSA_TEST_SEARCH_RECORDED_DURATION)
        {
                printf("GSA_TEST_SEARCH_RECORDED_DURATION: going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
                GSA_TEST_GetPluginData( GSA_TEST_SEARCH_RECORDED_DURATION,
                                        f_plugin_config.plugin_id,
                                        &(temp_sess_ptr->result_set) );
                printf("GSA_TEST_SEARCH_RECORDED_DURATION: num_data_element=%d\n",temp_sess_ptr->result_set.num_data_element);
        }
        else
        {
            printf("invalid test ID");
            plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
        }
        /*Delete later*/

    }


        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          *pSearch_handle,
                                          GSA_OPERATION_TYPE_SEARCH,
                                          &param_bag_handle);

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
        }

        param_bag.type = GSA_PARAM_TYPE_TEST_DATA_ID;
        param_bag.sources  = GSA_SEARCH_SOURCE_ALL;
        status = GSA_PARAMMGR_API_ParameterBagGetParameter(param_bag_handle,
                                                   &param_bag,
                                                    1 );
        do
        {
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag = 0;
            break;
        }

         if(param_bag.validity == GSA_PARAMETER_VALID )
        {
             printf("\n valid  \n");
        }
        else
        {
            printf("\n not valid \n");
            param_bag_flag = 0;
            break;
        }

        if(param.data.int_value == param_bag.data.int_value)
        {
             printf("\n values are same  \n");
        }
        else
        {
            printf("\n values are not same \n");
            param_bag_flag = 0;
            break;
        }

        }while(0);

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          *pSearch_handle,
                                          GSA_OPERATION_TYPE_UNDEF,
                                          &param_bag_handle);

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
            param_bag_flag1 = 0;
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle (f_plugin1_handle,
                                                          *pSearch_handle,
                                                          GSA_OPERATION_TYPE_SEARCH,
                                                          NULL);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
            param_bag_flag2 = 0;
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          8999999,
                                          GSA_OPERATION_TYPE_SEARCH,
                                          NULL);

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
            param_bag_flag3 = 0;
        }
        if(GSA_PLUGIN_STATUS_OK == plugin_status)
        {
        l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD));
        l_payload->session          = (DUMMY_PLUGIN_SESSION *)*pSearch_handle;
        l_payload->status_notify_cb = status_notify_cb;
        l_payload->user_cntx        = user_ctxt;
        l_payload->payload_result_window = l_result_window;

        /* Put data into your session */
        work.handler        = GSA_INT_DUMMY_PLUGIN_Start_search_Handler;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH;
        work.pHandler_param = (void*)l_payload;

        GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
       }

    printf("GSA_PLUGIN_1_API_StartEx_search : Exit\n");

    printf("\n*** Inside GSA_PLUGIN_1_API_StartEx_search: Exit\n");

    return plugin_status;
}


/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static void GSA_INT_DUMMY_PLUGIN_1_Stop_search_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                       void* pHandler_param )
{
    GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD *payload = pHandler_param;
    DUMMY_PLUGIN_SESSION *session;

    printf("GSA_INT_DUMMY_PLUGIN_1_Stop_search_Handler\n");
 #if 0
    session = (DUMMY_PLUGIN_SESSION*)pHandler_param;
    session->session_state = DUMY_PLUGIN_SESSION_STATE_INTERRUPT_PENDING;
#endif
    session = payload->session;

    payload->session->session_state = DUMY_PLUGIN_SESSION_STATE_INTERRUPT_PENDING;
    payload->session->flag = GSA_PLUGIN_FLAG_STOP;
    payload->client_callback( (GSA_PLUGIN_SEARCH_HANDLE)session,
                              GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED,
                              payload->user_cntx );
    free(payload);
}


/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Stop_search( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION *session = (DUMMY_PLUGIN_SESSION *)search_handle;
    GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD *payload;
    GSA_DUMMY_PLUGIN_NEW_WORK work;

    printf("Inside GSA_PLUGIN_1_API_Stop_search\n");
    if(DUMY_PLUGIN_SESSION_STATE_RUNNING == session->session_state)
    {
        session->flag = GSA_PLUGIN_FLAG_STOP;
        payload = malloc(sizeof(GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD));

        payload->session         = (DUMMY_PLUGIN_SESSION *)search_handle;
        payload->client_callback = stop_notify_cb;
        payload->user_cntx       = user_ctx;

        work.handler = GSA_INT_DUMMY_PLUGIN_1_Stop_search_Handler;
        work.type    = GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_SEARCH;
        work.pHandler_param = payload;

        GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
    }
    return plugin_status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_Close_search (GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION *session = (DUMMY_PLUGIN_SESSION *)search_handle;

    if(NULL == search_handle)
    {
        printf("GSA_PLUGIN_1_API_Close_search : Null search handle\n");
    }
    else if( DUMMY_PLUGIN_STATE_ALLOCATED == session->state )
    {
        session->state = DUMMY_PLUGIN_STATE_FREE;
    }
    return status;
}


static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_RetreveResultsAsyncHandler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                        void* pHandler_param )
{
    GSA_DUMMY_PLUGIN_SEARCH_RETREIVAL_PAYLOAD *l_payload = (GSA_DUMMY_PLUGIN_SEARCH_RETREIVAL_PAYLOAD *)pHandler_param;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session;
    GSA_RESULT_ELEM *l_result_elem = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
	GSA_SYSTEM_STRING thumbnail_handle = SYSTEMSTRING_NULL_HANDLE;
	uint8_t thumbnail_url_str[GSA_MAX_THUMBNAIL_SIZE] = "abcd";
    uint32_t retrieval_index_temp = 0;
    GSA_RESULT_SYSTEM_DLIST output_result_list;
    uint32_t req_num_elements = 0;
    GSA_PLUGIN_RETRIEVAL_STATUS retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_FAILED;
    GSA_PLUGIN_RETRIEVAL_RESULT_PARAM retrieval_result_param;

    l_session = l_payload->session;

    printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler enter\n");
    printf("retrieval_index = %d, req_num_elements = %d\n",l_payload->retrieval_index,l_payload->req_num_elements);
    
    printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler = Number of results to retreave = %d\n",l_payload->req_num_elements);
    printf("Value of l_session->total_results:%d\n",l_session->total_results);
    printf("String type = %d\n",l_session->string_type);
    printf("Number of results available = %d\n",l_session->total_results);

    /*Create the systemlang_handle*/
    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }
    printf("going to create list\n");
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)&output_result_list,
                             plugin_ctx,
                             (SYSTEMUTIL_DLIST_Count_t)l_payload->req_num_elements );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Create failed\n");
    }
    else if ((l_payload->retrieval_index < l_session->total_results) &&
        (DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_SUCCESS == l_session->retrieval_expected))
    {
        printf("After list creation\n");
        status = GSA_PLUGIN_STATUS_OK;
        for(l_index = 0; l_index <(l_payload->req_num_elements); l_index++)
        {

            printf("in loop [%d/%d] \n",l_index,l_payload->req_num_elements);

            l_result_elem = (GSA_RESULT_ELEM*) GSA_INT_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            if(!l_result_elem)
            {
                printf("mem allocation failed\n");
                status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                printf("memmory allocated for result element in Plugin 1 address = 0x%x\n",l_result_elem);
            }

            retrieval_index_temp = l_index + l_payload->retrieval_index;

            if((l_index + l_payload->retrieval_index )>= l_session->total_results)
            {
                if(GSA_CAROUSEL_MODE_ON != l_session->carousel_mode)
                {
                    break;
                }
                else
                {
                    retrieval_index_temp -= l_session->total_results;
                    printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler : Loop around\n");
                }
            }

            count++;

            printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler [%d] %d : %s, %d, %d\n", 
                (retrieval_index_temp),
                l_session->result_set.data_element[retrieval_index_temp].source,
                l_session->result_set.data_element[retrieval_index_temp].pName, 
                l_session->result_set.data_element[retrieval_index_temp].price,
                l_session->result_set.data_element[retrieval_index_temp].startTime);


            switch(l_session->result_set.data_element[retrieval_index_temp].source)
            {
                case GSA_SEARCH_SOURCE_SI:
                {
                    printf("inside GSA_SEARCH_SOURCE_SI\n");

                    l_result_elem->type = GSA_RESULT_ELEM_TYPE_SI_EVENT;
                    l_result_elem->relevancy_score = 10;
                    memset( &l_result_elem->elem.si_info,
                            0,
                            sizeof(l_result_elem->elem.si_info) );

                    l_result_elem->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_3D;

                    if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                    {
                        printf("Dont use plain string..!!\n");
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                    {
                        l_result_elem->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                        strlen(thumbnail_url_str),
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        language,
                                                        GSA_TEST_TRUE,
                                                        &thumbnail_handle);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
                        l_result_elem->elem.si_info.thumbnail_url = thumbnail_handle;

                        printf("SI plugin string goign to put in to sys string = %s\n",
                            l_session->result_set.data_element[retrieval_index_temp].pName);
                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                             strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.si_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }
                    }
                    else
                    {
                        printf("Invalid string type\n");
                    }
                    l_result_elem->elem.si_info.start_time =
                               l_session->result_set.data_element[retrieval_index_temp].startTime;
                    l_result_elem->elem.si_info.price =
                            l_session->result_set.data_element[retrieval_index_temp].price;
                    printf("inside GSA_PLUGIN_1_API_RetreveResultsAsyncHandler... plugin data goining to fill to list for SI =\n");
                    printf("Name\tPrice\tTime\t\n");
                    printf("%d,%d,%d\n\n",
                            l_result_elem->elem.si_info.result_name.string.plain_string.string_len,
                            l_result_elem->elem.si_info.start_time,
                            l_result_elem->elem.si_info.price);

                    printf("End of GSA_SEARCH_SOURCE_SI\n");
                    break;
                }
                case GSA_SEARCH_SOURCE_DVR:
                {
                    l_result_elem->type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;

                    memset( &l_result_elem->elem.dvr_info,
                            0,
                            sizeof(l_result_elem->elem.dvr_info) );
                     l_result_elem->elem.dvr_info.recorded_time =
                                l_session->result_set.data_element[retrieval_index_temp].startTime;
                    if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                    {
                        printf("nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                    {
                        l_result_elem->elem.dvr_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                             strlen(thumbnail_url_str),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &thumbnail_handle);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
                        l_result_elem->elem.dvr_info.thumbnail_url = thumbnail_handle;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                             strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.dvr_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }
                    }
                    else
                    {
                        printf("Invalid string type in DVR\n");
                    }

                    break;
                }
                case GSA_SEARCH_SOURCE_VOD:
                {
                    l_result_elem->type = GSA_RESULT_ELEM_TYPE_VOD_ASSET;

                    memset( &l_result_elem->elem.vod_info,
                            0,
                            sizeof(l_result_elem->elem.vod_info) );
                    l_result_elem->elem.vod_info.price =
                        l_session->result_set.data_element[retrieval_index_temp].price;

                    l_result_elem->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_HD;
                    if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                    {
                        printf("nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                    {
                        l_result_elem->elem.vod_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;


                        sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                             strlen(thumbnail_url_str),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &thumbnail_handle);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
						l_result_elem->elem.vod_info.thumbnail_url = thumbnail_handle;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                             strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.vod_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }
                    }
                    else
                    {
                        printf("Invalid string type in VOD info\n");
                    }

                    l_result_elem->elem.vod_info.price =
                            l_session->result_set.data_element[retrieval_index_temp].price;


                    break;
                }
                case GSA_SEARCH_SOURCE_VOD_LIBRARY:
                {
                    printf("inside GSA_SEARCH_SOURCE_VOD_LIBRARY\n");

                    l_result_elem->type = GSA_SEARCH_SOURCE_VOD_LIBRARY;
                    l_result_elem->relevancy_score = 10;
                    memset( &l_result_elem->elem.vod_library_info,
                            0,
                            sizeof(l_result_elem->elem.vod_library_info) );

                    l_result_elem->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_3D;

                    if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                    {
                        printf("ERROR Plain string not supported nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                    }
                    else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                    {
                        l_result_elem->elem.vod_library_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

						 sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                         strlen(thumbnail_url_str),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         language,
                                                         GSA_TEST_TRUE,
                                                         &thumbnail_handle);
						  if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
                        l_result_elem->elem.vod_library_info.thumbnail_url = thumbnail_handle;

                        printf("vod_library_info plugin string goign to put in to sys string = %s\n",
                            l_session->result_set.data_element[retrieval_index_temp].pName);
                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                         strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         language,
                                                         GSA_TEST_TRUE,
                                                         &system_string_handle);
                        l_result_elem->elem.vod_library_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }
                    }
                    else
                    {
                        printf("Invalid string type\n");
                    }
/*
                    l_result_elem->elem.vod_library_info.start_time =
                               l_session->result_set.data_element[l_index+retrieval_index].startTime;
*/
                    l_result_elem->elem.vod_library_info.added_time=
                            l_session->result_set.data_element[retrieval_index_temp].price;
                    printf("inside GSA_PLUGIN_1_API_RetreveResultsAsyncHandler... plugin data goining to fill to list for GSA_SEARCH_SOURCE_VOD_LIBRARY =\n");
                    printf("Name\tTime\t\n");
                    printf("%s,%d\n\n",
                        l_result_elem->elem.vod_library_info.result_name.string.system_string,
                        l_result_elem->elem.vod_library_info.added_time);

                    printf("End of GSA_SEARCH_SOURCE_VOD_LIBRARY\n");
                    break;
                }
                case GSA_SEARCH_SOURCE_CATCHUP_TV:
                case GSA_SEARCH_SOURCE_RESTART_TV:
                case GSA_SEARCH_SOURCE_PDL:
                default:
                {
                        l_result_elem->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                             strlen(thumbnail_url_str),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &thumbnail_handle);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
                        l_result_elem->elem.si_info.thumbnail_url = thumbnail_handle;

                        printf("SI plugin string goign to put in to sys string = %s\n",
                            l_session->result_set.data_element[retrieval_index_temp].pName);
                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                             strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.si_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }
                    }
            }
            if(GSA_PLUGIN_STATUS_OK != status)
            {
                break;
            }
            printf("sankar:- after switch\n");


            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem );
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
                printf("calling SYSTEMUTIL_DLIST_Append \n");
                SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) output_result_list,
                                     l_node );
                printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler SYSTEMUTIL_DLIST_Append[%d] l_node 0x%x\n",
                    retrieval_index_temp, l_node);
            }
        }
        req_num_elements = count;
    }
    else
    {
        printf("Retreival index greater than expected result \n");
    }

    if((sys_status == SYSTEMUTIL_STATUS_OK) && (status == GSA_PLUGIN_STATUS_OK))
    {
        retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_COMPLETED;
    }
    else
    {
        retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_FAILED;
        req_num_elements = 0;
    }

    if(DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_FAILURE == l_session->retrieval_expected)
    {
        retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_FAILED;
        req_num_elements = 0;
        printf("Retrieval failure is expected, hence callback is invoked with fail status\n");
    }

#if 1
    if(GSA_PLUGIN_RETRIEVAL_STATUS_FAILED == retrieval_status)
    {
        int nb_elem = 0;
        int loop_count = 0;
        GSA_RESULT_ELEM   *p_final_gsa_data;
        SYSTEMUTIL_DLIST_ListNode_t  p_result_node;

        if(NULL != output_result_list)
        {
            sys_status = SYSTEMUTIL_DLIST_Count(output_result_list,&nb_elem);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_Count failed\n");
            }

            if(nb_elem != 0)
            {

                for(loop_count = 0; loop_count < nb_elem; loop_count++ )
                {
                     sys_status = SYSTEMUTIL_DLIST_RemoveFirst(output_result_list, &p_result_node);
                     if(SYSTEMUTIL_STATUS_OK == sys_status)
                     {
                         printf("SYSTEMUTIL_DLIST_RemoveFirst success\n");

                         p_final_gsa_data = (GSA_RESULT_ELEM*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);
                         GSA_API_DestroyResultElement( p_final_gsa_data , p_final_gsa_data->type );
                     }
                 }

                sys_status = SYSTEMUTIL_DLIST_Destroy(output_result_list);
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_Destroy failed\n");
                }
                else
                {
                    printf("list destroyed\n");
                }
            }
        }

    }
#endif

    printf("GSA_PLUGIN_1_API_RetreveResultsAsyncHandler : retrieval_status  = %d output_result_list = 0x%x, status = %d, retrieval_gsa_user_ctx = 0x%x\n",
        retrieval_status, output_result_list,status, l_payload->retrieval_gsa_user_ctx);

    if(DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_TIMEOUT != l_session->retrieval_expected)
    {
        retrieval_result_param.retrieval_status = retrieval_status;
        retrieval_result_param.num_elems = req_num_elements;
        retrieval_result_param.output_result_list = output_result_list;

        status = l_payload->retrieval_notify_cb(l_payload->session,
                                        retrieval_result_param,
                                        l_payload->retrieval_gsa_user_ctx);
    }
    else
    {
        printf("TIMEOUT  is expected, hence callback is not invoked\n");
    }

    printf("Akshay: GSA_PLUGIN_1_API_RetreveResultsAsyncHandler. Exit status = %d\n", status);

    return status;
}


static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_RetreveResultsAsync (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                                GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                                GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                                GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_DUMMY_PLUGIN_SEARCH_RETREIVAL_PAYLOAD *l_payload;
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    DUMMY_PLUGIN_SESSION  *l_session;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;

    printf("GSA_PLUGIN_1_API_RetreveResultsAsync enter\n");

    l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_SEARCH_RETREIVAL_PAYLOAD));
    l_payload->session                  = (DUMMY_PLUGIN_SESSION *)search_handle;
    l_payload->retrieval_index          = retrieval_request_param.retrieval_index;
    l_payload->req_num_elements         = retrieval_request_param.num_elems;
    l_payload->retrieval_notify_cb      = retrieval_notify_cb;
    l_payload->retrieval_gsa_user_ctx   = user_ctx;

    printf("GSA_PLUGIN_1_API_RetreveResultsAsync user_ctx = 0x%x\n",user_ctx);

    if(DUMY_PLUGIN_SEARCH_RETRIEVAL_RESPONSE_EXP_API_FAILURE != l_payload->session->retrieval_expected)
    {
        /* Put data into your session */
        work.handler        = GSA_PLUGIN_1_API_RetreveResultsAsyncHandler;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_SEARCH_RETRIEVAL;
        work.pHandler_param = (void*)l_payload;
        
        GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
    }
    else
    {
        printf("GSA_PLUGIN_1_API_RetreveResultsAsync retrieval failure is expected\n");
        status = GSA_PLUGIN_STATUS_NOT_OK;
    }

    return status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_API_RetreveResults ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session = (DUMMY_PLUGIN_SESSION  *)search_handle;
    GSA_RESULT_ELEM *l_result_elem = NULL;
    //GSA_RESULT_ELEM *l_result_elem_compare = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    //SYSTEMUTIL_DLIST_ListNode_t l_node_verify;
    SYSTEM_STATUS sys_status;
    //int print_count=0;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    GSA_SYSTEM_STRING thumbnail_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t thumbnail_url_str[GSA_MAX_THUMBNAIL_SIZE] = "abcd";
    uint32_t retrieval_index_temp = 0;
    uint8_t locator_string0[10] = "test_0";
    GSA_SYSTEM_LOCATOR          system_locator_hdl0;
    GSA_PARAMETER_BAG_PARAMETER ext_param = {0};

    //l_result_elem = &(l_session->plugin_final_data);


    printf("GSA_PLUGIN_1_API_RetreveResults = Number of results to retreave = %d\n",*pNum_elems);
    printf("Value of l_session->total_results:%d\n",l_session->total_results);
    printf("String type = %d\n",l_session->string_type);
    printf("retrieval_index = %d\n",retrieval_index);
    printf("Number of results available = %d\n",l_session->total_results);
    if(PLUGIN_RETREIVE_STATUS_FAIL == f_plugin_config.behaviour.plugin_retreive_status)
    {
        retreival_count++;
    }
    /*Create the systemlang_handle*/
    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }
    printf("going to create list\n");
    if(3 == retreival_count)
    {
        status = GSA_PLUGIN_STATUS_NOT_OK;
        retreival_count = 0;
    }
    else
    {
        sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)output_result_list,
                                 plugin_ctx,
                                 (SYSTEMUTIL_DLIST_Count_t)*pNum_elems );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            printf("SYSTEMUTIL_DLIST_Create failed\n");
        }
        printf("After list creation\n");
        if (retrieval_index < l_session->total_results)
        {
            status = GSA_PLUGIN_STATUS_OK;
            for(l_index = 0; l_index <(*pNum_elems); l_index++)
            {
                l_result_elem = (GSA_RESULT_ELEM*) GSA_INT_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                if(!l_result_elem)
                {
                    printf("mem allocation failed\n");
                    status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
                }
                else
                {
                    printf("memmory allocated for result element in Plugin 1 address = 0x%x\n",l_result_elem);
                }

                retrieval_index_temp = l_index + retrieval_index;

                if((l_index + retrieval_index )>= l_session->total_results)
                {
                    if(GSA_CAROUSEL_MODE_ON != l_session->carousel_mode)
                    {
                        break;
                    }
                    else
                    {
                        retrieval_index_temp -= l_session->total_results;
                        printf("GSA_PLUGIN_1_API_RetreveResults : Loop around\n");
                    }
                }

                count++;

                printf("GSA_PLUGIN_1_API_RetreveResults [%d] %d : %s, %d, %d\n",
                    (retrieval_index_temp),
                    l_session->result_set.data_element[retrieval_index_temp].source,
                    l_session->result_set.data_element[retrieval_index_temp].pName,
                    l_session->result_set.data_element[retrieval_index_temp].price,
                    l_session->result_set.data_element[retrieval_index_temp].startTime);


                switch(l_session->result_set.data_element[retrieval_index_temp].source)
                {
                    case GSA_SEARCH_SOURCE_SI:
                    {
                        printf("inside GSA_SEARCH_SOURCE_SI\n");

                        l_result_elem->type = GSA_RESULT_ELEM_TYPE_SI_EVENT;
                        l_result_elem->relevancy_score = 10;
                        memset( &l_result_elem->elem.si_info,
                                0,
                                sizeof(l_result_elem->elem.si_info) );

                        l_result_elem->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_3D;

                        if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                        {
                            printf("Dont use plain string..!!\n");
                            l_result_elem->elem.si_info.result_name.string_type = GSA_STRING_TYPE_PLAIN_STRING;
                                l_result_elem->elem.si_info.result_name.string.plain_string.pString = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE,64);
                                sprintf((char *) l_result_elem->elem.si_info.result_name.string.plain_string.pString,
                                                               "%s",
                                                               l_session->result_set.data_element[retrieval_index_temp].pName);
                                printf("\n the pstring for SI is %s \n",l_result_elem->elem.si_info.result_name.string.plain_string.pString);
                                l_result_elem->elem.si_info.result_name.string.plain_string.string_len =
                                strlen(l_session->result_set.data_element[retrieval_index_temp].pName);

                                l_result_elem->elem.si_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                                sys_status = SYSTEMLOCATOR_Create(locator_string0,
                                                                    &l_result_elem->elem.si_info.locator.locator.locator_handle);
                                if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMLOCATOR_Create failed");
                                }
                                else
                                {
                            printf("\n the locator handle is %x %x\n",system_locator_hdl0,
                                            l_result_elem->elem.si_info.locator.locator.locator_handle);
                                }

                        }
                        else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                        {
                            l_result_elem->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                            sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                            strlen(thumbnail_url_str),
                                                            SYSTEMSTRING_ENCODING_UTF8,
                                                            language,
                                                            GSA_TEST_TRUE,
                                                            &thumbnail_handle);
                            if(SYSTEMSTRING_STATUS_OK != sys_status)
                            {
                                printf("SYSTEMSTRING_Create failed\n");
                                status = GSA_PLUGIN_STATUS_NOT_OK;
                                break;
                            }
                            else
                            {
                                printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                            }
                            l_result_elem->elem.si_info.thumbnail_url = thumbnail_handle;

                            printf("SI plugin string goign to put in to sys string = %s\n",
                                l_session->result_set.data_element[retrieval_index_temp].pName);
                            sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                                 strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                                 language,
                                                                 GSA_TEST_TRUE,
                                                                 &system_string_handle);
                            l_result_elem->elem.si_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                            if(SYSTEMSTRING_STATUS_OK != sys_status)
                            {
                                printf("SYSTEMSTRING_Create failed\n");
                                status = GSA_PLUGIN_STATUS_NOT_OK;
                                break;
                            }
                            else
                            {
                                printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                            }
                        }
                        else
                        {
                            printf("Invalid string type\n");
                        }
                        l_result_elem->elem.si_info.start_time =
                                   l_session->result_set.data_element[retrieval_index_temp].startTime;
                        l_result_elem->elem.si_info.price =
                                l_session->result_set.data_element[retrieval_index_temp].price;

                        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(l_result_elem->elem.si_info.extended_info),
                                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
                        {
                            printf("GSA_PARAM_TYPE_POPULARITY_RATING prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_POPULARITY_RATING;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER prop value 0x%x\n", retrieval_index_temp);
                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_EXHIBITION_TIME prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_EXHIBITION_TIME;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);
                        }
                        else
                        {
                            printf("Failed to create extended parambag\n");
                        }

                        printf("inside GSA_PLUGIN_1_API_RetreveResults... plugin data goining to fill to list for SI =\n");
                        printf("Name\tPrice\tTime\t\n");
                        printf("%d,%d,%d\n\n",
                                l_result_elem->elem.si_info.result_name.string.plain_string.string_len,
                                l_result_elem->elem.si_info.start_time,
                                l_result_elem->elem.si_info.price);

                            printf("End of GSA_SEARCH_SOURCE_SI\n");
                            break;
                        }
                        case GSA_SEARCH_SOURCE_GROUP:
                        {
                            l_result_elem->type = GSA_RESULT_ELEM_TYPE_GROUP_CONTENT;

                            memset( &l_result_elem->elem.group_info,
                                    0,
                                    sizeof(l_result_elem->elem.group_info) );
                            if(GSA_STRING_TYPE_SYSTEM_STRING == l_session->string_type)
                            {
                                printf("\r\n Creating system string for [%s]\r\n", l_session->result_set.data_element[retrieval_index_temp].pName);
                                l_result_elem->elem.group_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                                sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                                     strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                                     language,
                                                                     GSA_TEST_TRUE,
                                                                     &system_string_handle);
                                l_result_elem->elem.group_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                                }
                            }
                            l_result_elem->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_SERIES;
                            l_result_elem->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_GROUP_ASSET;

                            break;
                        }
                        case GSA_SEARCH_SOURCE_DVR:
                        {
                            l_result_elem->type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;

                            memset( &l_result_elem->elem.dvr_info,
                                    0,
                                    sizeof(l_result_elem->elem.dvr_info) );
                             l_result_elem->elem.dvr_info.recorded_time =
                                        l_session->result_set.data_element[retrieval_index_temp].startTime;

                             l_result_elem->elem.dvr_info.price =
                                        l_session->result_set.data_element[retrieval_index_temp].price;

                            if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                            {
                                printf("nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                            }
                            else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                            {
                                l_result_elem->elem.dvr_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                                sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                                     strlen(thumbnail_url_str),
                                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                                     language,
                                                                     GSA_TEST_TRUE,
                                                                     &thumbnail_handle);
                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                                }
                                l_result_elem->elem.dvr_info.thumbnail_url = thumbnail_handle;

                                sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                                     strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                                     language,
                                                                     GSA_TEST_TRUE,
                                                                     &system_string_handle);
                                l_result_elem->elem.dvr_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                                }
                            }
                            else
                            {
                                printf("Invalid string type in DVR\n");
                            }

                        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(l_result_elem->elem.dvr_info.extended_info),
                                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
                        {
                            printf("GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_DVR;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.dvr_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_POPULARITY_RATING prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_DVR;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_POPULARITY_RATING;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.dvr_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_EXHIBITION_TIME prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_DVR;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_EXHIBITION_TIME;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.dvr_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME prop value 0x%x\n", l_session->result_set.data_element[retrieval_index_temp].startTime);
                            ext_param.data.int_value = l_session->result_set.data_element[retrieval_index_temp].startTime;
                            ext_param.sources = GSA_SEARCH_SOURCE_DVR;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_PDL_DOWNLOAD_END_TIME;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.dvr_info.extended_info,
                                                                            &ext_param, 1U);
                        }
                        else
                        {
                            printf("Failed to create extended parambag\n");
                        }
                        break;
                    }

                    case GSA_SEARCH_SOURCE_VOD:
                    {
                        l_result_elem->type = GSA_RESULT_ELEM_TYPE_VOD_ASSET;

                            memset( &l_result_elem->elem.vod_info,
                                    0,
                                    sizeof(l_result_elem->elem.vod_info) );
                            l_result_elem->elem.vod_info.price =
                                l_session->result_set.data_element[retrieval_index_temp].price;

                            l_result_elem->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_HD;
                            if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                            {
                                printf("nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                            }
                            else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                            {
                                l_result_elem->elem.vod_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;


                                sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                                     strlen(thumbnail_url_str),
                                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                                     language,
                                                                     GSA_TEST_TRUE,
                                                                     &thumbnail_handle);
                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                                }
                                l_result_elem->elem.vod_info.thumbnail_url = thumbnail_handle;

                                sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                                     strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                                     language,
                                                                     GSA_TEST_TRUE,
                                                                     &system_string_handle);
                                l_result_elem->elem.vod_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                                }
                            }
                            else
                            {
                                printf("Invalid string type in VOD info\n");
                            }

                            l_result_elem->elem.vod_info.price =
                                    l_session->result_set.data_element[retrieval_index_temp].price;

                        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(l_result_elem->elem.vod_info.extended_info),
                                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
                        {
                            printf("GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_VOD;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.vod_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_POPULARITY_RATING prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_VOD;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_POPULARITY_RATING;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.vod_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_EXHIBITION_TIME prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_VOD;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_EXHIBITION_TIME;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.vod_info.extended_info,
                                                                            &ext_param, 1U);
                        }
                        else
                        {
                            printf("Failed to create extended parambag\n");
                        }
                        break;
                    }

                    case GSA_SEARCH_SOURCE_VOD_LIBRARY:
                    {
                        printf("inside GSA_SEARCH_SOURCE_VOD_LIBRARY\n");

                            l_result_elem->type = GSA_SEARCH_SOURCE_VOD_LIBRARY;
                            l_result_elem->relevancy_score = 10;
                            memset( &l_result_elem->elem.vod_library_info,
                                    0,
                                    sizeof(l_result_elem->elem.vod_library_info) );

                            l_result_elem->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_3D;

                            if(GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type)
                            {
                                printf("ERROR Plain string not supported nikhilr [D] gsa_dummy_plugin_1.c %d> \n", __LINE__);
                            }
                            else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
                            {
                                l_result_elem->elem.vod_library_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                                 sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                                 strlen(thumbnail_url_str),
                                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                                 language,
                                                                 GSA_TEST_TRUE,
                                                                 &thumbnail_handle);
                                  if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                                }
                                l_result_elem->elem.vod_library_info.thumbnail_url = thumbnail_handle;

                                printf("vod_library_info plugin string goign to put in to sys string = %s\n",
                                    l_session->result_set.data_element[retrieval_index_temp].pName);
                                sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                                 strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                                 language,
                                                                 GSA_TEST_TRUE,
                                                                 &system_string_handle);
                                l_result_elem->elem.vod_library_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                                if(SYSTEMSTRING_STATUS_OK != sys_status)
                                {
                                    printf("SYSTEMSTRING_Create failed\n");
                                    status = GSA_PLUGIN_STATUS_NOT_OK;
                                    break;
                                }
                                else
                                {
                                    printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                                }
                            }
                            else
                            {
                                printf("Invalid string type\n");
                            }
        /*
                            l_result_elem->elem.vod_library_info.start_time =
                                       l_session->result_set.data_element[l_index+retrieval_index].startTime;
        */
                            l_result_elem->elem.vod_library_info.added_time=
                                    l_session->result_set.data_element[retrieval_index_temp].price;
                            printf("inside GSA_PLUGIN_1_API_RetreveResults... plugin data goining to fill to list for GSA_SEARCH_SOURCE_VOD_LIBRARY =\n");
                            printf("Name\tTime\t\n");
                            printf("%s,%d\n\n",
                                l_result_elem->elem.vod_library_info.result_name.string.system_string,
                                l_result_elem->elem.vod_library_info.added_time);

                        printf("End of GSA_SEARCH_SOURCE_VOD_LIBRARY\n");
                        break;
                    }
                    case GSA_SEARCH_SOURCE_CATCHUP_TV:
                    case GSA_SEARCH_SOURCE_RESTART_TV:
                    case GSA_SEARCH_SOURCE_PDL:
                    default:
                    {
                        l_result_elem->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)thumbnail_url_str,
                                                             strlen(thumbnail_url_str),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &thumbnail_handle);
                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("Thumbnail_url_str systemstring handle created... handle = 0x%X\n",thumbnail_handle);
                        }
                        l_result_elem->elem.si_info.thumbnail_url = thumbnail_handle;

                        printf("SI plugin string goign to put in to sys string = %s\n",
                            l_session->result_set.data_element[retrieval_index_temp].pName);
                        sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_set.data_element[retrieval_index_temp].pName,
                                                             strlen(l_session->result_set.data_element[retrieval_index_temp].pName),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.si_info.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;

                        if(SYSTEMSTRING_STATUS_OK != sys_status)
                        {
                            printf("SYSTEMSTRING_Create failed\n");
                            status = GSA_PLUGIN_STATUS_NOT_OK;
                            break;
                        }
                        else
                        {
                            printf("systemstring handle created... handle = 0x%X\n",system_string_handle);
                        }

                        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(l_result_elem->elem.si_info.extended_info),
                                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
                        {
                            printf("GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_POPULARITY_RATING prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_POPULARITY_RATING;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);

                            printf("GSA_PARAM_TYPE_EXHIBITION_TIME prop value 0x%x\n", retrieval_index_temp);

                            ext_param.data.int_value = retrieval_index_temp;
                            ext_param.sources = GSA_SEARCH_SOURCE_SI;
                            ext_param.validity = GSA_PARAMETER_VALID;
                            ext_param.type = GSA_PARAM_TYPE_EXHIBITION_TIME;
                            (void)GSA_PARAMMGR_API_ParameterBagSetParameter(l_result_elem->elem.si_info.extended_info,
                                                                            &ext_param, 1U);
                        }
                        else
                        {
                            printf("Failed to create extended parambag\n");
                        }
                    }
                }
                if(GSA_PLUGIN_STATUS_OK != status)
                {
                    break;
                }
                printf("sankar:- after switch\n");


                sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                             plugin_ctx,
                                             l_result_elem );
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
                }
                else
                {
                    SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                         l_node );
                }
            }
            *pNum_elems = count;
        }
    }

    if(PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE == f_plugin_config.behaviour.offline_search_mode)
    {
        printf("PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE BUT check if time to reply complete\n");
        /* Chech if it the right time to POST the sempahore ??*/
        printf("Plugin1:Value of retrieval_index:%d\n",retrieval_index);
        printf("Plugin1:Value of :f_plugin_config.behaviour.notify_complete_value%d\n",f_plugin_config.behaviour.notify_complete_value);
        if(retrieval_index >= f_plugin_config.behaviour.notify_complete_value)
        {
            printf("Posting the semapore f_plugin_complete_sem\n");
            /*To send complete notification is waiting on the semaphore*/
            (void)sem_post(&f_plugin_complete_sem);
        }
    }
    printf("Plugin1:Value of *pNum_elems:%d\n",*pNum_elems);
    printf("Akshay: GSE_TEST_DummyPlugin_API_RetrieveResults. Exit status = %d\n", status);
    return status;

}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static void GSA_PLUGIN_INT_SetAutocompleteConfig( GSA_PARAMETER_BAG pAutocomplete_criteria ,
                                           DUMMY_PLUGIN_AUTOCOMPLETE_SESSION_SETTING *setting )
{
    GSA_AUTOCOMPLETE_CONFIGURATIONS autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER param;
    param.data.aggr_data.pData      = &autocomplete_config;
    param.data.aggr_data.data_len   = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    param.sources                   = GSA_SEARCH_SOURCE_ALL;
    param.type                      = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param.validity                  = GSA_PARAMETER_INVALID;
    GSA_PARAMMGR_API_ParameterBagGetParameter( pAutocomplete_criteria,
                                               &param,
                                               1 );
    setting->source = (f_plugin_config.capability.search_source);   // And it with the sources for which this is selected later
    return;
}


static GSA_PLUGIN_STATUS GSA_PLUGIN_API_CreateAutoCompleteSession( GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                            GSA_PARAMETER_BAG pAutocomplete_criteria )
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_OUT_OF_RESOURCE;
    int l_index;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *temp_sess_ptr = NULL;
    //GSA_SEARCH_SOURCE sources = 0;

    /* Create a session first */
    temp_sess_ptr = f_autocomplete_session_list.f_session;
    for(l_index = 0; l_index < f_autocomplete_session_list.num_sessions; l_index++)
    {
        if(DUMMY_PLUGIN_STATE_FREE == temp_sess_ptr[l_index].state)
        {
            ret_status = GSA_PLUGIN_STATUS_OK;
            temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
            temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_AC_SESSION_STATE_NOT_RUNNING;
            *pAutocomplete_handle = (GSA_PLUGIN_AUTOCOMPLETE_HANDLE )&(f_autocomplete_session_list.f_session[l_index]);
            temp_sess_ptr = &(f_autocomplete_session_list.f_session[l_index]);
        }
    }
    if(GSA_PLUGIN_STATUS_OK == ret_status)
    {
        /* Not sure what to take from the config!!! */
        GSA_PLUGIN_INT_SetAutocompleteConfig( pAutocomplete_criteria,
                                              &temp_sess_ptr->settings);
    }

    autocomplete_param_bag = pAutocomplete_criteria;
    return ret_status;
}

static GSA_PLUGIN_STATUS GSA_PLUGIN_API_CreateAutoCompleteExSession( GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                            GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                            GSA_PARAMETER_BAG pAutocomplete_criteria )
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_OUT_OF_RESOURCE;
    int l_index;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *temp_sess_ptr = NULL;
    //GSA_SEARCH_SOURCE sources = 0;

    /* Create a session first */
    temp_sess_ptr = f_autocomplete_session_list.f_session;
    for(l_index = 0; l_index < f_autocomplete_session_list.num_sessions; l_index++)
    {
        if(DUMMY_PLUGIN_STATE_FREE == temp_sess_ptr[l_index].state)
        {
            ret_status = GSA_PLUGIN_STATUS_OK;
            temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
            temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_AC_SESSION_STATE_NOT_RUNNING;
            *pAutocomplete_handle = (GSA_PLUGIN_AUTOCOMPLETE_HANDLE )&(f_autocomplete_session_list.f_session[l_index]);
            temp_sess_ptr = &(f_autocomplete_session_list.f_session[l_index]);
        }
    }
    if(GSA_PLUGIN_STATUS_OK == ret_status)
    {
        /* Not sure what to take from the config!!! */
        GSA_PLUGIN_INT_SetAutocompleteConfig( pAutocomplete_criteria,
                                              &temp_sess_ptr->settings);
    }

    autocomplete_param_bag = pAutocomplete_criteria;
    return ret_status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static void GSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                           void* pHandler_param)
{
    GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD *payload =(GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD*) pHandler_param;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    GSA_RESULT_SYSTEM_DLIST l_dlist;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *l_result_elem = NULL;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *l_session = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)payload->autocomplete_handle;
    int l_index;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    char res_str[GSA_MAX_RESULT_NAME_LENGTH]= {0};
    char sys_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
    char next_str[20] = {0};
    SYSTEMSTRING_Handle next_char_handle_1;
    struct timespec abs_time;
    uint32_t buffer_len;

    uint8_t set_data_value = 0U;
    printf("Plugin 1:GSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler\n");

    printf("Plugin 1:Value of payload->num_results_req:%d\n",payload->num_results_req);
    printf("Plugin 1:Value of  payload->autocomplete_handle:%d\n",payload->autocomplete_handle);
    printf("Plugin 1:Value of  payload:0x%x\n",payload);
    printf(" VAlue of str type:%d\n\n",payload->str_type);

   /* Added this condition to take of timeout scenario where any number of results to be notified to app.*/
   if( PLUGIN_AUTO_COMPLETE_API_START_SUCCESS_LESS_RESULTS == f_plugin_config.behaviour.ac_api_behaviour )
    {
        payload->num_results_req = payload->num_results_req - 3U;
    }
    printf("Plugin 1:AFTER  Value of payload->num_results_req:%d\n",payload->num_results_req);
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)&l_dlist, plugin_ctx, payload->num_results_req );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("Plugin 1:SYSTEMUTIL_DLIST_Create failed\n");
    }
    for(l_index= 0; l_index <payload->num_results_req; l_index++)
    {
        /*sleep(f_plugin_config.behaviour.callback_delay_milli_sec);*/
        (void) clock_gettime(CLOCK_REALTIME, &abs_time);
        abs_time.tv_sec += f_plugin_config.behaviour.callback_delay_milli_sec;
        (void)sem_timedwait(&f_plugin_stop_sem, &abs_time);

        if(GSA_PLUGIN_FLAG_STOP == l_session->flag)
        {
            printf("Plugin 1:Falg became GSA_PLUGIN_FLAG_STOP stopping search\n");
            break;
        }
        l_result_elem = GSA_API_GetResultElement(GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

        printf("Plugin 1:\nGSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler Index:%d Memory Address:0x%x\n",l_index,l_result_elem);
#if 1
        if(GSA_STRING_TYPE_PLAIN_STRING == payload->str_type)
        {

           if(NULL == l_result_elem)
           {
               printf("l_result_elem is NULL\n");
           }
           else
           {
               printf("Plugin 1:payload->str_type = %d\n",payload->str_type);
               printf("Plugin 1:payload->Reqd_str:%s\n",payload->reqd_str);
               l_result_elem->result_name.string_type = GSA_STRING_TYPE_PLAIN_STRING;
              l_result_elem->result_name.string.plain_string.pString = (uint8_t *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE,1);
               sprintf( (char *)l_result_elem->result_name.string.plain_string.pString,
                "%s-%d",
                payload->reqd_str,
                l_index);
               l_result_elem->nb_results = 2U;
               l_result_elem->result_name.string.plain_string.string_len =
                       strlen(l_result_elem->result_name.string.plain_string.pString);
                printf("The result string = %s\n",l_result_elem->result_name.string.plain_string.pString);
            }
        }
        else if(GSA_STRING_TYPE_SYSTEM_STRING == payload->str_type)
        {
            l_result_elem->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            //printf("Plugin 1: Value of sys_str: %s  \n",sys_str);
            //strcpy((char *)sys_str, "a");
            buffer_len = 10;
            sys_status = SYSTEMSTRING_GetBytes(payload->Autocomplete_str,
													SYSTEMSTRING_ENCODING_UTF8,
													buffer_len,
													&buffer_len,
													sys_str);

            printf("Plugin 1: Value of payload buffer sys_str: %s  \n",sys_str);
            sprintf((char *)res_str,
                    "%s-%d",
                    sys_str,
                    l_index);

            printf("Plugin 1: Value of Res_str: %s \n",res_str);

            /*create the lang handle*/
            l_result_elem->nb_results = 2U;
            sys_status = SYSTEMLANG_MapIso639("eng",&language);
            if(SYSTEMLANG_STATUS_OK != sys_status)
            {
                printf("SYSTEMLANG_MapIso639 failed in plugin 1\n");
            }

			sys_status = SYSTEMSTRING_Create((uint8_t *)res_str,
											 strlen(res_str),
											 SYSTEMSTRING_ENCODING_UTF8,
											 language,
											 GSA_TEST_TRUE,
											 &system_string_handle);
            l_result_elem->result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;
            l_result_elem->nb_results = 2U;

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("Plugin 1:---------------SYSTEMSTRING_Create failed\n");
                break;
            }
            else
            {
                printf("Plugin 1:systemstring handle created... handle = 0x%X\n",system_string_handle);
            }
        }
        else
        {
            printf("Plugin 1:Invalid string type\n");
        }

#endif
        /* Attrib can be taken from the search config if any set??? */
        l_result_elem->result_attributes = GSA_RESULT_ATTRIB_HD;
        l_result_elem->result_source     = l_session->settings.source;

        sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                     plugin_ctx,
                                     l_result_elem );
		printf("\nPlugin 1:Value of SYS_STATUS SYSTEMUTIL_DLIST_NODECreate:0x%X\n",sys_status);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
		    printf("Plugin 1:SYSTEMUTIL_DLIST_NodeCreate failed\n");
            break;

		}
        else
        {
            printf("Plugin 1:SYSTEMUTIL_DLIST_NodeCreate sucess\n");
        }
        sys_status = SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) l_dlist, l_node );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
		    printf("Plugin 1:SYSTEMUTIL_DLIST_Append failed\n\n");
            break;

		}
        else
        {
            printf("Plugin 1:SYSTEMUTIL_DLIST_Append sucess\n");
        }
    }
        printf("Plugin 1: ---Before NOTIFY----\n");
    /****Addition****/
    if (GSA_PLUGIN_FLAG_STOP != l_session->flag)
    {
        if(GSA_NEXT_CHAR_SUPPORT_REQUIRED == f_plugin_config.behaviour.auto_complete_support)
        {
            strcpy((char *)next_str ,"01234");

            sys_status = SYSTEMSTRING_Create((uint8_t *)next_str,
                                                strlen(next_str),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                language,
                                                GSA_TEST_TRUE,
                                                &next_char_handle_1);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("Plugin 1:GSA_NEXT_CHAR_SUPPORT_REQUIRED SYSTEMSTRING_Create failed\n");
            }
            else
            {
                printf("Plugin 1:GSA_NEXT_CHAR_SUPPORT_REQUIRED\nsystemstring handle created... handle = 0x%X\n",next_char_handle_1);
            }

            payload->autocomplete_notify_result_cb( payload->autocomplete_handle,
                                                GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                                l_dlist,
                                                payload->num_results_req,
                                                next_char_handle_1,
                                                payload->num_results_req,
                                                payload->user_ctxt );

                /* Lock the flag :)*/
            pthread_mutex_lock(&mutex_plugin_1);

            l_session->flag = GSA_PLUGIN_FALG_CANNOT_STOP;
            /*Please done try to stop it of NO USE
                PLUGIN has already replied with START CB :(*/

                /* UNLock the flag :)*/
            pthread_mutex_unlock(&mutex_plugin_1);
        }
        else
        {
            printf("Inside GSA_INVALID_HANDLE GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED\n");
            payload->autocomplete_notify_result_cb( payload->autocomplete_handle,
                                                    GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                                    l_dlist,
                                                    payload->num_results_req,
                                                    GSA_INVALID_HANDLE,
                                                    payload->num_results_req,
                                                    payload->user_ctxt );
                /* Lock the flag :)*/
            pthread_mutex_lock(&mutex_plugin_1);

            l_session->flag = GSA_PLUGIN_FALG_CANNOT_STOP;
            /*Please done try to stop it of NO USE
                PLUGIN has already replied with START CB :(*/

                /* UNLock the flag :)*/
            pthread_mutex_unlock(&mutex_plugin_1);

        }
    }
    printf("Plugin 1: ---After NOTIFY----\n");
    return;
}
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_API_StartAutoCompleteSearch( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                          GSA_STRING_DATA *pAutocomplete_str,
                                                          uint32_t num_results_req,
                                                          GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                          const GSA_PLUGIN_USER_CTX user_ctxt )
{
    uint32_t buffer_len = 0;
    char res_str[GSA_MAX_RESULT_NAME_LENGTH]= {0};
    SYSTEM_STATUS sys_status;
    int l_index;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_OK;
    GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD *payload;
    GSA_DUMMY_PLUGIN_NEW_WORK  work;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *l_session = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)autocomplete_handle;
    char sys_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
    GSA_PARAMETER_BAG param_bag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag;
    GSA_PARAMETER_BAG_PARAMETER param_bag1;
    GSA_SEARCH_CONFIGURATIONS l_search_config;
    GSA_API_STATUS status = GSA_API_STATUS_INVALID_PARAM;
    l_session->flag = GSA_PLUGIN_FLAG_CONTINUE;

    l_session->flag = GSA_PLUGIN_FLAG_CONTINUE;

    printf("Plugin 1:Changed the flag to GSA_PLUGIN_FLAG_CONTINUE\n");

    printf("Plugin 1:Value of pAutocomplete_str:%d\n\n",pAutocomplete_str->string_type);
    payload = (GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD*)malloc(sizeof(GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD));

    payload->autocomplete_handle           = autocomplete_handle;
    payload->autocomplete_notify_result_cb = autocomplete_notify_result_cb;
    payload->num_results_req               = num_results_req;
    //payload->pAutocomplete_str             = pAutocomplete_str;
    payload->user_ctxt                     = user_ctxt;
    payload->str_type					   = pAutocomplete_str->string_type;


    if(GSA_STRING_TYPE_PLAIN_STRING == payload->str_type)
    {

        printf("Plugin 1:payload->pAutocomplete_str->string.plain_string.pString:%s\n\n",
        pAutocomplete_str->string.plain_string.pString);

        strcpy((char *)payload->reqd_str,(char *)pAutocomplete_str->string.plain_string.pString);
    }
    else if (GSA_STRING_TYPE_SYSTEM_STRING == payload->str_type)
    {
        /*ADD*/
        payload->Autocomplete_str = pAutocomplete_str->string.system_string;
        payload->sys_handle= pAutocomplete_str->string.system_string;
    }
    for(l_index= 0; l_index <payload->num_results_req; l_index++)
    {
        buffer_len = 10;
        sys_status = SYSTEMSTRING_GetBytes(payload->Autocomplete_str,
        												SYSTEMSTRING_ENCODING_UTF8,
        												buffer_len,
        												&buffer_len,
        												sys_str);

        printf("Plugin 1: Value of payload buffer sys_str: %s  \n",sys_str);
        sprintf((char *)res_str,
                    "%s-%d",
                    sys_str,
                    l_index);

        printf("Plugin 1: Value of Res_str: %s \n",res_str);
    }

        param_bag1.type     = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag1.validity = GSA_PARAMETER_INVALID;
        param_bag1.sources  = GSA_SEARCH_SOURCE_SI;
        param_bag1.data.aggr_data.pData    = &l_search_config;
        param_bag1.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);


        status = GSA_PARAMMGR_API_ParameterBagGetParameter(autocomplete_param_bag,
                                                           &param_bag1,
                                                           1 );

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          autocomplete_handle,
                                          GSA_OPERATION_TYPE_AUTOCOMPLETE,
                                          &param_bag_handle);

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
        }

        param_bag.type     = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag.sources  = GSA_SEARCH_SOURCE_SI;
        param_bag.data.aggr_data.pData    = &l_search_config;
        param_bag.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        status = GSA_PARAMMGR_API_ParameterBagGetParameter(param_bag_handle,
                                                   &param_bag,
                                                    1 );
        do
        {
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag = 0;
            break;
        }

         if(param_bag.validity == GSA_PARAMETER_VALID )
        {
             printf("\n valid  \n");
        }
        else
        {
            printf("\n not valid \n");
            param_bag_flag = 0;
            break;
        }
        }while(0);

       status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          autocomplete_handle,
                                          GSA_OPERATION_TYPE_UNDEF,
                                          &param_bag_handle);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag1 = 0;
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                          autocomplete_handle,
                                          GSA_OPERATION_TYPE_UNDEF,
                                          NULL);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag2 = 0;
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(5763046,
                                          autocomplete_handle,
                                          GSA_OPERATION_TYPE_UNDEF,
                                          NULL);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag3 = 0;
        }

    printf("Plugin 1: Value of  payload->user_ctxt:%d\n\n", payload->user_ctxt);

    printf("Plugin 1: Value of  payload->autocomplete_handle:%d\n\n",payload->autocomplete_handle);

    printf("Plugin 1: Value of  payload:0x%x\n\n",payload);
    printf("Plugin 1: Value of  reqd_str:%s\n\n",payload->reqd_str);
    work.handler        = GSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler;
    work.pHandler_param = payload;
    work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_AUTOCOMPLETE;
    printf("Plugin 1:Value of payload->pAutocomplete_str->Type:%d\n\n",pAutocomplete_str->string_type);

    GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
    return ret_status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
#if 1
static void GSA_INT_DUMMY_PLUGIN_1_StopAutocompleteHandler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                    void* pHandler_param)
{
    GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD *payload = pHandler_param;
    GSA_PLUGIN_SEARCH_STATUS                    plugin_ret_status = GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED;

    printf("Plugin 1:GSA_INT_DUMMY_PLUGIN_1_StopAutocompleteHandler\n");

    if( PLUGIN_AUTO_COMPLETE_API_STOP_FAILED == f_plugin_config.behaviour.ac_api_behaviour)
    {
        plugin_ret_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
    }

    payload->ac_stop_notify_cb( payload->autocomplete_handle,
                                plugin_ret_status,
                                payload->user_ctx );
    return;
}
#endif
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_API_StopAutoCompleteSearch( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                         GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                         GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *l_session;
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD *payload;

    l_session       = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)autocomplete_handle;
    /* Lock the flag :)*/
    pthread_mutex_lock(&mutex_plugin_1);
    if( l_session->flag != GSA_PLUGIN_FALG_CANNOT_STOP)
    {
        ret_status = GSA_PLUGIN_STATUS_OK;
        l_session->flag = GSA_PLUGIN_FLAG_STOP;
        printf("Plugin 1:Flag changed to GSA_PLUGIN_FLAG_STOP\n ");
        /* UNLock the flag :)*/
        pthread_mutex_unlock(&mutex_plugin_1);

        payload = malloc(sizeof(GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD));
        payload->ac_stop_notify_cb = ac_stop_notify_cb;
        payload->autocomplete_handle = autocomplete_handle;
        payload->user_ctx = user_ctx;

        work.handler        = GSA_INT_DUMMY_PLUGIN_1_StopAutocompleteHandler;
        work.pHandler_param = payload;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_AUTOCOMPLETE;

        GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);

    /*Please specify who is waiting on the semaphore*/
        (void)sem_post(&f_plugin_stop_sem);
    }
    else
    {
        /* Plugin can not stop.... Will return API failure*/
        /* UNLock the flag :)*/
        pthread_mutex_unlock(&mutex_plugin_1);
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_API_CloseAutoCompleteSearch(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *l_session = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)autocomplete_handle;
    l_session->flag  = GSA_PLUGIN_FLAG_CONTINUE;
    l_session->state = DUMMY_PLUGIN_STATE_FREE;
    return GSA_PLUGIN_STATUS_OK;
}
/****************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_GetCapabilty( GSA_PARAM_TYPE type,
                                                 GSA_SEARCH_SOURCE *source )
{
    int l_index;

    *source = 0;

	printf("KRC :: GSA_PLUGIN_1_GetCapabilty : Num of cri = %d\n", f_plugin_config.capability.num_criteria_supported);

    for( l_index = 0;
         l_index < f_plugin_config.capability.num_criteria_supported;
         l_index++ )
    {
        if(f_plugin_config.capability.criteria_supported[l_index].type == type)
        {
            *source = f_plugin_config.capability.criteria_supported[l_index].source_mask;
            break;
        }
    }
    return GSA_PLUGIN_STATUS_OK;
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_TEST_Plugin_1_PrepareMemory(void)
{
GSA_BASIC_STATUS status = GSA_STATUS_OK;
uint32_t error = 0U;
SYSTEMCONFIG_HANDLE config_handle;
//SYSTEM_STATUS apiStatus;


/* Memory pool details */
char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
uint32_t poolNameLen = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
uint32_t poolFlags = 0U;
uint32_t systemutil_ExtraMemory = 0U;

/* Read all the values I need from the config file first... */
if (SYSTEMCONFIG_OpenFile("gsa_test.cfg", &config_handle) != SYSTEMCONFIG_STATUS_OK)
{
    printf("Inside SYSTEMCONFIG_OpenFile\n");
    status = GSA_STATUS_NOT_OK;
}
else
{
    /* --- Memory pool stuff --- */

    /* What's my memory pool? */
    if (SYSTEMCONFIG_GetStringValue(config_handle, "memory_pool", "pool_name", &poolNameLen, poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        printf("Inside SYSTEMCONFIG_GetStringValue\n");
        status = GSA_STATUS_NOT_OK;
        error |= 1U;
    }

    /* And do we need any memory pool flags? */
    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "pool_flags", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        printf("Inside SYSTEMCONFIG_GetIntegerValue\n");
        status = GSA_STATUS_NOT_OK;
        error |= 2U;
    }

    /* Extra memory for systemutil thread */

    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "systemutil_extramemory", &systemutil_ExtraMemory) != SYSTEMCONFIG_STATUS_OK)
    {
        printf("Inside SYSTEMCONFIG_GetIntegerValue\n");
        status = GSA_STATUS_NOT_OK;
        error |= 1024U;
    }

    /* --- Close up... --- */
    /* We're done here - Close up the file */
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
    {
        printf("Inside SYSTEMCONFIG_CloseFile\n");
        status = GSA_STATUS_NOT_OK;
    }

    if (status != GSA_STATUS_OK)
    {
        printf("Inside GSA_STATUS_OK\n");
        if (error != 0U)
        {
        }
        status = GSA_STATUS_NOT_OK;
    }
}

if (status != GSA_STATUS_OK)
{
}
else
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;

/*Copy the pool name*/
    strcpy(poolName,"gsa_test_1");

    memman_status = MEMMAN_API_MemoryPoolCreateP(&f_p_gsa_test_mem_pool_handle_plugin_1,
                                                 poolName,
                                                 poolFlags,
                                                 NULL,
                                                 systemutil_ExtraMemory,
                                                 (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                 0U);

    if ((memman_status != MEMMAN_API_STATUS_OK) &&
        (memman_status != MEMMAN_API_STATUS_POOL_EXISTS))
    {
        printf("Inside MEMMAN_API_STATUS_OK OR MEMMAN_API_STATUS_POOL_EXISTS\n");
        status = GSA_STATUS_NOT_OK;
    }
    else
    {
        printf("MEMMAN_API_MemoryPoolCreateP Succesfull in Plugin_1\n");
    }
}
return status;
}

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_CreateTask(void)
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    SYSTEM_STATUS    sys_status;

	static char data[10] = "thread";
    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<GSA_DUMMY_PLUGIN_1_CreateTask>\n",
              "Entry" ));



    do
    {
        sys_status = SYSTEMUTIL_CTX_ContextCreate(&plugin_ctx,
                                                      GSA_TEST_Plugin_1_thread_Malloc,
                                                      GSA_TEST_Plugin_1_thread_Free,
                                                      GSA_TEST_Plugin_Thread_PrintMsg,
                                                      GSA_TEST_Plugin_Thread_PrintError);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            printf("GSA_DUMMY_PLUGIN_1_CreateTask>  failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                &f_gsa_dummy_plugin_task_handle,
                                                                "gsa_test.cfg",
                                                        "GSA_DUMMY_PLUGIN_THREAD");

        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_DUMMY_PLUGIN_1_CreateTask",
                      "SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed with status = %d\n Priority = %d", sys_status, GSA_DUMMY_PLUGIN_TASK_PRIORITY ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
#if 0
        sys_status = SYSTEMUTIL_THR_SetStack( &f_gsa_dummy_plugin_task_handle,
                                              GSA_DUMMY_PLUGIN_STASK_STACK_SIZE,
                                              (void*)GSADummyPLuginStack );
        if( SYSTEMUTIL_STATUS_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Create_GSA_Task",
                      "SetStack Failed with status = %d", sys_status ));
            break;
        }
 #endif

         if (SYSTEMUTIL_THR_SetDetachState(&f_gsa_dummy_plugin_task_handle,
                                         SYSTEMUTIL_THR_STATE_JOINABLE) != SYSTEMUTIL_STATUS_OK)
         {
                printf("Errror in Joinable state\n");
         }

        sys_status = SYSTEMUTIL_THR_Create( &f_gsa_dummy_plugin_task_handle,
                                            "GSA_DUMMY_PLUGIN_THREAD",
                                            GSA_DUMMY_PLUGIN_Task,
                                            (void*)data,
                                            plugin_ctx );

        if( SYSTEMUTIL_STATUS_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_DUMMY_PLUGIN_1_CreateTask",
                      "Creating GSA Task failed. Status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }


    }while(0);

    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "</GSA_DUMMY_PLUGIN_1_CreateTask>\n",
              "[Exit_status] Status = %d", status));
    return status;
}

/*--------------------------------------------------------------------------------*/
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Task(void)
{
    SYSTEM_STATUS sys_staus;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;

    printf("Inside GSA_DUMMY_PLUGIN_1_Destroy_Task\n");

    sys_staus = SYSTEMUTIL_CTX_ContextDestroy(plugin_ctx);
    if(SYSTEMUTIL_STATUS_OK != sys_staus)
    {
        printf("SYSTEMUTIL_CTX_ContextDestroy  failed status = 0x%x\n",sys_staus);
        plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    }

    return plugin_status;
}
/*=-------------------------------------------------------------------------------*/


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void* GSA_DUMMY_PLUGIN_Task(void *pdata)
{
    //GSA_BASIC_STATUS status;
    SYSTEM_STATUS sys_status;
    uint32_t payloadsize;
    uint32_t msg_event;
    GSA_DUMMY_PLUGIN_NEW_WORK payload;


    printf("GSA_DUMMY_PLUGIN_Task : Dumy plugin got created\n");

    for (;;)
    {
        sys_status = SYSTEMITC_API_PendEvent( &f_gsa_dummytask_ev_queue,
                                                              -1 );
        if(SYSTEMITC_OK != sys_status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_DUMMY_PLUGIN_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", sys_status ));
           // sleep(2);
            continue;
        }
        payloadsize = sizeof(GSA_DUMMY_PLUGIN_NEW_WORK);
        sys_status = SYSTEMITC_API_ReadEvent( &f_gsa_dummytask_ev_queue,
                                              &msg_event,
                                              &payload,
                                              &payloadsize );
        if ( SYSTEMITC_OK == sys_status )
        {
                if(GSA_TEST_EV_STOP_THREAD == msg_event)
                {
                    printf("Got sg to stop the thread\n");
                    break;
                }
                printf("GSA_DUMMY_PLUGIN_Task-> Event = %d\n",msg_event);
                payload.handler( payload.type,
                                 payload.pHandler_param );
        }
        else
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_DUMMY_PLUGIN_Task",
                      "SYSTEMITC_API_ReadEvent. sys_status = 0x%X", sys_status));
        }
    }
	sem_post(&f_plugin_stop_sem);

    printf("Plugin1_ taksk comong out.......\n");
	return 0;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_CreateQueue(void)
{
    SYSTEM_STATUS sys_status;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;

    do
    {
        sys_status = SYSTEMITC_API_Init();
        if( SYSTEMITC_OK != sys_status )
        {

            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Create_GSA_Queue",
                      "SYSTEMITC_Init Failed. sys_status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

        sys_status = SYSTEMITC_API_CreateEventQueue(&f_gsa_dummytask_ev_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Create_GSA_Queue",
                      "SYSTEMITC_API_CreateEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
    }while(0);
    return status;
}
/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Queue(void)
{
    SYSTEM_STATUS sys_status;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;

    do
    {
        sys_status = SYSTEMITC_API_DeleteEventQueue(&f_gsa_dummytask_ev_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Create_GSA_Queue",
                      "SYSTEMITC_API_DeleteEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

        sys_status = SYSTEMITC_API_Term();
        if( SYSTEMITC_OK != sys_status )
        {

            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Delete_GSA_Queue",
                      "SYSTEMITC_API_Term Failed. sys_status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(0);
    return status;
}


static void GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                        void* pHandler_param )

{

    GSA_DUMMY_PLUGIN_START_QUERY_PAYLOAD *l_payload = pHandler_param;
    DUMMY_PLUGIN_SESSION *l_session = NULL;
    int l_index;
    int loop_limit;
    uint32_t                                param_index;
    GSA_PLUGIN_PARAM_VALUE_MAP             *pParam_map_list;



    l_session = l_payload->session;
    printf("\nValue of number of param:%d\n",l_session->nb_param);

    pParam_map_list = malloc(l_session->nb_param * sizeof( GSA_PLUGIN_PARAM_VALUE_MAP));
    for( param_index = 0 ;param_index < l_session->nb_param; param_index++)
    {
        pParam_map_list[param_index].nb_values = query_values_1[param_index];
        pParam_map_list[param_index].param     = l_session->pParamlist[param_index];
        printf("Value of pParam_map_list[param_index].nb_values :%d\n",pParam_map_list[param_index].nb_values);
        printf("Value of pParam_map_list[param_index].param :%d\n ",pParam_map_list[param_index].param );
    }
#if 1
    if(GSA_PLUGIN_FLAG_CONTINUE == l_session->flag)
#endif
    {
       /*give_final_callback*/
         switch(f_plugin_config.behaviour.api_behaviour)
            {
                case PLUGIN_BEHAVIOUR_FAIL_SEARCH:
                     l_session->total_results = 0;
                     printf("FAILED GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler session address = %d\n ",l_payload->session);

                      (void)l_payload->start_query_notify_cb( (GSA_PLUGIN_PARAM_QUERY_HANDLE )l_payload->session,
                                                            GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                                            pParam_map_list,
                                                            l_session->nb_param,
                                                            l_payload->user_cntx);
                break;

                case PLUGIN_BEHAVIOUR_PASS_SEARCH:
                    l_session->total_results = /*(l_session->result_query_set.num_query_results);*/10; /*sankar has to change*/

                    printf("PASS: GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler l_session->total_results  = %d\n ",l_session->total_results);

                     if( PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE== f_plugin_config.behaviour.partial_thr_support )
                    {
                            f_plugin_config.behaviour.api_behaviour  = PLUGIN_BEHAVIOUR_FAIL_SEARCH;
                            printf("[PLUGIN 1] Now Setting behaviour to FAIL: because we want to return fail from the retrive fucntion\n ");
                    }

                    printf("GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler session address = %d\n ",l_payload->session);
                    (void)l_payload->start_query_notify_cb( (GSA_PLUGIN_PARAM_QUERY_HANDLE )l_payload->session,
                                                            GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                                            pParam_map_list,
                                                            l_session->nb_param,
                                                            l_payload->user_cntx);
                break;

                  case PLUGIN_BEHAVIOUR_PARTIAL_SEARCH:
                 l_session->total_results = (l_session->result_set.num_data_element);
                    printf("partial: GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler l_session->total_results  = %d\n ",l_session->total_results);


                    printf("GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler session address = %d\n ",l_payload->session);
                    (void)l_payload->start_query_notify_cb( (GSA_PLUGIN_PARAM_QUERY_HANDLE )l_payload->session,
                                                            GSA_PLUGIN_SEARCH_STATUS_PARTIAL,
                                                            pParam_map_list,
                                                            l_session->nb_param,
                                                            l_payload->user_cntx);

                default:
                        printf("Not handle Api behaviour");
            }
    }
}


/**********************************************************************************/
GSA_PLUGIN_STATUS GSA_PLUGIN_1_START_Param_Query(GSA_PLUGIN_PARAM_QUERY_HANDLE *pPlugin_query_handle,
                                                                GSA_PARAMETER_BAG query_bag,
                                                                GSA_PARAM_TYPE *pParam_list,
                                                                uint32_t nb_params,
                                                                uint32_t max_results,
                                                                GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN start_query_notify_cb,
                                                                GSA_PLUGIN_USER_CTX user_ctx)
{
    int                                    l_index;
    GSA_DUMMY_PLUGIN_NEW_WORK              work;
    GSA_DUMMY_PLUGIN_START_QUERY_PAYLOAD  *l_payload;
    DUMMY_PLUGIN_SESSION                  *temp_sess_ptr = NULL;
    GSA_PARAMETER_BAG param_bag_handle;
    GSA_PARAMETER_BAG_PARAMETER param_bag;
    GSA_PARAMETER_BAG_PARAMETER param_bag1;
    GSA_API_STATUS status = GSA_API_STATUS_INVALID_PARAM;


    printf("Inside the function:GSA_PLUGIN_1_START_Param_Query\n");

    temp_sess_ptr = f_search_session_list.f_session;

    for( l_index = 0; l_index < f_search_session_list.num_sessions; l_index++ )
    {
        if(temp_sess_ptr[l_index].state == DUMMY_PLUGIN_STATE_FREE )
        {
           temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
           temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_SESSION_STATE_RUNNING;
           *pPlugin_query_handle = (GSA_PLUGIN_PARAM_QUERY_HANDLE)&(f_search_session_list.f_session[l_index]);
           temp_sess_ptr = &(f_search_session_list.f_session[l_index]);
           temp_sess_ptr->total_results = 0U;
           break;
        }
    }
#if 1



    printf("Plugin ID1:\tBefore calling GSA_TEST_GetPluginData_Query\n");
    printf("Value of pParam_list:%d\n",pParam_list[0]);
    GSA_TEST_GetPluginData_Query(pParam_list[0],
                         f_plugin_config.plugin_id,
                         &(temp_sess_ptr->result_query_set));

    if((pParam_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(pParam_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
    {
        printf("Plugin 1:InsideGSA_TEST_GetPluginData_Query_INT\n");
        printf("Plugin 1:Number of result elements : %d\n",temp_sess_ptr->result_query_set.num_query_results);

    }

    else if(( pParam_list[0] > GSA_PARAM_TYPE_STRING_INVLAID_LOW) && (pParam_list[0] < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))

    {
        printf("Plugin 1:InsideGSA_TEST_GetPluginData_Query_STR\n");
        printf("Plugin 1:Number of result elements : %d\n",temp_sess_ptr->result_query_set.num_query_results);

    }
    else if(( pParam_list[0] > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) && (pParam_list[0] < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))

    {
        printf("Plugin 1:InsideGSA_TEST_GetPluginData_Query_STR : AGGREGATE\n");
        printf("Plugin 1:Number of result elements : %d\n",temp_sess_ptr->result_query_set.num_query_results);

    }

#endif
    param_bag1.type             = GSA_PARAM_TYPE_GENRE;
    param_bag1.validity         = GSA_PARAMETER_VALID;
    param_bag1.data.int_value   = 5U;
    param_bag1.sources          = GSA_SEARCH_SOURCE_ALL;

        GSA_PARAMMGR_API_ParameterBagGetParameter(query_bag,
                                              &param_bag1,
                                              1 );

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      *pPlugin_query_handle,
                                      GSA_OPERATION_TYPE_QUERY_PARAMETER,
                                      &param_bag_handle);

        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
        }

        param_bag.type = GSA_PARAM_TYPE_GENRE;
        param_bag.sources  = GSA_SEARCH_SOURCE_ALL;
        status = GSA_PARAMMGR_API_ParameterBagGetParameter(param_bag_handle,
                                                   &param_bag,
                                                    1 );
        do
        {
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag  \n");
        }
        else
        {
            printf("\n Parameter Bag  not found \n");
            param_bag_flag = 0;
            break;
        }

         if(param_bag.validity == GSA_PARAMETER_VALID )
        {
             printf("\n valid  \n");
        }
        else
        {
            printf("\n not valid \n");
            param_bag_flag = 0;
            break;
        }

        if(param_bag1.data.int_value == param_bag.data.int_value)
        {
             printf("\n values are same  \n");
        }
        else
        {
            printf("\n values are not same \n");
            param_bag_flag = 0;
            break;
        }
       } while(0);

       status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      *pPlugin_query_handle,
                                      GSA_OPERATION_TYPE_UNDEF,
                                      &param_bag_handle);
         if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle1 \n");
        }
        else
        {
            printf("\n Parameter Bag Handle1 not found \n");
            param_bag_flag1 = 0;
        }

        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      *pPlugin_query_handle,
                                      GSA_OPERATION_TYPE_UNDEF,
                                      NULL);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle2 \n");
        }
        else
        {
            printf("\n Parameter Bag Handle2 not found \n");
            param_bag_flag2 = 0;
        }
        status = GSA_PLUGINMGR_API_GetParameterBagHandle(f_plugin1_handle,
                                      9534568,
                                      GSA_OPERATION_TYPE_UNDEF,
                                      NULL);
        if(status == GSA_API_STATUS_OK)
        {
             printf("\n Got Parameter Bag Handle \n");
        }
        else
        {
            printf("\n Parameter Bag Handle not found \n");
            param_bag_flag3 = 0;
        }
    l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_START_QUERY_PAYLOAD));
    l_payload->session               = (DUMMY_PLUGIN_SESSION *)*pPlugin_query_handle;
    l_payload->session->nb_param     = nb_params;
    l_payload->session->pParamlist = malloc(nb_params * sizeof(GSA_PARAM_TYPE));
    for(l_index = 0;l_index < nb_params ; l_index ++)
    {
        l_payload->session->pParamlist[l_index] = pParam_list[l_index];
    }
    l_payload->session->num_type_param_values = temp_sess_ptr->result_query_set.num_query_results;
    l_payload->start_query_notify_cb = start_query_notify_cb;
    l_payload->user_cntx             = user_ctx;

    /* Put data into your session */
    work.handler        = GSA_INT_DUMMY_PLUGIN_1_Start_Query_Handler;
    work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_QUERY;
    work.pHandler_param = (void*)l_payload;

    GSA_PLUGIN_1_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);


    printf("GSA_PLUGIN_1_START_Param_Query : Exit\n");

    return GSA_PLUGIN_STATUS_OK;

}
GSA_PLUGIN_STATUS GSA_PLUGIN_1_RETRIEVE_Param_Query(GSA_PLUGIN_PARAM_QUERY_HANDLE plugin_query_handle,
                                                                             GSA_PARAM_TYPE param_type,
                                                                     uint32_t* pNum_values,
                                                                     GSA_RESULT_SYSTEM_DLIST *p_Output_param_values_list,
                                                                     GSA_SORT_ORDER *pSort_order)
{

    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session = (DUMMY_PLUGIN_SESSION  *)plugin_query_handle;
    GSA_RESULT_PARAM_VALUE *l_result_elem_query = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;

    printf("Plugin1: Inside GSA_PLUGIN_1_RETRIEVE_Param_Query\n");

    if(f_plugin_config.behaviour.api_behaviour  == PLUGIN_BEHAVIOUR_FAIL_SEARCH)
    {
        printf("GSA_PLUGIN_1_RETRIEVE_Param_Query: PLUGIN_STATUS_NOT_OK\n");
        return GSA_PLUGIN_STATUS_NOT_OK;
    }

        /*Create the systemlang_handle*/
    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }

    printf("Plugin1:GSA_PLUGIN_1_RETRIEVE_Param_Query = Number of results to retreave = %d\n",*pNum_values);
    printf("Plugin1: Address of query_handle:ox%X\n",plugin_query_handle);

    printf("Going to create list\n");
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)p_Output_param_values_list,
                             plugin_ctx,
                             (SYSTEMUTIL_DLIST_Count_t)*pNum_values );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Create failed\n");
    }

    if(plugin_query_handle != 0U)
    {
        printf("Plugin handle not Zero\n");
        printf("Going to set Sort order as GSA_SORT_ORDER_ASCENDING\n");
        *pSort_order = GSA_SORT_ORDER_ASCENDING;
        printf("Value of pSort_order: %d\n",*pSort_order);
    }
    else
    {
        printf("Error: plugin_query_handle is ZERO\n");
    }


    for(l_index = 0U;l_index < *pNum_values;l_index++)
    {
         l_result_elem_query = (GSA_RESULT_PARAM_VALUE*)GSA_API_GetResultElement(GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);

        if(!l_result_elem_query)
        {
            printf("mem allocation failed\n");
            status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            printf("memmory allocated for result element in Plugin 1 address = 0x%x\n",l_result_elem_query);
        }

        if(*pNum_values > l_session->result_query_set.num_query_results)
        {
            printf("Num of values req are less than values present in l_session\n");
            break;
        }


        l_session->result_query_set.param = param_type;
        printf("Plugin1:Value of l_session->result_query_set.param:%d\n\n",l_session->result_query_set.param);
        if((l_session->result_query_set.param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
            (l_session->result_query_set.param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
    {
            printf("Inside GSA_PARAM_TYPE_STRING\n");
            printf("Plugin1:Value of str: %s\n",l_session->result_query_set.data_element_query[l_index].str);
            l_result_elem_query->param = l_session->result_query_set.param;
            l_result_elem_query->data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            l_result_elem_query->source_mask = GSA_SEARCH_SOURCE_SI;

            sys_status = SYSTEMSTRING_Create((uint8_t *)l_session->result_query_set.data_element_query[l_index].str,
                                         strlen(l_session->result_query_set.data_element_query[l_index].str),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         language,
                                         GSA_TEST_TRUE,
                                         &system_string_handle);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    printf("Plugin 1:SYSTEMSTRING_Create Hanlde Failed\n");
                }
                else
                {
                    printf("Plugin 1:systemstring handle created... handle = 0x%X\n",system_string_handle);
                }
            l_result_elem_query->data.string_data.string.system_string = system_string_handle;
        }
        else if((l_session->result_query_set.param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)
                &&(l_session->result_query_set.param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
        {
            printf("Inside GSA_PARAM_TYPE_INTEGER\n");
            printf("Plugin1:Value of int:%d\n",l_session->result_query_set.data_element_query[l_index].int_value);
            l_result_elem_query->param = l_session->result_query_set.param;
            l_result_elem_query->nb_results = 12U;
            l_result_elem_query->data.int_value = l_session->result_query_set.data_element_query[l_index].int_value;
            l_result_elem_query->source_mask = GSA_SEARCH_SOURCE_SI;
            printf("\n int value is %d ",l_result_elem_query->data.int_value);
        }
        else if((l_session->result_query_set.param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW)
                &&(l_session->result_query_set.param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
        {
            uint8_t                     locator_string[10] = "test";

            printf("Inside GSA_PARAM_TYPE_AGGREGATE\n");

            l_result_elem_query->param = l_session->result_query_set.param;
            l_result_elem_query->nb_results = 12U;
            l_result_elem_query->source_mask = GSA_SEARCH_SOURCE_SI;
            if(PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE == f_plugin_config.behaviour.partial_thr_support)
            {
                static count =0;
                l_result_elem_query->sort_key =  count + f_plugin_config.plugin_id;
                count++;
            }
            l_result_elem_query->data.int_value =  l_session->result_query_set.data_element_query[l_index].int_value;
            l_result_elem_query->data.aggr_data.pData =  GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_SERIALIZED_LOCATOR,sizeof(locator_string));
           l_result_elem_query->data.aggr_data.data_len = sizeof(locator_string);
            memcpy(l_result_elem_query->data.aggr_data.pData,locator_string,sizeof(locator_string));

            printf("\n int value is %d    result element:%d  aggre data len:%d sort key :%d\n ", l_result_elem_query->data.aggr_data.pData, l_session->result_query_set.data_element_query[l_index].int_value, l_result_elem_query->data.aggr_data.data_len, l_result_elem_query->sort_key);
        }

        else
        {
            printf("Error: Undefined PARAM TYPE\n");
        }
        sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                     plugin_ctx,
                                     l_result_elem_query );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
        }
        else
        {
            SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *p_Output_param_values_list,
                                             l_node );
        }
    }
#if 0
    if(f_plugin_config.behaviour.api_behaviour == PLUGIN_BEHAVIOUR_FAIL_SEARCH)
    {
        *p_Output_param_values_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }
#endif
    final_nb_results = final_nb_results + l_result_elem_query->nb_results;
    printf("\n final_nb_results are %d ",final_nb_results);

    return GSA_PLUGIN_STATUS_OK;
}

/*______________________________________________________________________________________*/

GSA_PLUGIN_STATUS GSA_PLUGIN_1_CLOSE_Param_Query(GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle)
{

    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION *session = (DUMMY_PLUGIN_SESSION *)query_handle;

    if( DUMMY_PLUGIN_STATE_ALLOCATED == session->state )
    {
        session->state = DUMMY_PLUGIN_STATE_FREE;
    }
    return status;
}

/*-----------------------------------------------------------------------------------------*/

#if 0
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Queue(void)
{
    SYSTEM_STATUS sys_Status;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;

    printf("Inside GSA_DUMMY_PLUGIN_1_Destroy_Queue");
    sys_Status = SYSTEMITC_API_DeleteEventQueue(&f_gsa_dummytask_ev_queue);

    if(SYSTEMITC_OK != sys_Status)
    {
        printf("SYSTEMITC_API_DeleteEventQueue failed\n");
        plugin_status= GSA_PLUGIN_STATUS_NOT_OK;
    }
    return plugin_status;
}

#endif
/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGIN_1_PostNewWork( GSA_DUMMY_PLUGIN_NEW_WORK *new_work, uint32_t event )
{
    SYSTEM_STATUS sys_status;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;


    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<GSA_PLUGIN_1_PostNewWork>\n",
              "Entry." ));
    printf("Event= %d\n",event);
    if( NULL != new_work )
    {
        GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                  GSA_INS_FILE_LINE,
                  "GSA_PLUGIN_1_PostNewWork",
                  "Work_type = %d", new_work->type ));

        sys_status = SYSTEMITC_API_PostEvent( &f_gsa_dummytask_ev_queue,
                                              event,
                                              new_work,
                                              sizeof(GSA_DUMMY_PLUGIN_NEW_WORK) );
        if( SYSTEMITC_OK == sys_status)
        {
            status = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_TASK_PostNewWork",
                      "SYSTEMITC_API_PostEvent Failed with sys_status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }
    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "</GSA_TASK_PostNewWork>\n",
              "[Exit_Status]status = %d.", status));
    return status;
}


/******************************************************************************
*
*  Function Name : GSA_DUMMY_PLUGIN_1_Register_Handler
*
******************************************************************************/
/*!
  \brief This API Used to register the plugin with GSA.


  \param[in]
  \return
  \return
*/
static void GSA_DUMMY_PLUGIN_1_Register_Handler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param)
{
    GSA_PLUGIN_CLASS l_plugin_class;
    GSA_PLUGIN_HANDLE l_plugin_handle;
    //GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS status;

    printf("Inside GSA_DUMMY_PLUGIN_1_Register_Handler\n");

    l_plugin_class.xCriteria_validationInterface = GSA_PLUGIN_1_API_ValidateCriteeria;
    l_plugin_class.xSearchStartInterface         = GSA_PLUGIN_1_API_Start_search;
    l_plugin_class.xStopSearchInterface          = GSA_PLUGIN_1_API_Stop_search;
    l_plugin_class.xCloseSearchInterface         = GSA_PLUGIN_1_API_Close_search;
    l_plugin_class.xRetrieveResultsInterface     = GSA_PLUGIN_1_API_RetreveResults;
     l_plugin_class.xRetrieveResultsAsyncInterface= GSA_PLUGIN_1_API_RetreveResultsAsync;
#if 1
    l_plugin_class.xStartParameterQuery          = GSA_PLUGIN_1_START_Param_Query;
    l_plugin_class.xRetreiveParamValue           = GSA_PLUGIN_1_RETRIEVE_Param_Query;
    l_plugin_class.xCloseParamQuery              = GSA_PLUGIN_1_CLOSE_Param_Query;
#endif
    l_plugin_class.xCreateAutoCompleteSession    = GSA_PLUGIN_API_CreateAutoCompleteSession;
    l_plugin_class.xAutoCompleteStartInterface   = GSA_PLUGIN_API_StartAutoCompleteSearch;
    l_plugin_class.xAutoCompleteStopInterface    = GSA_PLUGIN_API_StopAutoCompleteSearch;
    l_plugin_class.xDestroyAutoCompleteSession   = GSA_PLUGIN_API_CloseAutoCompleteSearch;

    l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source;
    l_plugin_class.plugin_capability.source_ordering_capability = f_plugin_config.capability.sourceOrdering;
    l_plugin_class.plugin_capability.source_flags = (GSA_PLUGIN_SOURCE_FLAGS_SERVER_AGGREGATION | GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER);

    printf("Plugin 1 Search source going to register with GSA = 0x%x\n",
        l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source);

    status = GSA_PLUGINMGR_API_Register( &l_plugin_class,
                                &f_plugin1_handle );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PLUGINMGR_API_Register failed\n");

    }

    return;
}

static void GSA_DUMMY_PLUGIN_1_Register_HandlerEx( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param)
{
    GSA_PLUGIN_CLASS l_plugin_class;
    GSA_PLUGIN_HANDLE l_plugin_handle;
    //GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS status;

    printf("\n*** Inside GSA_DUMMY_PLUGIN_1_Register_HandlerEx: Entry\n");

    l_plugin_class.xCriteria_validationInterface = NULL;
    l_plugin_class.xCriteriaValidationExInterface = GSA_PLUGIN_1_API_ValidationExCriteeria;
    l_plugin_class.xSearchStartInterface         = NULL;
    l_plugin_class.xSearchStartExInterface      = GSA_PLUGIN_1_API_StartEx_search;
    l_plugin_class.xStopSearchInterface          = GSA_PLUGIN_1_API_Stop_search;
    l_plugin_class.xCloseSearchInterface         = GSA_PLUGIN_1_API_Close_search;
    l_plugin_class.xRetrieveResultsInterface     = GSA_PLUGIN_1_API_RetreveResults;
#if 1
    l_plugin_class.xStartParameterQuery          = GSA_PLUGIN_1_START_Param_Query;
    l_plugin_class.xRetreiveParamValue           = GSA_PLUGIN_1_RETRIEVE_Param_Query;
    l_plugin_class.xCloseParamQuery              = GSA_PLUGIN_1_CLOSE_Param_Query;
#endif
    l_plugin_class.xCreateAutoCompleteSession    = NULL;
    l_plugin_class.xCreateAutoCompleteExSession = GSA_PLUGIN_API_CreateAutoCompleteExSession;
    l_plugin_class.xAutoCompleteStartInterface   = GSA_PLUGIN_API_StartAutoCompleteSearch;
    l_plugin_class.xAutoCompleteStopInterface    = GSA_PLUGIN_API_StopAutoCompleteSearch;
    l_plugin_class.xDestroyAutoCompleteSession   = GSA_PLUGIN_API_CloseAutoCompleteSearch;

    l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source;
    l_plugin_class.plugin_capability.source_ordering_capability = f_plugin_config.capability.sourceOrdering;

    printf("Plugin 1 Search source going to register with GSA = 0x%x\n",
        l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source);

    status = GSA_PLUGINMGR_API_Register( &l_plugin_class,
                                &f_plugin1_handle );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PLUGINMGR_API_Register failed\n");

    }

    printf("\n*** Inside GSA_DUMMY_PLUGIN_1_Register_HandlerEx: Exit\n");

    return;
}

#if 0
/*-----------------------------------------------------------------------------------------------------------------------------*/
static GSA_PLUGIN_STATUS GSA_DummyPlugin_INT_StartAutocompleteHandler(
                                        GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                            void* pHandler_param)
{
    int l_index, field_index;

    for(l_index = 0; l_index < payload->num_results_req; l_index++)
    {
        payload->pAutocomplete_results[l_index].result_source = GSA_PLUGIN_SOURCE_DISK;
        for(field_index = 0; field_index < payload->pAutocomplete_results->num_of_result_fields; field_index++)
        {
            switch(payload->pAutocomplete_results[l_index].pResult_field_array[field_index].type)
            {
                case GSA_PLUGIN_RESULT_FIELD_RESULT_NAME:
                {
                    sprintf( payload->pAutocomplete_results[l_index].pResult_field_array[field_index].data.string_data.string.plain_string.pString,
                             "%s-TEST",
                             payload->pAutocomplete_str.string.plain_string.pString );
                    payload->pAutocomplete_results[l_index].pResult_field_array[field_index].validity = GSA_PLUGIN_RESULT_FIELD_VALID;
                    break;
                }
                default:
                {
                    payload->pAutocomplete_results[l_index].pResult_field_array[field_index].data.int_data = GSA_PLUGIN_SOURCE_DISK;
                    payload->pAutocomplete_results[l_index].pResult_field_array[field_index].validity = GSA_PLUGIN_RESULT_FIELD_VALID;
                    break;
                }

            }
        }
    }

    payload->autocomplete_notify_result_cb(payload->autocomplete_handle,
                                           GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                           payload->pAutocomplete_results,
                                           payload->num_results_req,
                                           payload->user_ctxt );

    return GSA_PLUGIN_STATUS_OK;
}

#endif

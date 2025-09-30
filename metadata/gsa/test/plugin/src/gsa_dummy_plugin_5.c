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

static MEMMAN_API_MemoryPoolHandle  *f_p_gsa_test_mem_pool_handle_plugin_5;

/*Data set for dlna*/

char *album_name[100] = {"a","b","c","d","e","f","g","h","i","j","k","l","m","n","o","p"};

static uint32_t f_album_val_count;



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


typedef enum _gsa_dummy_plugin_work_type
{
    GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER,
    GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_CLOSE_SEARCH,
    GSA_DUMMY_PLUGIN_WORK_TYPE_START_AUTOCOMPLETE,
    GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_AUTOCOMPLETE
}GSA_DUMMY_PLUGIN_WORK_TYPE;


typedef enum _gsa_plugin_flag
{
    GSA_PLUGIN_FLAG_CONTINUE,
    GSA_PLUGIN_FLAG_STOP,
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
    uint32_t                  total_results;
    uint32_t                  partial_threshold_value;
    /* Put Result_set obtained from test_db into the session */
    GSA_PLUGIN_FLAG           flag;
    GSA_RESULT_ELEM           plugin_final_data;
    GSA_STRING_TYPE           string_type;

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
    DUMMY_PLUGIN_SESSION *session;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb;
    GSA_PLUGIN_USER_CTX user_cntx;
}GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD;
typedef struct _gsa_dummy_plugin_autocomplete_start_search_payload
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    //GSA_STRING_DATA *pAutocomplete_str;
    uint32_t num_results_req;
    GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
	uint32_t str_type;
	uint32_t sys_handle;
	uint32_t reqd_str[10];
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

static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Start_search ( GSA_PARAMETER_BAG criteria_bag,
                                                       GSA_SEARCH_SOURCE search_source_mask,
                                                       GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                       GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                       GSA_PLUGIN_USER_CTX user_ctxt);
static void GSA_INT_DUMMY_PLUGIN_5_Stop_search_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                       void* pHandler_param );
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Stop_search( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx);

static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Close_search (GSA_PLUGIN_SEARCH_HANDLE search_handle);
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_RetreveResults ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list );
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_GetCapabilty( GSA_PARAM_TYPE type,
                                                 GSA_SEARCH_SOURCE *source );
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_CreateQueue(void);

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_Destroy_Queue(void);


static GSA_PLUGIN_STATUS GSA_PLUGIN_5_PostNewWork( GSA_DUMMY_PLUGIN_NEW_WORK *new_work,uint32_t event );


static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_CreateTask(void);


static void GSA_DUMMY_PLUGIN_5_Register_Handler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param);

static void GSA_DUMMY_PLUGIN_5_Register_HandlerEx( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param);


static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_SetSearchSetting( GSA_SEARCH_CONFIGURATIONS *search_config,
                                                           DUMMY_PLUGIN_SESSION *session );

static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_Destroy_Task(void);
//static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_Destroy_Queue(void);

GSA_PLUGIN_STATUS GSA_PLUGIN_5_Init( PLUGIN_CONFIG *config_info );

GSA_PLUGIN_STATUS GSA_PLUGIN_5_Terminate( void );
GSA_PLUGIN_STATUS GSA_TEST_GetPluginData( uint32_t data_id,
                                         uint32_t plugin_id,
                                         GSA_RESULT_DATA_SET *result_set );

static GSA_BASIC_STATUS GSA_TEST_Plugin_5_PrepareMemory(void);

/*-----------------------------------------------------------------------------*/

//static uint8_t GSADummyPLuginStack[GSA_DUMMY_PLUGIN_STASK_STACK_SIZE];

static SYSTEMUTIL_CTX_Context plugin_ctx;

/*****************************************************************************/
/**** Payloads used internally defined here ****/
/*****************************************************************************/


static PLUGIN_CONFIG f_plugin_config;
static PLUGIN_STATE  f_plugin_state = PLUGIN_STATE_NOT_READY;    /* This will tell if the plugin is ready or not */
static GSA_PLUGIN_HANDLE f_plugin5_handle;



static void* GSA_DUMMY_PLUGIN_Task(void *pdata);

static SYSTEMITC_API_QUEUE  f_gsa_dummytask_ev_queue;
static SYSTEMUTIL_THR_Thread_t f_gsa_dummy_plugin_task_handle;
extern MEMMAN_API_MemoryPoolHandle  *f_p_gsa_test_mem_pool_handle;
static sem_t f_plugin_stop_sem_5;

/******************************************************************************/

static void *GSA_TEST_Plugin_thread_Malloc(uint32_t size)
{
   printf("memory allocat size %d", size);
   return MEMMAN_API_AllocStaticP(f_p_gsa_test_mem_pool_handle_plugin_5, size);
}


/**  @brief free function passed to SYSTEMUTIL for thread destruction
 *	 @param[in] ptr
 *	 @return SYSTEM_STATUS
 */
static SYSTEM_STATUS GSA_TEST_Plugin_thread_Free(void *ptr)
{
   return MEMMAN_API_FreeStaticP(f_p_gsa_test_mem_pool_handle_plugin_5, ptr);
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
GSA_PLUGIN_5_Init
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

    to_config->capability.num_criteria_supported = 0;
    to_config->capability.criteria_supported = malloc( sizeof(GSA_PARAM_TYPE_AND_SOURCE) *
                                                       from_config->capability.num_criteria_supported );

   if( NULL != to_config->capability.criteria_supported )
   {
		printf("KRC :: GSA_CopyPluginConfig 5 : Num of config  = %d\n", from_config->capability.num_criteria_supported);
        to_config->capability.num_criteria_supported = from_config->capability.num_criteria_supported;
        memcpy( to_config->capability.criteria_supported,
                from_config->capability.criteria_supported,
                sizeof(GSA_PARAM_TYPE_AND_SOURCE)*from_config->capability.num_criteria_supported );
        status = GSA_STATUS_OK;
   }
   return status;
}




/******************************************************************************
*
*  Function Name : GSA_PLUGIN_5_Init
*
******************************************************************************/
/*!
  \brief This API Used to configur and initialize plugin.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/

GSA_PLUGIN_STATUS GSA_PLUGIN_5_Init( PLUGIN_CONFIG *config_info )
{
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS gsa_status;


    sys_status = MEMMAN_API_Init();
     if(MEMMAN_API_STATUS_OK != sys_status)
     {
        printf("Plugin5:-> MEMMAN_Init failed\n");
     }
	 gsa_status =  GSA_TEST_Plugin_5_PrepareMemory();
     if(GSA_STATUS_OK != gsa_status)
     {
        printf("Plugin5->GSA_TEST_PrepareMemory failed\n");
     }

    printf("Inside GSA_PLUGIN_5_Init\n");
    f_plugin_state = PLUGIN_STATE_READY;
    do
    {
        /* Copy config */
        GSA_CopyPluginConfig( &f_plugin_config,
                              config_info );

        printf("Plugin 5 source mask =0x%x\n",f_plugin_config.capability.search_source);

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

		(void) sem_init(&f_plugin_stop_sem_5, 0, 0U);

        /* Create Queue and Task */
        plugin_status = GSA_DUMMY_PLUGIN_5_CreateQueue();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_Init -> GSA_DUMMY_PLUGIN_5_CreateQueue failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        plugin_status = GSA_DUMMY_PLUGIN_5_CreateTask();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_Init -> GSA_DUMMY_PLUGIN_5_CreateTask failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        /* Register  the plugin with GSA */
        work.handler        = GSA_DUMMY_PLUGIN_5_Register_Handler;
        work.pHandler_param = NULL;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER;

        plugin_status = GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_Init->GSA_PLUGIN_5_PostNewWork failed\n ");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(0);

        return status;
}


/******************************************************************************
*
*  Function Name : GSA_PLUGIN_5_InitEx
*
******************************************************************************/
/*!
  \brief This API Used to configur and initialize plugin.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/

GSA_PLUGIN_STATUS GSA_PLUGIN_5_InitEx( PLUGIN_CONFIG *config_info )
{
    GSA_DUMMY_PLUGIN_NEW_WORK work;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS gsa_status;

    sys_status = MEMMAN_API_Init();
     if(MEMMAN_API_STATUS_OK != sys_status)
     {
        printf("Plugin5:-> MEMMAN_Init failed\n");
     }
	 gsa_status =  GSA_TEST_Plugin_5_PrepareMemory();
     if(GSA_STATUS_OK != gsa_status)
     {
        printf("Plugin5->GSA_TEST_PrepareMemory failed\n");
     }

    printf("Inside GSA_PLUGIN_5_InitEx\n");
    f_plugin_state = PLUGIN_STATE_READY;
    do
    {
        /* Copy config */
        GSA_CopyPluginConfig( &f_plugin_config,
                              config_info );

        printf("Plugin 5 source mask =0x%x\n",f_plugin_config.capability.search_source);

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

		(void) sem_init(&f_plugin_stop_sem_5, 0, 0U);

        /* Create Queue and Task */
        plugin_status = GSA_DUMMY_PLUGIN_5_CreateQueue();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_InitEx -> GSA_DUMMY_PLUGIN_5_CreateQueue failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        plugin_status = GSA_DUMMY_PLUGIN_5_CreateTask();
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_InitEx -> GSA_DUMMY_PLUGIN_5_CreateTask failed\n");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
        /* Register  the plugin with GSA */
        work.handler        = GSA_DUMMY_PLUGIN_5_Register_HandlerEx;
        work.pHandler_param = NULL;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_REGISTEER;

        plugin_status = GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
        if(GSA_PLUGIN_STATUS_OK != plugin_status)
        {
            printf("GSA_PLUGIN_5_InitEx->GSA_PLUGIN_5_PostNewWork failed\n ");
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(0);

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
GSA_PLUGIN_STATUS GSA_PLUGIN_5_Terminate( void )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGIN_STATUS ret = GSA_PLUGIN_STATUS_OK;
    GSA_DUMMY_PLUGIN_NEW_WORK new_work;
    GSA_API_STATUS api_status;
	uint32_t poolsize = 0U,poolfree = 0U;
	int sem_value = -1;
	uint32_t * p_mainexit_value = NULL;

    printf("GSA_PLUGIN_5_Terminate\n");
	printf("\nPosting an event GSA_TEST_EV_STOP_THREAD \n");
    status = GSA_PLUGIN_5_PostNewWork(&new_work,GSA_TEST_EV_STOP_THREAD);

	if(GSA_PLUGIN_STATUS_OK == status)
	{
		printf("\nPending on semaphore\n");
		sem_value = sem_wait(&f_plugin_stop_sem_5);
		printf("\n semaphore posted\n");

		if(0 == sem_value)
		{
			printf("\n thread join\n");
			(void) SYSTEMUTIL_THR_Join(&f_gsa_dummy_plugin_task_handle, (void **) &p_mainexit_value);
		}
	}

    status = GSA_DUMMY_PLUGIN_5_Destroy_Task();
    if(GSA_PLUGIN_STATUS_OK != status)
    {
        printf("GSA_DUMMY_PLUGIN_5_Destroy_Task failed\n");
        ret= GSA_PLUGIN_STATUS_NOT_OK;
    }
#if 1
    status = GSA_DUMMY_PLUGIN_5_Destroy_Queue();
    if(GSA_PLUGIN_STATUS_OK != status)
    {
        printf("GSA_DUMMY_PLUGIN_5_Destroy_Queue failed\n");
        ret= GSA_PLUGIN_STATUS_NOT_OK;
    }
#endif
    /* De Register and clean up */
    api_status = GSA_PLUGINMGR_API_Deregister(f_plugin5_handle);
    if(GSA_API_STATUS_OK != api_status)
    {
        printf("GSA_PLUGINMGR_API_Deregister failed for plugin3");
    }

    f_plugin_state = PLUGIN_STATE_NOT_READY;
    free(f_search_session_list.f_session);
    free(f_autocomplete_session_list.f_session);

    (void) sem_destroy(&f_plugin_stop_sem_5);

    poolsize = MEMMAN_API_GetMemorySizeP(f_p_gsa_test_mem_pool_handle_plugin_5,MEMMAN_API_MemInfoPoolTotalSize);
	poolfree = MEMMAN_API_GetMemorySizeP(f_p_gsa_test_mem_pool_handle_plugin_5,MEMMAN_API_MemInfoPoolFreeSize);

    if (poolfree != poolsize)
    {
        printf("Failed to successfully empty memory pool (free:%d poolsize:%d)",poolfree,poolsize);


        (void)MEMMAN_API_CheckMemoryP(f_p_gsa_test_mem_pool_handle_plugin_5, (int32_t)MEMMAN_API_MEMSTATUS_USED);
    }

    return ret;
}



/******************************************************************************
*
*  Function Name : GSA_PLUGIN_5_API_ValidateCriteeria
*
******************************************************************************/
/*!
  \brief API to validate the criteria.


  \param[in] param_handle - Handle to the parameter_bag.

  \return #GSA_STATUS_OK on successful execution.
  \return Other #GSA_BASIC_STATUS value if an error occured.
*/
static GSA_PLUGIN_STATUS  GSA_PLUGIN_5_API_ValidateCriteeria( GSA_PARAMETER_BAG criteria_bag,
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

    printf("Inside GSA_PLUGIN_5_API_ValidateCriteeria\n");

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
		printf("KRC :: GSA_PLUGIN_5_API_ValidateCriteeria nu_cri = %d\n", numOfCriteria);
        /* Step 1- Cross check pType_sources with plugin_config info - Change Sources if rquird */
        for( i=0; i < numOfCriteria; i++)
        {
            plugin_ret_status = GSA_PLUGIN_5_GetCapabilty( pType_sources[i].type,
                                                             &source_mask );
			printf("KRC :: GSA_PLUGIN_5_API_ValidateCriteeria : GSA_PLUGIN_1_GetCapabilty : (type, source) = (%d, %d)", pType_sources[i].type,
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
    return plugin_ret_status ;
}

static GSA_PLUGIN_STATUS  GSA_PLUGIN_5_API_ValidateExCriteeria( GSA_PLUGIN_HANDLE reg_plugin_hdl,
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

    printf("Inside GSA_PLUGIN_5_API_ValidateExCriteeria\n");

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
		printf("KRC :: GSA_PLUGIN_5_API_ValidateExCriteeria nu_cri = %d\n", numOfCriteria);
        /* Step 1- Cross check pType_sources with plugin_config info - Change Sources if rquird */
        for( i=0; i < numOfCriteria; i++)
        {
            plugin_ret_status = GSA_PLUGIN_5_GetCapabilty( pType_sources[i].type,
                                                             &source_mask );
			printf("KRC :: GSA_PLUGIN_5_API_ValidateExCriteeria : GSA_PLUGIN_1_GetCapabilty : (type, source) = (%d, %d)", pType_sources[i].type,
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

    do
    {
        l_session = l_payload->session;

        if( PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE ==
            f_plugin_config.behaviour.partial_thr_support )
        {
            loop_limit = 2;


            for(l_index=0; l_index<loop_limit;l_index++)
            {
                if( GSA_PLUGIN_FLAG_CONTINUE != l_session->flag)
                {
                    break;
                }

#ifdef WIN32
f_plugin_config.behaviour.callback_delay_milli_sec = 0;
#endif
                sleep(f_plugin_config.behaviour.callback_delay_milli_sec);

                l_session->total_results = l_index*(l_session->partial_threshold_value);

                /*Give partial callback*/
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_PARTIAL,
                                            l_index * 5,
                                            l_payload->user_cntx );
            }
        }
        if(GSA_PLUGIN_FLAG_CONTINUE == l_session->flag)
        {
            sleep(f_plugin_config.behaviour.callback_delay_milli_sec);
           /*give_final_callback*/
            if(PLUGIN_BEHAVIOUR_PARTIAL_SEARCH == f_plugin_config.behaviour.api_behaviour)
            {
                l_session->total_results = 15;
                printf("PLUGIN_BEHAVIOUR_PARTIAL_SEARCH\n");
                printf("sankar:-GSA_INT_DUMMY_PLUGIN_Start_search_Handler session address = %d\n ",l_payload->session);
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_PARTIAL,
                                            l_session->total_results,
                                            l_payload->user_cntx);
            }
            else if(PLUGIN_BEHAVIOUR_FAIL_SEARCH != f_plugin_config.behaviour.api_behaviour)
            {
                l_session->total_results = 15;
                   printf("5 GSA_PLUGIN_SEARCH_STATUS_COMPLETED\n");
                printf("sankar:-GSA_INT_DUMMY_PLUGIN_Start_search_Handler session address = %d total result:%d\n ",l_payload->session,l_session->total_results);
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                            l_session->total_results,
                                            l_payload->user_cntx);
            }
            else
            {
                l_session->total_results = 0;
                printf("sankar:- FAILED GSA_INT_DUMMY_PLUGIN_Start_search_Handler session address = %d\n ",l_payload->session);
                l_payload->status_notify_cb( (GSA_PLUGIN_SEARCH_HANDLE )l_payload->session,
                                            GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                            l_session->total_results,
                                            l_payload->user_cntx);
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
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_SetSearchSetting( GSA_SEARCH_CONFIGURATIONS *search_config,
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

/*Fill commn da*/
#if 0
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_FillCommonResultData(GSA_RESULT_ELEM *pResult,
                                                                    uint32_t source)
{
    /*Fill the complete results*/
    switch(source)
    {
        case GSA_SEARCH_SOURCE_SI:
        {

            printf("data is for SI\n");

            pResult->type                        = GSA_RESULT_ELEM_TYPE_SI_EVENT;
            pResult->relevancy_score             = 0; /*dummy*/
            pResult->elem.si_info.content        = 0;
            pResult->elem.si_info.duration       = 0;
            pResult->elem.si_info.epg_info_bits  = 0;
            pResult->elem.si_info.event_flag     = GSA_RESULT_ATTRIB_SINGLE_ASSET;
            pResult->elem.si_info.extended_info  = 10;
            pResult->elem.si_info.genre          = 10;
            pResult->elem.si_info.locator.type = GSA_LOCATOR_TYPE_DVB_REF;
            pResult->elem.si_info.locator.locator.int_id = 10;
            pResult->elem.si_info.parental_rating = 10;
//            pResult->elem.si_info.price
//            pResult->elem.si_info.result_name
            pResult->elem.si_info.series_id   = 10;
//            pResult->elem.si_info.start_time
            pResult->elem.si_info.sub_genre  = 10;

            break;

        }
        case GSA_SEARCH_SOURCE_DVR:
        {
            pResult->type                        = GSA_RESULT_ELEM_TYPE_DVR_EVENT;
            pResult->relevancy_score             = 10; /*dummy*/
            pResult->elem.dvr_info.content        = 1;
            pResult->elem.dvr_info.duration       = 30;
            pResult->elem.dvr_info.dvr_flag       = 10;
            pResult->elem.dvr_info.epg_info_bits  = 10;
            pResult->elem.dvr_info.extended_info  = 10;
            pResult->elem.dvr_info.genre          = 10;
            pResult->elem.dvr_info.locator.type   = GSA_LOCATOR_TYPE_PROGRAM_ID;
            pResult->elem.dvr_info.locator.locator.int_id = 10;
            pResult->elem.dvr_info.parental_rating = 10;
//            pResult->elem.dvr_info.price
            pResult->elem.dvr_info.programme_id = 10;
            pResult->elem.dvr_info.recorded_time = 10;
//            pResult->elem.dvr_info.result_name

            pResult->elem.dvr_info.series_id = 10;
            pResult->elem.dvr_info.sub_genre = 10;
            break;

        }



    }
	 return GSA_STATUS_OK;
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Start_search ( GSA_PARAMETER_BAG criteria_bag,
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
    GSA_SEARCH_CONFIGURATIONS l_search_config;

    printf("Inside the function: GSA_PLUGIN_5_API_Start_search\n");

    temp_sess_ptr = f_search_session_list.f_session;

    f_album_val_count = 0;

    *pSearch_handle = 0;
    for( l_index = 0; l_index < f_search_session_list.num_sessions; l_index++ )
    {
        if(temp_sess_ptr[l_index].state == DUMMY_PLUGIN_STATE_FREE )
        {
           temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
           temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_SESSION_STATE_RUNNING;
           *pSearch_handle = (GSA_PLUGIN_SEARCH_HANDLE)&(f_search_session_list.f_session[l_index]);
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
            GSA_DUMMY_PLUGIN_5_SetSearchSetting( &l_search_config,
                                               temp_sess_ptr );
        }
        else
        {
            /* Set default values */
        }

#if 0

        param.type     = GSA_PARAM_TYPE_TEST_DATA_ID;
        param.validity = GSA_PARAMETER_INVALID;
        param.data.int_value = 0;
        param.sources  = GSA_SEARCH_SOURCE_ALL;
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                 1 );

        GSA_TEST_GetPluginData( f_plugin_config.plugin_id,
                                param.data.int_value,
                                &(temp_sess_ptr->result_set) );

         printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
         printf("Nikhil: Value of param.data.int_value:%d\n\n",param.data.int_value);

		if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_DATA_1)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_DATA_1,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}

		if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
    #endif
      }
        l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD));
        l_payload->session          = (DUMMY_PLUGIN_SESSION *)*pSearch_handle;
        l_payload->status_notify_cb = status_notify_cb;
        l_payload->user_cntx        = user_ctxt;

        /* Put data into your session */
        work.handler        = GSA_INT_DUMMY_PLUGIN_Start_search_Handler;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH;
        work.pHandler_param = (void*)l_payload;

        GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK );


    printf("GSA_TEST_DummyPlugin_API_StartSearch1 : Exit\n");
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_StartEx_search ( GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                       GSA_PARAMETER_BAG criteria_bag,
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
    GSA_SEARCH_CONFIGURATIONS l_search_config;

    printf("Inside the function: GSA_PLUGIN_5_API_StartEx_search\n");

    temp_sess_ptr = f_search_session_list.f_session;

    f_album_val_count = 0;

    *pSearch_handle = 0;
    for( l_index = 0; l_index < f_search_session_list.num_sessions; l_index++ )
    {
        if(temp_sess_ptr[l_index].state == DUMMY_PLUGIN_STATE_FREE )
        {
           temp_sess_ptr[l_index].state = DUMMY_PLUGIN_STATE_ALLOCATED;
           temp_sess_ptr[l_index].session_state = DUMY_PLUGIN_SESSION_STATE_RUNNING;
           *pSearch_handle = (GSA_PLUGIN_SEARCH_HANDLE)&(f_search_session_list.f_session[l_index]);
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
            GSA_DUMMY_PLUGIN_5_SetSearchSetting( &l_search_config,
                                               temp_sess_ptr );
        }
        else
        {
            /* Set default values */
        }

#if 0

        param.type     = GSA_PARAM_TYPE_TEST_DATA_ID;
        param.validity = GSA_PARAMETER_INVALID;
        param.data.int_value = 0;
        param.sources  = GSA_SEARCH_SOURCE_ALL;
        GSA_PARAMMGR_API_ParameterBagGetParameter( criteria_bag,
                                                   &param,
                                                 1 );

        GSA_TEST_GetPluginData( f_plugin_config.plugin_id,
                                param.data.int_value,
                                &(temp_sess_ptr->result_set) );

         printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
         printf("Nikhil: Value of param.data.int_value:%d\n\n",param.data.int_value);

		if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_DATA_1)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_DATA_1,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}

		if(param.data.int_value == GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1)
		{
		        printf("going to take data for plugin with ID=%d\n",f_plugin_config.plugin_id);
		        GSA_TEST_GetPluginData( GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1,
		                                f_plugin_config.plugin_id,
		                                &(temp_sess_ptr->result_set) );
		}
    #endif
      }
        l_payload = malloc(sizeof(GSA_DUMMY_PLUGIN_START_SEARCH_PAYLOAD));
        l_payload->session          = (DUMMY_PLUGIN_SESSION *)*pSearch_handle;
        l_payload->status_notify_cb = status_notify_cb;
        l_payload->user_cntx        = user_ctxt;

        /* Put data into your session */
        work.handler        = GSA_INT_DUMMY_PLUGIN_Start_search_Handler;
        work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_SEARCH;
        work.pHandler_param = (void*)l_payload;

        GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK );


    printf("GSA_PLUGIN_5_API_StartEx_search : Exit\n");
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
static void GSA_INT_DUMMY_PLUGIN_5_Stop_search_Handler ( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                       void* pHandler_param )
{
    GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD *payload = pHandler_param;
    DUMMY_PLUGIN_SESSION *session;

    printf("GSA_INT_DUMMY_PLUGIN_5_Stop_search_Handler\n");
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Stop_search( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION *session = (DUMMY_PLUGIN_SESSION *)search_handle;
    GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD *payload;
    GSA_DUMMY_PLUGIN_NEW_WORK work;

    if(DUMY_PLUGIN_SESSION_STATE_RUNNING == session->session_state)
    {
        session->flag = GSA_PLUGIN_FLAG_STOP;
        payload = malloc(sizeof(GSA_DUMMY_PLUGIN_STOP_SEARCH_PAYLOAD));

        payload->session         = (DUMMY_PLUGIN_SESSION *)search_handle;
        payload->client_callback = stop_notify_cb;
        payload->user_cntx       = user_ctx;

        work.handler = GSA_INT_DUMMY_PLUGIN_5_Stop_search_Handler;
        work.type    = GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_SEARCH;
        work.pHandler_param = payload;

        GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_Close_search (GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    DUMMY_PLUGIN_SESSION *session = (DUMMY_PLUGIN_SESSION *)search_handle;

    if( DUMMY_PLUGIN_STATE_ALLOCATED == session->state )
    {
        session->state = DUMMY_PLUGIN_STATE_FREE;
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_RetreveResults ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session = (DUMMY_PLUGIN_SESSION  *)search_handle;
    GSA_RESULT_ELEM *l_result_elem = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    GSA_SYSTEM_STRING thumbnail_handle = SYSTEMSTRING_NULL_HANDLE;

    printf("GSA_PLUGIN_5_API_RetreveResults = Number of results to retreave = %d\n",*pNum_elems);
    printf("GSA_PLUGIN_5_API_RetreveResults = retrieval_index = %d\n",retrieval_index);

    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }
    printf("going to create list\n");
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)output_result_list,
                             plugin_ctx,
                             (SYSTEMUTIL_DLIST_Count_t)*pNum_elems );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Create failed\n");
    }

    if (retrieval_index < l_session->total_results)
    {
        status = GSA_PLUGIN_STATUS_OK;
        for(l_index = 0; l_index <(*pNum_elems); l_index++)
        {
            printf("inside for\n");
            l_result_elem = (GSA_RESULT_ELEM*) GSA_INT_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            if(!l_result_elem)
            {
                printf("mem allocation failed\n");
                status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                printf("memory allocated for result element in plugin 5 address = 0x%x\n",l_result_elem);
            }
            if((l_index + retrieval_index )>= l_session->total_results)
            {
                break;
            }
            count++;

            if(GSA_PLUGIN_STATUS_OK != status)
            {
                break;
            }



            printf("Before filling data\n");
            /*here we will add the data fr dlna source*/
            l_result_elem->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO;

            memset( &l_result_elem->elem.dlna_info.dlna.audio_asset,
                    0,
                    sizeof(l_result_elem->elem.dlna_info.dlna.audio_asset) );
#if 0
            l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums = (GSA_RESULT_STRING *)malloc(sizeof(GSA_RESULT_STRING));
#endif
#if 1
            l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string_type= GSA_STRING_TYPE_PLAIN_STRING;
            l_result_elem->elem.dlna_info.dlna.audio_asset.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem->elem.dlna_info.dlna.audio_asset.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

#endif
            if( GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type )
            {
                printf("Inside GSA_STRING_TYPE_PLAIN_STRING\n");
                l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string_type= GSA_STRING_TYPE_PLAIN_STRING;
#if 0
                printf("Value of album_name[%d]:%s\n",l_index,album_name[l_index]);
                sprintf((char *) l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.plain_string.string,
                         "%s",
                         album_name[f_album_val_count]);
                f_album_val_count++;
#endif
                l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.plain_string.pString= (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE,64);
                sprintf((char *) l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.plain_string.pString,
                         "%s",
                         album_name[f_album_val_count]);
                 f_album_val_count++;
                l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.plain_string.string_len=
                                                                    strlen(album_name[f_album_val_count]);
            }
            else
            {
                    printf("Inside GSA_STRING_TYPE_SYSTEM_STRING\n");
                    l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                    sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                                     strlen(album_name[f_album_val_count]),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     language,
                                                     GSA_TEST_TRUE,
                                                     &system_string_handle);

                    f_album_val_count++;

                    l_result_elem->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.system_string = system_string_handle;
                    l_result_elem->elem.dlna_info.dlna.audio_asset.nb_albums = 1;
            }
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_RetreveResults_for_diff_assest_type ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session = (DUMMY_PLUGIN_SESSION  *)search_handle;
    GSA_RESULT_ELEM **l_result_elem = NULL,*temp_final_gsa_data = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    GSA_SYSTEM_STRING thumbnail_handle = SYSTEMSTRING_NULL_HANDLE;

    printf("GSA_PLUGIN_5_API_RetreveResults_for_diff_assest_type = Number of results to retreave = %d\n",*pNum_elems);
    printf("GSA_PLUGIN_5_API_RetreveResults_for_diff_assest_type = retrieval_index = %d\n",retrieval_index);

    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }
    printf("going to create list\n");
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)output_result_list,
                             plugin_ctx,
                             (SYSTEMUTIL_DLIST_Count_t)*pNum_elems );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Create failed\n");
    }

    if (retrieval_index < l_session->total_results)
    {
        status = GSA_PLUGIN_STATUS_OK;
        l_result_elem = (GSA_RESULT_ELEM**) malloc(sizeof(GSA_RESULT_ELEM*) * (*pNum_elems));
        if(l_result_elem)
        {
            for(l_index = 0; l_index <(*pNum_elems); l_index++)
            {
                printf("inside for\n");
                l_result_elem[l_index] = (GSA_RESULT_ELEM*) GSA_INT_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                if(!l_result_elem[l_index])
                {
                    printf("mem allocation failed\n");
                    status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
                }
                else
                {
                    printf("memory allocated for result element in plugin 5 address = 0x%x\n",l_result_elem[l_index]);
                }
                if((l_index + retrieval_index )>= l_session->total_results)
                {
                    status = GSA_PLUGIN_STATUS_NOT_OK;
                    break;
                }
                count++;
            }
        }
        if(GSA_PLUGIN_STATUS_OK == status)
        {
            printf("Before filling data with *pNum as %d\n",*pNum_elems);
            /*here we will add the data fr dlna source*/
            l_index = 0;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset) );

            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.pAlbums = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;



            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING with index as %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.pAlbums[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.pAlbums[0].string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_asset.nb_albums = 1;

            printf("\n the value of result_elem %x \n",l_result_elem[l_index]);

            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;
            printf("Before filling data\n");
            /*here we will add the data fr dlna source*/
            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_VIDEO;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.video_asset,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.video_asset) );

            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.pDirectors = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;


            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.pDirectors[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.pDirectors[0].string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.video_asset.date = 1;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_TEXT_ITEM;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item) );

            l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item.result_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_text_item.date = 1;


            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_ITEM;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item) );

            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.result_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.date = 1;


            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_PLAYLIST_CONTAINER;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container) );
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.pArtists = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.container_prop.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.container_prop.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.pArtists[0].string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.date = 1;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.synopsis.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.synopsis.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_playlist_container.nb_artists = 2;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MUSIC_ALBUM;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album) );
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.pArtists = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop.result_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.container_prop.result_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.album_prop.date = 1;
            l_result_elem[l_index]->elem.dlna_info.dlna.alb_music_album.nb_artists = 3;


            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_MOVIE_GENRE;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre) );

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.description.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.description.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.itm_playlist_item.date = 1;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop.result_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.cont_movie_genre.genre_prop.container_prop.child_count = 1;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;

            l_result_elem[l_index]->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem[l_index]->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_AUDIO_ALBUM;

            memset( &l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset,
                    0,
                    sizeof(l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset) );

            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.pArtists = (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_STRING_TYPE,1);
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.album_art.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.album_art.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            printf("Inside GSA_STRING_TYPE_SYSTEM_STRING for image asset with index %d\n",l_index);
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.album_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.album_name.string.system_string = system_string_handle;
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.nb_artists = 1;
            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.pArtists[0].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                             strlen(album_name[f_album_val_count]),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             language,
                                             GSA_TEST_TRUE,
                                             &system_string_handle);

            f_album_val_count++;

            l_result_elem[l_index]->elem.dlna_info.dlna.audio_album_asset.pArtists[0].string.system_string = system_string_handle;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                         plugin_ctx,
                                         l_result_elem[l_index]);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                printf("SYSTEMUTIL_DLIST_NodeCreate failed\n");
            }
            else
            {
               SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) *output_result_list,
                                     l_node );
            }
            l_index++;
        }
        *pNum_elems = count;
    }
    printf("GSA_PLUGIN_5_API_RetreveResults_for_diff_assest_type. Exit status = %d\n", status);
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_API_RetreveExResults ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                         uint32_t retrieval_index,
                                                         uint32_t* pNum_elems,
                                                         GSA_RESULT_SYSTEM_DLIST *output_result_list )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    DUMMY_PLUGIN_SESSION  *l_session = (DUMMY_PLUGIN_SESSION  *)search_handle;
    GSA_RESULT_ELEM *l_result_elem = NULL;
    int l_index;
    int count = 0;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    SYSTEM_STATUS sys_status;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    GSA_SYSTEM_STRING thumbnail_handle = SYSTEMSTRING_NULL_HANDLE;
//    GSA_DVR_BOOKING_TYPE    booking_type =  GSA_DVR_BOOKING_TYPE_EPG_RECORDING;
    int32_t          gsrs = 257;
    int32_t          series_id = 0;
    GSA_SYSTEM_LOCATOR system_locator_hdl = 0;
    uint8_t Url[MAX_URL_LENGTH]={0};   // mrdvr://xx.xx.xx/
    uint32_t duration=9000;
    uint32_t price;
    GSA_BOOKING_STATE booking_state=GSA_BOOKING_STATE_RECORDED;
    uint32_t actual_duration=9999;
    GSA_DVR_RECORD_STATUS record_status=GSA_DVR_RECORD_STATUS_COMPLETED;
//    GSA_DVR_CONTENT_STATUS content_status=GSA_DVR_CONTENT_STATUS_RECORDED;
    bool is_failed=false;
    bool     is_viewed=false;
    bool     is_keep=false;
    GSA_PARAMETER_BAG_PARAMETER param;
    uint16_t numParam =0;
    uint8_t synopsis_str[255]="Synopsis info....";


    printf("GSA_PLUGIN_5_API_RetreveExResults = Number of results to retreave = %d\n",*pNum_elems);
    printf("GSA_PLUGIN_5_API_RetreveExResults = retrieval_index = %d\n",retrieval_index);

    sys_status = SYSTEMLANG_MapIso639((uint8_t *)"eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed\n");
    }
    printf("going to create list\n");
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)output_result_list,
                             plugin_ctx,
                             (SYSTEMUTIL_DLIST_Count_t)*pNum_elems );
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Create failed\n");
    }

    if (retrieval_index < l_session->total_results)
    {
        status = GSA_PLUGIN_STATUS_OK;
        for(l_index = 0; l_index <(*pNum_elems); l_index++)
        {
            printf("inside for\n");
            l_result_elem = (GSA_RESULT_ELEM*) GSA_INT_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            if(!l_result_elem)
            {
                printf("mem allocation failed\n");
                status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                printf("memory allocated for result element in plugin 5 address = 0x%x\n",l_result_elem);
            }
            if((l_index + retrieval_index )>= l_session->total_results)
            {
                break;
            }
            count++;

            if(GSA_PLUGIN_STATUS_OK != status)
            {
                break;
            }



            printf("Before filling data\n");
            /*here we will add the data fr dlna source*/
            l_result_elem->type = GSA_RESULT_ELEM_TYPE_DLNA_ASSET;
            l_result_elem->is_collapsed = false;
            l_result_elem->elem.dlna_info.asset_type = GSA_RESULT_DLNA_ASSET_TYPE_VIDEO_EXT;

            // memset( &l_result_elem->elem.dlna_info, 0, sizeof(l_result_elem->elem.dlna_info));
            memset( &l_result_elem->elem.dlna_info.dlna.video_asset_ext, 0, sizeof(l_result_elem->elem.dlna_info.dlna.video_asset_ext));


            l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;

            if( GSA_STRING_TYPE_PLAIN_STRING == l_session->string_type )
            {
                printf("\nInside GSA_STRING_TYPE_PLAIN_STRING\n");
                l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string_type= GSA_STRING_TYPE_PLAIN_STRING;
                l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string.plain_string.pString= (GSA_RESULT_STRING *)GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_RESULT_PLAIN_STRING_TYPE,64);
                sprintf((char *) l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string.plain_string.pString,
                         "%s",
                         album_name[f_album_val_count]);
                 f_album_val_count++;
                l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string.plain_string.string_len=
                                                                    strlen(album_name[f_album_val_count]);
            }
            else if(GSA_STRING_TYPE_SYSTEM_STRING== l_session->string_type)
            {
                        printf("\nInside GSA_STRING_TYPE_SYSTEM_STRING\n");
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                        sys_status = SYSTEMSTRING_Create((uint8_t *)album_name[f_album_val_count],
                                                             strlen(album_name[f_album_val_count]),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                             &system_string_handle);
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;
                        f_album_val_count++;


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

                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.duration = duration;
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.locator.locator.locator_handle=SYSTEMLOCATOR_ILLEGAL_HANDLE;
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.genre = (gsrs & GENRE_MASK)>>GENRE_SHIFT_BITS ;
                        l_result_elem->elem.dlna_info.dlna.video_asset_ext.video_asset_prop.sub_genre = (gsrs & SUB_GENRE_MASK)>>SUB_GENRE_SHIFT_BITS ;

                        duration++; // increment the duration.. so as to enable us differenctiate between different outputs.
                        GSA_PARAMMGR_API_ParameterBagCreateEx (&l_result_elem->elem.dlna_info.dlna.video_asset_ext.extended_info, GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD );

                        param.type = GSA_PARAM_TYPE_RESULT_SYNOPSIS;
                        param.sources = GSA_SEARCH_SOURCE_DLNA;
                        param.validity = GSA_PARAMETER_VALID;
                        param.data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        SYSTEMSTRING_Create((uint8_t *)synopsis_str,
                                                             strlen(synopsis_str),
                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                             language,
                                                             GSA_TEST_TRUE,
                                                   &param.data.string_data.string.system_string);

                       GSA_PARAMMGR_API_ParameterBagSetParameter (l_result_elem->elem.dlna_info.dlna.video_asset_ext.extended_info,&param,1);


            }
            else
            {
                        printf("\nInvalid string type.\n");
            }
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
    printf("\nGSE_TEST_DummyPlugin_API_RetrieveResultsEx. Exit status = %d\n", status);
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
    SYSTEM_STATUS   sys_status;
	SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
	char res_str[GSA_MAX_RESULT_NAME_LENGTH]= {0};
	char sys_str[10] = {0};
    char next_str[20] = {0};
	uint8_t set_data_value =2U;
    SYSTEMSTRING_Handle next_char_handle_1;

    printf("Plugin 3:GSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler\n");

    printf("Plugin 3:Value of payload->num_results_req:%d\n\n ",payload->num_results_req);

	printf("Plugin 3:Value of  payload->user_ctxt:%d\n\n", payload->user_ctxt);
	printf("Plugin 3:Value of  payload->autocomplete_handle:%d\n\n",payload->autocomplete_handle);

	printf("Plugin 3:Value of  payload:0x%x\n\n",payload);
	printf("Plugin 3:VAlue of str type:%d\n\n",payload->str_type);
    sys_status = SYSTEMUTIL_DLIST_Create( (SYSTEMUTIL_DLIST_List_t *)&l_dlist, plugin_ctx, payload->num_results_req );
	if(SYSTEMUTIL_STATUS_OK != sys_status)
	{
		printf("SYSTEMUTIL_DLIST_Create failed\n");
	}
    for(l_index= 0; l_index <payload->num_results_req; l_index++)
    {
        sleep(f_plugin_config.behaviour.callback_delay_milli_sec);
        if(GSA_PLUGIN_FLAG_STOP == l_session->flag)
        {
            printf("Plugin 3:Falg became GSA_PLUGIN_FLAG_STOP stopping search\n");
            break;
        }
        l_result_elem = GSA_API_GetResultElement(GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

		printf("->\nPlugin 3:\nGSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler Index:%d Memory Address:0x%x\n\n",l_index,l_result_elem);

		printf(" Plugin 3:Befor IF VAlue of str type:%d\n\n",payload->str_type);
        if(GSA_STRING_TYPE_PLAIN_STRING == payload->str_type)
        {
            printf("nikhilr [D] gsa_dummy_plugin_5.c %d> \n", __LINE__);
        }
        else if(GSA_STRING_TYPE_SYSTEM_STRING == payload->str_type)
        {
            l_result_elem->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            printf(" \nPlugin 3:\nEntered Inside if payload->Autocomplete_str->string_typ\n");
            strcpy((char *)sys_str, "a");
            sprintf( (char *)res_str,
            "%s-%d",
            sys_str,
            l_index);
            printf("Plugin 3: Value of Res_str:%s\n\n",res_str);

            /*create the lang handle*/
            sys_status = SYSTEMLANG_MapIso639("eng",&language);
            if(SYSTEMLANG_STATUS_OK != sys_status)
            {
                printf("SYSTEMLANG_MapIso639 failed in plugin 3\n");
            }
			sys_status = SYSTEMSTRING_Create((uint8_t *)res_str,
											 strlen(res_str),
											 SYSTEMSTRING_ENCODING_UTF8,
											 language,
											 GSA_TEST_TRUE,
											 &system_string_handle);
			l_result_elem->result_name.string.system_string = (GSA_SYSTEM_STRING)system_string_handle;
			if(SYSTEMSTRING_STATUS_OK != sys_status)
			{
				printf("Plugin 3:---------------SYSTEMSTRING_Create failed\n");
				break;
			}
			else
			{
				printf("\nPlugin 3:\nsystemstring handle created... handle = 0x%X\n\n",system_string_handle);
			}
		}
		else
		{
			printf("Plugin 3:Invalid string type\n");
		}

        /* Attrib can be taken from the search config if any set??? */
        l_result_elem->result_attributes = GSA_RESULT_ATTRIB_HD;
        l_result_elem->result_source     = l_session->settings.source;

        sys_status = SYSTEMUTIL_DLIST_NodeCreate( &l_node,
                                     plugin_ctx,
                                     l_result_elem );
		printf("\nPlugin 3:Value of SYS_STATUS SYSTEMUTIL_DLIST_NODECreate:0x%X\n\n",sys_status);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
		    printf("Plugin 3:SYSTEMUTIL_DLIST_NodeCreate failed\n\n");
            break;
		}
        else
        {
            printf("Plugin 3:SYSTEMUTIL_DLIST_NodeCreate sucess\n");
        }
        sys_status = SYSTEMUTIL_DLIST_Append((SYSTEMUTIL_DLIST_List_t) l_dlist, l_node );
        if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
		    printf("Plugin 3:SYSTEMUTIL_DLIST_Append failed\n\n");
            break;
		}
        else
        {
            printf("Plugin 3:SYSTEMUTIL_DLIST_Append sucess\n");
			printf("Plugin 3:inside else\n");
    	}
		printf("Plugin 3:End of for loop\n");
    }
	printf("Plugin 3: ---Before NOTIFY----\n\n");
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
    		printf("Plugin 1:GSA_NEXT_CHAR_SUPPORT_REQUIRED---------------SYSTEMSTRING_Create failed\n");
    	}
    		else
    	{
    		printf("\nPlugin 1:GSA_NEXT_CHAR_SUPPORT_REQUIRED\nsystemstring handle created... handle = 0x%X\n",next_char_handle_1);
    	}


    	printf("\n\\n\n\nInside GSA_NEXT_CHAR_SUPPORT_REQUIRED\n\n\n\n");
    	printf("\n\\n\n\nInside GSA_NEXT_CHAR_SUPPORT_REQUIRED\n\n\n\n");


        payload->autocomplete_notify_result_cb( payload->autocomplete_handle,
                                            GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                            l_dlist,
                                            payload->num_results_req,
                                            next_char_handle_1,
                                            payload->num_results_req,
                                            payload->user_ctxt );
	}
	else
	{
		printf("\n\\n\n\nInside GSA_INVALID_HANDLE GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED\n\n\n\n");
        payload->autocomplete_notify_result_cb( payload->autocomplete_handle,
                                            GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                            l_dlist,
                                            payload->num_results_req,
                                            GSA_INVALID_HANDLE,
                                            payload->num_results_req,
                                            payload->user_ctxt );
	}
	printf("Plugin 3: ---After NOTIFY----\n\n");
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
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_OK;
    GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD *payload;
    GSA_DUMMY_PLUGIN_NEW_WORK  work;
    DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *l_session = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)autocomplete_handle;

    l_session->flag = GSA_PLUGIN_FLAG_CONTINUE;
    printf("Plugin 3:Changed the flag to GSA_PLUGIN_FLAG_CONTINUE\n");
	printf("\nPlugin 3:Value of pAutocomplete_str:%d\n\n",pAutocomplete_str->string_type);
	payload = (GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD*)malloc(sizeof(GSA_DUMMY_PLUGIN_AUTOCOMPLETE_START_SEARCH_PAYLOAD));

    payload->autocomplete_handle           = autocomplete_handle;
    payload->autocomplete_notify_result_cb = autocomplete_notify_result_cb;
    payload->num_results_req               = num_results_req;
    //payload->pAutocomplete_str             = pAutocomplete_str;
    payload->user_ctxt                     = user_ctxt;
	payload->str_type					   = pAutocomplete_str->string_type;
	if(GSA_STRING_TYPE_PLAIN_STRING == payload->str_type)
	{

	printf("Plugin 3:payload->pAutocomplete_str->string.plain_string.pString:%s\n\n",
		pAutocomplete_str->string.plain_string.pString);
		strcpy((char *)payload->reqd_str,(char *)pAutocomplete_str->string.plain_string.pString);
	}
	else if (GSA_STRING_TYPE_SYSTEM_STRING == payload->str_type)
	{
		payload->sys_handle = pAutocomplete_str->string.system_string;
	}
	printf("Plugin 3: Value of  payload->user_ctxt:%d\n\n", payload->user_ctxt);
	printf("Plugin 3: Value of  payload->autocomplete_handle:%d\n\n",payload->autocomplete_handle);
	printf("Plugin 3: Value of  payload:0x%x\n\n",payload);
    work.handler        = GSA_INT_DUMMY_PLUGIN_StartAutocompleteHandler;
    work.pHandler_param = payload;
    work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_START_AUTOCOMPLETE;
	printf("Plugin 3:Value of payload->pAutocomplete_str->Type:%d\n\n",pAutocomplete_str->string_type);

    GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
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
#if 0
static void GSA_INT_DUMMY_PLUGIN_StopAutocompleteHandler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                                    void* pHandler_param)
{
    GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD *payload = pHandler_param;

    payload->ac_stop_notify_cb( payload->autocomplete_handle,
                                GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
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
    //GSA_DUMMY_PLUGIN_NEW_WORK work;
    //GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD *payload;

    l_session       = (DUMMY_PLUGIN_AUTOCOMPLETE_SESSION *)autocomplete_handle;
    l_session->flag = GSA_PLUGIN_FLAG_STOP;
    printf("Plugin 3:Flag changed to GSA_PLUGIN_FLAG_STOP\n ");
#if 0
    payload = malloc(sizeof(GSA_DUMMY_PLUGIN_STOP_AUTOCOMPLETE_PAYLOAD));
    payload->ac_stop_notify_cb = ac_stop_notify_cb;
    payload->autocomplete_handle = autocomplete_handle;
    payload->user_ctx = user_ctx;

    work.handler        = GSA_INT_DUMMY_PLUGIN_StopAutocompleteHandler;
    work.pHandler_param = payload;
    work.type           = GSA_DUMMY_PLUGIN_WORK_TYPE_STOP_AUTOCOMPLETE;

    GSA_PLUGIN_5_PostNewWork(&work,GSA_TEST_EV_NEW_WORK);
#endif
#if 0
    ac_stop_notify_cb( autocomplete_handle,
                                GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                user_ctx );
#endif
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_GetCapabilty( GSA_PARAM_TYPE type,
                                                 GSA_SEARCH_SOURCE *source )
{
    int l_index;

    *source = 0;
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

static GSA_BASIC_STATUS GSA_TEST_Plugin_5_PrepareMemory(void)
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
    status = GSA_STATUS_NOT_OK;
}
else
{
    /* --- Memory pool stuff --- */

    /* What's my memory pool? */
    if (SYSTEMCONFIG_GetStringValue(config_handle, "memory_pool", "pool_name", &poolNameLen, poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1U;
    }

    /* And do we need any memory pool flags? */
    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "pool_flags", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 2U;
    }

    /* Extra memory for systemutil thread */

    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "systemutil_extramemory", &systemutil_ExtraMemory) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1024U;
    }

    /* --- Close up... --- */
    /* We're done here - Close up the file */
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
    {
        status = GSA_STATUS_NOT_OK;
    }

    if (status != GSA_STATUS_OK)
    {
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
    strcpy(poolName,"gsa_test_5");

    memman_status = MEMMAN_API_MemoryPoolCreateP(&f_p_gsa_test_mem_pool_handle_plugin_5,
                                                 poolName,
                                                 poolFlags,
                                                 NULL,
                                                 systemutil_ExtraMemory,
                                                 (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                 0U);

    if ((memman_status != MEMMAN_API_STATUS_OK) &&
        (memman_status != MEMMAN_API_STATUS_POOL_EXISTS))
    {
        status = GSA_STATUS_NOT_OK;
    }
    else
    {
        printf("MEMMAN_API_MemoryPoolCreateP success in Plugin_5\n");
    }
}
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
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_CreateTask(void)
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;
    SYSTEM_STATUS    sys_status;
	static char data[10] = "thread";
    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<GSA_DUMMY_PLUGIN_5_CreateTask>\n",
              "Entry" ));

    do
    {
        sys_status = SYSTEMUTIL_CTX_ContextCreate(&plugin_ctx,
                                                      GSA_TEST_Plugin_thread_Malloc,
                                                      GSA_TEST_Plugin_thread_Free,
                                                      GSA_TEST_Plugin_Thread_PrintMsg,
                                                      GSA_TEST_Plugin_Thread_PrintError);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            printf("Plugin 3:GSA_DUMMY_PLUGIN_5_CreateTask>  failed\n");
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
                      "GSA_DUMMY_PLUGIN_5_CreateTask",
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
                      "GSA_DUMMY_PLUGIN_5_CreateTask",
                      "Creating GSA Task failed. Status = %d", sys_status ));
            status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }


    }while(0);

    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "</GSA_DUMMY_PLUGIN_5_CreateTask>\n",
              "[Exit_status] Status = %d", status));
    return status;
}

/*=-----------------------------------------------------------------------------------*/
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_Destroy_Task(void)
{
    SYSTEM_STATUS sys_staus;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;

    printf("Inside GSA_DUMMY_PLUGIN_5_Destroy_Task\n");

    sys_staus = SYSTEMUTIL_CTX_ContextDestroy(plugin_ctx);
    if(SYSTEMUTIL_STATUS_OK != sys_staus)
    {
        printf("SYSTEMUTIL_CTX_ContextDestroy  failed\n");
        plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    }

    return plugin_status;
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
static void* GSA_DUMMY_PLUGIN_Task(void *pdata)
{
    //GSA_BASIC_STATUS status;
    SYSTEM_STATUS sys_status;
    uint32_t payloadsize;
    uint32_t msg_event;
    GSA_DUMMY_PLUGIN_NEW_WORK payload;


    printf("GSA_DUMMY_PLUGIN_5_Task : Dumy plugin got created\n");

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
                    break;
                }
                printf("GSA_DUMMY_PLUGIN_5_Task-> Event = %d\n",msg_event);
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

	sem_post(&f_plugin_stop_sem_5);

    printf("GSA_DUMMY_PLUGIN_5_Task terminatting....\n");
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
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_CreateQueue(void)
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
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_5_Destroy_Queue(void)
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

/*--------------------------------------------------------------------------------------*/
#if 0
static GSA_PLUGIN_STATUS GSA_DUMMY_PLUGIN_1_Destroy_Queue(void)
{
    SYSTEM_STATUS sys_Status;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;

    printf("Inside GSA_DUMMY_PLUGIN_5_Destroy_Queue");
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
static GSA_PLUGIN_STATUS GSA_PLUGIN_5_PostNewWork( GSA_DUMMY_PLUGIN_NEW_WORK *new_work,uint32_t event )
{
    SYSTEM_STATUS sys_status;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;

    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<GSA_PLUGIN_5_PostNewWork>\n",
              "Entry." ));

    if( NULL != new_work )
    {
        GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                  GSA_INS_FILE_LINE,
                  "GSA_PLUGIN_5_PostNewWork",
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
*  Function Name : GSA_DUMMY_PLUGIN_5_Register_Handler
*
******************************************************************************/
/*!
  \brief This API Used to register the plugin with GSA.


  \param[in]
  \return
  \return
*/
static void GSA_DUMMY_PLUGIN_5_Register_Handler( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param)
{
    GSA_PLUGIN_CLASS l_plugin_class;
    GSA_PLUGIN_HANDLE l_plugin_handle;
    //GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS status;

    printf("Inside GSA_DUMMY_PLUGIN_5_Register_Handler\n");

    l_plugin_class.xCriteria_validationInterface = GSA_PLUGIN_5_API_ValidateCriteeria;
    l_plugin_class.xSearchStartInterface         = GSA_PLUGIN_5_API_Start_search;
    l_plugin_class.xStopSearchInterface          = GSA_PLUGIN_5_API_Stop_search;
    l_plugin_class.xCloseSearchInterface         = GSA_PLUGIN_5_API_Close_search;
    if(PLUGIN_STRING_TYPE_SYSTEM_STRING == f_plugin_config.plugin_support)
    {
        l_plugin_class.xRetrieveResultsInterface     = GSA_PLUGIN_5_API_RetreveResults;
    }
    else
    {
        l_plugin_class.xRetrieveResultsInterface     = GSA_PLUGIN_5_API_RetreveResults_for_diff_assest_type;
    }
    l_plugin_class.xCreateAutoCompleteSession    = GSA_PLUGIN_API_CreateAutoCompleteSession;
    l_plugin_class.xAutoCompleteStartInterface   = GSA_PLUGIN_API_StartAutoCompleteSearch;
    l_plugin_class.xAutoCompleteStopInterface    = GSA_PLUGIN_API_StopAutoCompleteSearch;
    l_plugin_class.xDestroyAutoCompleteSession   = GSA_PLUGIN_API_CloseAutoCompleteSearch;

    l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source;
    l_plugin_class.plugin_capability.source_ordering_capability = f_plugin_config.capability.sourceOrdering;
    l_plugin_class.plugin_capability.source_flags = GSA_PLUGIN_SOURCE_FLAGS_HOME_NETWORK;

    printf("Plugin 5 Search source going to register with GSA = 0x%x\n",
        l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source);
    status = GSA_PLUGINMGR_API_Register( &l_plugin_class,
                                &f_plugin5_handle );
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PLUGINMGR_API_Register failed\n");

    }

    return;
}


/******************************************************************************
*
*  Function Name : GSA_DUMMY_PLUGIN_5_Register_Handler
*
******************************************************************************/
/*!
  \brief This API Used to register the plugin with GSA.


  \param[in]
  \return
  \return
*/
static void GSA_DUMMY_PLUGIN_5_Register_HandlerEx( GSA_DUMMY_PLUGIN_WORK_TYPE payload_type,
                                           void* pHandler_param)
{
    GSA_PLUGIN_CLASS l_plugin_class;
    GSA_PLUGIN_HANDLE l_plugin_handle;
    //GSA_BASIC_STATUS gsa_status;
    SYSTEM_STATUS status;

    printf("Inside GSA_DUMMY_PLUGIN_5_Register_HandlerEx\n");

    l_plugin_class.xCriteria_validationInterface = NULL;
    l_plugin_class.xCriteriaValidationExInterface = GSA_PLUGIN_5_API_ValidateExCriteeria;

    l_plugin_class.xSearchStartInterface         = NULL;
    l_plugin_class.xSearchStartExInterface      = GSA_PLUGIN_5_API_StartEx_search;
    l_plugin_class.xStopSearchInterface          = GSA_PLUGIN_5_API_Stop_search;
    l_plugin_class.xCloseSearchInterface         = GSA_PLUGIN_5_API_Close_search;
    l_plugin_class.xRetrieveResultsInterface     = GSA_PLUGIN_5_API_RetreveExResults;

    l_plugin_class.xCreateAutoCompleteSession    = NULL;
    l_plugin_class.xCreateAutoCompleteExSession  = GSA_PLUGIN_API_CreateAutoCompleteExSession;
    l_plugin_class.xAutoCompleteStartInterface   = GSA_PLUGIN_API_StartAutoCompleteSearch;
    l_plugin_class.xAutoCompleteStopInterface    = GSA_PLUGIN_API_StopAutoCompleteSearch;
    l_plugin_class.xDestroyAutoCompleteSession   = GSA_PLUGIN_API_CloseAutoCompleteSearch;

    l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source;
    l_plugin_class.plugin_capability.source_ordering_capability = f_plugin_config.capability.sourceOrdering;

    printf("Plugin 5 Search source going to register with GSA = 0x%x\n",
        l_plugin_class.plugin_capability.sources_supported = f_plugin_config.capability.search_source);
    status = GSA_PLUGINMGR_API_Register( &l_plugin_class,
                                &f_plugin5_handle );
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_DUMMY_PLUGIN_5_Register_HandlerEx failed\n");

    }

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

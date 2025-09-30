/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSE
*  Task/Module Name    : GSE
*  File Name           : gsa_task.c
*  Author              : Akshay R
*  Creation Date       :
*
*  Description         : Implements and maintains the GSE Task.
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/* ANSI includes */
#include <string.h>
#include <stdarg.h>
#include "unistd.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "systemutil_handle.h"


/* Intramodule includes */
#include "gsa_types.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "gsa_int.h"
#include "gsa_util.h"
#include "gsa_mem_port.h"
#include "gsa_os_port.h"
#include "gsa_parammgr.h"
#include "gsa_sessmgr.h"
#include "gsa_pluginmgr.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define GSA_EVENT_TEMP   20


/* --Task Related defines-- */
#define GSA_TASK_PRIORITY                                     		(6U)
#define GSA_TASK_STACK_SIZE                                   	(16384U)
#define GSA_MESSAGE_QUEUE_SIZE                                 (30U)
#define GSA_MAX_COMPONENT_NAME_LEN                       (5U)
#define GSA_MAX_KEY_NAME_SIZE                                   (15U)
#define GSA_MAX_KEY_NAME_FLAGS                   (3U)
#define GSA_MAX_PRECENDENCE_STRING_SIZE                (30U)

#define GSA_NUM_PRECEDENCES              			("num_precedences")
#define GSA_NUM_SUB_PRECEDENCES              			("num_sub_precedences")
#define GSA_AGGREGATION_ENABLED      			("GSA_AGGREGATION_ENABLED")
#define GSA_GLOBAL_CONFIGURATION         		("GLOBAL_CONFIGURATION")
#define GSA_KEY_LOCAL                                    ("LOCAL")
#define GSA_KEY_HOME_NETWORK                          ("HOME_NETWORK")
#define GSA_KEY_SERVER                                  ("SERVER")
#define GSA_MAX_SKIP_COUNT                              ("max_skip_count")
#define GSA_CONFIG_KEYWORD_PLUGIN_RETRIEVAL_TYPE                ("GSA_PLUGIN_RETRIEVAL_TYPE")
#define GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION        ("GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION")
#define GSA_SEARCH_SOURCE_MASK_CONFIG                ("gsa_search_source_mask_config")
#define DVR_PLUGIN_SECTION                           ("DVR_PLUGIN_SECTION")
#define DVR_PLUGIN_CMDC_EVENT_LIST_SEARCH_IN_DVR     ("CMDC_EVENT_LIST_SEARCH_IN_DVR")

DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;
static uint8_t gsaInitCount = 0U;
bool    g_is_cmdc_list_search_in_dvr_enabled = true; /*has to be true by default*/

PRIVATE SYSTEMUTIL_THR_Thread_t f_gsa_task_handle = SYSTEMUTIL_THR_INITIALIZER;
PRIVATE SYSTEMITC_API_QUEUE     f_gsa_ev_queue;

GSA_BASIC_STATUS GSA_Term_Destroy_GSA_Task( void );

SYSTEMUTIL_HDL_ClientID_t f_gsa_client_id;

SYSTEMUTIL_CTX_Context g_gsa_context = NULL;

SYSTEMUTIL_CTX_Context GSA_INT_Get_Context( void );

/* --Task Related-- */

PRIVATE GSA_BASIC_STATUS GSA_INT_Create_GSA_Task( void );
PRIVATE GSA_BASIC_STATUS GSA_INT_Create_GSA_Queue( void );
PRIVATE GSA_BASIC_STATUS GSA_INT_Delete_GSA_Queue( void );

int printError(const char * msg);
int printMsg(const char* msg);
GSA_BASIC_STATUS GSA_ComponentInit_Interenel(void);
GSA_BASIC_STATUS GSA_ComponentTerm(void);
GSA_BASIC_STATUS GSA_TASK_PostNewWork(const GSA_INT_WORKER_THREAD_PAYLOAD *new_work);
static GSA_BASIC_STATUS GSA_ReadConfigFile(void);
SYSTEM_STATUS GSA_SYSTEMUTIL_CTX_FreeMemFunc (void *ptr);
void GSA_DestroyNumSubPrecedence(void);

static GSA_PLUGINMGR_PRECEDENCE_INFO f_gsa_precedence_info[GSA_MAX_NUM_PRECEDENCE];
static uint32_t f_gsa_num_precedences = 0U;
static sem_t f_gsa_task_sem;
static uint32_t f_gsa_search_source_mask = GSA_SEARCH_SOURCE_ALL;

/* This value represents the maximum skip value allowed in a multiple plugin environment. For a single plugin there is no limitation
for the skip count value*/
int32_t g_gsa_max_skip_count = 0U;

GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR g_search_plugin_retrieval_behaviour = GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC;

SYSTEM_STATUS GSA_SYSTEMUTIL_CTX_FreeMemFunc (void *ptr)
{
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;

    GSA_PORT_free(ptr);
    return (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, SEVERITY_NONE,gsa_status));
}

int printMsg(const char* msg)
{
    GSA_DBG_ENTER(("printMsg"));

    GSA_DBG_INFO(("%s",msg));
    return 0;
}

int printError(const char * msg)
{
    GSA_DBG_ENTER(("printError"));

    GSA_DBG_ERROR(("%s",msg));
    return 0;
}

SYSTEMUTIL_CTX_Context GSA_INT_Get_Context( void )
{
    GSA_DBG_ENTER(("GSA_INT_Get_Context"));

    GSA_DBG_INFO(("g_gsa_context = 0x%x",g_gsa_context));

    GSA_DBG_EXIT(0);
    return g_gsa_context;
}

static GSA_BASIC_STATUS GSA_ReadConfigFile(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    char* buffer = NULL;
    uint32_t precedence_index = 0U;
    uint32_t key_index = 0U;
    uint32_t value = 0U;
    uint8_t ** key_name = NULL;
    uint32_t key_value[GSA_MAX_KEY_NAME_FLAGS] = { GSA_PLUGIN_SOURCE_FLAGS_LOCAL,
                                                   GSA_PLUGIN_SOURCE_FLAGS_HOME_NETWORK,
                                                   (GSA_PLUGIN_SOURCE_FLAGS_SERVER_AGGREGATION +
                                                   GSA_PLUGIN_SOURCE_FLAGS_REMOTE_SERVER)
                                                 };

    GSA_DBG_ENTER(("GSA_ReadConfigFile"));

    if (SYSTEMCONFIG_OpenFile(COMPONENT_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        GSA_DBG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
    }
    else
    {
        if (SYSTEMCONFIG_GetIntegerValue(config_handle,(const char *)GSA_GLOBAL_CONFIGURATION,(const char *)GSA_MAX_SKIP_COUNT, (uint32_t*)&g_gsa_max_skip_count) != SYSTEMCONFIG_STATUS_OK)
        {
            GSA_DBG_INFO(("SYSTEMCONFIG_GetIntegerValue failed while reading max skip count"));
            /*Many existing projects are not using skip count API.We need not fail the initialisation in these projects if skip count value is not
                      configured Let us make it zero*/
            g_gsa_max_skip_count = 0;
        }
        /* read the source mask value from gsa.cfg
         *This mask is formed by bitwise OR of all source types except PURCHASE_HISTORY.[gsa.h]
         *because In OSN project for PURCHASE HISTORY the source type is a constant[HEP]
         */
        if (SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                (const char *)GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION,
                                                                (const char *)GSA_SEARCH_SOURCE_MASK_CONFIG,
                                                                (uint32_t*)&f_gsa_search_source_mask) != SYSTEMCONFIG_STATUS_OK)
        {
            GSA_DBG_INFO(("SYSTEMCONFIG_GetIntegerValue failed while reading max skip count"));
            f_gsa_search_source_mask = GSA_SEARCH_SOURCE_ALL;
        }

        if (SYSTEMCONFIG_GetIntegerValue(config_handle,(const char *)GSA_GLOBAL_CONFIGURATION,(const char *)GSA_CONFIG_KEYWORD_PLUGIN_RETRIEVAL_TYPE, (uint32_t *)&g_search_plugin_retrieval_behaviour) != SYSTEMCONFIG_STATUS_OK)
        {
            GSA_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed while reading retreival type"));
            /* If the retreival type is not specified then it should be SYNC by default */
            g_search_plugin_retrieval_behaviour = GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC;
        }
        else
        {
            if((GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC != g_search_plugin_retrieval_behaviour) &&
               (GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC != g_search_plugin_retrieval_behaviour))
            {
                /*
                 * If this value is not configured with proper value, Make it as failure.
                 * Fusion project will not have default value
                 */
                GSA_DBG_ERROR(("plugin retrieval behaviour is not configured with proper value, It is failure"));
                status = GSA_STATUS_NOT_OK;
            }
        }

        if (SYSTEMCONFIG_GetIntegerValue(config_handle,(const char *)GSA_GLOBAL_CONFIGURATION,(const char *)GSA_NUM_PRECEDENCES, &f_gsa_num_precedences) != SYSTEMCONFIG_STATUS_OK)
        {
            GSA_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed"));
        }
        else
        {
            buffer = (char *)GSA_PORT_malloc(strlen("PLUGIN_PRECEDENCE")+3);
            if(NULL != buffer)
            {
                key_name = (uint8_t**)GSA_PORT_malloc(GSA_MAX_KEY_NAME_FLAGS * sizeof(uint8_t *));

                if(NULL != key_name)
                {
                    for(key_index = 0U;key_index < GSA_MAX_KEY_NAME_FLAGS;key_index++)
                    {
                        key_name[key_index] = (uint8_t*)GSA_PORT_malloc(GSA_MAX_KEY_NAME_SIZE * sizeof(uint8_t ));
                    }

                    strncpy((char *)key_name[0],GSA_KEY_LOCAL,strlen(GSA_KEY_LOCAL) + 1U);
                    strncpy((char *)key_name[1],GSA_KEY_HOME_NETWORK,strlen(GSA_KEY_HOME_NETWORK) + 1U);
                    strncpy((char *)key_name[2],GSA_KEY_SERVER,strlen(GSA_KEY_SERVER) + 1U);

                    for(precedence_index = 0U;precedence_index < f_gsa_num_precedences;precedence_index++)
                    {
                        /*Having string length added with 3 as plugins are 32 and so the precedences may increase*/
                        snprintf(buffer,strlen("PLUGIN_PRECEDENCE")+3,"PLUGIN_PRECEDENCE%d",precedence_index+1);

                        /*This is to get the value of gsa_aggregation_flag if enabled or not from gsa.cfg file*/
                        if (SYSTEMCONFIG_GetBooleanValue(config_handle,(const char *)buffer,(const char *)GSA_AGGREGATION_ENABLED,&f_gsa_precedence_info[precedence_index].gsa_aggregation_enabled) != SYSTEMCONFIG_STATUS_OK)
                        {
                            GSA_DBG_ERROR((" SYSTEMCONFIG_GetBooleanValue failed"));
                            break;/*If gsa aggregation flag value not got shouldn't proceed*/
                        }
                        /*As for BASESET configuration there are no precedence for flags*/
                        status = GSA_STATUS_OK;
                        if (SYSTEMCONFIG_GetIntegerValue(config_handle,(const char *)buffer,(const char *)GSA_NUM_SUB_PRECEDENCES, &f_gsa_precedence_info[precedence_index].num_sub_precedences) != SYSTEMCONFIG_STATUS_OK)
                        {
                            GSA_DBG_WARN(("SYSTEMCONFIG_GetIntegerValue failed"));
                            f_gsa_precedence_info[precedence_index].num_sub_precedences = 0U;
                        }
                        else
                        {
                            if(0U != f_gsa_precedence_info[precedence_index].num_sub_precedences)
                            {
                                f_gsa_precedence_info[precedence_index].source_flag_level = GSA_PORT_malloc(sizeof(GSA_PLUGIN_SOURCE_FLAGS) * f_gsa_precedence_info[precedence_index].num_sub_precedences);
                                if(NULL != f_gsa_precedence_info[precedence_index].source_flag_level)
                                {
                                    memset(f_gsa_precedence_info[precedence_index].source_flag_level,0,(sizeof(GSA_PLUGIN_SOURCE_FLAGS) * f_gsa_precedence_info[precedence_index].num_sub_precedences));
                                    for(key_index = 0U;key_index < GSA_MAX_KEY_NAME_FLAGS;key_index++)
                                    {
                                        /*This is to get the precedence value of flags from gsa.cfg file*/
                                        if (SYSTEMCONFIG_GetIntegerValue(config_handle,buffer,(const char *)key_name[key_index],&value) != SYSTEMCONFIG_STATUS_OK)
                                        {
                                            GSA_DBG_INFO(("Key_name %s not found ",key_name[key_index]));
                                        }
                                        else
                                        {
                                            GSA_DBG_INFO(("Key_name %s found ",key_name[key_index]));
                                            f_gsa_precedence_info[precedence_index].source_flag_level[value-1U] |= key_value[key_index];
                                        }
                                    }
                                }
                            }
                        }
                    }

                    for(key_index = 0U;key_index < GSA_MAX_KEY_NAME_FLAGS;key_index++)
                    {
                        GSA_PORT_free(key_name[key_index]);
                    }

                    GSA_PORT_free(key_name);
                }
                GSA_PORT_free(buffer);
            }
        }

        if (SYSTEMCONFIG_GetBooleanValue(config_handle,(const char *)DVR_PLUGIN_SECTION,
                        (const char *)DVR_PLUGIN_CMDC_EVENT_LIST_SEARCH_IN_DVR,
                        &g_is_cmdc_list_search_in_dvr_enabled) != SYSTEMCONFIG_STATUS_OK)
        {
            GSA_DBG_INFO(("SYSTEMCONFIG_GetIntegerValue failed while reading \"is_cmdc_list_search_in_dvr_enabled\""));
            //Setting this value to true if reading the configuration fails
            g_is_cmdc_list_search_in_dvr_enabled = true;
        }

            /* --- Close up... --- */
            /* We're done here - Close up the file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            GSA_DBG_ERROR(("Inside SYSTEMCONFIG_CloseFile\n"));
            status = GSA_STATUS_NOT_OK;
        }
    }

    GSA_DBG_EXIT(status);
    return(status);
}
/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_BASIC_STATUS GSA_ComponentInit_Interenel(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GSA_ComponentInit_Interenel"));

    if(gsaInitCount)
    {
        status = GSA_STATUS_OK;
    }
    else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
    {
        status = GSA_STATUS_FAILED;
    }
    else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(GSA_DIAG_SEGMENT_NAME,
                                                                     GSA_DIAG_SEGMENT_NAME_LEN,
                                                                     NULL,
                                                                     &g_gsaDiagSegId))
    {
        status = GSA_STATUS_FAILED;
    }
    else if(DIAG_LOG_FormatTraceSegment(g_gsaDiagSegId, "", "", "%p %t %f@%l") != DIAG_LOG_STATUS_SUCCESS)
    {
        status = GSA_STATUS_FAILED;
    }
    /* Initialize memory manager */
    else if(GSA_STATUS_OK !=  GSA_PORT_MemInit())
    {
        GSA_DBG_ERROR(("GSA_PORT_MemInit failed"));
        status = GSA_STATUS_OUT_OF_MEMORY;
    }
    /* Create GSE Queue */
    else if(GSA_STATUS_OK != GSA_INT_Create_GSA_Queue())
    {
        GSA_DBG_ERROR(("GSA_INT_Create_GSA_Queue failed"));
        status = GSA_STATUS_OUT_OF_MEMORY;
    }
    /*Intialise systemstring*/
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Init())
    {
        status = GSA_STATUS_NOT_OK;
    }
    /*Intialise sytem time*/
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_Init())
    {
        GSA_DBG_ERROR(("SYSTEMTIME_Init failed Error "));
        status = GSA_STATUS_NOT_OK;
    }
    /*Intialise sytem alaram*/
    else if(SYSTEMALARM_STATUS_OK != SYSTEMALARM_Init())
    {
        GSA_DBG_ERROR(("SYSTEMALARM_Init failed Error "));
        status = GSA_STATUS_NOT_OK;
    }
    else if(GSA_STATUS_OK != GSA_ReadConfigFile())
    {
        GSA_DBG_ERROR(("GSA_ReadConfigFile() failed"));
        status = GSA_STATUS_NOT_OK;
    }
    /*SYSTEMUTIL THR init*/
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        status = GSA_STATUS_NOT_OK;
    }
    /*Intialise systemutil dlist*/
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Init())
    {
        status = GSA_STATUS_NOT_OK;
    }
    /* Start GSA Task */
    else if(GSA_STATUS_OK != GSA_INT_Create_GSA_Task())
    {
        status = GSA_STATUS_NOT_OK;
        GSA_DBG_ERROR(("GSA_INT_Create_GSA_Task failed"));
    }
    /* Initialise param manager. */
    else if(GSA_STATUS_OK != GSA_PARAMMGR_Init())
    {
        GSA_DBG_ERROR(("GSA_PARAMMGR_Init() failed"));
        status = GSA_STATUS_NOT_OK;
    }
    else if(GSA_STATUS_OK != GSA_SESSMGR_Init())
    {
        GSA_DBG_ERROR(("GSA_SESSMGR_Init() failed"));
        status = GSA_STATUS_NOT_OK;
    }
    else if(GSA_STATUS_OK != GSA_PLUGINMGR_Init())
    {
        GSA_DBG_ERROR(("GSA_PLUGINMGR_Init() failed"));
        status = GSA_STATUS_NOT_OK;
    }
    else
    {
        GSA_DBG_INFO(("GSA_ComponentInit_Interenel passed"));
    }

    if(GSA_STATUS_OK == status)
    {
        gsaInitCount ++;
    }

    return status;
}
/********************************************************************************/
GSA_BASIC_STATUS GSA_ComponentTerm(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_ComponentTerm"));

    if(1U != gsaInitCount)
    {
        status = GSA_STATUS_OK;
    }
    else
    {
        if(GSA_STATUS_OK != GSA_Term_Destroy_GSA_Task())
        {
            GSA_DBG_ERROR(("GSA_Term_Destroy_GSA_Task  failed"));
            status = GSA_STATUS_FAILED;
        }

        /*Term pluginmgr*/
        if(GSA_STATUS_OK != GSA_PLUGINMGR_Term())
        {
            GSA_DBG_ERROR(("GSA_PLUGINMGR_Term failed"));
            status = GSA_STATUS_NOT_OK;
        }

        /*Term sessmgr*/
        if(GSA_STATUS_OK != GSA_SESSMGR_Term())
        {
            GSA_DBG_ERROR(("GSA_SESSMGR_Term failed"));
            status = GSA_STATUS_NOT_OK;
        }

        /*Term parammgr*/
        if(GSA_STATUS_OK != GSA_PARAMMGR_Term())
        {
            GSA_DBG_ERROR(("GSA_PARAMMGR_Term failed"));
            status = GSA_STATUS_NOT_OK;
        }

        /*Term sytem alaram*/
        if(SYSTEMALARM_STATUS_OK != SYSTEMALARM_Term())
        {
            GSA_DBG_ERROR(("SYSTEMALARM_Term failed"));
            status = GSA_STATUS_NOT_OK;
        }

        GSA_DestroyNumSubPrecedence();

        /*Term sytem time*/
        if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_Term())
        {
            GSA_DBG_ERROR(("SYSTEMTIME_Term failed"));
            status = GSA_STATUS_NOT_OK;
        }

        if(SYSTEMSTRING_STATUS_OK!= SYSTEMSTRING_Term())
        {
            GSA_DBG_ERROR(("SYSTEMSTRING_Term failed"));
            status = GSA_STATUS_FAILED;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Term())
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Term failed"));
            status = GSA_STATUS_FAILED;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_THR_Term failed"));
            status = GSA_STATUS_FAILED;
        }

        if(GSA_STATUS_OK != GSA_INT_Delete_GSA_Queue())
        {
            GSA_DBG_ERROR(("GSA_INT_Delete_GSA_Queue failed"));
            status = GSA_STATUS_NOT_OK;
        }

        if(GSA_STATUS_OK != GSA_PORT_MemTerm())
        {
            GSA_DBG_ERROR(("GSA_PORT_MemTerm failed"));
            status = GSA_STATUS_FAILED;
        }

        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(g_gsaDiagSegId))
        {
            status = GSA_STATUS_FAILED;
        }

        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Term())
        {
            status = GSA_STATUS_FAILED;
        }

    }

    if(GSA_STATUS_OK == status)
    {
        gsaInitCount--;
    }

    return status;
}




/**********************************************************************************/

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
PRIVATE GSA_BASIC_STATUS GSA_INT_Create_GSA_Queue(void)
{
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_Create_GSA_Queue"));

    sys_status = SYSTEMITC_API_Init();
    if( SYSTEMITC_OK != sys_status )
    {

        GSA_DBG_ERROR(("SYSTEMITC_Init failed satus = %d",sys_status));
        status = GSA_STATUS_NOT_OK;
    }
    else
    {
        sys_status = SYSTEMITC_API_CreateEventQueue(&f_gsa_ev_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_ERROR(("SYSTEMITC_API_CreateEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_STATUS_NOT_OK;
        }
    }

    GSA_DBG_EXIT(status);
    return status;
}

/**********************************************************************************/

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
PRIVATE GSA_BASIC_STATUS GSA_INT_Delete_GSA_Queue(void)
{
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_INT_Delete_GSA_Queue"));

    sys_status = SYSTEMITC_API_DeleteEventQueue(&f_gsa_ev_queue);
    if(SYSTEMITC_OK == sys_status )
    {
        sys_status = SYSTEMITC_API_Term();
        if(SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_ERROR(("SYSTEMITC_API_Term failed with status = %d",sys_status));
            status = GSA_STATUS_NOT_OK;
        }
    }
    else
    {
        GSA_DBG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed with status = %d",sys_status));
        status = GSA_STATUS_NOT_OK;
    }

    GSA_DBG_EXIT(status);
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
PRIVATE GSA_BASIC_STATUS GSA_INT_Create_GSA_Task( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_INT_Create_GSA_Task"));

    if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_gsa_task_handle,"gsa.cfg","GSA_TASK"))
    {
        GSA_DBG_ERROR(( "SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed "));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&g_gsa_context,
                                               GSA_PORT_malloc,
                                               GSA_SYSTEMUTIL_CTX_FreeMemFunc,
                                               (SYSTEMUTIL_CTX_PrintMsgFunc)printMsg,
                                               (SYSTEMUTIL_CTX_PrintErrFunc)printError))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed "));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Init())
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Init failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_CreateClient(&f_gsa_client_id,g_gsa_context))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_CreateClient failed"));
    }
    else
    {

        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&f_gsa_task_handle,
                                                                    SYSTEMUTIL_THR_STATE_JOINABLE) )
        {
            GSA_DBG_ERROR(("Failed to initialise thread to detatched/joinable state"));
        }
        else
        {
            if( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create( &f_gsa_task_handle,
                                                                "GSE TASK",
                                                                GSA_Task,
                                                                NULL,
                                                                g_gsa_context))
            {
                GSA_DBG_ERROR(("Creating GSA Task failed"));
            }
            else
            {
                status = GSA_STATUS_OK;
            }
        }
    }

    GSA_DBG_INFO(("[Exit_status] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*****************************************************************************/
GSA_BASIC_STATUS GSA_Term_Destroy_GSA_Task( void )
{
    SYSTEM_STATUS apiStatus;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_INT_WORKER_THREAD_PAYLOAD new_work = {GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_INVALID,NULL,NULL};
    int sem_value = -1;
    int sem_init_return_value;

    GSA_DBG_ENTER(("GSA_Term_Destroy_GSA_Task"));

    sem_init_return_value = sem_init(&f_gsa_task_sem, 0, 0U);

    apiStatus = SYSTEMITC_API_PostEvent( &f_gsa_ev_queue,
                                     GSA_EV_STOP_THREAD,
                                     &new_work,
                                     sizeof(GSA_INT_WORKER_THREAD_PAYLOAD) );
    if(SYSTEMITC_OK != apiStatus)
    {
        GSA_DBG_ERROR(("SYSTEMITC_API_PostEvent failed"));
        status = GSA_STATUS_FAILED;
    }
    else
    {
        sem_value = sem_wait(&f_gsa_task_sem);
        if(0 == sem_value)
        {
            (void) SYSTEMUTIL_THR_Join(&f_gsa_task_handle, NULL);

            if(SYSTEMUTIL_HDL_DestroyClient(f_gsa_client_id)!= SYSTEMUTIL_STATUS_OK)
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_DestroyClient failed"));
            }

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Term())
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Term failed"));
            }

            apiStatus = SYSTEMUTIL_CTX_ContextDestroy(g_gsa_context);
            if(SYSTEMUTIL_STATUS_OK != apiStatus)
            {
                status = GSA_STATUS_FAILED;
            }
        }
    }

    if(0 == sem_init_return_value)
    {
        (void) sem_destroy(&f_gsa_task_sem);
    }

    return status;
}



/******************************************************************************/
/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
GSA_BASIC_STATUS GSA_TASK_PostNewWork(const GSA_INT_WORKER_THREAD_PAYLOAD *new_work)
{
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    GSA_DBG_ENTER(("GSA_TASK_PostNewWork"));


    if( NULL != new_work )
    {
        GSA_DBG_INFO(("Work_type = %d", new_work->type));

        sys_status = SYSTEMITC_API_PostEvent( &f_gsa_ev_queue,
                                              GSA_EV_NEW_WORK,
                                              new_work,
                                              sizeof(GSA_INT_WORKER_THREAD_PAYLOAD) );
        if( SYSTEMITC_OK == sys_status)
        {
            status = GSA_STATUS_OK;
        }
        else
        {
            GSA_DBG_ERROR(("SYSTEMITC_API_PostEvent Failed with sys_status = %d", sys_status ));
            status = GSA_STATUS_NOT_OK;
        }
    }
    GSA_DBG_INFO(("[Exit_Status]status = %d.", status));
    GSA_DBG_EXIT(status);
    return status;
}




/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void* GSA_Task(void *pdata)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;
    GSA_INT_WORKER_THREAD_PAYLOAD payload;
#ifdef ENABLE_LP64_SUPPORT	
    size_t payloadsize;
    uintptr_t msg_event;
#else
    uint32_t payloadsize;
    uint32_t msg_event;
#endif
    uint32_t task_flag = 1U;

    GSA_DBG_ENTER(("GSA_Task"));
    status = status;/*To Remove PC Lint warning*/
    /*Misra*/
    pdata = pdata;

    while(task_flag)
    {
        sys_status = SYSTEMITC_API_PendEvent( &f_gsa_ev_queue,
                                              SYSTEMITC_API_PEND_FOREVER );
        if(SYSTEMITC_OK != sys_status)
        {
            GSA_DBG_ERROR(("SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", sys_status ));
            (void)sleep(2U);
        }
        else
        {
            payloadsize = sizeof(GSA_INT_WORKER_THREAD_PAYLOAD);
            sys_status = SYSTEMITC_API_ReadEvent( &f_gsa_ev_queue,
                                                  &msg_event,
                                                  &payload,
                                                  &payloadsize );
            if ( SYSTEMITC_OK == sys_status )
            {
                /* handle events if any */
                switch (msg_event)
                {
                    case GSA_EVENT_TEMP:
                        break;

                    case GSA_EV_NEW_WORK:
                        payload.handler(payload.type, payload.pHandler_param);
                        break;

                    case GSA_EV_STOP_THREAD:
                        task_flag = 0U;
                        break;

                    default:
                        GSA_DBG_INFO(( "case Default, %d!!!", msg_event));
                        break;
                }
            }
            else
            {
                GSA_DBG_INFO(("SYSTEMITC_API_ReadEvent. sys_status = 0x%X", sys_status));
            }
        }
    }
    sem_post(&f_gsa_task_sem);
    GSA_DBG_EXIT(status);
    return (void*)0;
}

GSA_BASIC_STATUS GSA_GetPrecedenceInfo(uint32_t * gsa_num_precedences , GSA_PLUGINMGR_PRECEDENCE_INFO * precedence_info )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t precedence_index = 0U;
    uint32_t sub_precedence_index = 0U;

    GSA_DBG_ENTER(("GSA_GetPrecedenceInfo"));

    if((NULL != gsa_num_precedences) && (NULL != precedence_info))
    {
        *gsa_num_precedences = f_gsa_num_precedences;
        GSA_DBG_INFO(("The number of precedences are %d ",*gsa_num_precedences));

        memset(precedence_info,0,(sizeof(GSA_PLUGINMGR_PRECEDENCE_INFO)*GSA_MAX_NUM_PRECEDENCE));

        for(precedence_index = 0U; precedence_index < *gsa_num_precedences; precedence_index++)
        {
            memcpy(&precedence_info[precedence_index],&f_gsa_precedence_info[precedence_index],sizeof(GSA_PLUGINMGR_PRECEDENCE_INFO));

            for(sub_precedence_index = 0;sub_precedence_index < f_gsa_precedence_info[precedence_index].num_sub_precedences;sub_precedence_index++)
            {
                precedence_info[precedence_index].source_flag_level[sub_precedence_index] = f_gsa_precedence_info[precedence_index].source_flag_level[sub_precedence_index];
                GSA_DBG_INFO(("The source flag with sub precedence index %d is %d ",sub_precedence_index,precedence_info[precedence_index].source_flag_level[sub_precedence_index]));
            }
        }
    }
    else
    {
        status = GSA_STATUS_NOT_OK;
    }

    GSA_DBG_EXIT(status);
    return(status);

}

void GSA_DestroyNumSubPrecedence(void)
{
    uint32_t precedence_index = 0U;

    GSA_DBG_ENTER(("GSA_DestroyNumSubPrecedence"));

    for(precedence_index = 0U;precedence_index < f_gsa_num_precedences;precedence_index++)
    {
        if(0U != f_gsa_precedence_info[precedence_index].num_sub_precedences)
        {
            if(NULL != f_gsa_precedence_info[precedence_index].source_flag_level)
            {
                GSA_PORT_free(f_gsa_precedence_info[precedence_index].source_flag_level);
            }
        }
    }
}

uint32_t GSA_GetGsaClientId(void)
{
    return (f_gsa_client_id);
}

uint32_t GSA_ReadSourceMask(void)
{
    return (f_gsa_search_source_mask);
}

/*DONE*/

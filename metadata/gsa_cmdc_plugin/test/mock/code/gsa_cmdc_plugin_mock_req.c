/*
*
*    File name : gsa_equest_api.c
*
*    Ver :1.0
*
*    Author :Raviteja Kamath
*
*    Description : Mock CMDC request APIs
*
*/
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
/*General Includes*/

#include "system_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

#include "cmdc_api.h"
#include "gsa_cmdc_plugin_mock_resp.h"
#include "cmdc_api_pb.h"

CMDC_API_PropertyCollection_Handle f_propCollectionHandle=0u;

#define CMDC_DUMMY_EVENT 0x50000020U

#define CMDC_TASK_NAME           "CMDC_TASK"
#define CMDC_CONFIG_FILE        "cmdc.cfg"
typedef struct
{
    CMDC_API_Request_Handle request_handle;
    CMDC_API_UserTag           user_tag;
    CMDC_API_ResponseListenerCb     callback;

}callback_register_struct;


static uint32_t                                        cmdcInitCounter = 0U;

static CMDC_API_Client_Handle              f_client_handle=0u;

static CMDC_API_Request_Handle           f_request_handle=0u;

callback_register_struct callback_register_list[128];



#define CMDC_IsInitialized()            ((cmdcInitCounter > 0U) ? true : false)

SYSTEMUTIL_THR_Thread_t g_cmdc_thread;

uint32_t    base_stack[1024];

void* f_cmdc_task_stack;

SYSTEMUTIL_CTX_Context g_cmdc_thread_context;

static void* CMDC_Task(void *p);

SYSTEMITC_API_QUEUE f_cmdc_event_queue;

void testcmdccallback(uint32_t* cmdc_payload);



SYSTEM_STATUS CMDC_API_Init(void)
{

    SYSTEM_STATUS           task_status = CMDC_API_STATUS_OK;

    cmdcInitCounter++;

    f_cmdc_task_stack = &base_stack;

    SYSTEMITC_API_Init();
    SYSTEMLOCATOR_Init();
    SYSTEMSTRING_Init();

    task_status = SYSTEMITC_API_CreateEventQueue(&f_cmdc_event_queue );

    if(task_status == SYSTEMITC_OK)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                                &g_cmdc_thread,
                                                                CMDC_CONFIG_FILE,
                                                                CMDC_TASK_NAME))
        {
            /* allocate the memory for the stack */
            task_status = SYSTEMUTIL_THR_SetStack(&g_cmdc_thread,
                                              g_cmdc_thread.stacksize,
                                              f_cmdc_task_stack);


            if(task_status == SYSTEMUTIL_STATUS_OK)
            {
            printf("set stack stacksize %u  f_cmdc_task_stack 0x%X\n", g_cmdc_thread.stacksize,f_cmdc_task_stack);
                /* Create the Thread */
                task_status = SYSTEMUTIL_THR_Create(&g_cmdc_thread,
                                                CMDC_TASK_NAME,
                                                CMDC_Task,
                                                NULL,
                                                g_cmdc_thread_context);
                if(task_status != SYSTEMUTIL_STATUS_OK)
                {
                    printf("SYSTEMUTIL_THR_Create failed status 0x%X\n", task_status);
                }
            }
            else
            {
                    printf("SYSTEMUTIL_THR_SetStack failed status 0x%X\n", task_status);
            }
        }
        else
        {
            printf("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed\n");
        }
    }
    else
    {
        printf("Queue creation failed status 0x%X\n", task_status);
    }

        set_prop();

    return task_status;

}

static void* CMDC_Task(void *p)
{
    SYSTEM_STATUS       status;
    uint32_t        event_payload_data;
    uint32_t            event;
    uint32_t*             event_payload;
    uint32_t            payload_length;
    bool                flag = true;

    (void) p;

    while (flag)
    {
        event_payload = &event_payload_data;
        status = SYSTEMITC_API_PendEvent(&f_cmdc_event_queue, SYSTEMITC_API_PEND_FOREVER);
        if(status == SYSTEMITC_OK)
        {
            payload_length = sizeof(event_payload_data);

            printf("posting CMDC event length\n");

            status  = SYSTEMITC_API_ReadEvent(
                                          &f_cmdc_event_queue,
                                          &event,
                                          event_payload,
                                          &payload_length);

            printf("event -  0x%X\n",event);

            if(status == SYSTEMITC_OK)
            {
                switch(event)
                {
                    case CMDC_DUMMY_EVENT:
                    {
                        printf("event - CMDC_DUMMY_EVENT\n");
                        testcmdccallback(event_payload);
                    }
                    break;
                }
            }
        }
    }
}

void testcmdccallback(uint32_t* cmdc_payload)
{
    uint32_t i;
    CMDC_API_Notify_Response_t cmdc_response;

    for(i=0;i<=f_request_handle;i++)
    {
        if(callback_register_list[i].request_handle == (CMDC_API_Request_Handle)*cmdc_payload)
        {
            cmdc_response.request_handle = callback_register_list[i].request_handle;
            cmdc_response.response_handle = 100;
            cmdc_response.error_response = NULL;
            cmdc_response.user_tag = callback_register_list[i].user_tag;
            callback_register_list[i].callback(&cmdc_response);
            break;
        }
    }
}
SYSTEM_STATUS CMDC_API_Terminate(void)
{

    SYSTEM_STATUS status = CMDC_API_STATUS_OK;

    if(true == CMDC_IsInitialized())
    {
        cmdcInitCounter--;

        SYSTEMLOCATOR_Term();
        SYSTEMSTRING_Term();
    }

    return status;

}

SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                       uint32_t num_sort_criteria,
                                       CMDC_API_Sort_Type_t *sort_params )
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_OK;

    return status;
}

SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,CMDC_API_Client_Handle *client_handle)
{

    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    printf("CMDC_API_Register_Client\n");

    if ((component_name == NULL) || (client_handle == NULL))
    {
        printf("Invalid parameters passed\n");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized\n");
    }
    else
    {
    *client_handle = ++f_client_handle;
        printf("Client %s successfully registered; clientHandle = 0x%x\n", component_name, *client_handle);
        status = CMDC_API_STATUS_OK;
    }

    return status;

}
SYSTEM_STATUS CMDC_API_UnRegister_Client(CMDC_API_Client_Handle client_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;

    return status;
}



SYSTEM_STATUS CMDC_API_Create_RequestHandle( CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle *request_handle)
{

    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    static int count=0;

    if (request_handle == NULL)
    {
        printf("Invalid parameters passed\n");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized\n");
    }
    else
    {
    *request_handle = ++f_request_handle;
    callback_register_list[count].request_handle=*request_handle;
	count++;
        printf("request_handle %x successfully created\n", *request_handle);
        status = CMDC_API_STATUS_OK;
    }

    return status;

}


SYSTEM_STATUS CMDC_API_Create_PropertyCollection(CMDC_API_Client_Handle client_handle,uint32_t numpropIDs,uint32_t * propIDList,CMDC_API_PropertyCollection_Handle *propCollectionHandle )
{

	SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    if ((propIDList == NULL) || (propCollectionHandle == NULL))
    {
        printf("Invalid parameters passed\n");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized\n");
    }
    else
    {
    *propCollectionHandle = ++f_propCollectionHandle;

        printf("PropertyCollection %x successfully created\n", *propCollectionHandle);
        status = CMDC_API_STATUS_OK;
    }

    return status;

}


SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,uint32_t num_filters,CMDC_API_Filter_Info_t *filter_info )
{

    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    if ((request_handle == 0) || (num_filters == 0))
    {
        printf("Invalid parameters passed\n");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized\n");
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

        printf("CMDC status 0x%X\n",status);

    return status;

}

SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,CMDC_API_Config_Parameter_Name_t configPropName,void * configPropValue)
{

	int i;

    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    if ((configPropValue == NULL) || (configPropName >= CMDC_API_CONFIG_PARAM_END))
    {
        printf("Invalid parameters passed");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized");
    }
    else
    {
        for(i=0;i<=f_request_handle;i++)
        {
            if(callback_register_list[i].request_handle == request_handle)
            {
                callback_register_list[i].user_tag = ((CMDC_API_Request_Config_Params_t*)configPropValue)->user_tag;
                callback_register_list[i].request_handle = request_handle;
                callback_register_list[i].callback = ((CMDC_API_Request_Config_Params_t*)configPropValue)->callback;
                                    printf("request_handle %x successfully configured\n", request_handle);
                                     status = CMDC_API_STATUS_OK;
                                     break;
            }
        }
    }

    return status;

}

SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    SYSTEM_STATUS post_status = SYSTEMITC_NOT_OK;
    uint32_t ret_eve;
    CMDC_API_Request_Handle cmdc_payload;
    uint32_t i;

    printf("CMDC_API_Request_Perform\n");

    if (request_handle == CMDC_API_INVALID_HANDLE)
    {
        printf("Invalid parameters passed");
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        printf("CMDC is not initialized\n");
    }
    else
    {
        status = CMDC_API_STATUS_OK;

        for(i=0;i<=f_request_handle;i++)
        {
            if(callback_register_list[i].request_handle == request_handle)
            {
                cmdc_payload = request_handle;

                post_status = SYSTEMITC_API_PostEvent (
                                              &f_cmdc_event_queue,
                                              CMDC_DUMMY_EVENT,
                                              &cmdc_payload,
                                              sizeof(cmdc_payload));


                printf("mdm CMDC post status 0x%X\n",post_status);
                break;
            }
        }
    }

    return status;

}


SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle)
{

	return  CMDC_API_STATUS_OK;

}
	
SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle)
{

	return  CMDC_API_STATUS_OK;
	
}

SYSTEM_STATUS CMDC_API_Create_PropertyId(uint8_t* object_name,
                                         uint8_t* property_name,
                                         uint32_t* prop_id)
{

	return  CMDC_API_STATUS_OK;
	
}	

SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle)					
{

	return  CMDC_API_STATUS_OK;
	
}	

SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                             uint32_t num_sort_criteria,
                                             CMDC_API_Sort_Info_t *sort_info )
{
	return  CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                              uint32_t filter_sort_name,
                                              CMDC_API_Filter_Params_t *filter_sort_config_info)
											  
{

	return  CMDC_API_STATUS_OK;
	
}

SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle, CMDC_API_PropertyCollection_Handle propCollectionHandle)

{
    return  CMDC_API_STATUS_OK;

}

SYSTEM_STATUS CMDC_API_Create_PropertyLocator (CMDC_API_Object_Handle object_handle,
                                                           uint32_t property_id,
                                                           uint32_t index,
                                                           uint32_t *numElmts,
                                                           SYSTEMLOCATOR_Handle* values )
{
    return  CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
            return  CMDC_API_STATUS_OK;

}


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
*  Project Name        :
*  Task/Module Name    :
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"


#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"

#include "gsa_types.h"
#include "gsa_test_header.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "gsa_plugin_data.h"
#include "gsa_test_interfaces.h"


#define SETSTRING(cri,idx,val,source,str)  \
{ \
	cri[idx].type = val;\
	cri[idx].data.string_data.string.plain_string.pString = malloc(strlen(str));\
	strcpy(cri[idx].data.string_data.string.plain_string.pString,str); \
	cri[idx].data.string_data.string.plain_string.string_len = strlen(str);\
	cri[idx].sources = source;\
}

static char query_values_1[10] = {6,2,3,4,5,7,1,2,3,4};

static char query_values_2[10] = {6,2,3,4,5,7,1,2,3,4};

static char query_values_3[10] = {6,2,3,4,5,7,1,2,3,4};

static char query_total[10] = {18,6,0,0,0};


typedef struct
{
    GSA_START_PARAM_QUERY_STATUS     query_status;
    GSA_TEST_BOOLEAN                      multiple_Plugin;
}GSA_TEST_START_QUERY_USER_CNXT;

typedef struct
{
    GSA_OPERATION_HANDLE op_handle;
    GSA_START_PARAM_QUERY_STATUS query_status;
}GSA_TEST_START_QUERY_MSG_PAYLOAD;

typedef struct
{
    GSA_OPERATION_HANDLE op_handle;
    GSA_START_PARAM_QUERY_STATUS query_status;
}GSA_TEST_RETRIEVE_QUERY_MSG_PAYLOAD;

typedef struct
{
    uint32_t available_Results;
    GSA_RESULT_DATA_QUERY_SET *p_sort_result_query;
	GSA_PARAM_TYPE param_type;
    GSA_RETRIEVE_PARAM_STATUS expected_status;
}GSA_TEST_RETREIVE_USER_CNXT;

typedef enum
{
    GSA_TEST_QUERY_MSG_START_VALUE,
    GSA_TEST_QUERY_MSG_START_SUCCES,
    GSA_TEST_QUERY_MSG_START_FAILURE,
    GSA_TEST_QUERY_MSG_GET_PARAM_VALUES,
    GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED,
    GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES,
    GSA_TEST_QUERY_MSG_STOP,
    GSA_TEST_QUERY_MSG_STOP_SUCCESS,
    GSA_TEST_QUERY_MSG_STOP_FAILURE,
    GSA_TEST_QUERY_MSG_CLOSE_SUCCESS,
    GSA_TEST_QUERY_MSG_CLOSE_FAILURE,
    GSA_TEST_QUERY_MSG_LAST_VALUE
}GSA_TEST_QUERY_MSG_LIST;

typedef enum
{
    GSA_TEST_QUERY_TOATL_RESULTS,
    GSA_TEST_QUERY_PLUGIN_1_RESULTS,
    GSA_TEST_QUERY_PLUGIN_2_RESULTS,
    GSA_TEST_QUERY_PLUGIN_3_RESULTS
}GSA_TEST_QUERY_PLUGIN_DATA;

PRIVATE uint32_t f_test_search_user_ctx = 904830;
/*PRIVATE SYSTEMUTIL_THR_Thread_t f_gse_dummy_plugin_task_handle = SYSTEMUTIL_THR_MUTEX_INITIALIZER;*/
PRIVATE SYSTEMITC_API_QUEUE     f_gse_dummytask_ev_queue;
PRIVATE uint32_t                F_gsaTeStRetreaVeTaSkStack;
extern SYSTEMITC_API_QUEUE             f_gsa_test_thread_queue;
PRIVATE GSA_OPERATION_HANDLE    f_Search_handle1;
extern uint32_t final_nb_results;
extern int param_bag_flag;
extern int param_bag_flag1;
extern int param_bag_flag2;
extern int param_bag_flag3;

static int SetSICriteria_query( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    int *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_SI,"event");
	*l_index+=1;
    return 0;
}
/*---------------------------------------------------------------------------------*/
static int SetDVR_Criteria_query( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    int *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_DVR,"event");
	*l_index+=1;
    return 0;
}

/*-------------------------------------------------------------------------------------*/
static int SetVOD_Criteria_query( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    int *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_VOD,"event");
	*l_index+=1;
    return 0;
}

/*------------------------------------------------------------------------------*/
static int SetSI_DVR_VOD_Criteria_query( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    int *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,(GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD),"event");
	*l_index+=1;
    return 0;
}
/*--------------------------------------------------------------------------------*/
static int Set_PDL_Criteria_query( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    int *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_PDL,"event");
	*l_index+=1;
    return 0;
}
 GSA_BASIC_STATUS GSA_TEST_Init_Thread_queue_query(void)
{
    SYSTEM_STATUS    sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    {
        printf("GSA_TEST_Init_Thread_queue\n");
        sys_status = SYSTEMITC_API_Init();
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "SYSTEMITC_API_Init",
                      "SYSTEMITC_API_Init Failed. sys_status = %d", sys_status ));
            status = GSA_STATUS_FAILED;

        }


    }while(0);
    return status;
}
/*-----------------------------------------------------------------------------------*/
 GSA_BASIC_STATUS GSA_TEST_Delete_Thread_queue_query(void)
{

    SYSTEM_STATUS    sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    printf("Inside GSA_TEST_Delete_Thread_queue\n");
    do
    {
        sys_status = SYSTEMITC_API_DeleteEventQueue(&f_gsa_test_thread_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "SYSTEMITC_API_DeleteEventQueue",
                      "SYSTEMITC_API_DeleteEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_STATUS_FAILED;
            break;
        }
    }while(0);
    return status;

}

/*------------------------------------------------------------------------------*/
 GSA_BASIC_STATUS GSA_TEST_Thread_Queue_Create_query(void)
{
    SYSTEM_STATUS    sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    printf("Inside GSA_TEST_Create_DUMMY_PLUGIN_Queue\n");
    do
    {
        sys_status = SYSTEMITC_API_CreateEventQueue(&f_gsa_test_thread_queue);
        if( SYSTEMITC_OK != sys_status )
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_INT_Create_GSA_Queue",
                      "SYSTEMITC_API_CreateEventQueue Failed with sys_status = %d", sys_status ));
            status = GSA_STATUS_FAILED;
            break;
        }
    }while(0);

    return status;
}
/*------------------------------------------------------------------------------*/
static GSA_BASIC_STATUS sendMessageToTestTask( GSA_TEST_QUERY_MSG_LIST event, void* msg, uint32_t size )
{
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<sendMessageToTestTask>\n",
              "Entry." ));
        printf("event = %d\n",event);
        printf("size = %d\n",size);
        sys_status = SYSTEMITC_API_PostEvent( &f_gsa_test_thread_queue,
                                              event,
                                              msg,
                                              size );
        if( SYSTEMITC_OK == sys_status)
        {
            status = GSA_STATUS_OK;
        }
        else
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_TASK_PostNewWork",
                      "SYSTEMITC_API_PostEvent Failed with sys_status = %d", sys_status ));
            status = GSA_STATUS_NOT_OK;
        }
    return status;
}

GSA_API_STATUS GSA_Param_Query_Close_CB (GSA_OPERATION_HANDLE query_handle,
                                                                   GSA_PARAM_QUERY_CLOSE_STATUS status,
                                                                   GSA_USER_COOKIE user_ctx)
{

    printf("Inside GSA_Param_Query_Close_CB\n");
    if( GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS ==  status )
    {
        printf("GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS\n");
        CU_ASSERT(1);
    }
    else
    {
        printf("GSA_PARAM_QUERY_CLOSE_STATUS_FAILED\n");
        CU_ASSERT(0);
    }

}

GSA_API_STATUS GSA_Param_Query_Close_CB_1 (GSA_OPERATION_HANDLE query_handle,
                                                                   GSA_PARAM_QUERY_CLOSE_STATUS status,
                                                                   GSA_USER_COOKIE user_ctx)
{

    GSA_TEST_QUERY_MSG_LIST             event;
    GSA_TEST_START_QUERY_MSG_PAYLOAD   *pStart_msg_payload;
    GSA_BASIC_STATUS                    gsa_status = GSA_STATUS_OK;
    GSA_TEST_BOOLEAN                         sendMesg = GSA_TEST_FALSE;

    printf("Inside GSA_Param_Query_Close_CB_1\n");
    if( GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS ==  status )
    {
        printf("GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS\n");
        event = GSA_TEST_QUERY_MSG_CLOSE_SUCCESS;
        CU_ASSERT(1);
    }
    else
    {
        printf("GSA_PARAM_QUERY_CLOSE_STATUS_FAILED\n");
        event = GSA_TEST_QUERY_MSG_CLOSE_FAILURE;
        CU_ASSERT(0);
    }

    pStart_msg_payload = (GSA_TEST_START_QUERY_MSG_PAYLOAD *)malloc(sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));

    printf("Event Being passed :%d\n",event);
    /*send the msg*/
    gsa_status = sendMessageToTestTask(event,
                                        pStart_msg_payload,
                                        sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));
    if(GSA_STATUS_OK != gsa_status)
    {
        printf("sendMessageToTestTask failed\n");
        gsa_status = GSA_STATUS_NOT_OK;
    }
    (void)free(pStart_msg_payload);

}

GSA_API_STATUS GSA_TEST_Start_Param_Query_Notify_CB(GSA_OPERATION_HANDLE query_handle,
                                                                           GSA_START_PARAM_QUERY_STATUS status,
                                                                           GSA_USER_COOKIE user_ctx)
{

    GSA_TEST_START_QUERY_USER_CNXT     *pStart_User_cnxt;
    GSA_TEST_START_QUERY_MSG_PAYLOAD   *pStart_msg_payload;
    GSA_TEST_QUERY_MSG_LIST             event;
    GSA_BASIC_STATUS                    gsa_status = GSA_STATUS_OK;
    GSA_TEST_BOOLEAN                         sendMesg = GSA_TEST_FALSE;
    uint32_t                            param_index;
    GSA_TEST_BOOLEAN                         cmp_flag = GSA_TEST_FALSE;


    pStart_User_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)user_ctx;

    printf("Inside GSA_TEST_Start_Param_Query_Notify_CB\n");
    if(pStart_User_cnxt->query_status == status)
    {
        printf("GSA_START_PARAM_QUERY_STATUS_SUCCESS\n");
        event = GSA_TEST_QUERY_MSG_START_SUCCES;
        sendMesg = GSA_TEST_TRUE;
        CU_ASSERT(1);
    }
    else if(GSA_START_PARAM_QUERY_STATUS_INITIATED == status)
    {
        printf("GSA_START_PARAM_QUERY_STATUS_INITIATED\n");
        sendMesg = GSA_TEST_FALSE;
        CU_ASSERT(1);
    }
    else
    {
        printf("GSA_TEST_START_PARAM_QUERY_NOTIFY_CB Failed\n");
        printf("Value of Status from CB:%d\n",status);
        event = GSA_TEST_QUERY_MSG_START_FAILURE;
        sendMesg = GSA_TEST_TRUE;
        CU_ASSERT(0);
    }
#if 0
    if()

    if(pStart_User_cnxt->multiple_Plugin == GSA_TEST_FALSE)
    {
        for(param_index = 0;param_index > nb_params ;param_index++)
        {
            if(pParam_value_map[param_index].nb_values == query_values_1[param_index])
            {
                printf("Success, same vales being passed\n");
                cmp_flag = GSA_TEST_TRUE;
            }
            else
            {
                printf("Values dont match\n");
                cmp_flag = GSA_TEST_FALSE;
                break;
            }
        }
    }
    else
    {
        /*Yet to complete this part coding*/
        cmp_flag = GSA_TEST_TRUE;
    }

    if(cmp_flag == GSA_TEST_TRUE)
    {
        event = GSA_TEST_QUERY_MSG_START_SUCCES;
    }
    else
    {
        event = GSA_TEST_QUERY_MSG_START_FAILURE;
    }
#endif
    pStart_msg_payload = (GSA_TEST_START_QUERY_MSG_PAYLOAD *)malloc(sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));

    if(sendMesg == GSA_TEST_TRUE)
    {
        printf("Event Being passed :%d\n",event);
        /*send the msg*/
        gsa_status = sendMessageToTestTask(event,
                                            pStart_msg_payload,
                                            sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));
        if(GSA_STATUS_OK != gsa_status)
        {
            printf("sendMessageToTestTask failed\n");
            gsa_status = GSA_STATUS_NOT_OK;
        }
        (void)free(pStart_msg_payload);

    }
    else
    {
        printf("No message posted back to test thread\n");
    }
}



GSA_API_STATUS GSA_TEST_Param_Query_Retreive_Values_CB (GSA_OPERATION_HANDLE query_handle,
                                                                   GSA_RESULT_SYSTEM_DLIST value_list,
                                                                   GSA_RETRIEVE_PARAM_STATUS status,
                                                                   uint32_t nb_elem,
                                                                   GSA_USER_COOKIE user_ctx)
{
    uint32_t                             number_of_nodes;
    uint32_t                             l_index;
    SYSTEM_STATUS                        sys_status;
    SYSTEMLANG_ISO639                    language;
    GSA_TEST_QUERY_MSG_LIST              event;
    SYSTEMUTIL_DLIST_ListNode_t          p_result_node;
    SYSTEMSTRING_Handle                  system_string_handle_to_compare;
    SYSTEMSTRING_CompareResult           systesm_string_comapre_result;
    GSA_RESULT_PARAM_VALUE               *p_gsa_query_result_data;
    GSA_TEST_RETREIVE_USER_CNXT          *p_retrieve_query_result_set;
    GSA_BASIC_STATUS                     gsa_status = GSA_STATUS_OK;
    GSA_TEST_RETRIEVE_QUERY_MSG_PAYLOAD  *pRetrieve_msg_payload  = NULL;
    GSA_TEST_BOOLEAN                          data_equal = GSA_TEST_FALSE;
    GSA_RESULT_DATA_QUERY_SET            *sorted_query_result_cb;

    printf("Inside GSA_TEST_Param_Query_Retreive_Values_CB\n");
    printf("Value of nb_elem :%d\t, Status:%d\n List hanlde = 0x%x",nb_elem,status,value_list);

/*Result from the all the plugins are failed*/

        /*Initailising value of Msg_payload*/
        pRetrieve_msg_payload = malloc(sizeof(GSA_TEST_RETRIEVE_QUERY_MSG_PAYLOAD));
        if(pRetrieve_msg_payload)
        {
            pRetrieve_msg_payload->op_handle = query_handle;
        }


        p_retrieve_query_result_set = (GSA_TEST_RETREIVE_USER_CNXT *)user_ctx;

        sorted_query_result_cb = p_retrieve_query_result_set->p_sort_result_query;


        if(status == p_retrieve_query_result_set->expected_status)
        {
            /*All the plugin returns zero result so we are retruing status OK */
            if(nb_elem == 0)
            {
                data_equal = GSA_TEST_TRUE;
            }
            else
            {
                sys_status = SYSTEMUTIL_DLIST_Count(value_list,
                                                                &number_of_nodes);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    CU_FAIL("failed to get the list count");
                    event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;

                }
                printf("\n%d nb_elem value\n ",nb_elem);
                printf("\n%d nodes are avalibale in the list \n",number_of_nodes);

               /*Create the lang handle*/
                sys_status = SYSTEMLANG_MapIso639("eng",&language);
                if(SYSTEMLANG_STATUS_OK != sys_status)
                {
                    printf("SYSTEMLANG_MapIso639 failed\n");
                }
             }

            for(l_index = 0U;l_index < nb_elem;l_index++)
            {

                /*take the first node*/
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(value_list,
                                                                 &p_result_node);
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x\n",sys_status);
                    event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
                    break;
                }
                printf("Got the 0x%x node from the list node for l_index %d\n",p_result_node,l_index);

                //p_final_gsa_data = (GSA_RESULT_ELEM*)p_result_node->pvListNodeData;

                p_gsa_query_result_data = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);

                if( (p_gsa_query_result_data->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                    (p_gsa_query_result_data->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH))
                {

                     sys_status = SYSTEMSTRING_Create(sorted_query_result_cb->data_element_query[l_index].str,
                                                 strlen(sorted_query_result_cb->data_element_query[l_index].str),
                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                 language,
                                                 GSA_TEST_TRUE,
                                                 &system_string_handle_to_compare);
                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        printf("SYSTEMSTRING_Create for the compare sorted data failed\n");
                        gsa_status = GSA_STATUS_NOT_OK;
                        break;
                    }
                    else
                    {
                        printf("SYSTEMSTRING_Create passed for sorted data.. handle = 0x%X for l_index = %d\n",
                                                 system_string_handle_to_compare,
                                                                l_index);
                    }

                    sys_status = SYSTEMSTRING_Compare(system_string_handle_to_compare,
                                                      (SYSTEMSTRING_Handle *)p_gsa_query_result_data->data.string_data.string.system_string,
                                                       language,
                                                       &systesm_string_comapre_result);


                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);

                        break;
                    }
                    else
                    {
                        printf("\nSystem string Compare successsfull %X\n",sys_status);

                    }

                    printf("GSA_TEST_Param_Query_Retreive_Values_CB Value of Result_comp:%d\n\n",systesm_string_comapre_result);

                    if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == systesm_string_comapre_result)
                    {
                        printf("GSA_TEST_Param_Query_Retreive_Values_CB Success the hanldes are same\n");
                        data_equal = GSA_TEST_TRUE;
                    }
                    else
                    {
                        printf("GSA_TEST_Param_Query_Retreive_Values_CB Failure both are different\n\n");
                        data_equal = GSA_TEST_FALSE;
                        CU_ASSERT(0);
                        break;
                    }
                }

                else if((p_gsa_query_result_data->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&
                        (p_gsa_query_result_data->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
                {

                    printf("Inside GSA_PARAM_TYPE_INTEGER\n");
                    if(p_gsa_query_result_data->data.int_value == sorted_query_result_cb->data_element_query[l_index].int_value)
                    {
                        printf("Int values are same\n");
                        data_equal = GSA_TEST_TRUE;
                        printf("Data from test case:%d\n",sorted_query_result_cb->data_element_query[l_index].int_value);
                        printf("Data from GSA:%d\n",p_gsa_query_result_data->data.int_value);

                        /* Just for testing purpose as we know that the 4th element in the list is the one which is not added
                        in the list and so the result counts for it were not added so comparing the list sub-genre type with 4*/
                        if (4U == p_gsa_query_result_data->data.int_value)
                        {
                            CU_ASSERT_EQUAL(final_nb_results, p_gsa_query_result_data->nb_results);
                            printf(" The final nb results are %d ",p_gsa_query_result_data->nb_results);
                        }
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Int results are not same\n");
                        printf("Data from test case:%d\n",sorted_query_result_cb->data_element_query[l_index].int_value);
                        printf("Data from GSA:%d\n",p_gsa_query_result_data->data.int_value);
                        CU_ASSERT(0);
                        data_equal = GSA_TEST_FALSE;
                        //break;
                    }
                }
                else  if( (p_gsa_query_result_data->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                    (p_gsa_query_result_data->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
                    {
                        data_equal = GSA_TEST_TRUE;
                         printf("Callback function : aggregate data\n");
                    }
                else
                {
                    printf("Error: Undefined PARAM TYPE\n");
                    data_equal = GSA_TEST_FALSE;
                }

    	        printf("Going to free the result element addrss=0x%x\n",
                                                           p_gsa_query_result_data);

    	        GSA_INT_DestroyResultElement(p_gsa_query_result_data,
    		                            GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);
            }
            printf("End of for loop\n");
            if(value_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
        	    sys_status = SYSTEMUTIL_DLIST_Destroy(value_list);
        	    if(SYSTEMUTIL_STATUS_OK != sys_status)
        	    {
        	        printf("SYSTEMUTIL_DLIST_Destroy failed\n");
        			CU_ASSERT(0);
        	    }
        	    else
        	    {
        	        printf("value_list destroyed\n");
        	    }
        	 }

            if((nb_elem == 0)  || GSA_TEST_TRUE == data_equal)
            {
                printf("All results are same\n");
                event = GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES;
            }
            else
            {
                printf("Results are not same\n");
                event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
            }

        }
        else
        {
        CU_ASSERT(0);
        printf("Status failure\n");
        event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
        }

    printf("Event Being passed :%d\n",event);
    /*send the msg*/
    gsa_status = sendMessageToTestTask(event,
                                        pRetrieve_msg_payload,
                                        sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));
    if(GSA_STATUS_OK != gsa_status)
    {
        printf("sendMessageToTestTask failed\n");
        gsa_status = GSA_STATUS_NOT_OK;
    }

    final_nb_results = 0;
}
/*No comparision done here as has to be checked only for codecov*/
GSA_API_STATUS GSA_TEST_Param_Query_Retreive_Values_CB_for_Descending_Sorting_Order (GSA_OPERATION_HANDLE query_handle,
                                                                   GSA_RESULT_SYSTEM_DLIST value_list,
                                                                   GSA_RETRIEVE_PARAM_STATUS status,
                                                                   uint32_t nb_elem,
                                                                   GSA_USER_COOKIE user_ctx)
{
    uint32_t                             number_of_nodes;
    uint32_t                             l_index;
    SYSTEM_STATUS                        sys_status;
    SYSTEMLANG_ISO639                    language;
    GSA_TEST_QUERY_MSG_LIST              event;
    SYSTEMUTIL_DLIST_ListNode_t          p_result_node;
    SYSTEMSTRING_Handle                  system_string_handle_to_compare;
    SYSTEMSTRING_CompareResult           systesm_string_comapre_result;
    GSA_RESULT_PARAM_VALUE               *p_gsa_query_result_data;
    GSA_TEST_RETREIVE_USER_CNXT          *p_retrieve_query_result_set;
    GSA_BASIC_STATUS                     gsa_status = GSA_STATUS_OK;
    GSA_TEST_RETRIEVE_QUERY_MSG_PAYLOAD  *pRetrieve_msg_payload  = NULL;
    GSA_TEST_BOOLEAN                          data_equal = GSA_TEST_FALSE;
    GSA_RESULT_DATA_QUERY_SET            *sorted_query_result_cb;

    printf("Inside GSA_TEST_Param_Query_Retreive_Values_CB_for_Descending_Sorting_Order\n");
    printf("Value of nb_elem :%d\t, Status:%d\n List hanlde = 0x%x",nb_elem,status,value_list);

/*Result from the all the plugins are failed*/

        /*Initailising value of Msg_payload*/
        pRetrieve_msg_payload = malloc(sizeof(GSA_TEST_RETRIEVE_QUERY_MSG_PAYLOAD));
        if(pRetrieve_msg_payload)
        {
            pRetrieve_msg_payload->op_handle = query_handle;
        }


        p_retrieve_query_result_set = (GSA_TEST_RETREIVE_USER_CNXT *)user_ctx;

        sorted_query_result_cb = p_retrieve_query_result_set->p_sort_result_query;


        if(status == p_retrieve_query_result_set->expected_status)
        {
            /*All the plugin returns zero result so we are retruing status OK */
            if(nb_elem == 0)
            {
                data_equal = GSA_TEST_TRUE;
            }
            else
            {
                sys_status = SYSTEMUTIL_DLIST_Count(value_list,
                                                                &number_of_nodes);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    CU_FAIL("failed to get the list count");
                    event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;

                }
                printf("\n%d nb_elem value\n ",nb_elem);
                printf("\n%d nodes are avalibale in the list \n",number_of_nodes);

               /*Create the lang handle*/
                sys_status = SYSTEMLANG_MapIso639("eng",&language);
                if(SYSTEMLANG_STATUS_OK != sys_status)
                {
                    printf("SYSTEMLANG_MapIso639 failed\n");
                }
             }

            for(l_index = 0U;l_index < nb_elem;l_index++)
            {

                /*take the first node*/
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(value_list,
                                                                 &p_result_node);
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x\n",sys_status);
                    event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
                    break;
                }
                printf("Got the 0x%x node from the list node for l_index %d\n",p_result_node,l_index);

                //p_final_gsa_data = (GSA_RESULT_ELEM*)p_result_node->pvListNodeData;

                p_gsa_query_result_data = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);


    	        printf("Going to free the result element addrss=0x%x\n",
                                                           p_gsa_query_result_data);
                data_equal = GSA_TEST_TRUE;

    	        GSA_INT_DestroyResultElement(p_gsa_query_result_data,
    		                            GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);
            }
            printf("End of for loop\n");
            if(value_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
        	    sys_status = SYSTEMUTIL_DLIST_Destroy(value_list);
        	    if(SYSTEMUTIL_STATUS_OK != sys_status)
        	    {
        	        printf("SYSTEMUTIL_DLIST_Destroy failed\n");
        			CU_ASSERT(0);
        	    }
        	    else
        	    {
        	        printf("value_list destroyed\n");
        	    }
        	 }

            if((nb_elem == 0)  || GSA_TEST_TRUE == data_equal)
            {
                printf("All results are same\n");
                event = GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES;
            }
            else
            {
                printf("Results are not same\n");
                event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
            }

        }
        else
        {
        CU_ASSERT(0);
        printf("Status failure\n");
        event = GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED;
        }

    printf("Event Being passed :%d\n",event);
    /*send the msg*/
    gsa_status = sendMessageToTestTask(event,
                                        pRetrieve_msg_payload,
                                        sizeof(GSA_TEST_START_QUERY_MSG_PAYLOAD));
    if(GSA_STATUS_OK != gsa_status)
    {
        printf("sendMessageToTestTask failed\n");
        gsa_status = GSA_STATUS_NOT_OK;
    }

    final_nb_results = 0;
}

void GSA_Test_Query_Normal_Start_Retrieve_Integers()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integers\n");
    
     /*Intialise the GSA*/
     gsaStatus = GSA_ComponentInit_Interenel();
     if(GSA_STATUS_OK != gsaStatus)
     {
         printf("GSA_ComponentInit_Interenel failed\n");
         CU_ASSERT_FATAL(0);
     }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));

            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                    //query_count--;

                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                         GSA_PARAM_TYPE_GENRE,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[0] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[0]);
                        CU_ASSERT(0);
                    }

                    /*Setting data for Cross verification*/
                    printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                    GSA_TEST_GetPluginData_Query(Param_list[0],
                                                 1,
                                                 &sorted_query_result);
                    printf("Going to call retreave function\n");
                    num_max_params_req = 5U;

                    if(sorted_query_result.num_query_results &&
                        ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                    {
                        for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                        {
                            printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                        }
                    }
                    pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                    pRetrieve_query_usr_cnxt->available_Results   = 5U;
                    pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                    pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                    pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                    status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                              Param_list[0],
                                                              num_max_params_req,
                                                              GSA_TEST_Param_Query_Retreive_Values_CB,
                                                              pRetrieve_query_usr_cnxt);
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("\nInside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_System_String()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_System_String\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));
    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    printf("After GSA_TEST_Thread_Queue_Create_query\n");
    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_PERSON_GIVEN_NAME;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             1,
                                             &sorted_query_result);
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
             case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    printf("GSA_PLUGIN_1_Init sucess\n");


    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);



    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             0,
                                             &sorted_query_result);
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}


void GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_PERSON_GIVEN_NAME;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             0,
                                             &sorted_query_result);
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }

}


void GSA_Test_Query_Normal_Start_Retrieve_Integers_Nb_Param()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integers_Nb_Param\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    printf("GSA_PLUGIN_1_Init sucess\n");

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 3U;
    max_num_results_req     = 5U;

    Param_list[1]           = GSA_PARAM_TYPE_SUB_GENRE;

    Param_list[2]           = GSA_PARAM_TYPE_CURRENCY_CODE;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status    = GSA_START_PARAM_QUERY_STATUS_SUCCESS;
    pStart_query_usr_cnxt->multiple_Plugin = GSA_TEST_FALSE;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                //query_count--;

                for(l_index = 0;l_index < num_param_list_elem ; l_index++)
                {
                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                             Param_list[l_index] ,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[l_index] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[l_index]);
                        CU_ASSERT(0);
                    }
                }

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             1,
                                             &sorted_query_result);
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_Nb_Param()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_Nb_Param\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);
    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD) ;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                     GSA_PARAM_TYPE_GENRE,
                                                     &num_param_count);

                if(GSA_API_STATUS_OK != status)
                {
                    printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                    CU_ASSERT(0);
                }
                else
                {
                    printf("GSA_API_ParameterQueryGetResultCount passed");
                }

                if(query_total[0] == num_param_count)
                {
                    printf("Succes\n");
                    CU_ASSERT(1);
                }
                else
                {
                    printf("Values dont match\n");
                    printf("Value of num_param_count:%d\n",num_param_count);
                    printf("Value of query[0]:%d\n",query_total[0]);
                    CU_ASSERT(0);
                }

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             0,
                                             &sorted_query_result);
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }
    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Repeated_Start_Close()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0, i;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    bool                                 end_loop = false;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integers\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = NULL;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    for(i = 0U; i < 200U; i++)
    {
        /*Seting value for GSA_API_ParameterQueryStart*/
        Param_list[0]           = GSA_PARAM_TYPE_GENRE;
        num_param_list_elem     = 1U;
        max_num_results_req     = 5U;

        pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
        pStart_query_usr_cnxt->multiple_Plugin = GSA_TEST_FALSE;
        pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

        status = GSA_API_ParameterQueryStart(query_bag,
                                             &pQuery_handle,
                                             Param_list,
                                             num_param_list_elem,
                                             max_num_results_req,
                                             GSA_TEST_Start_Param_Query_Notify_CB,
                                             pStart_query_usr_cnxt);
        if(GSA_API_STATUS_OK != status)
        {
            printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
            CU_ASSERT(0);
        }
        else
        {
            printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
            CU_ASSERT(1);
            query_count ++;
        }

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");

                    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                             GSA_Param_Query_Close_CB,
                                             1U);
                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
                        end_loop = true;
                        query_count--;
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
                        CU_ASSERT(1);
                    }
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    end_loop = true;
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_CLOSE_SUCCESS:
                {
                    printf("GSA_TEST_QUERY_MSG_CLOSE_SUCCESS\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_CLOSE_FAILURE:
                {
                    printf("GSA_TEST_QUERY_MSG_CLOSE_FAILURE\n");
                    end_loop = true;
                    query_count--;
                    break;
                }
            }
        }

        if(true == end_loop)
        {
            break;        /*break out of the FOR loop if there is a failure*/
        }
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }


    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_More_Plugins_WithSameData()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_More_Plugins_WithSameData\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = /*2U*/1U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));

        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");

                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             4,
                                             &sorted_query_result);

                printf("Going to call retreave function\n");

                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

     status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_one_plugin_fail()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_one_plugin_fail\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_FAIL_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));

        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             4,
                                             &sorted_query_result);

                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

     status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromOnePlugins()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromOnePlugins\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             4,
                                             &sorted_query_result);

                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS; /*GSA_RETRIEVE_PARAM_VALUE_STATUS_FAILED*/;
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }
     status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromMultiplePlugins()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromMultiplePlugins\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_2.behaviour.num_sessions   = 1;

	plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_2.capability.num_criteria_supported = 2;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    //plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_2.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_3.behaviour.num_sessions   = 1;

	plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[0].type	  = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap[1].type	  = GSA_PARAM_TYPE_TEST_DATA_ID;

	plugin_config_3.capability.num_criteria_supported = 2;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    //plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_VOD);
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    while(query_count)
    {
        /* Wait for the message from Search call back*/
        status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                          -1 );
        if(SYSTEMITC_OK != status)
        {
            GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_Test_Retreave_Task",
                      "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
        }

        status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                          &msg_event,
                                          &buff_payload,
                                          &payloadsize );
        if (SYSTEMITC_OK != status )
        {
            printf("SYSTEMITC_API_ReadEvent failed\n");
            //CU_ASSERT(0);
        }
        printf("Got message event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_QUERY_MSG_START_SUCCES:
            {
                printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                /*Setting data for Cross verification*/
                printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                GSA_TEST_GetPluginData_Query(Param_list[0],
                                             4,
                                             &sorted_query_result);

                printf("Going to call retreave function\n");
                num_max_params_req = 5U;

                if(sorted_query_result.num_query_results &&
                    ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                {
                    for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                    {
                        printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                    }
                }
                pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                pRetrieve_query_usr_cnxt->available_Results   = 5U;
                pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                pRetrieve_query_usr_cnxt->expected_status  = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;/*GSA_RETRIEVE_PARAM_VALUE_STATUS_FAILED;*/
                pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                          Param_list[0],
                                                          num_max_params_req,
                                                          GSA_TEST_Param_Query_Retreive_Values_CB,
                                                          pRetrieve_query_usr_cnxt);

                break;
            }
            case GSA_TEST_QUERY_MSG_START_FAILURE:
            {
                printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                printf("Coming out of Switch case\n");
                query_count--;
                break;
            }
            case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
            {
                printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                printf("Coming out of Switch case\n");
                CU_ASSERT(0);
                query_count--;
                break;
            }
        }
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }
    gsaPluginStatus = GSA_PLUGIN_3_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateData()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;
      GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    GSA_LOCATOR                 locator = {0,0};

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateData\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_SI_SERVICE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                    //query_count--;

                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                         GSA_PARAM_TYPE_SI_SERVICE,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[0] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[0]);
                        CU_ASSERT(0);
                    }

                    /*Setting data for Cross verification*/
                    printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                    GSA_TEST_GetPluginData_Query(Param_list[0],
                                                 1,
                                                 &sorted_query_result);
                    printf("Going to call retreave function\n");
                    num_max_params_req = 5U;

                    if(sorted_query_result.num_query_results &&
                        ((Param_list[0] > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH)))
                    {
                        for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                        {
                            printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                        }
                    }
                    pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                    pRetrieve_query_usr_cnxt->available_Results   = 5U;
                    pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                    pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                    pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                    status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                              Param_list[0],
                                                              num_max_params_req,
                                                              GSA_TEST_Param_Query_Retreive_Values_CB,
                                                              pRetrieve_query_usr_cnxt);

                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}


void GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateDataWith_Diff_SortKey()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;
      GSA_SYSTEM_LOCATOR          system_locator_hdl;
    SYSTEM_STATUS               sys_status;
    uint8_t                     locator_string[10] = "test";
    GSA_LOCATOR                 locator = {0,0};

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateDataWith_Diff_SortKey\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_SI_SERVICE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("Got msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                    //query_count--;

                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                         GSA_PARAM_TYPE_SI_SERVICE,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[0] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[0]);
                        CU_ASSERT(0);
                    }

                    /*Setting data for Cross verification*/
                    printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                    GSA_TEST_GetPluginData_Query(Param_list[0],
                                                 1,
                                                 &sorted_query_result);
                    printf("Going to call retreave function\n");
                    num_max_params_req = 5U;

                    if(sorted_query_result.num_query_results &&
                        ((Param_list[0] > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH)))
                    {
                        for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                        {
                            printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                        }
                    }
                    pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                    pRetrieve_query_usr_cnxt->available_Results   = 5U;
                    pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                    pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                    pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                    status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                              Param_list[0],
                                                              num_max_params_req,
                                                              GSA_TEST_Param_Query_Retreive_Values_CB,
                                                              pRetrieve_query_usr_cnxt);

                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_Retrieve_IntegersEx()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("\n*** Inside GSA_Test_Query_Normal_Start_Retrieve_IntegersEx: Entry\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_InitEx(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_InitEx failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreateEx (&query_bag, GSA_PARAMBAG_TYPE_REQUEST);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreateEx failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");
                    //query_count--;

                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                         GSA_PARAM_TYPE_GENRE,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[0] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[0]);
                        CU_ASSERT(0);
                    }

                    /*Setting data for Cross verification*/
                    printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                    GSA_TEST_GetPluginData_Query(Param_list[0],
                                                 1,
                                                 &sorted_query_result);
                    printf("Going to call retreave function\n");
                    num_max_params_req = 5U;

                    if(sorted_query_result.num_query_results &&
                        ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                    {
                        for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                        {
                            printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                        }
                    }
                    pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                    pRetrieve_query_usr_cnxt->available_Results   = 5U;
                    pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                    pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                    pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                    status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                              Param_list[0],
                                                              num_max_params_req,
                                                              GSA_TEST_Param_Query_Retreive_Values_CB,
                                                              pRetrieve_query_usr_cnxt);

                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n ");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n ");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_START_FAILURE\n ");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }
    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }

    printf("\n*** Inside GSA_Test_Query_Normal_Start_Retrieve_IntegersEx: Exit\n");
}

void GSA_Test_Query_Normal_Start_Retrieve_Integers_for_Descending_Sorting_Order()
{

    PLUGIN_CONFIG                       plugin_config_6;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_Retrieve_Integers_for_Descending_Sorting_Order\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_6,0,sizeof(PLUGIN_CONFIG));

    plugin_config_6.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_6.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_6.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_6.behaviour.callback_delay_milli_sec = 1;
    plugin_config_6.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_6.behaviour.num_sessions   = 1;

    plugin_config_6.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_6.capability.num_criteria_supported = 2;
    plugin_config_6.capability.criteria_supported = &source_typemap;

    plugin_config_6.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_6.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_6.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_6.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_6.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_6.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_6.plugin_id = 1U;
    plugin_config_6.plugin_sort_order = PLUGIN_SORT_ORDER_DESCENDING;
    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_DESCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_6_Init(&plugin_config_6);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_SUCCESS;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("\nGot msg GSA_TEST_QUERY_MSG_START_SUCCES\n ");

                    status = GSA_API_ParameterQueryGetResultCount(pQuery_handle,
                                                         GSA_PARAM_TYPE_GENRE,
                                                         &num_param_count);

                    if(GSA_API_STATUS_OK != status)
                    {
                        printf("GSA_API_ParameterQueryGetResultCount failed status  = %d\n",status);
                        CU_ASSERT(0);
                    }
                    else
                    {
                        printf("GSA_API_ParameterQueryGetResultCount passed");
                    }

                    if(query_values_1[0] == num_param_count)
                    {
                        printf("Succes\n");
                        CU_ASSERT(1);
                    }
                    else
                    {
                        printf("Values dont match\n");
                        printf("Value of num_param_count:%d\n",num_param_count);
                        printf("Value of query[0]:%d\n",query_values_1[0]);
                        CU_ASSERT(0);
                    }

                    /*Setting data for Cross verification*/
                    printf("Going to call GSA_TEST_GetPluginData_Query inside test case\n");
                    GSA_TEST_GetPluginData_Query(Param_list[0],
                                                 1,
                                                 &sorted_query_result);
                    printf("Going to call retreave function\n");
                    num_max_params_req = 5U;

                    if(sorted_query_result.num_query_results &&
                        ((Param_list[0] > GSA_PARAM_TYPE_INTEGER_INVALID_LOW)&&(Param_list[0] < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH)))
                    {
                        for(l_index = 0; l_index < sorted_query_result.num_query_results;l_index++)
                        {
                            printf("Before passing to CB value of result[%d]:%d\n",l_index,sorted_query_result.data_element_query[l_index].int_value);
                        }
                    }
                    pRetrieve_query_usr_cnxt = (GSA_TEST_RETREIVE_USER_CNXT *)malloc(sizeof(GSA_TEST_RETREIVE_USER_CNXT));
                    pRetrieve_query_usr_cnxt->available_Results   = 5U;
                    pRetrieve_query_usr_cnxt->p_sort_result_query = &sorted_query_result;
                    pRetrieve_query_usr_cnxt->expected_status              = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
                    pRetrieve_query_usr_cnxt->param_type          = Param_list[0];
                    status = GSA_API_ParameterQueryRetrieveValues(pQuery_handle,
                                                              Param_list[0],
                                                              num_max_params_req,
                                                              GSA_TEST_Param_Query_Retreive_Values_CB_for_Descending_Sorting_Order,
                                                              pRetrieve_query_usr_cnxt);

                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("\nInside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_6_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}

void GSA_Test_Query_Normal_Start_fail()
{

    PLUGIN_CONFIG                       plugin_config_1,plugin_config_3,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap[2];
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   query_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { 0 };
    uint8_t                             query_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_PARAMETER_BAG_PARAMETER         query_data[10];
    GSA_OPERATION_HANDLE                pQuery_handle;
    GSA_PARAM_TYPE                      Param_list[10];
    uint32_t                            num_param_list_elem;
    uint32_t                            max_num_results_req;
    uint32_t                            num_max_params_req;
    GSA_TEST_START_QUERY_USER_CNXT      *pStart_query_usr_cnxt;
    GSA_RESULT_DATA_QUERY_SET            sorted_query_result;
    GSA_TEST_RETREIVE_USER_CNXT         *pRetrieve_query_usr_cnxt;
    uint32_t                             num_param_count;
    GSA_SEARCH_CONFIGURATIONS           search_config;

    printf("Inside GSA_Test_Query_Normal_Start_fail\n");

    /*Intialise the GSA*/
    gsaStatus = GSA_ComponentInit_Interenel();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentInit_Interenel failed\n");
        CU_ASSERT_FATAL(0);
    }

    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));

    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_FAIL_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[0].type     = GSA_PARAM_TYPE_RESULT_NAME;

    source_typemap[1].source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap[1].type     = GSA_PARAM_TYPE_TEST_DATA_ID;
    plugin_config_1.capability.num_criteria_supported = 2;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    memset(&search_config,0,sizeof(GSA_SEARCH_CONFIGURATIONS));

    search_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    search_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    search_config.sort_criteria.num_sort_criterion      = 1U;
    search_config.source_list.num_sources               = 0;
    search_config.max_results_req                       = 100U;
    search_config.time_out_limit                        = 0U;
    search_config.partial_threshold                     = 10U;
    search_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    search_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    search_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &search_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Create the parambag*/
    status =  GSA_PARAMMGR_API_ParameterBagCreate (&query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagCreate failed\n");
        CU_ASSERT(0);
    }
    printf("GSA_PARAMMGR_API_ParameterBagCreate passed parambag= 0x%x\n",query_bag);

    l_index = 0;

    query_data[l_index].type             = GSA_PARAM_TYPE_GENRE;
    query_data[l_index].validity         = GSA_PARAMETER_VALID;
    query_data[l_index].data.int_value   = 5U;
    query_data[l_index].sources          = GSA_SEARCH_SOURCE_ALL;

    l_index++;

    query_data[l_index].type                       = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    query_data[l_index].validity                   = GSA_PARAMETER_VALID;
    query_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    query_data[l_index].data.aggr_data.pData       = &search_config;
    query_data[l_index].data.aggr_data.data_len    = sizeof(GSA_SEARCH_CONFIGURATIONS);

    printf("going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",query_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( query_bag,
                                                          query_data,
                                                              2 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",query_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue_query();
    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create_query();

    /*Seting value for GSA_API_ParameterQueryStart*/
    Param_list[0]           = GSA_PARAM_TYPE_GENRE;
    num_param_list_elem     = 1U;
    max_num_results_req     = 5U;

    pStart_query_usr_cnxt = (GSA_TEST_START_QUERY_USER_CNXT *)malloc(sizeof(GSA_TEST_START_QUERY_USER_CNXT));
    pStart_query_usr_cnxt->multiple_Plugin =GSA_TEST_FALSE;
    pStart_query_usr_cnxt->query_status = GSA_START_PARAM_QUERY_STATUS_FAILED;

    status = GSA_API_ParameterQueryStart(query_bag,
                                         &pQuery_handle,
                                         Param_list,
                                         num_param_list_elem,
                                         max_num_results_req,
                                         GSA_TEST_Start_Param_Query_Notify_CB,
                                         pStart_query_usr_cnxt);

    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryStart failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryStart passed search handle = %ld\n",query_bag);
        query_count ++;

        while(query_count)
        {
            /* Wait for the message from Search call back*/
            status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                              -1 );
            if(SYSTEMITC_OK != status)
            {
                GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_Test_Retreave_Task",
                          "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
            }

            status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                              &msg_event,
                                              &buff_payload,
                                              &payloadsize );
            if (SYSTEMITC_OK != status )
            {
                printf("SYSTEMITC_API_ReadEvent failed\n");
                //CU_ASSERT(0);
            }
            printf("Got message event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_QUERY_MSG_START_SUCCES:
                {
                    printf("\nGSA_API_ParameterQueryStart failed successfully\n ");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES:
                {
                    printf("\nInside GSA_TEST_QUERY_MSG_COMPARE_DATA_SUCCES\n");
                    printf("Coming out of Switch case\n");
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED:
                {
                    printf("Inside GSA_TEST_QUERY_MSG_COMPARE_DATA_FAILED\n");
                    printf("Coming out of Switch case\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
                case GSA_TEST_QUERY_MSG_START_FAILURE:
                {
                    printf("Error:GSA_API_ParameterQueryStart Start failed\n");
                    CU_ASSERT(0);
                    query_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    status = GSA_API_ParameterQueryClose(pQuery_handle,
                                         GSA_Param_Query_Close_CB,
                                         1U);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_API_ParameterQueryClose failed status  = %d\n",status);
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_API_ParameterQueryClose passed search handle = %ld\n",query_bag);
        query_count ++;
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(query_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue_query();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Deregistr the plugins*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate();
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Terminate failed\n");
        CU_ASSERT(0);
    }

    /*Terminate GSA*/
    gsaStatus = GSA_ComponentTerm();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("GSA_ComponentTerm failed\n");
        CU_ASSERT(0);
    }
}


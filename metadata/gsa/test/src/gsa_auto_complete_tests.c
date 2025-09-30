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


typedef enum
{
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_UNDEF,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_LAST_VALUE
}GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP;

typedef enum
{
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_UNDEF,
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS,
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED,
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_LAST_VALUE
}GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE;

typedef enum
{
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_UNDEF,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_LAST_VALUE
}GSA_TEST_MSGS_TO_AUTO_COMPLETE_START;

typedef enum
{
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_UNDEF,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_NOT_REQUIRED,
   GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_LAST_VALUE
}GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR;

typedef enum
{
    GSA_TEST_AUTO_SEARCH_TYPE_UNDEF,
    GSA_TEST_AUTO_SEARCH_TYPE_QUICK,
    GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE,
    GSA_TEST_AUTO_SEARCH_TYPE_LASTVLUE
}GSA_TEST_AUTO_SEARCH_TYPE;


typedef enum GSA_TEST_PLUGINS_FAILED_
{
    GSA_NO_PLUGIN_FAILED,          /*!< @brief No plugin failed. */
    GSA_ALL_PLUGINS_FAILED,          /*!< @brief All plugins failed. */
    GSA_ONE_PLUGIN_FAILED,          /*!< @brief One plugin failes. */
    GSA_PLUGIN_LAST_VALUE      /*!< @brief Last Value of Plugin Failed. */
}GSA_TEST_PLUGINS_FAILED;


typedef struct
{
    uint32_t auto_comp_results;
	char name[10];
    char next_char[10];
	uint32_t sys_handle;
	GSA_STRING_TYPE str_type;
	GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR next_char_support;
    GSA_TEST_AUTO_SEARCH_TYPE search_type;
    GSA_AUTOCOMPLETE_START_STATUS expected_status;
}GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD;


typedef struct
{
    GSA_AUTOCOMPLETE_STOP_STATUS expected_status;
}GSA_TEST_AUTO_COMP_STOP_USER_CNXT;

typedef struct
{
    GSA_AUTOCOMPLETE_CREATE_STATUS expectd_status;
}GSA_TEST_AUTO_COMP_CREATE_USR_CNXT;


GSA_API_STATUS GSA_API_AutocompleteCreateSession (GSA_PARAMETER_BAG param_bag,
													  GSA_OPERATION_HANDLE *pAutocomplete_handle,
													  GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN create_session_cb,
													  GSA_USER_COOKIE user_ctx);

GSA_API_STATUS GSA_API_AutocompleteStart (GSA_STRING_DATA *autocomplete_str,
                                         			 GSA_OPERATION_HANDLE autocomplete_handle,
                                          		     uint32_t num_result_elems,
                                         			 GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb,
                                     			     GSA_USER_COOKIE user_ctx);
/***********CALLBACK**************/


GSA_API_STATUS GSA_Auto_Complete_Search_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
															 GSA_RESULT_SYSTEM_DLIST result_list,
															 uint32_t num_result_elems,
															 GSA_SYSTEM_STRING next_char_set,
															 uint32_t max_available_results,
															 GSA_AUTOCOMPLETE_START_STATUS status,
															 GSA_USER_COOKIE user_ctx );
GSA_API_STATUS GSA_Auto_Complete_Create_Session_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
                                                                       GSA_AUTOCOMPLETE_CREATE_STATUS status,
                                                                       GSA_USER_COOKIE user_ctx);

GSA_API_STATUS GSA_Auto_Complete_Create_Session_Invalid_Source_Cb (GSA_OPERATION_HANDLE autocomplete_handle,
                                                                       		   GSA_AUTOCOMPLETE_CREATE_STATUS status,
                                                                       		   GSA_USER_COOKIE user_ctx);


GSA_API_STATUS GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK(GSA_OPERATION_HANDLE autocomplete_handle,
                                                                        GSA_AUTOCOMPLETE_DESTROY_STATUS status,
                                                                        GSA_USER_COOKIE user_ctx);


GSA_API_STATUS GSA_Auto_Complete_Stop_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
                                                             GSA_AUTOCOMPLETE_STOP_STATUS status,
                                                                 GSA_USER_COOKIE user_ctx );

SYSTEMSTRING_Handle GSA_String_Create(uint8_t *system_string_char,SYSTEMSTRING_Handle handle1);


// TASK functions
#if 0
GSA_BASIC_STATUS sendMessageToAutoCompleteTestTask_Start( GSA_TEST_MSGS_TO_AUTO_COMPLETE_START event,
																			void* msg,
																			uint32_t size );

GSA_BASIC_STATUS sendMessageToAutoCompleteTestTask_Stop( GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP event,
																			void* msg,
																			uint32_t size );

#endif

/****PLUGIN PROTOTYPES**/

GSA_PLUGIN_STATUS GSA_PLUGIN_1_Init( PLUGIN_CONFIG *config_info );
GSA_PLUGIN_STATUS GSA_PLUGIN_2_Init( PLUGIN_CONFIG *config_info );
GSA_PLUGIN_STATUS GSA_PLUGIN_3_Init( PLUGIN_CONFIG *config_info );

GSA_PLUGIN_STATUS GSA_PLUGIN_1_Terminate( PLUGIN_CONFIG *config_info );
GSA_PLUGIN_STATUS GSA_PLUGIN_2_Terminate( PLUGIN_CONFIG *config_info );
GSA_PLUGIN_STATUS GSA_PLUGIN_3_Terminate( PLUGIN_CONFIG *config_info );

/**********************/


GSA_BASIC_STATUS GSA_TEST_Init_Thread_queue(void);
GSA_BASIC_STATUS GSA_TEST_Delete_Thread_queue(void);
GSA_BASIC_STATUS GSA_TEST_Thread_Queue_Create(void);




extern SYSTEMITC_API_QUEUE     f_gsa_test_thread_queue;
extern int param_bag_flag;
extern int param_bag_flag1;
extern int param_bag_flag2;
extern int param_bag_flag3;
GSA_TEST_PLUGINS_FAILED plugin_fail;


/*----------------------------------------------------------------------------------------------------------------------*/




static GSA_BASIC_STATUS sendMessageToAutoCompleteTestTask_Start( GSA_TEST_MSGS_TO_AUTO_COMPLETE_START event, void* msg, uint32_t size )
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

static GSA_BASIC_STATUS sendMessageToAutoCompleteTestTask_Stop( GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP event, void* msg, uint32_t size )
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

/*---------------------------------------------------------------------------------------------------------------------*/
GSA_API_STATUS GSA_Auto_Complete_Create_Session_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
                                                                       GSA_AUTOCOMPLETE_CREATE_STATUS status,
                                                                       GSA_USER_COOKIE user_ctx)
{
	GSA_API_STATUS ret_val;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *pUsr_cnxt;
    char data[10]= {"SCB"};
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE event;
    GSA_BASIC_STATUS gsa_status;

    pUsr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *)user_ctx;

	printf("\n\n GSA_Auto_Complete_Create_Session_Call_Back\n\n");
	printf("Create session status = %d\n",status);

    CU_ASSERT_EQUAL(status,pUsr_cnxt->expectd_status);

	if(pUsr_cnxt->expectd_status == status)
	{
	printf("GSA_Auto_Complete_Create_Session_Call_Back SUCCESS\n");
    	ret_val = GSA_API_STATUS_OK;
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS;
	}
	else
	{
	printf("GSA_Auto_Complete_Create_Session_Call_Back Failure\n");
    	ret_val = GSA_API_STATUS_NOT_OK;
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED;
	}

    gsa_status = sendMessageToAutoCompleteTestTask_Start(event,data,10);
	if(GSA_STATUS_OK != gsa_status)
	{
        printf("sendMessageToAutoCompleteTestTask failed\n");
        ret_val = GSA_API_STATUS_NOT_OK;
	  CU_ASSERT(0);
	}

    free(pUsr_cnxt);

	return ret_val;
}

 //GSA_TEST_SEARCH_USER_CTX_PAYLOAD    *p_user_ctx_payload = NULL;

 GSA_API_STATUS GSA_Auto_Complete_Search_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
                                                              GSA_RESULT_SYSTEM_DLIST result_list,
                                                              uint32_t num_result_elems,
                                                              GSA_SYSTEM_STRING next_char_set,
                                                              uint32_t max_available_results,
                                                              GSA_AUTOCOMPLETE_START_STATUS status,
                                                              GSA_USER_COOKIE user_ctx )
{
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD	*p_userCtxPayload;
    uint32_t num;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t p_result_node;
    GSA_API_STATUS ret_val;
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_START event;
    char data[10]= {"SCB"};
    GSA_BASIC_STATUS gsa_status;
    uint8_t sys_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
    uint8_t res_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
    uint8_t next_char_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
    uint8_t next_str_call_back[20] = {0};
    SYSTEMSTRING_Handle next_char_handle_cb;
    uint32_t count = 0U;

    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;

    SYSTEMSTRING_CompareResult result_comp;
    uint32_t buffer_len;

    GSA_AUTOCOMPLETE_RESULT_ELEMENT *comp_result_elem = NULL;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *dlist_result_elem = NULL;
    p_userCtxPayload = (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*)user_ctx;

    sys_status = SYSTEMLANG_MapIso639("eng",&language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        printf("SYSTEMLANG_MapIso639 failed in GSA_Auto_Complete_Search_Call_Back\n");
    }

    printf("Search status = %d\n",status);
    printf(" ---BEFORE if INSIDE GSA_Auto_Complete_Search_Call_Back----\n\n");

    printf("Value of num_result_elems:%d\n",num_result_elems);

    printf("Value of p_userCtxPayload->auto_comp_results:%d\n",
                                    p_userCtxPayload->auto_comp_results);

    if(p_userCtxPayload->expected_status == status)
    {
        switch(status)
        {
            case GSA_AUTOCOMPLETE_START_SUCCCESS:
                 event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS;
             break;

            case GSA_AUTOCOMPLETE_START_FAILED:
                 event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED;
            break;

            case GSA_AUTOCOMPLETE_TIME_OUT:
                if(GSA_INVALID_HANDLE == result_list)
                {
                     event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED;
                }
                else
                {
                     event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS;
                }
            break;

            default:
                 event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED;
            break;
        }

        if(GSA_AUTOCOMPLETE_START_SUCCCESS == status)
        {
            if(p_userCtxPayload->auto_comp_results == num_result_elems)
            {
                event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME;
                ret_val = GSA_API_STATUS_OK;
                CU_ASSERT_EQUAL(status,GSA_AUTOCOMPLETE_START_SUCCCESS);
            }
            else
            {
                event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME;
                ret_val = GSA_API_STATUS_NOT_OK;
                CU_ASSERT(0);
            }
        }

        if((p_userCtxPayload->next_char_support == GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED ) &&
           (SYSTEMSTRING_NULL_HANDLE != next_char_set))
        {
            printf("The next char support enabled\n\n");
            printf("--->>> NEXT CHAR handle:ox%X\n",next_char_set);

#if 1
            buffer_len = 3;
            memset(sys_str,0,GSA_MAX_RESULT_NAME_LENGTH);
            sys_status = SYSTEMSTRING_GetBytes(next_char_set,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        buffer_len,
                                        &buffer_len,
                                        sys_str);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("SYSTEMSTRING_GetBytes failed\n");

            }
            printf("The next character set = %s\n",sys_str);
#endif /*sankar:has to remove */

            /*strcpy((char *)next_str_call_back,"12");*/

            strncpy(
                    (char *)next_str_call_back,
                    p_userCtxPayload->next_char,
                    strlen(p_userCtxPayload->next_char));


            sys_status = SYSTEMSTRING_Create((uint8_t *)next_str_call_back,
                                            strlen(next_str_call_back),
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            language,
                                            GSA_TEST_TRUE,
                                            &next_char_handle_cb);


            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("GSA_NEXT_CHAR_SUPPORT_REQUIRED---------------SYSTEMSTRING_Create failed\n");
            }
            else
            {
                printf("GSA_NEXT_CHAR_SUPPORT_REQUIRED\nsystemstring handle created... handle = 0x%X\n",next_char_handle_cb);
            }

            sys_status = SYSTEMSTRING_Compare(next_char_handle_cb,
                                            next_char_set,
                                            language,
                                            &result_comp);


            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                printf("NEXT CHAR SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                ret_val = GSA_API_STATUS_NOT_OK;
            }
            else
            {
                printf("\nNEXT CHAR System string Compare successsfull %X\n",sys_status);

            }

            printf("NEXT CHAR Value of Result_comp:%d\n\n",result_comp);

            SYSTEMSTRING_Destroy(next_char_handle_cb);

            SYSTEMSTRING_Destroy(next_char_set);
        }
        else
        {
            printf("The next char support Disabled\n\n");
            printf("--->>> NEXT CHAR handle:ox%X\n",next_char_set);

            if(GSA_INVALID_HANDLE == next_char_set)
            {
                printf("---------------------Handle not Enabled\n\n");
            }
            else
            {
                printf("Failure\n\n");
                CU_ASSERT(0);
            }
        }

        if(p_userCtxPayload->str_type == GSA_STRING_TYPE_PLAIN_STRING)
        {
            printf("Dont dare use plain string..!!\n");
        }
        else if(p_userCtxPayload->str_type == GSA_STRING_TYPE_SYSTEM_STRING)
        {
            printf("INSIDE GSA_STRING_TYPE_SYSTEM_STRING");
            for(num = 0U ;num < num_result_elems;num++)
            {
                if(0U == num)
                {
                    count = 0U;
                }
                else if ((GSA_TEST_AUTO_SEARCH_TYPE_QUICK == p_userCtxPayload->search_type )||
                    (GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE == p_userCtxPayload->search_type ))
                {
                    count = num;
                }
                else
                {
                    printf("Invalid search confiuration with CB....");
                    CU_ASSERT(0);
                }

                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_list,
                                                           &p_result_node);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x\n",sys_status);
                    break;
                }
                printf("\nGot the 0x%x node from the list node for index %d\n",p_result_node,num);

                dlist_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);
                /*comp_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *) malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));*/
                if(!dlist_result_elem)
                {
                    printf("dlist_result_elem is NULL\n");
                }

                printf("-\n\nGSA_STRING_TYPE_SYSTEM_STRING Index:%d Memory Address:0x%x\n\n",num,dlist_result_elem);

                buffer_len = 3;
                printf("\n\n\n->>Value OF buffer_len:%d\n\n",buffer_len);


                printf("system string handle = 0x%x\n",dlist_result_elem->result_name.string.system_string);
#if 1
                memset(sys_str,0,GSA_MAX_RESULT_NAME_LENGTH);
                sys_status = SYSTEMSTRING_GetBytes(dlist_result_elem->result_name.string.system_string,
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    buffer_len,
                                                    &buffer_len,
                                                    sys_str);

                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    printf("SYSTEMSTRING_get bytes failed\n");
                    ret_val = GSA_API_STATUS_NOT_OK;
                    CU_ASSERT(0);
                    break;
                }
                else
                {
                    printf("\n\n-->>systemstring get bytes Success = 0x%X\n\n\n\n",dlist_result_elem->result_name.string.system_string);
                    ret_val = GSA_API_STATUS_OK;
                }

                printf("\n\nStr from Dlist ->:%s\n\n",sys_str);
#endif

                sprintf( (char *) res_str,
                         "%s-%d",
                         p_userCtxPayload->name,
                         count);

                printf("\n\nValue of Res_str:%s\n\n",res_str);

                printf("\n\nsys_Str->:%s\n\n",sys_str);


                sys_status = SYSTEMSTRING_Create(res_str,
                                                 strlen((char *)res_str),
                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                 language,
                                                 GSA_TEST_TRUE,
                                                 &system_string_handle);
                /*comp_result_elem->result_name.string.system_string = (uint32_t)system_string_handle;*/

                printf("  value of system_string_handle:ox%x\n\n\n\n",system_string_handle);

                printf("  value of dlist_result_elem->result_name.string.system_string:ox%x\n\n\n\n",
                    dlist_result_elem->result_name.string.system_string);

#if 1
                sys_status = SYSTEMSTRING_Compare(system_string_handle,
                                                (SYSTEMSTRING_Handle *)dlist_result_elem->result_name.string.system_string,
                                                language,
                                                &result_comp);

                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                    printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                    ret_val = GSA_API_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    printf("\nSystem string Compare successsfull %X\n",sys_status);
                }
                printf("2 Value of Result_comp:%d\n\n",result_comp);

                if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
                {
                    printf("Success the hanldes are same\n");
                    ret_val = GSA_API_STATUS_OK;
                }
                else
                {
                    printf("Failure both are different\n\n");
                    ret_val = GSA_API_STATUS_NOT_OK;
                    CU_ASSERT(0);
                }

                SYSTEMSTRING_Destroy(system_string_handle);

                //SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle *)dlist_result_elem->result_name.string.system_string);

                /*free(comp_result_elem);*/

                GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
            }
        }
#endif
    }
    else
    {
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED;
        ret_val = GSA_API_STATUS_NOT_OK;
        CU_ASSERT(0);
    }

     if(NULL != result_list)
    {
         sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
         if(SYSTEMUTIL_STATUS_OK != sys_status)
         {
             printf("SYSTEMUTIL_DLIST_Destroy failed\n");
             CU_FAIL(" SYSTEMUTIL_DLIST_Destroy failed ");
         
         }
         else
         {
             printf("list destroyed\n");
         }
    }

     //GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
      /*send msg*/
    gsa_status = sendMessageToAutoCompleteTestTask_Start(event,data,10);
    if(GSA_STATUS_OK != gsa_status)
    {
      printf("sendMessageToAutoCompleteTestTask failed\n");
      ret_val = GSA_API_STATUS_NOT_OK;
      CU_ASSERT(0);
    }

    return ret_val;
}

GSA_API_STATUS GSA_Auto_Complete_Search_Call_Back_for_plain_string(GSA_OPERATION_HANDLE autocomplete_handle,
                                                           GSA_RESULT_SYSTEM_DLIST result_list,
                                                           uint32_t num_result_elems,
                                                           GSA_SYSTEM_STRING next_char_set,
                                                           uint32_t max_available_results,
                                                           GSA_AUTOCOMPLETE_START_STATUS status,
                                                           GSA_USER_COOKIE user_ctx )
{

GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_userCtxPayload;
uint32_t num;
SYSTEM_STATUS sys_status;
SYSTEMUTIL_DLIST_ListNode_t p_result_node;
GSA_API_STATUS ret_val;
GSA_TEST_MSGS_TO_AUTO_COMPLETE_START event;
char data[10]= {"SCB"};
GSA_BASIC_STATUS gsa_status;
uint8_t sys_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
uint8_t res_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
uint8_t next_char_str[GSA_MAX_RESULT_NAME_LENGTH] = {0};
uint8_t next_str_call_back[20] = {0};
SYSTEMSTRING_Handle next_char_handle_cb;
uint32_t count = 0U;

SYSTEMLANG_ISO639  language;
SYSTEMSTRING_Handle system_string_handle;

SYSTEMSTRING_CompareResult result_comp;
uint32_t buffer_len;

GSA_AUTOCOMPLETE_RESULT_ELEMENT *comp_result_elem = NULL;
GSA_AUTOCOMPLETE_RESULT_ELEMENT *dlist_result_elem = NULL;
p_userCtxPayload = (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*)user_ctx;

sys_status = SYSTEMLANG_MapIso639("eng",&language);
if(SYSTEMLANG_STATUS_OK != sys_status)
{
    printf("SYSTEMLANG_MapIso639 failed in GSA_Auto_Complete_Search_Call_Back\n");
}

printf("Search status = %d\n",status);
printf(" ---BEFORE if INSIDE GSA_Auto_Complete_Search_Call_Back----\n\n");

printf("Value of num_result_elems:%d\n",num_result_elems);

printf("Value of p_userCtxPayload->auto_comp_results:%d\n",
                         p_userCtxPayload->auto_comp_results);




    if(p_userCtxPayload->expected_status == status)
    {
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS;

        if(GSA_AUTOCOMPLETE_START_SUCCCESS == status)
        {
            if(p_userCtxPayload->auto_comp_results == num_result_elems)
            {
                event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME;
                ret_val = GSA_API_STATUS_OK;
                CU_ASSERT_EQUAL(status,GSA_AUTOCOMPLETE_START_SUCCCESS);
            }
            else
            {
                event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME;
                ret_val = GSA_API_STATUS_NOT_OK;
                CU_ASSERT(0);

            }
        }


        if( p_userCtxPayload->next_char_support == GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED )
        {
            printf("The next char support enabled\n\n");
            printf("--->>> NEXT CHAR handle:ox%X\n",next_char_set);


#if 1
            buffer_len = 3;
            memset(sys_str,0,GSA_MAX_RESULT_NAME_LENGTH);
            sys_status = SYSTEMSTRING_GetBytes(next_char_set,
                 SYSTEMSTRING_ENCODING_UTF8,
                 buffer_len,
                 &buffer_len,
                 sys_str);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
            printf("SYSTEMSTRING_GetBytes failed\n");

            }
            printf("The next character set = %s\n",sys_str);
#endif /*sankar:has to remove */

         /*strcpy((char *)next_str_call_back,"12");*/

            strncpy(
                 (char *)next_str_call_back,
                 p_userCtxPayload->next_char,
                 strlen(p_userCtxPayload->next_char));


            sys_status = SYSTEMSTRING_Create((uint8_t *)next_str_call_back,
                             strlen(next_str_call_back),
                             SYSTEMSTRING_ENCODING_UTF8,
                             language,
                             GSA_TEST_TRUE,
                             &next_char_handle_cb);


            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
             printf("GSA_NEXT_CHAR_SUPPORT_REQUIRED---------------SYSTEMSTRING_Create failed\n");
            }
            else
            {
             printf("GSA_NEXT_CHAR_SUPPORT_REQUIRED\nsystemstring handle created... handle = 0x%X\n",next_char_handle_cb);
            }

            sys_status = SYSTEMSTRING_Compare(next_char_handle_cb,
                                         next_char_set,
                                         language,
                                         &result_comp);


            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
             printf("NEXT CHAR SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
             ret_val = GSA_API_STATUS_NOT_OK;
            }
            else
            {
             printf("\nNEXT CHAR System string Compare successsfull %X\n",sys_status);

            }

            printf("NEXT CHAR Value of Result_comp:%d\n\n",result_comp);

            SYSTEMSTRING_Destroy(next_char_handle_cb);

            SYSTEMSTRING_Destroy(next_char_set);
            }
            else
            {
             printf("The next char support Disabled\n\n");
             printf("--->>> NEXT CHAR handle:ox%X\n",next_char_set);

             if(GSA_INVALID_HANDLE == next_char_set)
             {
                 printf("---------------------Handle not Enabled\n\n");
             }
             else
             {
                 printf("Failure\n\n");
                 CU_ASSERT(0);
             }

        }


        if(p_userCtxPayload->str_type == GSA_STRING_TYPE_PLAIN_STRING)
        {
            for(num = 0U ;num < num_result_elems;num++)
            {
                if(0U == num)
                {
                    count = 0U;
                }
                if ((GSA_TEST_AUTO_SEARCH_TYPE_QUICK == p_userCtxPayload->search_type) ||
                    (GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE == p_userCtxPayload->search_type))                    
                {
                    count =  num;

                }                 
                else
                {
                    printf("Invalid search confiuration with CB....");
                    CU_ASSERT(0);
                }

                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_list,
                                                           &p_result_node);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    printf("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x\n",sys_status);
                    break;
                }
                printf("\nGot the 0x%x node from the list node for index %d\n",p_result_node,num);



                dlist_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);
                printf("-\n\nGSA_STRING_TYPE_PLAIN_STRING Index:%d Memory Address:0x%x\n\n",num,dlist_result_elem);
                comp_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *) malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));
                comp_result_elem->result_name.string.plain_string.pString = (uint8_t *)malloc(sizeof(uint8_t) * strlen(p_userCtxPayload->name));
                sprintf( (char *)comp_result_elem->result_name.string.plain_string.pString,
                             "%s-%d",
                             p_userCtxPayload->name,
                             count);

                printf("\ngen-->>String:%s\n\n",comp_result_elem->result_name.string.plain_string.pString);

                printf("Dlist STR---->>:%s\n\n",dlist_result_elem->result_name.string.plain_string.pString);

                if(!memcmp(comp_result_elem->result_name.string.plain_string.pString,
                    dlist_result_elem->result_name.string.plain_string.pString,
                    strlen(dlist_result_elem->result_name.string.plain_string.pString)))
                {
                    printf("Success\n");
                    event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME;
                    ret_val = GSA_API_STATUS_OK;
                }
                else
                {
                    event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME;
                    ret_val = GSA_API_STATUS_NOT_OK;
                    CU_ASSERT(0);

                }
                free(comp_result_elem);
                free(comp_result_elem->result_name.string.plain_string.pString);
                GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
            }
            printf("\n Num_of_results:%d\n",num_result_elems);
            printf("\nStatus:%d\n",status);
        }
        else if(p_userCtxPayload->str_type == GSA_STRING_TYPE_SYSTEM_STRING)
        {
            printf("INSIDE GSA_STRING_TYPE_SYSTEM_STRING");
            for(num = 0U ;num < num_result_elems;num++)
            {
                if(0U == num)
                {
                 count = 0U;
                }
                else if ((GSA_TEST_AUTO_SEARCH_TYPE_QUICK == p_userCtxPayload->search_type )||
                 (GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE == p_userCtxPayload->search_type ))
                {
                 count = num;
                }
                else
                {
                    printf("Invalid search confiuration with CB....");
                    CU_ASSERT(0);
                }

                sys_status = SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)result_list,
                                                        &p_result_node);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                 printf("SYSTEMUTIL_DLIST_RemoveFirst failed sys_status = 0x%x\n",sys_status);
                 break;
                }
                printf("\nGot the 0x%x node from the list node for index %d\n",p_result_node,num);

                dlist_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)SYSTEMUTIL_DLIST_NodeGet(p_result_node);
                /*comp_result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *) malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));*/
                if(!dlist_result_elem)
                {
                 printf("dlist_result_elem is NULL\n");
                }

                printf("-\n\nGSA_STRING_TYPE_SYSTEM_STRING Index:%d Memory Address:0x%x\n\n",num,dlist_result_elem);

                buffer_len = 3;
                printf("\n\n\n->>Value OF buffer_len:%d\n\n",buffer_len);


                printf("system string handle = 0x%x\n",dlist_result_elem->result_name.string.system_string);
#if 1
                memset(sys_str,0,GSA_MAX_RESULT_NAME_LENGTH);
                sys_status = SYSTEMSTRING_GetBytes(dlist_result_elem->result_name.string.system_string,
                                                 SYSTEMSTRING_ENCODING_UTF8,
                                                 buffer_len,
                                                 &buffer_len,
                                                 sys_str);

                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                 printf("SYSTEMSTRING_get bytes failed\n");
                 ret_val = GSA_API_STATUS_NOT_OK;
                 CU_ASSERT(0);
                 break;
                }
                else
                {
                 printf("\n\n-->>systemstring get bytes Success = 0x%X\n\n\n\n",dlist_result_elem->result_name.string.system_string);
                 ret_val = GSA_API_STATUS_OK;
                }

                printf("\n\nStr from Dlist ->:%s\n\n",sys_str);
#endif



                sprintf( (char *) res_str,
                      "%s-%d",
                      p_userCtxPayload->name,
                      count);

                printf("\n\nValue of Res_str:%s\n\n",res_str);

                printf("\n\nsys_Str->:%s\n\n",sys_str);


                sys_status = SYSTEMSTRING_Create(res_str,
                                              strlen((char *)res_str),
                                              SYSTEMSTRING_ENCODING_UTF8,
                                              language,
                                              GSA_TEST_TRUE,
                                              &system_string_handle);
                /*comp_result_elem->result_name.string.system_string = (uint32_t)system_string_handle;*/

                printf("  value of system_string_handle:ox%x\n\n\n\n",system_string_handle);

                printf("  value of dlist_result_elem->result_name.string.system_string:ox%x\n\n\n\n",
                 dlist_result_elem->result_name.string.system_string);

#if 1
                sys_status = SYSTEMSTRING_Compare(system_string_handle,
                                             (SYSTEMSTRING_Handle *)dlist_result_elem->result_name.string.system_string,
                                             language,
                                             &result_comp);


                if(SYSTEMSTRING_STATUS_OK != sys_status)
                {
                 printf("SYSTEMSTRING COMPARE failed sys_status = %d\n",sys_status);
                 ret_val = GSA_API_STATUS_NOT_OK;
                 break;
                }
                else
                {
                 printf("\nSystem string Compare successsfull %X\n",sys_status);

                }

                printf("2 Value of Result_comp:%d\n\n",result_comp);

                if(SYSTEMSTRING_COMPARE_RESULT_EQUAL == result_comp)
                {
                 printf("Success the hanldes are same\n");
                 ret_val = GSA_API_STATUS_OK;
                }
                else
                {
                 printf("Failure both are different\n\n");
                 ret_val = GSA_API_STATUS_NOT_OK;
                 CU_ASSERT(0);
                }

                SYSTEMSTRING_Destroy(system_string_handle);

                //SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle *)dlist_result_elem->result_name.string.system_string);

                /*free(comp_result_elem);*/


                GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

            }
        }
#endif
    }
    else
    {
     event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED;
     ret_val = GSA_API_STATUS_NOT_OK;
     CU_ASSERT(0);
    }

    sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        printf("SYSTEMUTIL_DLIST_Destroy failed\n");
        CU_FAIL(" SYSTEMUTIL_DLIST_Destroy failed ");

    }
    else
    {
        printf("list destroyed\n");
    }

    //GSA_API_DestroyResultElement(dlist_result_elem,GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
    /*send msg*/
    gsa_status = sendMessageToAutoCompleteTestTask_Start(event,data,10);
    if(GSA_STATUS_OK != gsa_status)
    {
        printf("sendMessageToAutoCompleteTestTask failed\n");
        ret_val = GSA_API_STATUS_NOT_OK;
        CU_ASSERT(0);
    }

    return ret_val;

}


GSA_API_STATUS GSA_Auto_Complete_Create_Session_Invalid_Source_Cb (GSA_OPERATION_HANDLE autocomplete_handle,
                                                                       		   GSA_AUTOCOMPLETE_CREATE_STATUS status,
                                                                       		   GSA_USER_COOKIE user_ctx)
{

	GSA_API_STATUS ret_val;

    if(status != GSA_AUTOCOMPLETE_CREATE_SUCCCESS )
    {
        CU_ASSERT_EQUAL(status,GSA_AUTOCOMPLETE_CREATE_FAILED);
        printf("\nGSA_AUTOCOMPLETE_CALLBACK_Invalidsource\n\n");
		ret_val = GSA_API_STATUS_OK;
    }
    else
    {
        CU_ASSERT(0);
		ret_val = GSA_API_STATUS_NOT_OK;
    }

	return ret_val;
}

GSA_API_STATUS GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK(GSA_OPERATION_HANDLE autocomplete_handle,
                                                                        GSA_AUTOCOMPLETE_DESTROY_STATUS status,
                                                                        GSA_USER_COOKIE user_ctx)
{
	GSA_API_STATUS ret_val;
	printf(" Session destroy\n\n");
	if(GSA_AUTOCOMPLETE_DESTROY_SUCCESS == status)
	{
		printf( " Successsfully session destroy\n\n");
		ret_val = GSA_API_STATUS_OK;
	}
	else
	{
		printf("failure of session destroy \n\n");
		ret_val = GSA_API_STATUS_NOT_OK;
		CU_ASSERT(0);
	}

	return ret_val;
}


/*-----------------------------------------------------------------------------------------------------*/

GSA_API_STATUS GSA_Auto_Complete_Stop_Call_Back (GSA_OPERATION_HANDLE autocomplete_handle,
                                                             GSA_AUTOCOMPLETE_STOP_STATUS status,
                                                                 GSA_USER_COOKIE user_ctx )
{
    GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP event;
    char data[10]= {"SCB"};
    GSA_BASIC_STATUS gsa_status;
	GSA_API_STATUS ret_val;
    
    GSA_TEST_AUTO_COMP_STOP_USER_CNXT    *pstop_usr_cnxt = NULL;

    pstop_usr_cnxt = (GSA_TEST_AUTO_COMP_STOP_USER_CNXT *)user_ctx;


    printf("\n GSA_AUTOCOMPLETE_CALLBACK_FUNC_Stop \n\n");

    if(pstop_usr_cnxt->expected_status == status)
    {
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS;
		ret_val = GSA_API_STATUS_OK;
    }
    else
    {
        event = GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED;
		ret_val = GSA_API_STATUS_NOT_OK;
        CU_ASSERT(0);
    }

    /*send msg*/
    gsa_status = sendMessageToAutoCompleteTestTask_Stop(event,data,10);
    if(GSA_STATUS_OK != gsa_status)
    {
        printf("sendMessageToAutoCompleteTestTask failed\n");
        CU_ASSERT(0);
		ret_val = GSA_API_STATUS_OK;
    }

    if(pstop_usr_cnxt)
    {
        free(pstop_usr_cnxt);
    }

    return ret_val;
}

/*--------------------------------------------------------------------------------------------------------*/


#define SETSTRING(cri,idx,val,source,str)  \
{ \
	cri[idx].type = val;\
	cri[idx].data.string_data.string.plain_string.pString = malloc(strlen((char *)str));\
	strcpy((char *)cri[idx].data.string_data.string.plain_string.pString,str); \
	cri[idx].data.string_data.string.plain_string.string_len = strlen((char *)str);\
	cri[idx].sources = source;\
}


static int SetSICriteria( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    uint32_t *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,GSA_SEARCH_SOURCE_SI,"event");
	*l_index+=1;
    return 0;
}

static int SetSI_DVR_VOD_Criteria( GSA_PARAMETER_BAG_PARAMETER *param_bags,
				    int num_of_bags,
				    uint32_t *l_index )
{
	SETSTRING(param_bags,(*l_index),GSA_PARAM_TYPE_RESULT_NAME,(GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD),"event");
	*l_index+=1;
    return 0;
}


void GSA_Test_GSA_API_AutoComplete_Create_Destroy_Session()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint32_t                            payloadsize = 256;
    uint8_t                             buff_payload[256];
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS 						sys_status;
    GSA_OPERATION_HANDLE                auto_comp;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            wait_count = 0U;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("1)Inside GSA_Test_GSA_API_AutoComplete_Create_Destroy_Session\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/

    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    else
    {
        printf("GSA_PLUGIN_1_Init sucess\n");
    }

    /******Create the parambag*******/

    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    //ret_val = GSA_GET_STATUS_FROM_RETURN_CODE(sys_status);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("1)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
	autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
	autocomplete_config.max_results							  = 1000U;
	autocomplete_config.time_out_limit						  = 100U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;


    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("1)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        (uint32_t)1 );

    if(GSA_API_STATUS_OK != status)
    {
        printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

       /*init the queue*/
    GSA_TEST_Init_Thread_queue();

       /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Create session Failed\n\n");
        CU_ASSERT(0);
    }
    else
	{
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from create session\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }
            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }


        printf("Check Before Destroy Session\n");

    /**Destroy the session **/
    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);

    printf("Check After Destroy Session");

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Terminate the Plugin*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("1)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("1)GSA_PLUGIN_1_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle handle2;
    SYSTEMSTRING_Handle handle1;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    GSA_PARAMETER_BAG_PARAMETER         test_data_to_compare;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	 autocomplete_config,autocomplete_config_1;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("2)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }
    else
    {
        printf("2)GSA_PLUGIN_1_Init sucess\n");
    }

    /*Create the parambag*/

    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("2)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;
    autocomplete_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("2)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1 );
    if(GSA_API_STATUS_OK != status)
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter passed handle = 0x%x\n",param_bag);
    }

    memset(&test_data_to_compare,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    memset(&autocomplete_config_1,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

    test_data_to_compare.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data_to_compare.sources = GSA_SEARCH_SOURCE_SI;
    test_data_to_compare.data.aggr_data.pData = &autocomplete_config_1;
    test_data_to_compare.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

    status = GSA_PARAMMGR_API_ParameterBagGetParameter( param_bag,
                                                          &test_data_to_compare,
                                                              1);
    if(GSA_API_STATUS_OK == status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagGetParameter Passed for setting test ID\n");
        printf("values are \n");
        printf("type = %d\n",test_data_to_compare.type);
        printf("sources = %d\n",test_data_to_compare.sources);

        CU_ASSERT_EQUAL(autocomplete_config_1.lang_handle, SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed for setting testID status =%d \n",gsaStatus);
        CU_ASSERT(0);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("2)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    /** set the value of Str_data**/
    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    printf("nikhilr [D] gsa_auto_complete_tests.c %d> \n", __LINE__);

    /*Just to ensure */
    wait_count = 0;

    printf("nikhilr [D] gsa_auto_complete_tests.c %d> \n", __LINE__);


    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("2)Stop Failed\n\n");
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("2)Waiting for msg from Start callback cb\n");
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
                printf("2)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("2)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
				case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
					printf("2)SUCCESS\n\n");
                    break;
                }
				case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("2)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_1_terminate sucess\n");
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteCreateSession_InvalidSource()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    SYSTEM_STATUS 						sys_status;
    SYSTEMLANG_ISO639                   language;
    GSA_OPERATION_HANDLE                auto_comp;
    SYSTEMSTRING_Handle handle1;
    SYSTEMSTRING_Handle handle2;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    uint32_t                            wait_count = 0U;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_BASIC_STATUS                    gsaStatus;

     printf("3)Inside GSA_Test_GSA_API_AutoCompleteCreateSession_InvalidSource\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_INVALID;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_INVALID;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("3)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("3)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 1000U;
    autocomplete_config.time_out_limit						  = 100U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;


    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("3)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        (uint32_t)1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("3)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("3)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

        /*init the queue*/
        GSA_TEST_Init_Thread_queue();

        /*Create the queue*/
        GSA_TEST_Thread_Queue_Create();

        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_FAILED;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Stop Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("1)waiting for msg from stop cb\n");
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
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);

                }
                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("3)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }

    sleep(1);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
}


void GSA_Test_GSA_API_AutoCompleteStop_Normal()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMSTRING_Handle handle1;
    SYSTEMSTRING_Handle handle2;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    uint8_t                             wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    GSA_TEST_AUTO_COMP_STOP_USER_CNXT    *pstop_usr_cnxt = NULL;

    printf("4)Inside GSA_Test_GSA_API_AutoCompleteStop_Normal\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("4)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("4)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results                           = 100U;
    autocomplete_config.time_out_limit                        = 3000U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_ENCODING_UTF8;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;


    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("4)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("4)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("4)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("4.a)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("4.a)waiting for msg from stop cb\n");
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
                printf("4.a)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("4.a)got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results  = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type          = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type       = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support  = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
    p_user_ctx_payload->expected_status    = GSA_AUTOCOMPLETE_START_SUCCCESS;

    wait_count = 0;

    pstop_usr_cnxt = (GSA_TEST_AUTO_COMP_STOP_USER_CNXT *)malloc(sizeof
                                                                (GSA_TEST_AUTO_COMP_STOP_USER_CNXT));

    pstop_usr_cnxt->expected_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)start Failed\n\n");
        CU_ASSERT(0);
    }

    printf("4.b)Before Calling Stop\n\n");

    status = GSA_API_AutocompleteStop(auto_comp,GSA_Auto_Complete_Stop_Call_Back,pstop_usr_cnxt);
    if(status != GSA_API_STATUS_OK)
    {
        printf("4.b)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("4.b)waiting for msg from stop cb\n");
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
                printf("4)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus  = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("4)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("4)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}


void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    uint8_t sys_str[5] = {0};

    printf("5)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour 			= PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support 		= PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support 	= PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec 	= 1;
    plugin_config_1.behaviour.string_support 			= PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
	plugin_config_1.behaviour.num_sessions 				= 1;

	plugin_config_1.capability.search_source 			= GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask 							= GSA_SEARCH_SOURCE_SI;
    source_typemap.type        							= GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported 		= &source_typemap;

    plugin_config_1.capability.sourceOrdering 			= GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported 	= 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language 				= GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding 				= GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id 							= 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("5)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("5)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
	{
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("5)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    strcpy((char *)sys_str, "a");

    sys_status = SYSTEMSTRING_Create(sys_str,
                                        strlen((char *)sys_str),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &system_string_handle);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        printf("5)SYSTEMSTRING_Create failed\n");
        status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        printf("5)systemstring handle created... handle = 0x%X\n",system_string_handle);
    }

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    str_data.string.system_string = (uint32_t) system_string_handle;

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->sys_handle = (uint32_t)system_string_handle;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
    strcpy(p_user_ctx_payload->next_char,"01234");

    wait_count = 0;

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    if(status != GSA_API_STATUS_OK)
    {
        printf("5)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("5)waiting for msg from stop cb\n");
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
                printf("5)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }

            printf("5)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("5)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME SUCCESSS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("5)GSA_PLUGIN_1_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*******Free the user context***********/
    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    SYSTEMLANG_ISO639                    language;
    SYSTEMSTRING_Handle                  handle1;
    SYSTEMSTRING_Handle                  handle2;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;
    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;
    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_ENCODING_UTF8;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;


    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp handle:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);


    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins(void)
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    GSA_BASIC_STATUS                    ret_val;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    uint8_t sys_str[5] = {0};
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;


    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 1U;

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;

    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
		
    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("7)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("7)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != gsaStatus)
    {
        printf("7)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("7)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    memset(&param_bag_for_test_number,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("7)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    strcpy((char *)sys_str,"a");

    sys_status = SYSTEMSTRING_Create(sys_str,
                                        strlen((char *)sys_str),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &system_string_handle);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        printf("7)SYSTEMSTRING_Create failed\n");
        status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        printf("7)systemstring handle created... handle = 0x%X\n\n",system_string_handle);
    }

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    str_data.string.system_string = (uint32_t)system_string_handle;

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->sys_handle = (uint32_t)system_string_handle;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;

    wait_count = 0;
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    if(status != GSA_API_STATUS_OK)
    {
        printf("7)GSA_API_AutocompleteStart Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("7)waiting for msg from stop cb\n");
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
                printf("7)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("7)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
					printf("7)SUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
					CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("7)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("7)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Stop_Start()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    GSA_TEST_AUTO_COMP_STOP_USER_CNXT   *pstop_usr_cnxt = NULL;

    printf("8)Inside GSA_Test_GSA_API_AutoCompleteStart_Stop_Start\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("8)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("8)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 5U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("8)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              (uint32_t)1);

    if(GSA_API_STATUS_OK != status)
    {
        printf("8)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("8)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    printf("8)Value of Param bag:%d\n",param_bag);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    printf("\n the GSA_API_AutocompleteCreateSession status is %d \n",status);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;
        printf("NGR: Waiting for message from GSA_Auto_Complete_Create_Session_Call_Back \n");

        while(wait_count)
        {
            printf("8)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("Got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    printf("NGR: GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS \n");
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("8)Inside AC Value of Auto_comp:%d\n\n",auto_comp);


    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);
    if(sys_status = SYSTEMSTRING_STATUS_OK)
    {
        printf("\n string created \n");
    }
    else
    {
        printf("\n system string create failed\n");
    }

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    printf("Going to call start for first time...\n");

    wait_count = 0;
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);


    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if( GSA_API_STATUS_OK != status )
    {
        printf("GSA_API_AutocompleteStart Failed\n");
    }

    printf("8)Before Calling Stop\n");

    pstop_usr_cnxt = (GSA_TEST_AUTO_COMP_STOP_USER_CNXT *)malloc(sizeof
                                                                (GSA_TEST_AUTO_COMP_STOP_USER_CNXT));

    pstop_usr_cnxt->expected_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

    status = GSA_API_AutocompleteStop(auto_comp,
                                        GSA_Auto_Complete_Stop_Call_Back,
                                        (GSA_USER_COOKIE)pstop_usr_cnxt);
    if(status != GSA_API_STATUS_OK)
    {
        printf("8)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        printf("NGR: Waiting for message from GSA_Auto_Complete_Stop_Call_Back \n");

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
            printf("8)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
            CU_ASSERT(0);
        }

        printf("Got msg event = %d\n",msg_event);
        switch(msg_event)
        {
            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS:
            {
                printf("NGR: GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS \n");
                str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                //str_data.string.plain_string.pString= (uint8_t *)"b";
                strcpy((char *)system_string_char, "b");
                handle2 = GSA_String_Create(system_string_char,&handle1);

                str_data.string.system_string = handle2;
                printf("\n the system string handle is %d\n",handle2);
                if(sys_status = SYSTEMSTRING_STATUS_OK)
                {
                    printf("\n string created \n");
                }
                else
                {
                    printf("\n system string create failed\n");
                }
                str_data.string.plain_string.string_len = strlen((char *)str_data.string.plain_string.pString);
                printf("First Stop sucess..Going to start again...\n");
                printf("8)STR value:%s\n",str_data.string.plain_string.pString);

                printf("8)STR len value:%d\n",str_data.string.plain_string.string_len);

                p_user_ctx_payload->auto_comp_results = 5;
                strcpy((char *)p_user_ctx_payload->name, "b");
                p_user_ctx_payload->sys_handle = handle2;
                p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
                p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;

                status = GSA_API_AutocompleteStart(&str_data,
                                                    auto_comp,
                                                    (uint32_t)5,
                                                    GSA_Auto_Complete_Search_Call_Back,
                                                    (GSA_USER_COOKIE)p_user_ctx_payload);
                CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
                if(status != GSA_API_STATUS_OK)
                {
                printf("8)Second start failed \n\n");
                CU_ASSERT(0);
                }
                else
                {
                    wait_count++;

                    while(wait_count)
                    {
                        printf("8)waiting for msg from start cb\n");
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
                            printf("8)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                            CU_ASSERT(0);

                        }

                        printf("8)got msg  in the second read of start_stop_start Event= %d\n",msg_event);
                        switch(msg_event)
                        {
                            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                            {
                                printf("Auto complete start sucess. but data not equel...\n");
                                CU_ASSERT(0);
                                wait_count --;
                                break;
                            }
                            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                            {
                                wait_count --;
                                printf("8)SUCCESSSS\n\n");
                                break;
                            }
                            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                            {
                                CU_ASSERT(0);
                                wait_count --;
                                break;
                            }
                            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                            {
                                CU_ASSERT(0);
                                wait_count--;
                                break;
                            }
                            default:
                            {
                                CU_ASSERT(0);
                                wait_count--;
                                break;
                            }
                        }
                    }
                }
                break;
            }
            case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED:
            {
                CU_ASSERT(0);
                break;
            }
            default:
            {
                CU_ASSERT(0);
                break;
            }
        }
    }

    /*Delete the q*/
    gsaStatus  = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("8)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

        gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("8)GSA_PLUGIN_1_terminate failed\n");
            CU_ASSERT(0);
        }
	
    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    SYSTEMSTRING_Handle system_string_handle;
    uint8_t sys_str[5] = {0};

    printf("5)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour 			= PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support 		= PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support 	= PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec 	= 1;
    plugin_config_1.behaviour.string_support 			= PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
	plugin_config_1.behaviour.num_sessions 				= 1;

	plugin_config_1.capability.search_source 			= GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask 							= GSA_SEARCH_SOURCE_SI;
    source_typemap.type        							= GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported 		= &source_typemap;

    plugin_config_1.capability.sourceOrdering 			= GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported 	= 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language 				= GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding 				= GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id 							= 1U;
    plugin_config_1.behaviour.auto_complete_support     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;

    /*Intialise the GSA*/

    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("5)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;

    /* Next char support*/
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("5)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

       /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
	{
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("5)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results   = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type 			= GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->sys_handle 			= (uint32_t)system_string_handle;
    p_user_ctx_payload->next_char_support 	= GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
    p_user_ctx_payload->search_type         = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status     = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");

    wait_count = 0;

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("5)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("5)waiting for msg from stop cb\n");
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
                printf("5)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("5)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("5)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME SUCCESSS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("5)GSA_PLUGIN_1_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*******Free the user context***********/
    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar_not_req()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
   GSA_PARAMETER_BAG_PARAMETER          test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    uint32_t                            wait_count = 0U;
    SYSTEMLANG_ISO639  language;
    SYSTEMSTRING_Handle system_string_handle;
    uint8_t sys_str[5] = {0};
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("5)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar_not_req\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour 			= PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support		= PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support 	= PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec	= 1;
    plugin_config_1.behaviour.string_support			= PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_1.behaviour.num_sessions				= 1;
    plugin_config_1.capability.search_source			= GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask							= GSA_SEARCH_SOURCE_SI;
    source_typemap.type 								= GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported		= &source_typemap;
    plugin_config_1.capability.sourceOrdering			= GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported	= 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language 				= GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding 				= GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id							= 1U;
    plugin_config_1.behaviour.auto_complete_support 	= GSA_NEXT_CHAR_SUPPORT_REQUIRED;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("5)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion	  = 2U;

    /* Next char support*/
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
    autocomplete_config.max_results                           = 100U;
    autocomplete_config.time_out_limit                        = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                                   = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                               = GSA_PARAMETER_VALID;
    test_data[l_index].sources                                = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData                   = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len                = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("5)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        1);

    if(GSA_API_STATUS_OK != status)
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("5)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("5)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    strcpy((char *)sys_str, "a");

    sys_status = SYSTEMSTRING_Create(sys_str,
                                        strlen((char *)sys_str),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &system_string_handle);
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        printf("5)SYSTEMSTRING_Create failed\n");
        status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        printf("5)systemstring handle created... handle = 0x%X\n",system_string_handle);
    }

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    str_data.string.system_string = (uint32_t) system_string_handle;

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                            (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results	= (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->str_type			= GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->sys_handle			= (uint32_t)system_string_handle;
    p_user_ctx_payload->next_char_support	= GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_NOT_REQUIRED;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status     = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");

    wait_count = 0;

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("5)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("5)waiting for msg from stop cb\n");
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
            printf("5)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
            CU_ASSERT(0);
            }

            printf("5)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("5)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME SUCCESSS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                (GSA_USER_COOKIE)1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("5)GSA_PLUGIN_1_terminate failed\n");
    CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("5)GSA_PLUGIN_1_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    /*******Free the user context***********/
    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*-------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete(void)
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                          0U,
                                                          0U,
                                                          GSA_PARAMETER_OPERATOR_UNDEF,
                                                          GSA_PARAMETER_VALIDITY_UNDEF,
                                                          {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete\n");


    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_2.behaviour.num_sessions   = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_3.behaviour.num_sessions   = 1;

    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    printf("6)GSA_PLUGIN_3_Init sucess\n");

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results                           = 5U;
    autocomplete_config.time_out_limit                        = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);


    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status     = GSA_AUTOCOMPLETE_START_SUCCCESS;
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
    strcpy(p_user_ctx_payload->next_char,"12");

    wait_count = 0;

    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {

        wait_count++;

        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                            GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                            1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*--------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete\n");

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;

    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
	autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
	autocomplete_config.max_results                           = 5U;
	autocomplete_config.time_out_limit                        = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

   /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
        wait_count--;
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*-------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_TimeOut_All_Plugin()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_TimeOut_All_Plugin\n");

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec =5;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;


    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 5;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;

    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 5U;
    autocomplete_config.time_out_limit						  = 5000U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);
    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_TIME_OUT;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
        wait_count--;
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*------------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_OnePlugin_TimeOut()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_OnePlugin_TimeOut\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    do
    {
        /*Intialise the GSA*/
        sys_status = GSA_API_Init();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        /*Intialise the plugin1*/
        gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_Init failed\n");
            CU_ASSERT(0);
        }

        /*Configure the plugin 2*/
        plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
        plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
        plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
        plugin_config_2.behaviour.callback_delay_milli_sec =1;
        plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
        plugin_config_2.behaviour.num_sessions	 = 1;
        plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
        source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
        source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
        plugin_config_2.capability.criteria_supported = &source_typemap;
        plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
        plugin_config_2.capability.num_criteria_supported = 1U;
        plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
        plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
        plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
        plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
        plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
        plugin_config_2.plugin_id = 2U;

        gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_2_Init failed\n");
            CU_ASSERT(0);
        }

        /*Configure the plugin 3*/
        plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
        plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
        plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
        plugin_config_3.behaviour.callback_delay_milli_sec = 10;
        plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
        plugin_config_3.behaviour.num_sessions	 = 1;

        plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
        source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
        source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
        plugin_config_3.capability.num_criteria_supported = 1;
        plugin_config_3.capability.criteria_supported = &source_typemap;

        plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
        plugin_config_3.capability.num_criteria_supported = 1U;
        plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
        plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
        plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
        plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
        plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        plugin_config_3.plugin_id = 3U;

        gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_3_Init failed\n");
            CU_ASSERT(0);
        }

        /*Create the parambag*/
        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

        /*Fill the data for setting parambag*/
        autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
        autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
        autocomplete_config.max_results							  = 5U;
        autocomplete_config.time_out_limit						  = 7000U;
        autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
        autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

        test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        l_index++;

        plugin_fail =  GSA_ONE_PLUGIN_FAILED;

        printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

        status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                              test_data,
                                                                  1);
        if(GSA_API_STATUS_OK != status)
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
        }
        else
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
        }

        param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
        param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
        param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
        param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

        /*init the queue*/
        GSA_TEST_Init_Thread_queue();

        /*Create the queue*/
        GSA_TEST_Thread_Queue_Create();

        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Stop Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("1)waiting for msg from stop cb\n");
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
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);

                }

                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);
        str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        strcpy((char *)system_string_char, "a");
        handle2 = GSA_String_Create(system_string_char,&handle1);
        str_data.string.system_string = handle2;
        printf("\n the system string handle is %d\n",handle2);


        p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                            (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

        /*Fill the user ctx*/
        p_user_ctx_payload->auto_comp_results = (uint32_t)5;
        strcpy(p_user_ctx_payload->name,"a");
        p_user_ctx_payload->sys_handle = handle2;
        p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
        p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
        p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_TIME_OUT;
        p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
        strcpy(p_user_ctx_payload->next_char,"012");

        wait_count = 0;
        printf("GOING to startSearch\n\n");
        status = GSA_API_AutocompleteStart(&str_data,
                                            auto_comp,
                                            (uint32_t)5,
                                            GSA_Auto_Complete_Search_Call_Back,
                                            (GSA_USER_COOKIE)p_user_ctx_payload);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("6)Stop Failed\n\n");
            CU_ASSERT(0);
            wait_count--;
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("6)waiting for msg from Start cb\n");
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
                    printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }
    
                printf("6)Got msg EVENT:%d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                    {
                        wait_count --;
                        printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                    {
                        CU_ASSERT(0);
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                    default:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        /*Delete the q*/
        gsaStatus = GSA_TEST_Delete_Thread_queue();
        if(GSA_STATUS_OK != gsaStatus)
        {
            printf("6)GSA_TEST_Delete_Thread_queue failed\n");
            CU_ASSERT(0);
        }

        status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                    1);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

        gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_1_terminate sucess\n");
        }

        gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_2_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_2_terminate sucess\n");
        }

        gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_3_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_3_terminate sucess\n");
        }

        /*Destroy the parambag handle*/
        status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
        if(GSA_API_STATUS_OK != status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
            CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        }
        if(p_user_ctx_payload)
        {
            free(p_user_ctx_payload);
        }

        plugin_fail =  GSA_NO_PLUGIN_FAILED;

        sys_status = GSA_API_Term();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    }while(0);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SearchInOnePlugIn_TimerExpiredAndResultsNotifiedASameTime()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
        GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SearchInOnePlugIn_TimerExpiredAndResultsNotifiedASameTime\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[0].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[0].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    do
    {
        /*Intialise the GSA*/
        sys_status = GSA_API_Init();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        /*Intialise the plugin1*/
        gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_Init failed\n");
            CU_ASSERT(0);
        }

        /*Create the parambag*/
        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

        /*Fill the data for setting parambag*/
        autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
        autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
        autocomplete_config.max_results							  = 5U;
        autocomplete_config.time_out_limit						  = 10000U;
        autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
        autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

        test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
        test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        l_index++;

        plugin_fail =  GSA_ONE_PLUGIN_FAILED;

        printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

        status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                              test_data,
                                                                  1);
        if(GSA_API_STATUS_OK != status)
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
        }
        else
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
        }

        param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
        param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
        param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
        param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

        /*init the queue*/
        GSA_TEST_Init_Thread_queue();

        /*Create the queue*/
        GSA_TEST_Thread_Queue_Create();

        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                    &auto_comp,
                                                    GSA_Auto_Complete_Create_Session_Call_Back,
                                                    (GSA_USER_COOKIE)pCreate_usr_cnxt);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Stop Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("1)waiting for msg from stop cb\n");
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
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

        str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        strcpy((char *)system_string_char, "a");
        handle2 = GSA_String_Create(system_string_char,&handle1);
        str_data.string.system_string = handle2;
        printf("\n the system string handle is %d\n",handle2);

        p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                            (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

        /*Fill the user ctx*/
        p_user_ctx_payload->auto_comp_results = (uint32_t)5;
        strcpy(p_user_ctx_payload->name,"a");
        p_user_ctx_payload->sys_handle = handle2;
        p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
        p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
        p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
        p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
        strcpy(p_user_ctx_payload->next_char,"012");

        wait_count = 0;
        printf("GOING to startSearch\n\n");
        status = GSA_API_AutocompleteStart(&str_data,
                                            auto_comp,
                                            (uint32_t)5,
                                            GSA_Auto_Complete_Search_Call_Back,
                                            (GSA_USER_COOKIE)p_user_ctx_payload);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

        if(status != GSA_API_STATUS_OK)
        {
            printf("6)Stop Failed\n\n");
            CU_ASSERT(0);
            wait_count--;
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("6)waiting for msg from Start cb\n");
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
                    printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("6)Got msg EVENT:%d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                    {
                        wait_count --;
                        printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                    {
                        CU_ASSERT(0);
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                    default:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        /*Delete the q*/
        gsaStatus = GSA_TEST_Delete_Thread_queue();
        if(GSA_STATUS_OK != gsaStatus)
        {
            printf("6)GSA_TEST_Delete_Thread_queue failed\n");
            CU_ASSERT(0);
        }

        status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                    1);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

        gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_1_terminate sucess\n");
        }

        /*Destroy the parambag handle*/
        status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
        if(GSA_API_STATUS_OK != status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
            CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        }
        if(p_user_ctx_payload)
        {
            free(p_user_ctx_payload);
        }

        plugin_fail =  GSA_NO_PLUGIN_FAILED;

        sys_status = GSA_API_Term();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    }while(0);

}

/*------------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_No_Plugin_TimeOut()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER        test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_No_Plugin_TimeOut\n");


    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);


    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec =1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;

    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;

    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 5U;
    autocomplete_config.time_out_limit						  = 10000U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
        wait_count--;
    }
    else
    {
        wait_count++;
        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*-------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AC_Start_Normal_GetResults_Multiple_plugins_Complete_Less_Results_OnePlugin_TimeOut()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("Inside GSA_Test_GSA_API_AC_Start_Normal_GetResults_Multiple_plugins_Complete_Less_Results_OnePlugin_TimeOut");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_START_SUCCESS_LESS_RESULTS;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    do
    {
        /*Intialise the GSA*/
        sys_status = GSA_API_Init();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        /*Intialise the plugin1*/
        gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_Init failed\n");
            CU_ASSERT(0);
        }

        /*Configure the plugin 2*/
        plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
        plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
        plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
        plugin_config_2.behaviour.callback_delay_milli_sec =1;
        plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
        plugin_config_2.behaviour.num_sessions	 = 1;
        plugin_config_2.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_START_SUCCESS_LESS_RESULTS;


        plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
        source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
        source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
        plugin_config_2.capability.criteria_supported = &source_typemap;

        plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
        plugin_config_2.capability.num_criteria_supported = 1U;
        plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
        plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
        plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
        plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
        plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
        plugin_config_2.plugin_id = 2U;

        gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_2_Init failed\n");
            CU_ASSERT(0);
        }

        /*Configure the plugin 3*/
        plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
        plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
        plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
        plugin_config_3.behaviour.callback_delay_milli_sec = 10;
        plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
        plugin_config_3.behaviour.num_sessions	 = 1;
        plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
        source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
        source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
        plugin_config_3.capability.num_criteria_supported = 1;
        plugin_config_3.capability.criteria_supported = &source_typemap;
        plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
        plugin_config_3.capability.num_criteria_supported = 1U;
        plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
        plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
        plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
        plugin_config_3.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
        plugin_config_3.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        plugin_config_3.plugin_id = 3U;

        gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
        sleep(1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_3_Init failed\n");
            CU_ASSERT(0);
        }

        printf("6)GSA_PLUGIN_3_Init sucess\n");

        /*Create the parambag*/
        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

        /*Fill the data for setting parambag*/
        autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
        autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
        autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
        autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
        autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
        autocomplete_config.max_results							  = 5U;
        autocomplete_config.time_out_limit						  = 7000U;
        autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
        autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
        autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

        test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        test_data[l_index].validity                   = GSA_PARAMETER_VALID;
        test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
        test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
        test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        l_index++;

        plugin_fail =  GSA_ONE_PLUGIN_FAILED;

        printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

        status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                              test_data,
                                                                  1);
        if(GSA_API_STATUS_OK != status)
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
        }
        else
        {
            printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
        }

        param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
        param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
        param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
        param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

           /*init the queue*/
        GSA_TEST_Init_Thread_queue();

        /*Create the queue*/
        GSA_TEST_Thread_Queue_Create();

        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                    &auto_comp,
                                                    GSA_Auto_Complete_Create_Session_Call_Back,
                                                    (GSA_USER_COOKIE)pCreate_usr_cnxt);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Stop Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("1)waiting for msg from stop cb\n");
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
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

        str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        strcpy((char *)system_string_char, "a");
        handle2 = GSA_String_Create(system_string_char,&handle1);
        str_data.string.system_string = handle2;
        printf("\n the system string handle is %d\n",handle2);

        p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                            (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

        /*Fill the user ctx*/
        p_user_ctx_payload->auto_comp_results = (uint32_t)5;
        strcpy(p_user_ctx_payload->name,"a");
        p_user_ctx_payload->sys_handle = handle2;
        p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
        p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
        p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_TIME_OUT;
        p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;
        strcpy(p_user_ctx_payload->next_char,"012");


    wait_count = 0;
        printf("GOING to startSearch\n\n");
        status = GSA_API_AutocompleteStart(&str_data,
                                            auto_comp,
                                            (uint32_t)5,
                                            GSA_Auto_Complete_Search_Call_Back,
                                            (GSA_USER_COOKIE)p_user_ctx_payload);

        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("6)Stop Failed\n\n");
            CU_ASSERT(0);
            wait_count--;
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("6)waiting for msg from Start cb\n");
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
                    printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("6)Got msg EVENT:%d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                    {
                        wait_count --;
                        printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                    {
                        CU_ASSERT(0);
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                    default:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        /*Delete the q*/
        gsaStatus = GSA_TEST_Delete_Thread_queue();
        if(GSA_STATUS_OK != gsaStatus)
        {
            printf("6)GSA_TEST_Delete_Thread_queue failed\n");
            CU_ASSERT(0);
        }

        status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                    1);
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

        gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_1_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_1_terminate sucess\n");
        }

        gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_2_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_2_terminate sucess\n");
        }

        gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
        if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
        {
            printf("6)GSA_PLUGIN_3_terminate failed\n");
            CU_ASSERT(0);
        }
        else
        {
            sleep(1);
            printf("6)GSA_PLUGIN_3_terminate sucess\n");
        }

        /*Destroy the parambag handle*/
        status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
        if(GSA_API_STATUS_OK != status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
            CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        }

        if(p_user_ctx_payload)
        {
            free(p_user_ctx_payload);
        }

        plugin_fail =  GSA_NO_PLUGIN_FAILED;

        sys_status = GSA_API_Term();
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
    }while(0);

}
/*-------------------------------------------------------------------------------*/


void GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0, count = 0U;
    uint32_t                            payloadsize = 256;
    uint8_t                             buff_payload[256];
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       sys_status;
    GSA_OPERATION_HANDLE                auto_comp;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            wait_count = 0U;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    printf("1)Inside GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session\n");

    /*Intialise the GSA*/

    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /******Create the parambag*******/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("1)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
    autocomplete_config.max_results							  = 1000U;
    autocomplete_config.time_out_limit						  = 100U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("1)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                        test_data,
                                                        (uint32_t)1 );
    if(GSA_API_STATUS_OK != status)
    {
        printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

       /*init the queue*/
    GSA_TEST_Init_Thread_queue();

       /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();


    for(count = 0U; count < 1477U; count++)
    {
        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                    &auto_comp,
                                                    GSA_Auto_Complete_Create_Session_Call_Back,
                                                    (GSA_USER_COOKIE)pCreate_usr_cnxt);

        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Create session Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("1)waiting for msg from create session\n");
                status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                                  -1 );
                if(SYSTEMITC_OK != status)
                {
                    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                              GSA_INS_FILE_LINE,
                              "GSA_Test_Retreave_Task",
                              "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
                }

                payloadsize = 256U;

                status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                                  &msg_event,
                                                  &buff_payload,
                                                  &payloadsize );
                if (SYSTEMITC_OK != status )
                {
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        printf("Check Before Destroy Session\n");

        /**Destroy the session **/
        status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                    (GSA_USER_COOKIE)1);

            printf("Check After Destroy Session");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
	}

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Terminate the Plugin*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("1)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("1)GSA_PLUGIN_1_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

/*-----------------------------------------------------------------------------------*/

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete_with_next_char(void)
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle1;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEM_STATUS                       sys_status;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                          0U,
                                                          0U,
                                                          GSA_PARAMETER_OPERATOR_UNDEF,
                                                          GSA_PARAMETER_VALIDITY_UNDEF,
                                                          {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete_with_next_char\n");


    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;


    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_2.behaviour.num_sessions   = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_3.behaviour.num_sessions   = 1;
    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;
    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
    autocomplete_config.max_results                           = 5U;
    autocomplete_config.time_out_limit                        = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);
    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI || GSA_SEARCH_SOURCE_DVR || GSA_SEARCH_SOURCE_VOD;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;

    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                            &auto_comp,
                                            GSA_Auto_Complete_Create_Session_Call_Back,
                                            (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp:%d\n\n",auto_comp);


    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    strcpy(p_user_ctx_payload->next_char,"12");
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status     = GSA_AUTOCOMPLETE_START_SUCCCESS;
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_NOT_REQUIRED;
    strcpy(p_user_ctx_payload->next_char,"01");

wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    if(status != GSA_API_STATUS_OK)
    {
        printf("6)Stop Failed\n\n");
        CU_ASSERT(0);
        wait_count--;
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("6)waiting for msg from Start cb\n");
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
                printf("6)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("6)Got msg EVENT:%d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("6)GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAMESUCCESS\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                            GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                            1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }
    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEMSTRING_Handle                 handle1;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	 autocomplete_config;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("2)Inside GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle\n");

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;

    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("2)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("2)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1 );
    if(GSA_API_STATUS_OK != status)
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }

            }
        }
    }
    printf("2)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    /** set the value of Str_data**/
    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    printf("nikhilr [D] gsa_auto_complete_tests.c %d> \n", __LINE__);

    /*Just to ensure */
    wait_count = 0;

    printf("nikhilr [D] gsa_auto_complete_tests.c %d> \n", __LINE__);

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);


    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("2)Stop Failed\n\n");

        CU_ASSERT(0);
    }
    else
	{
        wait_count++;

        while(wait_count)
        {
            printf("2)Waiting for msg from Start callback cb\n");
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
                printf("2)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("2)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("2)SUCCESS\n\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("2)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_2_terminate sucess\n");
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_InvalidString(void)
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                          0U,
                                                          0U,
                                                          GSA_PARAMETER_OPERATOR_UNDEF,
                                                          GSA_PARAMETER_VALIDITY_UNDEF,
                                                          {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    SYSTEMSTRING_Handle handle1;
    SYSTEMSTRING_Handle  handle2;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("8)Inside GSA_Test_GSA_API_AutoCompleteStart_InvalidString\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("8)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);

    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("8)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                       = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results                              = 5U;
    autocomplete_config.time_out_limit                          = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("8)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              (uint32_t)1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("8)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("8)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    printf("8)Value of Param bag:%d\n",param_bag);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                            &auto_comp,
                                            GSA_Auto_Complete_Create_Session_Call_Back,
                                            (GSA_USER_COOKIE)pCreate_usr_cnxt);
    printf("\n the GSA_API_AutocompleteCreateSession status is %d \n",status);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)create AC Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;
        printf("NGR: Waiting for message from GSA_Auto_Complete_Create_Session_Call_Back \n");

        while(wait_count)
        {
            printf("8)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("Got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    printf("NGR: GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS \n");
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("8)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = SYSTEMSTRING_NULL_HANDLE;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_UNDEF;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    printf("Going to call start for NULL string...\n");

    wait_count = 0;
    status = GSA_API_AutocompleteStart(NULL,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_NOT_EQUAL(status, GSA_API_STATUS_OK);

    if( GSA_API_STATUS_OK == status )
    {
        printf("GSA_API_AutocompleteStart succeeded with NULL String\n");
        sleep(10);
    }

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    str_data.string.system_string = SYSTEMSTRING_NULL_HANDLE;

    p_user_ctx_payload->sys_handle = SYSTEMSTRING_NULL_HANDLE;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;

    printf("Going to call start for NULL system String handle...\n");

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_NOT_EQUAL(status, GSA_API_STATUS_OK);

    if( GSA_API_STATUS_OK == status )
    {
        printf("GSA_API_AutocompleteStart succeeded with NULL system String handle \n");
        sleep(10);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                        GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                        1);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("8)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    sleep(1);

    /*Delete the q*/
    gsaStatus  = GSA_TEST_Delete_Thread_queue();

    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("8)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }
}

SYSTEMSTRING_Handle GSA_String_Create(uint8_t * system_string_char,SYSTEMSTRING_Handle handle1)
{
    SYSTEM_STATUS               sys_status;
    SYSTEMLANG_ISO639           language;

    sys_status = SYSTEMSTRING_Create((uint8_t *)system_string_char,
                                        strlen(system_string_char),
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        language,
                                        GSA_TEST_TRUE,
                                        &handle1);
    if(sys_status = SYSTEMSTRING_STATUS_OK)
    {
        printf("\n string created in GSA_STRING_CREATE \n");
    }
    else
    {
        printf("\n system string create failed\n");
    }

    printf("\n the system string handle is %d and status is %d\n",handle1,sys_status);

    return(handle1);
}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_All()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    SYSTEMLANG_ISO639                    language;
    SYSTEMSTRING_Handle                  handle1;
    SYSTEMSTRING_Handle                  handle2;
    GSA_TEST_AUTO_COMP_STOP_USER_CNXT    *pstop_usr_cnxt = NULL;

    printf("Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_All\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;
    plugin_config_1.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 5;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;
    plugin_config_2.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 5;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;
    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;
    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;
    plugin_config_3.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
	autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
	autocomplete_config.max_results							  = 100U;
	autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_ENCODING_UTF8;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp handle:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    pstop_usr_cnxt = (GSA_TEST_AUTO_COMP_STOP_USER_CNXT *)malloc(sizeof
                                                                (GSA_TEST_AUTO_COMP_STOP_USER_CNXT));

    pstop_usr_cnxt->expected_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    status = GSA_API_AutocompleteStop(auto_comp,GSA_Auto_Complete_Stop_Call_Back,pstop_usr_cnxt);
    if(status != GSA_API_STATUS_OK)
    {
        printf("4.b)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("4.b)waiting for msg from stop cb\n");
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
                printf("4)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_One_failed()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2,plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS 						sys_status;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	autocomplete_config;
    GSA_PARAMETER_BAG_PARAMETER         param_bag_for_test_number;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    SYSTEMLANG_ISO639                    language;
    SYSTEMSTRING_Handle                  handle1;
    SYSTEMSTRING_Handle                  handle2;
    GSA_TEST_AUTO_COMP_STOP_USER_CNXT    *pstop_usr_cnxt = NULL;

    printf("6)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_One_failed\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 5;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;
    plugin_config_1.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 5;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;
    plugin_config_2.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 5;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_3.behaviour.num_sessions	 = 1;
    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type 	   = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;
    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type =	GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type =	GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;
    plugin_config_3.behaviour.ac_api_behaviour = PLUGIN_AUTO_COMPLETE_API_STOP_FAILED;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("6)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_ENCODING_UTF8;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].sources                    = (GSA_SEARCH_SOURCE_SI|GSA_SEARCH_SOURCE_DVR|GSA_SEARCH_SOURCE_VOD);
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("6)going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1);
    if(GSA_API_STATUS_OK != status)
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("6)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    param_bag_for_test_number.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    param_bag_for_test_number.sources = GSA_SEARCH_SOURCE_SI;
    param_bag_for_test_number.validity = GSA_PARAMETER_VALID;
    param_bag_for_test_number.data.aggr_data.pData = &autocomplete_config;
    param_bag_for_test_number.data.aggr_data.data_len = sizeof(autocomplete_config);

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("6)Inside AC Value of Auto_comp handle:%d\n\n",auto_comp);

    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy(p_user_ctx_payload->name,"a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    pstop_usr_cnxt = (GSA_TEST_AUTO_COMP_STOP_USER_CNXT *)malloc(sizeof
                                                                (GSA_TEST_AUTO_COMP_STOP_USER_CNXT));

    pstop_usr_cnxt->expected_status = GSA_AUTOCOMPLETE_STOP_FAILED;

    wait_count = 0;
    printf("GOING to startSearch\n\n");
    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    status = GSA_API_AutocompleteStop(auto_comp,GSA_Auto_Complete_Stop_Call_Back,(GSA_USER_COOKIE)pstop_usr_cnxt);
    if(status != GSA_API_STATUS_OK)
    {
        printf("4.b)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("4.b)waiting for msg from stop cb\n");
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
                printf("4)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_STOP_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("6)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_2_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("6)GSA_PLUGIN_3_terminate sucess\n");
    }

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}
void GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session_Parambag_Destroyed_before_destroy_session()
{
    PLUGIN_CONFIG                       plugin_config_1;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0, count = 0U;
    uint32_t                            payloadsize = 256;
    uint8_t                             buff_payload[256];
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEM_STATUS                       sys_status;
    GSA_OPERATION_HANDLE                auto_comp;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            wait_count = 0U;
    GSA_AUTOCOMPLETE_CONFIGURATIONS     autocomplete_config;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("1)Inside GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session_Parambag_Destroyed_before_destroy_session\n");

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
	plugin_config_1.behaviour.num_sessions   = 1;

	plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_LANGUAGE_UNDEF;
    plugin_config_1.capability.encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
    autocomplete_config.max_results							  = 1000U;
    autocomplete_config.time_out_limit						  = 100U;
    autocomplete_config.char_encoding                         = GSA_SEARCH_CHAR_ENCODING_UNDEF;
    autocomplete_config.search_lang                           = GSA_SEARCH_LANGUAGE_UNDEF;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    for(count = 0U; count < 50U; count++)
    {
        /******Create the parambag*******/

        sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
        CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

        printf("1)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

        status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                            test_data,
                                                            (uint32_t)1 );
        if(GSA_API_STATUS_OK != status)
        {
            printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
        }
        else
        {
            printf("1)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
        }

        pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

        pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

        /**Create the session **/
        status = GSA_API_AutocompleteCreateSession(param_bag,
                                                    &auto_comp,
                                                    GSA_Auto_Complete_Create_Session_Call_Back,
                                                    (GSA_USER_COOKIE)pCreate_usr_cnxt);

        /*Destroy the parambag handle*/
        status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
        if(GSA_API_STATUS_OK != status)
        {
            printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
            CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        }

        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("1)Create session Failed\n\n");
            CU_ASSERT(0);
        }
        else
        {
            wait_count++;
            while(wait_count)
            {
                printf("1)waiting for msg from create session\n");
                status = SYSTEMITC_API_PendEvent( &f_gsa_test_thread_queue,
                                                  -1 );
                if(SYSTEMITC_OK != status)
                {
                    GSA_DBG_LOCAL(( GSA_SEVERITY_NONE,
                              GSA_INS_FILE_LINE,
                              "GSA_Test_Retreave_Task",
                              "SYSTEMITC_API_PendEvent Failed. sys_status = 0x%X", status ));
                }

                payloadsize = 256U;

                status = SYSTEMITC_API_ReadEvent( &f_gsa_test_thread_queue,
                                                  &msg_event,
                                                  &buff_payload,
                                                  &payloadsize );
                if (SYSTEMITC_OK != status )
                {
                    printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("got msg event = %d\n",msg_event);
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }
        }

        printf("Check Before Destroy Session\n");

        /**Destroy the session **/
        status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                    (GSA_USER_COOKIE)1);

        printf("Check After Destroy Session");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
	}

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("5)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    /*Terminate the Plugin*/
    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("1)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("1)GSA_PLUGIN_1_terminate sucess\n");
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
}

void GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle_with_plain_string()
{
    PLUGIN_CONFIG                       plugin_config_1,plugin_config_2;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEMSTRING_Handle                 handle1;
    GSA_STRING_DATA                     str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS 	 autocomplete_config;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;

    printf("2)Inside GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle_with_plain_string\n");

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 2*/
    plugin_config_2.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_2.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_2.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_2.behaviour.callback_delay_milli_sec = 1;
    plugin_config_2.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_2.behaviour.num_sessions	 = 1;
    plugin_config_2.capability.search_source = GSA_SEARCH_SOURCE_DVR;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_DVR;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_2.capability.criteria_supported = &source_typemap;
    plugin_config_2.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_2.capability.num_criteria_supported = 1U;
    plugin_config_2.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_2.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_2.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_2.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_2.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_2.plugin_id = 2U;

    gsaPluginStatus = GSA_PLUGIN_2_Init(&plugin_config_2);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_2_Init failed\n");
        CU_ASSERT(0);
    }
	
    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;
    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;
    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("2)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support 					  = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results							  = 100U;
    autocomplete_config.time_out_limit						  = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_PLAIN_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK;

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("2)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1 );
    if(GSA_API_STATUS_OK != status)
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter passed handile = 0x%x\n",param_bag);
    }

    /*init the queue*/
    GSA_TEST_Init_Thread_queue();

    /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                                &auto_comp,
                                                GSA_Auto_Complete_Create_Session_Call_Back,
                                                (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("2)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    /** set the value of Str_data**/
    str_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
    str_data.string.plain_string.pString = (uint8_t *)malloc(sizeof(uint8_t));

    printf("Tanvi->The pstring allocated at [0x%x]\n",str_data.string.plain_string.pString);

    strcpy((char *)str_data.string.plain_string.pString, "a");
    str_data.string.plain_string.string_len = strlen((char *)str_data.string.plain_string.pString);

    printf("2)STR value:%s\n",str_data.string.plain_string.pString);

    printf("2)STR len value:%d\n",str_data.string.plain_string.string_len);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_PLAIN_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_QUICK;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;

    /*Just to esure */
    wait_count = 0;

    status = GSA_API_AutocompleteStart(&str_data,
                                        auto_comp,
                                        (uint32_t)5,
                                        GSA_Auto_Complete_Search_Call_Back_for_plain_string,
                                        (GSA_USER_COOKIE)p_user_ctx_payload);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("2)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("2)Waiting for msg from Start callback cb\n");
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
                printf("2)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);

            }

            printf("2)Got msg \n");
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                {
                    wait_count --;
                    printf("2)SUCCESS\n\n");
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                {
                    CU_ASSERT(0);
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
                default:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }

        CU_ASSERT_EQUAL(param_bag_flag, 1);
        CU_ASSERT_EQUAL(param_bag_flag1,0);
        CU_ASSERT_EQUAL(param_bag_flag2,0);
        CU_ASSERT_EQUAL(param_bag_flag3,0);
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("2)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_2_Terminate(&plugin_config_2);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_2_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_2_terminate sucess\n");
    }

    if(p_user_ctx_payload)
    {
    	free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

}

void GSA_Test_GSA_API_AutoCompleteStart_Normal_Two_plugins_Repeated_For_5_Times_SystemString(void)
{
    PLUGIN_CONFIG                       plugin_config_1, plugin_config_3;
    GSA_PARAM_TYPE_AND_SOURCE           source_typemap;
    GSA_PLUGIN_STATUS                   gsaPluginStatus;
    GSA_BASIC_STATUS                    gsaStatus;
    SYSTEMLANG_ISO639                   language;
    SYSTEMSTRING_Handle                 handle2;
    SYSTEMSTRING_Handle                 handle1;
    GSA_STRING_DATA 					str_data;
    GSA_OPERATION_HANDLE                auto_comp;
    GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD *p_user_ctx_payload = NULL;
    SYSTEM_STATUS                       sys_status;
    SYSTEM_STATUS                       status;
    GSA_PARAMETER_BAG                   param_bag;
    GSA_PARAMETER_BAG_PARAMETER         test_data[32] = { {GSA_PARAM_TYPE_UNDEF,
                                                            0U,
                                                            0U,
                                                            GSA_PARAMETER_OPERATOR_UNDEF,
                                                            GSA_PARAMETER_VALIDITY_UNDEF,
                                                            {0U}}};
    GSA_PARAMETER_BAG_PARAMETER         test_data_to_compare;
    uint32_t                            payloadsize = 256;
    uint32_t                            msg_event;
    uint32_t                            l_index = 0;
    uint8_t                             buff_payload[256];
    uint8_t                             system_string_char[10];
    GSA_AUTOCOMPLETE_CONFIGURATIONS      autocomplete_config,autocomplete_config_1;
    uint32_t                            wait_count = 0U;
    GSA_TEST_AUTO_COMP_CREATE_USR_CNXT  *pCreate_usr_cnxt;
    uint32_t start_op_index = 0U;

    printf("2)Inside GSA_Test_GSA_API_AutoCompleteStart_Normal_Repeated_For_5_Times\n");

    /*Intialise the GSA*/
    sys_status = GSA_API_Init();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    /*Configure the plugin 1*/
    memset(&plugin_config_1,0,sizeof(PLUGIN_CONFIG));
    plugin_config_1.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_1.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_1.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_1.behaviour.callback_delay_milli_sec = 1;
    plugin_config_1.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_1.behaviour.num_sessions   = 1;

    plugin_config_1.capability.search_source = GSA_SEARCH_SOURCE_SI;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_SI;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_1.capability.criteria_supported = &source_typemap;

    plugin_config_1.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    plugin_config_1.capability.num_criteria_supported = 1U;
    plugin_config_1.capability.sort_criteria_list.criteria[1].field_type =  GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_1.capability.sort_criteria_list.criteria[1].order_type =  GSA_SORT_ORDER_ASCENDING;
    plugin_config_1.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_1.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_1.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_1.plugin_id = 1U;

    /*Intialise the plugin1*/
    gsaPluginStatus = GSA_PLUGIN_1_Init(&plugin_config_1);
    sleep(1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_Init failed\n");
        CU_ASSERT(0);
    }

    printf("2)GSA_PLUGIN_1_Init sucess\n");

    /*Configure the plugin 3*/
    plugin_config_3.behaviour.api_behaviour = PLUGIN_BEHAVIOUR_PASS_SEARCH;
    plugin_config_3.behaviour.partial_thr_support = PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE;
    plugin_config_3.behaviour.auto_complete_support = PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE;
    plugin_config_3.behaviour.callback_delay_milli_sec = 1;
    plugin_config_3.behaviour.string_support = PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING;
    plugin_config_3.behaviour.num_sessions   = 1;
    plugin_config_3.capability.search_source = GSA_SEARCH_SOURCE_VOD;
    source_typemap.source_mask = GSA_SEARCH_SOURCE_VOD;
    source_typemap.type        = GSA_PARAM_TYPE_RESULT_NAME;
    plugin_config_3.capability.num_criteria_supported = 1;
    plugin_config_3.capability.criteria_supported = &source_typemap;
    plugin_config_3.capability.sourceOrdering = GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED;
    plugin_config_3.capability.num_criteria_supported = 1U;
    plugin_config_3.capability.sort_criteria_list.criteria[1].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    plugin_config_3.capability.sort_criteria_list.criteria[1].order_type = GSA_SORT_ORDER_ASCENDING;
    plugin_config_3.capability.num_simultaneous_sort_fields = 1U;
    plugin_config_3.capability.language = GSA_SEARCH_ISO639_ENGLISH;
    plugin_config_3.capability.encoding = GSA_ENCODING_UTF8;
    plugin_config_3.plugin_id = 3U;

    gsaPluginStatus = GSA_PLUGIN_3_Init(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("6)GSA_PLUGIN_3_Init failed\n");
        CU_ASSERT(0);
    }
    else
    {
        printf("6)GSA_PLUGIN_3_Init sucess\n");
    }
    sleep(1);

    /*Create the parambag*/
    sys_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag);
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);

    printf("2)GSA_PARAMMGR_ParameterBagCreate passed parambag= 0x%x\n",param_bag);

    /*Fill the data for setting parambag*/
    autocomplete_config.sort_criteria.criteria[0].field_type  = GSA_RESULT_SORT_FIELD_RESULT_NAME;
    autocomplete_config.sort_criteria.criteria[0].order_type  = GSA_SORT_ORDER_ASCENDING;
    autocomplete_config.sort_criteria.criteria[1].field_type  = GSA_RESULT_SORT_FIELD_START_TIME;
    autocomplete_config.sort_criteria.criteria[1].order_type  = GSA_SORT_ORDER_DESCENDING;
    autocomplete_config.sort_criteria.num_sort_criterion      = 2U;
    autocomplete_config.next_char_support                     = GSA_NEXT_CHAR_SUPPORT_REQUIRED;
    autocomplete_config.max_results                           = 100U;
    autocomplete_config.time_out_limit                        = 0U;
    autocomplete_config.char_encoding                         = GSA_ENCODING_UTF8;
    autocomplete_config.search_lang                           = GSA_SEARCH_ISO639_ENGLISH;
    autocomplete_config.string_type                           = GSA_STRING_TYPE_SYSTEM_STRING;
    autocomplete_config.search_type                           = GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE;
    autocomplete_config.lang_handle                           = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');

    test_data[l_index].type                       = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data[l_index].sources                    = GSA_SEARCH_SOURCE_SI | GSA_SEARCH_SOURCE_VOD;
    test_data[l_index].validity                   = GSA_PARAMETER_VALID;
    test_data[l_index].data.aggr_data.pData       = &autocomplete_config;
    test_data[l_index].data.aggr_data.data_len    = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
    l_index++;

    printf("2)Going to call GSA_PARAMMGR_API_ParameterBagSetParameter handle=0x%x\n",param_bag);

    status = GSA_PARAMMGR_API_ParameterBagSetParameter( param_bag,
                                                          test_data,
                                                              1 );
    if(GSA_API_STATUS_OK != status)
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter failed\n");
    }
    else
    {
        printf("2)GSA_PARAMMGR_API_ParameterBagSetParameter passed handle = 0x%x\n",param_bag);
    }

    memset(&test_data_to_compare,0,sizeof(GSA_PARAMETER_BAG_PARAMETER));
    memset(&autocomplete_config_1,0,sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

    test_data_to_compare.type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
    test_data_to_compare.sources = GSA_SEARCH_SOURCE_SI;
    test_data_to_compare.data.aggr_data.pData = &autocomplete_config_1;
    test_data_to_compare.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

    status = GSA_PARAMMGR_API_ParameterBagGetParameter( param_bag,
                                                          &test_data_to_compare,
                                                              1);
    if(GSA_API_STATUS_OK == status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagGetParameter Passed for setting test ID\n");
        printf("values are \n");
        printf("type = %d\n",test_data_to_compare.type);
        printf("sources = %d\n",test_data_to_compare.sources);

        CU_ASSERT_EQUAL(autocomplete_config_1.lang_handle, SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
    }
    else
    {
        printf("GSA_PARAMMGR_API_ParameterBagGetParameter failed for setting testID status =%d \n",gsaStatus);
        CU_ASSERT(0);
    }

       /*init the queue*/
    GSA_TEST_Init_Thread_queue();

       /*Create the queue*/
    GSA_TEST_Thread_Queue_Create();

    pCreate_usr_cnxt = (GSA_TEST_AUTO_COMP_CREATE_USR_CNXT *) malloc(sizeof(GSA_TEST_AUTO_COMP_CREATE_USR_CNXT));

    pCreate_usr_cnxt->expectd_status = GSA_AUTOCOMPLETE_CREATE_SUCCCESS;

    /**Create the session **/
    status = GSA_API_AutocompleteCreateSession(param_bag,
                                               &auto_comp,
                                               GSA_Auto_Complete_Create_Session_Call_Back,
                                               (GSA_USER_COOKIE)pCreate_usr_cnxt);

    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    if(status != GSA_API_STATUS_OK)
    {
        printf("1)Stop Failed\n\n");
        CU_ASSERT(0);
    }
    else
    {
        wait_count++;

        while(wait_count)
        {
            printf("1)waiting for msg from stop cb\n");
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
                printf("1)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                CU_ASSERT(0);
            }

            printf("got msg event = %d\n",msg_event);
            switch(msg_event)
            {
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_SUCCESS:
                {
                    wait_count --;
                    break;
                }
                case GSA_TEST_MSGS_TO_AUTO_COMPLETE_CREATE_FAILED:
                {
                    CU_ASSERT(0);
                    wait_count--;
                    break;
                }
            }
        }
    }

    printf("2)Inside AC Value of Auto_comp:%d\n\n",auto_comp);

    /** set the value of Str_data**/
    str_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    strcpy((char *)system_string_char, "a");
    handle2 = GSA_String_Create(system_string_char,&handle1);
    str_data.string.system_string = handle2;
    printf("\n the system string handle is %d\n",handle2);

    p_user_ctx_payload =(GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD*) malloc(sizeof
                                        (GSA_TEST_AUTO_COMP_USER_CTX_PAYLOAD));

    /*Fill the user ctx*/
    p_user_ctx_payload->auto_comp_results = (uint32_t)5;
    strcpy((char *)p_user_ctx_payload->name, "a");
    p_user_ctx_payload->sys_handle = handle2;
    p_user_ctx_payload->str_type = GSA_STRING_TYPE_SYSTEM_STRING;
    p_user_ctx_payload->search_type = GSA_TEST_AUTO_SEARCH_TYPE_COMPLETE;
    p_user_ctx_payload->expected_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
    strcpy(p_user_ctx_payload->next_char,"01234");
    p_user_ctx_payload->next_char_support = GSA_TEST_MSGS_TO_AUTO_COMPLETE_NEXT_CHAR_REQUIRED;


    for(start_op_index = 0; start_op_index < 5;start_op_index++)
    {
        printf(" Starting autocomplete for %u time", start_op_index+1);
        /*Just to ensure */
        wait_count = 0;

        status = GSA_API_AutocompleteStart(&str_data,
                                           auto_comp,
                                           (uint32_t)5,
                                           GSA_Auto_Complete_Search_Call_Back,
                                           (GSA_USER_COOKIE)p_user_ctx_payload);


        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
        if(status != GSA_API_STATUS_OK)
        {
            printf("2)start Failed\n\n");

            CU_ASSERT(0);
        }
        else
        {
            wait_count++;

            while(wait_count)
            {
                printf("2)Waiting for msg from Start callback cb\n");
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
                    printf("2)SYSTEMITC_API_ReadEvent failed status = 0x%x\n",status);
                    CU_ASSERT(0);
                }

                printf("2)Got msg \n");
                switch(msg_event)
                {
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_SCUCESS:
                    {
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_SAME:
                    {
                        wait_count --;
                        printf("2)SUCCESS\n\n");
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_RESULTS_NOT_SAME:
                    {
                        CU_ASSERT(0);
                        wait_count --;
                        break;
                    }
                    case GSA_TEST_MSGS_TO_AUTO_COMPLETE_START_FAILED:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                    default:
                    {
                        CU_ASSERT(0);
                        wait_count--;
                        break;
                    }
                }
            }

            CU_ASSERT_EQUAL(param_bag_flag, 1);
            CU_ASSERT_EQUAL(param_bag_flag1,0);
            CU_ASSERT_EQUAL(param_bag_flag2,0);
            CU_ASSERT_EQUAL(param_bag_flag3,0);
        }
    }

    /*Delete the q*/
    gsaStatus = GSA_TEST_Delete_Thread_queue();
    if(GSA_STATUS_OK != gsaStatus)
    {
        printf("2)GSA_TEST_Delete_Thread_queue failed\n");
        CU_ASSERT(0);
    }

    status = GSA_API_AutocompleteDestroySession(auto_comp,
                                                GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK,
                                                1);
    CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);

    /*Destroy the parambag handle*/
    status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag);
    if(GSA_API_STATUS_OK != status)
    {
        printf("GSA_PARAMMGR_API_ParameterBagDestroy failed for destroying parambag");
        CU_ASSERT_EQUAL(status, GSA_API_STATUS_OK);
    }

    gsaPluginStatus = GSA_PLUGIN_1_Terminate(&plugin_config_1);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_1_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_1_terminate sucess\n");
    }

    gsaPluginStatus = GSA_PLUGIN_3_Terminate(&plugin_config_3);
    if(GSA_PLUGIN_STATUS_OK != gsaPluginStatus)
    {
        printf("2)GSA_PLUGIN_3_terminate failed\n");
        CU_ASSERT(0);
    }
    else
    {
        sleep(1);
        printf("2)GSA_PLUGIN_3_terminate sucess\n");
    }

    if(p_user_ctx_payload)
    {
        free(p_user_ctx_payload);
    }

    sys_status = GSA_API_Term();
    CU_ASSERT_EQUAL(sys_status, GSA_API_STATUS_OK);
}


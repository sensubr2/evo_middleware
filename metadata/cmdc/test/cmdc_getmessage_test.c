/*
*    Copyright (c) NDS Limited 2010
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/
#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_api.h"
#include "http_api.h"
#include "CUnit.h"


#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void getMessageResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_request_getMessage_RequestBeforeCmdcInit(void);
static void test_cmdc_request_getMessage_RequestBeforeServerLocSet(void);
static void test_cmdc_request_getMessage_Send_illegal_Params(void);
static void test_cmdc_request_getMessage_SetIllegalClassificationIdList(void);
static void test_cmdc_request_getMessage_SetIllegalProfileID(void);
static void test_cmdc_request_getMessage_SetIllegalLang(void);
static void test_cmdc_request_getMessage_SetNoRequestType(void);
static void test_cmdc_request_getMessage_Success(void);
static void test_cmdc_set_get_message_mandatory_params(char *funcName, 
                                                    CMDC_API_Promotion_Request_t *request, 
                                                    SYSTEMLANG_ISO639 default_lang);
extern SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url);
static void test_cmdc_print_keyedMessages(char *funcName, CMDC_API_ClassificationId_Messages_Pair_t *keyedMessages);
static void test_cmdc_print_messages(char *funcName, CMDC_API_Message_t *messages);
static void test_cmdc_print_bannerMessage(char *funcName, CMDC_API_Banner_Message_t *bannerMessage);
static void test_cmdc_print_textMessage(char *funcName, CMDC_API_Text_Message_t *messages);



static void getMessageResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("getMessageResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
        {
            CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));
            if ( response->responseType != CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE) 
            {
                CMDC_TEST_ERROR(("ResponseType is wrong"));
            }
            else
            {
                uint32_t num_of_keyed_messages = response->response_tag.get_message_response.num_of_keyed_messages;
                uint32_t iCount = 0;

                CMDC_TEST_DEBUG(("num_of_keyed_messages = %d", num_of_keyed_messages));

                for (iCount= 0; iCount < num_of_keyed_messages; iCount++)
                {
                    test_cmdc_print_keyedMessages("getMessageResponseListenerCb", &response->response_tag.get_message_response.keyedMessages[iCount]);
                }
            }
            break;
        }
        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Response partially retrieved"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;
    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_keyedMessages(char *funcName, CMDC_API_ClassificationId_Messages_Pair_t *keyedMessages)
{
    uint8_t     lTempLocStr[CMDC_MAX_SYSLOC_STRING_SIZE] = "";
    uint8_t     *lclassificationIdStr = NULL;   
    uint32_t    num_of_messages = 0;    
    uint32_t    jCount = 0;
        
    CMDC_TEST_DECLARE_FUNC((funcName));

    if(SYSTEMLOCATOR_GetStringProperty(keyedMessages->classificationId, 
                             SYSTEMLOCATOR_PROPID_S_CRID_URI, 
                             CMDC_MAX_SYSLOC_STRING_SIZE, 
                             lTempLocStr) == SYSTEMLOCATOR_STATUS_OK)
    {
        if ((lclassificationIdStr = (uint8_t *)HTTP_API_Escape((const char *)lTempLocStr, (int)strlen((char *)lTempLocStr))) == NULL)
        {
            CMDC_TEST_ERROR(("HTTP_API_Escape failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("lclassificationIdStr = %s", lclassificationIdStr));
            HTTP_API_Free((char *)lclassificationIdStr);    
            num_of_messages = keyedMessages->num_of_messages;
            CMDC_TEST_DEBUG(("num_of_messages = %d", num_of_messages));

            for (jCount= 0; jCount < num_of_messages; jCount++)
            {
                test_cmdc_print_messages(funcName, &keyedMessages->messages[jCount]);
            }           
        }
    }
    else
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
    }
    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_print_messages(char *funcName, CMDC_API_Message_t *messages)
{
    CMDC_TEST_DECLARE_FUNC((funcName));

    CMDC_TEST_DEBUG(("messageType = %d", messages->messageType));

    if (messages->messageType == CMDC_API_MESSAGE_TYPE_BANNER)
    {
        test_cmdc_print_bannerMessage(funcName, &messages->message_tag.bannerMessage);
    }
    else if (messages->messageType == CMDC_API_MESSAGE_TYPE_TEXT)
    {
        test_cmdc_print_textMessage(funcName, &messages->message_tag.textMessage);
    }
    else
    {
        CMDC_TEST_ERROR(("Illegal message type"));
    }
    
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_bannerMessage(char *funcName, CMDC_API_Banner_Message_t *bannerMessage)
{
    uint8_t lAppendStr[100] = "";
    
    CMDC_TEST_DECLARE_FUNC((funcName));

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->bannerMessageId.offerId, (uint8_t *) "", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offerId failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerMessage offerId = %s", lAppendStr));    
    }
    
    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->bannerMessageId.communicationId, (uint8_t *) "", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offerId failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerMessage communicationId = %s", lAppendStr));    
    }
    
    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->bannerUri, (uint8_t *) "", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -bannerUri failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerMessage bannerUri = %s", lAppendStr));  
    }

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->bannerLink, (uint8_t *)"", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -bannerLink failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerMessage bannerLink = %s", lAppendStr)); 
    }

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->bannerLinkType, (uint8_t *)"", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -bannerLink failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerLinkType = %s", lAppendStr)); 
    }

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(bannerMessage->offer, (uint8_t *)"", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offer failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("bannerMessage offer = %s", lAppendStr));  
    }
    
    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_print_textMessage(char *funcName, CMDC_API_Text_Message_t *textMessage)
{                               
    uint8_t lAppendStr[100] = "";

    CMDC_TEST_DECLARE_FUNC((funcName));
    
    lAppendStr[0] = '\0';                           
    if (Cmdc_AppendSysStringToUrl(textMessage->textMessageId.offerId, (uint8_t *) "", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offerId failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("textMessage offerId = %s", lAppendStr));  
    }

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(textMessage->textMessageId.communicationId, (uint8_t *) "", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offerId failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("textMessage communicationId = %s", lAppendStr));  
    }

    lAppendStr[0] = '\0';                               
    if (Cmdc_AppendSysStringToUrl(textMessage->promoText, (uint8_t *)"", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -promoText failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("promoText = %s", lAppendStr));    
    }

    lAppendStr[0] = '\0';
    if (Cmdc_AppendSysStringToUrl(textMessage->offer, (uint8_t *)"", lAppendStr)!= CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_AppendSysStringToUrl -offer failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("offer = %s", lAppendStr));    
    }       
    
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_get_message_mandatory_params(char *funcName, CMDC_API_Promotion_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Get_Message_Request_t   *getMessage = NULL;
    uint8_t                                                     classificationIdList[50] = "";
    uint32_t                                                    iCount = 0;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE, request);
    getMessage = &request->request_tag.getMessage;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &getMessage->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else 
    {
        getMessage->num_of_classifIds = 1;
        
        getMessage->classificationIdList = (SYSTEMLOCATOR_Handle *)malloc((size_t)getMessage->num_of_classifIds * sizeof(SYSTEMLOCATOR_Handle));

        if (getMessage->classificationIdList == NULL)
        {
                CMDC_TEST_ERROR(("malloc failed"));
        }
        else 
        {
            for (iCount = 0; iCount <getMessage->num_of_classifIds; iCount++)
            {           
                if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &getMessage->classificationIdList[iCount]) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                }
                else 
                {
                    sprintf((char*)classificationIdList, "classificationIdList%d", iCount);
                    
                    if (SYSTEMLOCATOR_SetStringProperty(getMessage->classificationIdList[iCount], SYSTEMLOCATOR_PROPID_S_CRID_URI, classificationIdList) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                    }
                    else
                    {
                        CMDC_TEST_DEBUG(("locator %s is created", classificationIdList));
                    }
                }
            }
            getMessage->lang = default_lang;
            CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
        }
    }
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_get_message_request(CMDC_API_Get_Message_Request_t *getMessage)
{
    uint32_t    iCount = 0;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_get_message_request"));
    
    if (getMessage->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(getMessage->profileId);
        getMessage->profileId = SYSTEMSTRING_NULL_HANDLE;
    }

    if (getMessage->classificationIdList != NULL)
    {
        for (iCount = 0; iCount <getMessage->num_of_classifIds; iCount++)
        {       
            if(getMessage->classificationIdList[iCount] != SYSTEMLOCATOR_NULL_HANDLE)
            {
                 SYSTEMLOCATOR_Delete(getMessage->classificationIdList[iCount]);
                 getMessage->classificationIdList[iCount] = SYSTEMLOCATOR_NULL_HANDLE;
            }
        }
        free(getMessage->classificationIdList);
    }
    CMDC_TEST_DEBUG(("sucessfully free request"));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_Send_illegal_Params()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Promotion_Request_t                                request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_Send_illegal_Params"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE, &request);    

    /* sending NULL request handle */
    lStatus = CMDC_API_Promotion_Request(
                                        NULL,
                                        clientHandle,
                                        getMessageResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

    /* sending Illegal client handle */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        -1,
                                        getMessageResponseListenerCb,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

    /* sending NULL call back */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        NULL,
                                        &request,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));
    
    /* sending NULL request structure */
    lStatus = CMDC_API_Promotion_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        getMessageResponseListenerCb,
                                        NULL,
                                        0); 
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL recommentation struct is sucessfully passsed"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Promotion_Request_t        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request without initialization is passed"));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          clientHandle = -1;
    CMDC_API_Promotion_Request_t        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                        
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
    lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_SetNoRequestType()
{
    SYSTEM_STATUS                                                       lStatus =CMDC_API_STATUS_OK;    
    CMDC_ClientRegister_Handle                                      clientHandle = 0;
    CMDC_API_Promotion_Request_t     request = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_SetNoRequestType"));
    
    test_init_all(&clientHandle, NULL, "1234", "101");
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));                                     
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Get Message Request without request type is passed"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_SetIllegalProfileID()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_get_message_mandatory_params("test_cmdc_request_getMessage_SetIllegalProfileID",
                                                                                                &request, default_lang);

    if (request.request_tag.getMessage.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.getMessage.profileId);
        request.request_tag.getMessage.profileId = SYSTEMSTRING_NULL_HANDLE;
    }
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal profile ID"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_getMessage_SetIllegalClassificationIdList()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t                                    request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    uint32_t                                                                                iCount = 0;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_SetIllegalClassificationIdList"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_get_message_mandatory_params("test_cmdc_request_getMessage_SetIllegalClassificationIdList",
                                                                                                &request, default_lang);

    if((request.request_tag.getMessage.num_of_classifIds > 0) 
            && (request.request_tag.getMessage.classificationIdList != NULL))
    {
        for (iCount = 0; iCount <request.request_tag.getMessage.num_of_classifIds; iCount++)
        {    
            if(request.request_tag.getMessage.classificationIdList[iCount] != SYSTEMLOCATOR_NULL_HANDLE)
            {
                SYSTEMLOCATOR_Delete(request.request_tag.getMessage.classificationIdList[iCount]);
                request.request_tag.getMessage.classificationIdList[iCount] = SYSTEMLOCATOR_NULL_HANDLE;
            }
        }
        free(request.request_tag.getMessage.classificationIdList);
        request.request_tag.getMessage.classificationIdList = NULL;     
        request.request_tag.getMessage.num_of_classifIds = 0;       
    }
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal Classification ID List"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_getMessage_SetIllegalLang()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t                                    request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_SetIllegalSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_get_message_mandatory_params("test_cmdc_request_getMessage_SetIllegalLang",
                                                                                                &request, default_lang);

    request.request_tag.getMessage.lang = SYSTEMLANG_NONE;
    
    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Get Message Request with Illegal Lang"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_getMessage_Success()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Promotion_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_getMessage_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_get_message_mandatory_params("test_cmdc_request_getMessage_Success",
                                                                                                &request, default_lang);

    lStatus = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, getMessageResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));                                    
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Get Message Request with valid parameters"));

    test_cmdc_free_get_message_request(&request.request_tag.getMessage);
    test_cmdc_sem_lock(0);
    
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *ggetMessageTestCaseNames[] = 
{
    "REQ WITH ILLEGAL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                    /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                               /*2*/
    "REQ WITH INVALID REQ TYPE",                               /*3*/
    "REQ WITH ILLEGAL PROFILE ID",                             /*4*/
    "REQ WITH ILLEGAL CLASSIFICATION ID LIST",                 /*5*/
    "REQ WITH ILLEGAL LANG",                                   /*6*/
    "REQ WITH VALID PARAMS"                                    /*7*/
};

const CU_TestFunc ggetMessageTestsArr[] = 
{
    test_cmdc_request_getMessage_Send_illegal_Params,                      /*0*/
    test_cmdc_request_getMessage_RequestBeforeCmdcInit,                    /*1*/  
    test_cmdc_request_getMessage_RequestBeforeServerLocSet,                /*2*/
    test_cmdc_request_getMessage_SetNoRequestType,                         /*3*/
    test_cmdc_request_getMessage_SetIllegalProfileID,                      /*4*/
    test_cmdc_request_getMessage_SetIllegalClassificationIdList,           /*5*/
    test_cmdc_request_getMessage_SetIllegalLang,                           /*6*/
    test_cmdc_request_getMessage_Success                                   /*7*/
};


CU_ErrorCode test_cmdc_add_test_suite_get_message(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_get_message"));

    lMax = sizeof(ggetMessageTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, ggetMessageTestCaseNames[lCount], ggetMessageTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }
   
    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}


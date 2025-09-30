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

#include "cmdc_test.h"
#include "cmdc_test_classificationHierarchy.h"
#include "cmdc_api.h"
#include "CUnit.h"


/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;


static void test_classificationHierarchyReq_NullParam(void);
static void test_classificationHierarchyReq_NoCmdcInit(void);
static void test_classificationHierarchyReq_NoCmdcServerSet(void);
static void test_classificationHierarchyReq_NoClientRegistration(void);
static void test_classificationHierarchyReq_Success(void);
static void test_classificationHierarchyReq_Cache(void);
void classificationHierarchyResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                        CMDC_API_UserTag          user_tag,
                                                        SYSTEM_STATUS             status,
                                                        CMDC_API_Response_t       *response);



void  test_classificationHierarchyReq_NullParameter_cunit(void)
{
    test_classificationHierarchyReq_NullParam();
}

void  test_classificationHierarchyReq_NoCmdcInit_cunit(void)
{
    test_classificationHierarchyReq_NoCmdcInit();
}

void  test_classificationHierarchyReq_NoCmdcServerSet_cunit(void)
{
    test_classificationHierarchyReq_NoCmdcServerSet();
}

void  test_classificationHierarchyReq_NoClientRegistration_cunit(void)
{
    test_classificationHierarchyReq_NoClientRegistration();
}

void  test_classificationHierarchyReq_Success_cunit(void)
{
    test_classificationHierarchyReq_Success();
}

void  test_classificationHierarchyReq_Cache_cunit(void)
{
    test_classificationHierarchyReq_Cache();
}

static void test_classificationHierarchyReq_NullParam(void)
{
    SYSTEM_STATUS status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_NullParam"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, NULL, 0);
    CMDC_TEST_DEBUG(("Classification request made with NULL parameter"));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request failed"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_classificationHierarchyReq_NoCmdcInit(void)
{
    SYSTEM_STATUS status;
    CMDC_ClientRegister_Handle clientHandle = 1U;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_NoCmdcInit"));

    request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request made without initialising CMDC"));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request failed"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_classificationHierarchyReq_NoCmdcServerSet(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_NoCmdcServerSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request made without setting CMDC server"));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request failed"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_classificationHierarchyReq_NoClientRegistration(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 1U;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_NoClientRegistration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request made without registering the client"));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request failed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_classificationHierarchyReq_Success(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_Success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    Set_LocalizationInfo();

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    /* Init the request */
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    request.request_tag.classificationHierarchy.parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = CMDC_CLASSIFICATION_HIERARCHY_EXPANDED_INVALID;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    CMDC_TEST_DEBUG(("MAKING 2nd CMDC_API_Classification_Request"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                        &request.request_tag.classificationHierarchy.parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.classificationHierarchy.parentClassificationId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"dvb://0600.0013.4a39") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* To keep Misra happy */
    }

    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 0;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_classificationHierarchyReq_Cache(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_classificationHierarchyReq_Cache"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    Set_LocalizationInfo();

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    /* 1) Send expand=1 default=false and then expand=0 default=false => second request shall use the cache */
    /* Init the request */
    CMDC_TEST_WARN(("Send expand=1 default=false and then expand=0 default=false => second request shall use the cache"));
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    request.request_tag.classificationHierarchy.parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 1;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    CMDC_TEST_DEBUG(("Send the same request. Shall use cache"));

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);


    CMDC_TEST_DEBUG(("MAKING 2nd CMDC_API_Classification_Request"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                        &request.request_tag.classificationHierarchy.parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.classificationHierarchy.parentClassificationId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"dvb://0600.0013.4a39") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* To keep Misra happy */
    }

    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 0;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    /* 2) Send expand=1 default=true and then expand=0 default=false => second request shall NOT use the cache because cache doesn't contain all data */
    /* Init the request */
    CMDC_TEST_WARN(("Send expand=1 default=true and then expand=0 default=false => second request shall NOT use the cache because cache doesn't contain all data"));
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    request.request_tag.classificationHierarchy.parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 1;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_TRUE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    CMDC_TEST_DEBUG(("MAKING 2nd CMDC_API_Classification_Request"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                        &request.request_tag.classificationHierarchy.parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.classificationHierarchy.parentClassificationId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"dvb://0600.0013.4a39") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* To keep Misra happy */
    }

    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 0;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_FALSE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    /* 3) Send expand=1 default=true and then expand=0 default=true => second request shall use the cache */
    /* Init the request */
    CMDC_TEST_WARN(("Send expand=1 default=true and then expand=0 default=false => second request shall use the cache"));
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    request.request_tag.classificationHierarchy.parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 1;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_TRUE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    CMDC_TEST_DEBUG(("MAKING 2nd CMDC_API_Classification_Request"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                        &request.request_tag.classificationHierarchy.parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.classificationHierarchy.parentClassificationId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"dvb://0600.0013.4a39") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* To keep Misra happy */
    }

    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 0;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_TRUE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    /* 4) Send expand=1 default=false and then expand=0 default=true => second request shall use the cache and keep only default values */
    /* Init the request */
    CMDC_TEST_WARN(("Send expand=1 default=false and then expand=0 default=true => second request shall use the cache and keep only default values"));
    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    request.request_tag.classificationHierarchy.parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 1;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_FALSE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    CMDC_TEST_DEBUG(("MAKING 2nd CMDC_API_Classification_Request"));

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                        &request.request_tag.classificationHierarchy.parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.classificationHierarchy.parentClassificationId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"dvb://0600.0013.4a39") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_WARN(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* To keep Misra happy */
    }

    request.request_tag.classificationHierarchy.lang = SYSTEMLANG_NONE;
    request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_UNDEF;
    request.request_tag.classificationHierarchy.expanded = 0;
    request.request_tag.classificationHierarchy.defaultFilter = CMDC_API_BOOLEAN_TRUE;
    request.request_tag.classificationHierarchy.parentalRating = 14;

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationHierarchyResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Classification request sent for request handle: %d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));

    test_cmdc_sem_lock(0);

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintExpandedClassificationResponse(CMDC_API_Expanded_Classification_t *ptr_Expanded_Response)
{
    CMDC_API_Classification_t *ptr_Classification = NULL;
    int noOfContents=0,counter=0;
    CMDC_API_Expanded_Classification_t *ptr_Expanded_Response2=NULL;

    CMDC_TEST_DECLARE_FUNC(("PrintExpandedClassificationResponse"));

    ptr_Classification = &ptr_Expanded_Response->classification;

    PrintClassification(ptr_Classification);

    if(ptr_Expanded_Response->num_of_expanded_classifications != 0)
    {
        noOfContents = ptr_Expanded_Response->num_of_expanded_classifications;
        for(counter = 0; counter < noOfContents; counter++)
        {
            ptr_Expanded_Response2 = &ptr_Expanded_Response->expanded_classifications[counter];
            CU_ASSERT_NOT_EQUAL(ptr_Expanded_Response2, NULL);
            PrintExpandedClassificationResponse(ptr_Expanded_Response2);
        }
    }
    CMDC_TEST_FUNC_EXIT(0);
}

void PrintClassificationHierarchyResponse(CMDC_API_Response_t *response)
{
    CMDC_API_Classification_Hierarchy_Response_t *ptr_Classification_Hierarchy=NULL;
    CMDC_API_Expanded_Classification_t *ptr_Expanded_Classification = NULL;
    uint32_t i = 0U;

    CMDC_TEST_DECLARE_FUNC(("PrintClassificationHierarchyResponse"));

    CU_ASSERT_EQUAL(response->responseType , CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY);

    ptr_Classification_Hierarchy = &(response->response_tag.classification_hierarchy_response);

    CMDC_TEST_DEBUG(("No of Hierarchy Entries:%d", ptr_Classification_Hierarchy->number_of_hierarchy_classification));

    for(i = 0U; i < ptr_Classification_Hierarchy->number_of_hierarchy_classification; i++)
    {
        CMDC_TEST_DEBUG(("Printing Classification %d", i));
        ptr_Expanded_Classification = &ptr_Classification_Hierarchy->hierarchy_classification[i];
        PrintExpandedClassificationResponse(ptr_Expanded_Classification);
    }

    CMDC_TEST_FUNC_EXIT(0);
}


void classificationHierarchyResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                        CMDC_API_UserTag          user_tag,
                                                        SYSTEM_STATUS             status,
                                                        CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("classificationHierarchyResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintClassificationHierarchyResponse(response);
            break;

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



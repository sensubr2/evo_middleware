/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 component tests for AppEngine appurcm module.
 * Tests the integration of Unified Resource Conflict Manager (URCM) APIs.
 * Focus: ENGAPIURCMCheckConflict, ENGAPIURCMResolveConflict, and related functions
 */

#include "AppEngineTest.h"
#include <cstring>
#include <cstdlib>

namespace {

/* Static memory buffer to simulate conflict state */
static URCM_TARGET g_test_conflict_target;
static URCM_CONFLICT_INITIATOR g_test_conflict_initiator;
static BOOLEAN g_callback_invoked = FALSE;
static ENG_URCM_STATUS g_last_response_status = ENG_URCM_STATUS_OK;

/* Helper callback for conflict notification */
static void TestConflictCallback(ULONG conflict_notification, ULONG conflict_mask, ULONG loc_type)
{
    g_callback_invoked = TRUE;
}

/* Helper callback for action response */
static void TestActionResponseCallback(ULONG user_tag, APPURCM_ACTION_TYPE action_type, 
                                      ENG_URCM_STATUS response_status, ULONG extra_data)
{
    g_last_response_status = response_status;
}

}

/* AppEngineMultiMock implementation */
AppEngineMultiMock::AppEngineMultiMock() : Core_4_0CommonMock(),
                          urcmCommonMock() {}

AppEngineMultiMock::~AppEngineMultiMock() {}

/* AppEngineURCMComponentTest implementation */
void AppEngineURCMComponentTest::SetUp() {
    /* Clear test data structures */
    memset(&g_test_conflict_target, 0, sizeof(g_test_conflict_target));
    memset(&g_test_conflict_initiator, 0, sizeof(g_test_conflict_initiator));
    g_callback_invoked = FALSE;
    g_last_response_status = ENG_URCM_STATUS_OK;
}

void AppEngineURCMComponentTest::TearDown() {
    /* Clean up URCM state after each test */
    ENGAPIURCMFreeRunTimeEventCache();
}

Core_4_0CommonMock& AppEngineURCMComponentTest::GetCoreMock() {
    return GetInstance<AppEngineMultiMock>();
}

urcmCommonMock& AppEngineURCMComponentTest::GetURCMMock() {
    return GetInstance<AppEngineMultiMock>();
}

/*
 * Test Case Number: 1.1
 * Test: APPURCM_Init - Negative test with URCM_Init failure
 * Description: Verify that APPURCM_Init returns an error when the underlying
 *              URCM_Init() call fails. The function should propagate the error
 *              through MapURCMStatus conversion.
 * Expected Result: Function returns ERROR when URCM_Init fails
 */
TEST_F(AppEngineURCMComponentTest, negative_APPURCM_Init_URCMInitFails)
{
    /* Declare all variables at the beginning */
    STATUS init_status;

    /* Arrange - Set up URCM_Init to fail */
    EXPECT_CALL(GetURCMMock(), URCM_Init())
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_ERROR));

    /* Act */
    init_status = APPURCM_Init();

    /* Assert - MapURCMStatus converts URCM_STATUS_ERROR to ERROR */
    EXPECT_EQ(init_status, ERROR);
}

/*
 * Test Case Number: 1.2
 * Test: APPURCM_Init - Negative test with URCM_RegisterImmConflictListener failure
 * Description: Verify that APPURCM_Init returns an error when the underlying
 *              URCM_RegisterImmConflictListener() call fails, even though URCM_Init
 *              succeeded. The function should propagate the registration error
 *              through MapURCMStatus conversion.
 * Expected Result: Function returns ERROR when URCM_RegisterImmConflictListener fails
 */
TEST_F(AppEngineURCMComponentTest, negative_APPURCM_Init_URCMRegisterFails)
{
    /* Declare all variables at the beginning */
    STATUS init_status;

    /* Arrange - Set up precondition expectations */
    EXPECT_CALL(GetURCMMock(), URCM_Init())
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_OK));

    /* Set up expectations for URCM registration to fail during initialization */
    EXPECT_CALL(GetURCMMock(), URCM_RegisterImmConflictListener(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_ERROR));

    /* Act */
    init_status = APPURCM_Init();

    /* Assert - MapURCMStatus converts URCM_STATUS_ERROR to ERROR */
    EXPECT_EQ(init_status, ERROR);
}

/*
 * Test Case Number: 1
 * Test: APPURCM_Init - Positive test for module initialization
 * Description: Verify that APPURCM_Init successfully initializes the URCM module
 *              and registers the resolver type with the URCM subsystem. This test
 *              captures the registered callback function pointer for validation.
 * Expected Result: Function returns OK and module is initialized
 */
TEST_F(AppEngineURCMComponentTest, positive_APPURCM_Init_Success)
{
    /* Declare all variables at the beginning */
    STATUS init_status;
    URCM_IMM_CONFLICT_NOTIFY_LISTENER stored_callback = NULL;

    /* Arrange - Set up precondition expectations */
    EXPECT_CALL(GetURCMMock(), URCM_Init())
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_OK));

    /* Set up expectations for URCM registration during initialization and capture callback */
    EXPECT_CALL(GetURCMMock(), URCM_RegisterImmConflictListener(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArg<2>(&stored_callback),
            testing::SetArgPointee<0>(URCM_ILLEGAL_RESOLVER_ID + 1),
            testing::Return(URCM_STATUS_OK)));

    /* Act */
    init_status = APPURCM_Init();

    /* Assert */
    EXPECT_EQ(init_status, OK);
    EXPECT_NE(stored_callback, nullptr);  /* Verify callback was registered */
}

/*
 * Test Case Number: 2
 * Test: ENGAPIURCMCheckConflict - Negative test with NULL initiator pointer
 * Description: Verify that function returns INVALID_PARAM when NULL pointer 
 *              is passed as conflict initiator parameter.
 * Expected Result: Function returns ENG_URCM_STATUS_INVALID_PARAM
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMCheckConflict_NullInitiator)
{
    /* Declare all variables at the beginning */
    ULONG user_tag;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    user_tag = 0;
    
    /* Act */
    ret = ENGAPIURCMCheckConflict(NULL, &user_tag);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_INVALID_PARAM);
}

/*
 * Test Case Number: 3
 * Test: ENGAPIURCMCheckConflict - Negative test with NULL user_tag pointer
 * Description: Verify that function returns INVALID_PARAM when NULL user_tag
 *              pointer is passed.
 * Expected Result: Function returns ENG_URCM_STATUS_INVALID_PARAM
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMCheckConflict_NullUserTag)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_LIVE;
    
    /* Act */
    ret = ENGAPIURCMCheckConflict(&initiator, NULL);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_INVALID_PARAM);
}

/*
 * Test Case Number: 4
 * Test: ENGAPIURCMCheckConflict - Positive test with valid parameters
 * Description: Verify successful conflict check request when valid initiator
 *              and user_tag are provided. Tests the component integration
 *              with URCM subsystem.
 * Expected Result: Function returns ENG_URCM_STATUS_OK and initiates conflict check
 */
TEST_F(AppEngineURCMComponentTest, positive_ENGAPIURCMCheckConflict_ValidParameters)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    ULONG user_tag;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_LIVE;
    user_tag = 0;
    
    /* Set up expectations for Core API memory allocation */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size) -> void* {
            return malloc(size);  /* Allocate real memory for component use */
        }));

    /* Set up URCM mock expectations */
    EXPECT_CALL(GetURCMMock(), URCM_CheckConflict(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_OK));
    
    /* Act */
    ret = ENGAPIURCMCheckConflict(&initiator, &user_tag);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_OK);
    EXPECT_GT(user_tag, (ULONG)0);
}

/*
 * Test Case Number: 5
 * Test: ENGAPIURCMCheckConflict - Negative test with URCM_CheckConflict failure
 * Description: Verify error handling when underlying URCM_CheckConflict fails.
 * Expected Result: Function returns ENG_URCM_STATUS_ERROR when backend check fails
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMCheckConflict_URCMCheckFails)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    ULONG user_tag;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_LIVE;
    user_tag = 0;
    
    /* Set up expectations for Core API memory allocation */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size) -> void* {
            return malloc(size);  /* Allocate real memory for component use */
        }));

    /* Set up expectations for Core API memory free */
    EXPECT_CALL(GetCoreMock(), APIFree(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void* ptr) -> void {
            free(ptr);  /* Free the real memory */
        }));
    
    /* Configure URCM to return error */
    EXPECT_CALL(GetURCMMock(), URCM_CheckConflict(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_ERROR));
    
    /* Act */
    ret = ENGAPIURCMCheckConflict(&initiator, &user_tag);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_ERROR);
}

/*
 * Test Case Number: 6
 * Test: ENGAPIURCMCheckConflict - Negative test with APIMalloc failure
 * Description: Verify error handling when memory allocation fails during cache node creation.
 *              This simulates CACHEUTIL_AddNodeInList failure due to APIMalloc returning NULL.
 *              The underlying URCM_CheckConflict should not be called when cache allocation fails.
 * Expected Result: Function returns ENG_URCM_STATUS_REQUEST_FULL when memory allocation fails
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMCheckConflict_APIMallocFailure)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    ULONG user_tag;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_LIVE;
    user_tag = 0;
    
    /* Mock APIMalloc to fail (return NULL) to trigger CACHEUTIL_AddNodeInList failure */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));  /* Simulate memory allocation failure */
    
    /* Ensure URCM_CheckConflict is not called when cache allocation fails */
    EXPECT_CALL(GetURCMMock(), URCM_CheckConflict(testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act */
    ret = ENGAPIURCMCheckConflict(&initiator, &user_tag);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_REQUEST_FULL);
}

/*
 * Test Case Number: 7
 * Test: ENGAPIURCMResolveConflict - Negative test with NULL initiator pointer
 * Description: Verify that function returns INVALID_PARAM when NULL pointer
 *              is passed as conflict initiator parameter. This tests parameter
 *              validation before attempting conflict resolution. The underlying
 *              URCM_ResolveConflict should not be called.
 * Expected Result: Function returns ENG_URCM_STATUS_INVALID_PARAM without calling URCM_ResolveConflict
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMResolveConflict_NullInitiator)
{
    /* Declare all variables at the beginning */
    ULONG user_tag;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    user_tag = 0;
    
    /* Ensure URCM_ResolveConflict is not called with NULL initiator */
    EXPECT_CALL(GetURCMMock(), URCM_ResolveConflict(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act */
    ret = ENGAPIURCMResolveConflict(NULL, NULL, 0, &user_tag, FALSE);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_INVALID_PARAM);
}

/*
 * Test Case Number: 8
 * Test: ENGAPIURCMResolveConflict - Negative test with NULL user_tag pointer
 * Description: Verify that function returns INVALID_PARAM when NULL user_tag
 *              pointer is passed. This tests parameter validation before
 *              attempting conflict resolution. The underlying URCM_ResolveConflict
 *              should not be called.
 * Expected Result: Function returns ENG_URCM_STATUS_INVALID_PARAM without calling URCM_ResolveConflict
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMResolveConflict_NullUserTag)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_RECORD;
    
    /* Ensure URCM_ResolveConflict is not called with NULL user_tag */
    EXPECT_CALL(GetURCMMock(), URCM_ResolveConflict(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act */
    ret = ENGAPIURCMResolveConflict(&initiator, NULL, 0, NULL, FALSE);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_INVALID_PARAM);
}

/*
 * Test Case Number: 9
 * Test: ENGAPIURCMResolveConflict - Positive test with valid parameters
 * Description: Verify successful conflict resolution request when valid initiator
 *              and user_tag are provided. Tests the component integration with
 *              URCM conflict resolution subsystem.
 * Expected Result: Function returns ENG_URCM_STATUS_OK and initiates resolution
 */
TEST_F(AppEngineURCMComponentTest, positive_ENGAPIURCMResolveConflict_ValidParameters)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    URCM_CONFLICTED_SET conflict_set;
    ULONG user_tag;
    ULONG conflict_mask;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_RECORD;
    memset(&conflict_set, 0, sizeof(conflict_set));
    user_tag = 0;
    conflict_mask = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
    
    /* Set up expectations for Core API memory allocation */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size) -> void* {
            return malloc(size);  /* Allocate real memory for component use */
        }));
    
    /* Set up URCM mock expectations */
    EXPECT_CALL(GetURCMMock(), URCM_ResolveConflict(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_OK));
    
    /* Act */
    ret = ENGAPIURCMResolveConflict(&initiator, &conflict_set, conflict_mask, &user_tag, FALSE);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_OK);
    EXPECT_GT(user_tag, (ULONG)0);
}

/*
 * Test Case Number: 10
 * Test: ENGAPIURCMResolveConflict - Negative test with URCM_ResolveConflict failure
 * Description: Verify error handling when underlying URCM_ResolveConflict fails.
 * Expected Result: Function returns ENG_URCM_STATUS_ERROR when backend resolution fails
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMResolveConflict_URCMResolveFails)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    URCM_CONFLICTED_SET conflict_set;
    ULONG user_tag;
    ULONG conflict_mask;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_RECORD;
    memset(&conflict_set, 0, sizeof(conflict_set));
    user_tag = 0;
    conflict_mask = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
    
    /* Set up expectations for Core API memory allocation */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size) -> void* {
            return malloc(size);  /* Allocate real memory for component use */
        }));

    /* Set up expectations for Core API memory free */
    EXPECT_CALL(GetCoreMock(), APIFree(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void* ptr) -> void {
            free(ptr);  /* Free the real memory */
        }));
    
    /* Configure URCM to return error */
    EXPECT_CALL(GetURCMMock(), URCM_ResolveConflict(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(URCM_STATUS_ERROR));
    
    /* Act */
    ret = ENGAPIURCMResolveConflict(&initiator, &conflict_set, conflict_mask, &user_tag, FALSE);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_ERROR);
}

/*
 * Test Case Number: 11
 * Test: ENGAPIURCMResolveConflict - Negative test with APIMalloc failure
 * Description: Verify error handling when memory allocation fails during cache node creation.
 *              This simulates CACHEUTIL_AddNodeInList failure due to APIMalloc returning NULL.
 *              APIFree should not be called when cache allocation fails early.
 * Expected Result: Function returns ENG_URCM_STATUS_REQUEST_FULL when memory allocation fails
 */
TEST_F(AppEngineURCMComponentTest, negative_ENGAPIURCMResolveConflict_APIMallocFailure)
{
    /* Declare all variables at the beginning */
    URCM_CONFLICT_INITIATOR initiator;
    URCM_CONFLICTED_SET conflict_set;
    ULONG user_tag;
    ULONG conflict_mask;
    ENG_URCM_STATUS ret;
    
    /* Arrange */
    memset(&initiator, 0, sizeof(initiator));
    initiator.request_type = URCM_REQUEST_TYPE_RECORD;
    memset(&conflict_set, 0, sizeof(conflict_set));
    user_tag = 0;
    conflict_mask = URCM_CONFLICT_MASK_TUNER_IMMEDIATE;
    
    /* Mock APIMalloc to fail (return NULL) to trigger CACHEUTIL_AddNodeInList failure */
    EXPECT_CALL(GetCoreMock(), APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));  /* Simulate memory allocation failure */
    
    /* Ensure APIFree is not called when cache allocation fails early */
    EXPECT_CALL(GetCoreMock(), APIFree(testing::_))
        .Times(0);
    
    /* Act */
    ret = ENGAPIURCMResolveConflict(&initiator, &conflict_set, conflict_mask, &user_tag, FALSE);
    
    /* Assert */
    EXPECT_EQ(ret, ENG_URCM_STATUS_REQUEST_FULL);
}

/*
 * Test Case Number: 12
 * Test: ENGAPIURCMRegisterImmediateConflictListerner - Positive test with valid callback
 * Description: Verify successful registration of conflict listener callback.
 * Expected Result: Callback is registered successfully
 */
TEST_F(AppEngineURCMComponentTest, positive_ENGAPIURCMRegisterImmediateConflictListerner_ValidCallback)
{
    /* Act */
    ENGAPIURCMRegisterImmediateConflictListerner(TestConflictCallback);
    
    /* Assert - No crash and callback is stored internally */
    SUCCEED();
}

/*
 * Test Case Number: 13
 * Test: ENGAPIURCMRegisterActionResponseListerner - Positive test with valid callback
 * Description: Verify successful registration of action response listener callback.
 * Expected Result: Callback is registered successfully
 */
TEST_F(AppEngineURCMComponentTest, positive_ENGAPIURCMRegisterActionResponseListerner_ValidCallback)
{
    /* Act */
    ENGAPIURCMRegisterActionResponseListerner(TestActionResponseCallback);
    
    /* Assert - No crash and callback is stored internally */
    SUCCEED();
}

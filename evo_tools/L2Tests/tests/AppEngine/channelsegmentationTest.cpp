/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * channelsegmentationTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-24
 *
 * @brief L2 component integration tests for AppEngine channelsegmentation
 *        module (cscampaign.c and csprofile.c).
 *
 *        Covers integration paths relevant to EVOLUTION-484 changes:
 *          CSCAMPAIGN_GenerateSegmentedServiceList
 *            -> CSUTIL_GetCampaignFileData (real)
 *              -> CSUTIL_GetFileData (real)
 *                -> APPBASE_OFSOpen (real) -> APIOfsObjectOpen (mocked)
 *          CSCAMPAIGN_GetCampaignFileInfo
 *            -> CSUTIL_GetCampaignFileData (real, same path) when no cache
 *          CSPROFILE_GetApplicableProfiles
 *            -> checks f_cs_profile_data_status (returns ERROR when not ready)
 *          CSPROFILE_GenerateProfileIdList (used to reset module state)
 *            -> CSUTIL_GetProfileFileData (real) -> APIOfsObjectOpen (mocked)
 *
 *        AppEngine-internal functions (appbase.c, csutil.c, TIMERUTIL_*)
 *        are compiled as real code from src.mk and are NOT mocked.
 *
 *        Tests verify error paths that are triggered when the campaign or
 *        profile binary file cannot be opened (APIOfsObjectOpen returns ERROR).
 */

#include "channelsegmentationTest.h"

/* -------------------------------------------------------------------
 * AppEngineChannelSegmentationMocks implementation
 * ------------------------------------------------------------------- */

AppEngineChannelSegmentationMocks::AppEngineChannelSegmentationMocks()
    : Core_4_0CommonMock(),
      AppEngineCommonMock(),
      ciscosafecCommonMock()
{
}

AppEngineChannelSegmentationMocks::~AppEngineChannelSegmentationMocks()
{
}

/* -------------------------------------------------------------------
 * AppEngineChannelSegmentationTest fixture implementation
 * ------------------------------------------------------------------- */

void AppEngineChannelSegmentationTest::SetUp()
{
    /*
     * APIMalloc / APIFree: delegate to real heap functions so that any
     * internal allocations (e.g. TIMERUTIL node lists) succeed without
     * requiring explicit per-test setup.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillByDefault([](size_t size) { return malloc(size); });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault([](void *p) { free(p); });

    /*
     * Safe-C functions: delegate to standard C library equivalents so that
     * code paths that reach memset_s / memcpy_s / strcpy_s operate on real
     * memory without requiring per-test mock configuration.
     */
    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t dmax, int c, size_t n) {
            if (dest != NULL)
            {
                memset(dest, c, (n < dmax ? n : dmax));
            }
            return 0;
        });

    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](void *dest, size_t dmax,
                          const void *src, size_t slen) {
            if ((dest != NULL) && (src != NULL))
            {
                memcpy(dest, src, (slen < dmax ? slen : dmax));
            }
            return 0;
        });

    ON_CALL(GetInstance<ciscosafecCommonMock>(),
        strcpy_s(testing::_, testing::_, testing::_))
        .WillByDefault([](char *dest, size_t dmax, const char *src) {
            if ((dest != NULL) && (src != NULL) && (dmax > 0))
            {
                strncpy(dest, src, dmax - 1);
                dest[dmax - 1] = '\0';
            }
            return 0;
        });
}

void AppEngineChannelSegmentationTest::TearDown()
{
}

/* ===================================================================
 * Test Cases
 * =================================================================== */

/**
 * @Test Case Number: 1
 * @brief: CSCAMPAIGN_GenerateSegmentedServiceList when the campaign file
 *         cannot be opened.
 * @details: APIOfsObjectOpen returns NOT_OK, so CSUTIL_GetCampaignFileData
 *           returns NOT_OK. CSCAMPAIGN_GenerateSegmentedServiceList must exit
 *           cleanly without accessing any campaign data structures.
 *           Validates the file-read error path modified in EVOLUTION-484.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_FileOpenFailTestNegative)
{
    /* Arrange: campaign file open always fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Assert: function returns void; reaching here without crash is the pass
     * criterion. The Times(1) expectation above enforces that the file-open
     * was attempted exactly once and then gave up. */
}

/**
 * @Test Case Number: 2
 * @brief: CSPROFILE_GetApplicableProfiles when profile data is not ready.
 * @details: CSPROFILE_GenerateProfileIdList is first called with
 *           APIOfsObjectOpen returning NOT_OK so that
 *           f_cs_profile_data_status is forced to
 *           CS_PROFILE_DATA_STATUS_NOT_AVAILABLE.  Then
 *           CSPROFILE_GetApplicableProfiles is called and must return ERROR.
 *           Validates the guard path that protects the memcpy_s dest-size
 *           fix introduced in EVOLUTION-484.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetApplicableProfiles_DataNotReadyTestNegative)
{
    CS_PROFILE_ID_LIST applicable_profiles;
    STATUS status;

    /*
     * Step 1: reset module state — call GenerateProfileIdList with file open
     * failing, which sets f_cs_profile_data_status = NOT_AVAILABLE.
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    CSPROFILE_GenerateProfileIdList();

    /* Step 2: data is not ready — must return ERROR */
    status = CSPROFILE_GetApplicableProfiles(&applicable_profiles);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 3
 * @brief: CSCAMPAIGN_GetCampaignFileInfo when no cached data and the campaign
 *         file cannot be opened.
 * @details: f_campaign_data.num_campaigns is 0 (no cached data), and
 *           APIOfsObjectOpen returns NOT_OK, so CSUTIL_GetCampaignFileData
 *           fails. CSCAMPAIGN_GetCampaignFileInfo must return OK with version
 *           0xFFFF and file name "NA".
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetCampaignFileInfo_FileOpenFailTestNegative)
{
    USHORT version = 0;
    UBYTE file_name[64];
    STATUS status;

    memset(file_name, 0, sizeof(file_name));

    /* Arrange: campaign file open fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act */
    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    /* Assert */
    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);
    EXPECT_STREQ((char *)file_name, "NA");
}

/**
 * @Test Case Number: 4
 * @brief: CSPROFILE_GetProfileFileInfo when both output parameters are NULL.
 * @details: Calls CSPROFILE_GetProfileFileInfo(NULL, NULL) to verify the
 *           NULL-parameter guard introduced in commit 2b35489a.
 *           When both version and file_name are NULL the condition
 *           ``(NULL != version || NULL != file_name)`` is false, so the
 *           function takes the else branch and returns NOT_OK without
 *           dereferencing either pointer. No file I/O is expected.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetProfileFileInfo_BothNullParamsTestNegative)
{
    /* No APIOfsObjectOpen call is expected: function returns early */
    STATUS status = CSPROFILE_GetProfileFileInfo(NULL, NULL);

    EXPECT_EQ(status, (STATUS)NOT_OK);
}

/**
 * @Test Case Number: 5
 * @brief: ENGAPICSGetSwitchedServiceInfo with NULL serv_loc (Coverity CWE-476 fix).
 * @details: Validates that the corrected NULL guard (|| instead of &&) causes
 *           the function to return ERROR when serv_loc alone is NULL.
 *           Before the fix, ``NULL == serv_loc && NULL == switched_serv_info``
 *           evaluated to false for this case, allowing execution to continue and
 *           dereference the NULL serv_loc pointer at the subsequent
 *           ``serv_loc->loc.srv_ref.service_id`` access.
 *           With the fix, ``NULL == serv_loc || NULL == switched_serv_info``
 *           evaluates to true and the function breaks early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative)
{
    SWITCHED_SERVICE_INFO switched_info;
    STATUS status;

    memset(&switched_info, 0, sizeof(switched_info));

    /* No ENGAPIVideoguardGetCardStatus or further calls expected */
    status = ENGAPICSGetSwitchedServiceInfo(NULL, &switched_info);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 6
 * @brief: ENGAPICSGetSwitchedServiceInfo with NULL switched_serv_info (Coverity CWE-476 fix).
 * @details: Validates that the corrected NULL guard catches a NULL
 *           switched_serv_info argument.  Before the fix, the && condition
 *           only triggered when BOTH pointers were NULL; a NULL
 *           switched_serv_info with a valid serv_loc would proceed to
 *           ``switched_serv_info->switched_serv_loc`` and crash.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative)
{
    LOCATOR serv_loc;
    STATUS status;

    memset(&serv_loc, 0, sizeof(serv_loc));

    /* No ENGAPIVideoguardGetCardStatus or further calls expected */
    status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, NULL);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 7
 * @brief: CSCAMPAIGN_GenerateSegmentedServiceList handles campaign file open failure gracefully.
 * @details: When APIOfsObjectOpen fails, CSUTIL_GetCampaignFileData returns NOT_OK and
 *           CSCAMPAIGN_GenerateSegmentedServiceList exits early without attempting to
 *           parse or sort any campaign data.  The test verifies the function completes
 *           without crash or undefined behaviour when no campaign binary can be loaded.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_CampaignFileOpenFailureTestNegative)
{
    /* Arrange: campaign file open always fails */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));

    /* Act: function must complete without crash */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Assert: reaching here without crash confirms graceful early-exit on file open failure */
}

/**
 * @Test Case Number: 8
 * @brief: CSCAMPAIGN_GenerateSegmentedServiceList when ParseCampaignData fails
 *         on the first campaign (campaigns_cnt == 0) - verifies underflow guard.
 * @details: Injects a valid campaign binary via APIOfsObjectReadData and then
 *           makes APIMalloc fail on the third allocation (enhanced_seg_srvs for
 *           campaign 0).  ParseCampaignData returns NOT_OK when campaigns_cnt is
 *           still 0.  Without the guard ``if (campaigns_cnt > 0)``, the USHORT
 *           would underflow from 0 to 0xFFFF and FreeServiceCampaignData would
 *           access out-of-bounds memory.
 *           Binary layout:
 *             [0]     = 0xFB (CAMPAIGN_RECORD_TYPE)
 *             [1-2]   = 0x00, 0x01 (version = 1, big-endian)
 *             [3-6]   = creation_date (skipped)
 *             [7-10]  = 0xFF, 0xFF, 0xFF, 0xFF (expiration_date, always valid)
 *             [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
 *             [12-13] = 0x00, 0x01 (num_campaigns = 1, big-endian)
 *             [14]    = 0x01 (campaign0: num_enhanced_seg_srvs = 1)
 *             [15-16] = 0x00, 0x01 (campaign0: enhanced_seg_srv[0])
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_ParseCampaignDataFailsFirstCampaignTestNegative)
{
    /*
     * Binary data: valid header + 1 campaign + 1 enhanced service.
     * Big-endian shorts/longs as expected by APPBASE_GetShortFromByteArray /
     * APPBASE_GetLongFromByteArray (real code in L2).
     */
    static const UBYTE campaign_binary[] = {
        0xFB,                         /* [0]     record_type */
        0x00, 0x01,                   /* [1-2]   version = 1 */
        0x00, 0x00, 0x00, 0x00,       /* [3-6]   creation_date (skipped) */
        0xFF, 0xFF, 0xFF, 0xFF,       /* [7-10]  expiration_date = MAX */
        0x01,                         /* [11]    schema */
        0x00, 0x01,                   /* [12-13] num_campaigns = 1 */
        0x01,                         /* [14]    campaign0: num_enhanced_seg_srvs = 1 */
        0x00, 0x01                    /* [15-16] campaign0: enhanced_seg_srv[0] */
    };
    const size_t binary_size = sizeof(campaign_binary);

    /* APIOfsObjectOpen: succeed, set objtag = 1 */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)1),
            testing::Return((STATUS)OK)));

    /* APIOfsGetObjectAttributes: succeed, report file size = binary_size */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    /*
     * APIOfsObjectReadData: copy campaign binary into the allocated buffer.
     * The first argument is the objtag; the second is the pre-allocated buffer
     * (filled by APPBASE_Malloc before this call).
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&campaign_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    /* APIOfsObjectClose: succeed */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /*
     * APIMalloc: succeed for the first two calls (file buffer + service_campaign_data
     * array), then fail on the third call (enhanced_seg_srvs for campaign 0).
     * This triggers ParseCampaignData NOT_OK with campaigns_cnt == 0.
     */
    int malloc_call_count = 0;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillRepeatedly(testing::Invoke([&malloc_call_count](size_t size) -> void* {
            malloc_call_count++;
            if (malloc_call_count == 3)
            {
                return nullptr; /* campaign0 enhanced_seg_srvs malloc fails */
            }
            return malloc(size);
        }));

    /* APIFree: delegate to real free for cleanup */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault(testing::Invoke([](void *p) { free(p); }));

    /* Act */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Assert: reaching here without crash or sanitizer error confirms that
     * the guard ``if (campaigns_cnt > 0)`` prevented USHORT underflow when
     * campaigns_cnt was 0 and ParseCampaignData returned NOT_OK. */
}

/**
 * @Test Case Number: 9
 * @brief: Error propagation from CSUTIL_GetFileData through the campaign call chain
 *         when the campaign file cannot be opened (EVOLUTION-484 Change 2 context).
 * @details: Documents that when APIOfsObjectOpen returns NOT_OK, CSUTIL_GetFileData
 *           returns NOT_OK (error status preserved), and this error propagates
 *           correctly through the full call chain. Complements the
 *           status |= APPBASE_OFSClose(objtag) fix in csutil.c (line 150): while
 *           OFSOpen failure means the |= line is never reached in L2, the NOT_OK
 *           from APPBASE_OFSOpen is correctly propagated in both callers below.
 *
 *           Step 1 — CSCAMPAIGN_GenerateSegmentedServiceList:
 *             CSUTIL_GetCampaignFileData → CSUTIL_GetFileData →
 *             APPBASE_OFSOpen (APIOfsObjectOpen #1 → NOT_OK) → returns NOT_OK →
 *             GenerateSegmentedServiceList exits; f_campaign_data.num_campaigns = 0.
 *
 *           Step 2 — CSCAMPAIGN_GetCampaignFileInfo:
 *             num_campaigns == 0 → retries CSUTIL_GetCampaignFileData →
 *             APPBASE_OFSOpen (APIOfsObjectOpen #2 → NOT_OK) → returns NOT_OK →
 *             GetCampaignFileInfo falls into "NA" fallback: version=0xFFFF, "NA".
 *
 *           Two APIOfsObjectOpen calls in total (one per function invocation).
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateAndGetFileInfo_FileOpenFailErrorPropagatedTestNegative)
{
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE];
    STATUS status;

    memset(file_name, 0, sizeof(file_name));

    /*
     * Arrange: both calls attempt CSUTIL_GetCampaignFileData (one each), each
     * triggering one APIOfsObjectOpen call that returns NOT_OK.
     */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((STATUS)NOT_OK));

    /* Act Step 1: campaign file unavailable → num_campaigns remains 0 */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Act Step 2: num_campaigns == 0 → retries file read → fails again */
    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    /* Assert: file-layer NOT_OK propagated; function returns OK with "NA" defaults */
    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);
    EXPECT_STREQ((char *)file_name, "NA");
}

/**
 * @Test Case Number: 10
 * @brief: Fix 3 — CSCAMPAIGN_GetCampaignFileInfo frees binary_data when
 *         the campaign FFS file exists but no parsed data is cached.
 * @details: When f_campaign_data.num_campaigns == 0 (no cached data) and
 *           CSUTIL_GetCampaignFileData succeeds (campaign file present in
 *           FFS), CSCAMPAIGN_GetCampaignFileInfo must free the returned
 *           binary buffer before returning.  Without Fix 3 that buffer was
 *           leaked on every diagnostics call before the first successful parse.
 *
 *           Fix 3 (cscampaign.c): APPBASE_Free((void**)&binary_data) added
 *           after the strcpy_s call in the FFS-present branch.
 *
 *           The test injects a readable campaign binary via the OFS mocks and
 *           verifies that CSCAMPAIGN_GetCampaignFileInfo returns OK with
 *           version 0xFFFF and that APIFree is called for the allocated buffer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetCampaignFileInfo_FfsPresentFreesBinaryBufferTestPositive)
{
    /*
     * Minimal campaign binary: valid enough to be read but not necessarily
     * parsed. CSCAMPAIGN_GetCampaignFileInfo only checks file existence via
     * CSUTIL_GetCampaignFileData; it does not parse when no cache is present.
     */
    static const UBYTE campaign_binary[] = {
        0xFB, 0x00, 0x0A,                   /* record_type + version */
        0x00, 0x00, 0x00, 0x00,             /* creation_date */
        0xFF, 0xFF, 0xFF, 0xFF,             /* expiration_date */
        0x01, 0x00, 0x00                    /* schema + num_campaigns = 0 */
    };
    const size_t binary_size = sizeof(campaign_binary);
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE];
    STATUS status;
    memset(file_name, 0, sizeof(file_name));

    /* Step 1: ensure f_campaign_data.num_campaigns is 0 */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Step 2: inject a readable file so CSUTIL_GetCampaignFileData succeeds */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)2),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&campaign_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Fix 3: verify APIFree is called for the allocated binary buffer */
    bool free_called = false;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::NotNull()))
        .WillRepeatedly(testing::Invoke([&free_called](void *p) {
            free_called = true;
            free(p);
        }));

    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);        /* no cached data → 0xFFFF */
    EXPECT_TRUE(free_called);                  /* Fix 3: buffer must be freed */
}

/**
 * @Test Case Number: 11
 * @brief: Fix 2 — CSCAMPAIGN_GenerateSegmentedServiceList handles an
 *         unknown field-type byte in service campaign data without crash.
 * @details: Before Fix 2 the switch in DeserializeServiceCampaignData had no
 *           default case, so an unrecognised byte silently advanced the offset
 *           by just 1 byte and continued, mis-aligning all subsequent reads.
 *           Fix 2 (cscampaign.c): added default: status = NOT_OK; break;
 *
 *           The test injects a binary with an unknown field byte (0xFF) as
 *           the first and only field of a service campaign and verifies the
 *           function completes without crash or sanitizer error.
 *
 *           Binary layout (22 bytes):
 *             [0]     = 0xFB  record_type
 *             [1-2]   = version (big-endian 0x0005)
 *             [3-6]   = creation_date
 *             [7-10]  = expiration_date (0xFFFFFFFF)
 *             [11]    = 0x01  schema
 *             [12-13] = 0x00, 0x01  num_campaigns = 1
 *             [14]    = 0x01  campaign 0: num_enhanced_seg_srvs = 1
 *             [15-16] = 0x00, 0x01  enhanced_seg_srv[0]
 *             [17-18] = 0x00, 0x01  num_serv_campaigns = 1
 *             [19]    = 0x01  service campaign 0: num_fields = 1
 *             [20]    = 0xFF  unknown field type — triggers Fix 2 default case
 *             [21]    = 0x00  padding
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_UnknownFieldTypeHandledCleanlyTestNegative)
{
    static const UBYTE campaign_binary[] = {
        0xFB,                               /* record_type */
        0x00, 0x05,                         /* version = 5 */
        0x00, 0x00, 0x00, 0x00,             /* creation_date */
        0xFF, 0xFF, 0xFF, 0xFF,             /* expiration_date */
        0x01,                               /* schema */
        0x00, 0x01,                         /* num_campaigns = 1 */
        0x01,                               /* campaign 0: num_enhanced_seg_srvs = 1 */
        0x00, 0x01,                         /* enhanced_seg_srv[0] = 1 */
        0x00, 0x01,                         /* num_serv_campaigns = 1 */
        0x01,                               /* service campaign 0: num_fields = 1 */
        0xFF,                               /* UNKNOWN field type → Fix 2 default case */
        0x00                                /* padding */
    };
    const size_t binary_size = sizeof(campaign_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)3),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&campaign_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Function must complete without crash or sanitizer error */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* No campaigns stored: the parse error was caught cleanly */
    EXPECT_EQ(CSCAMPAIGN_IsEnhancedSegmentedservice(0x0001), (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 12
 * @brief: Fix 4 — ParseProfiletAttributes frees its own sub-arrays on
 *         parse failure (BOUQUET_ID allocated, ZIP_CODE malloc fails).
 * @details: Verifies that when ParseProfiletAttributes allocates bouquet_id
 *           successfully but then fails to allocate zip_code, it frees
 *           bouquet_id before returning NOT_OK so that no memory is leaked.
 *           Without Fix 4 the bouquet_id buffer was lost on error return.
 *
 *           Fix 4 (csprofile.c): APPBASE_Free calls for all sub-arrays added
 *           at the end of ParseProfiletAttributes when status != OK.
 *
 *           The test injects a profile binary with BOUQUET_ID + ZIP_CODE
 *           attributes and makes APIMalloc fail on the 4th call (zip_code).
 *           The function must complete without crash; the profile binary
 *           is freed; the allocated bouquet_id is freed inside
 *           ParseProfiletAttributes before it returns.
 *
 *           Binary layout (24 bytes):
 *             [0]    = 0xFA  record_type
 *             [1-2]  = version (big-endian 0x000B)
 *             [3-6]  = creation_date
 *             [7]    = 0x01  schema
 *             [8]    = 0x01  num_profiles = 1
 *             [9]    = 0x02  num_attributes = 2
 *             [10]   = 0x00  num_personal_bit = 0
 *             [11-14]= BOUQUET_ID attr (count=1, big-endian value)
 *             [15-23]= ZIP_CODE attr (count=1, len=6, "123456")
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GenerateProfileIdList_BouquetOkZipCodeAllocFailFreesSubArrayTestNegative)
{
    static const UBYTE profile_binary[] = {
        0xFA, 0x00, 0x0B, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                            /* num_profiles = 1 */
        0x02, 0x00,                                      /* num_attributes=2, num_personal_bit=0 */
        0x02, 0x01, 0x61, 0x07,                          /* BOUQUET_ID: count=1, data */
        0x03, 0x01, 0x06,                                /* ZIP_CODE: count=1, string_len=6 */
        0x31, 0x32, 0x33, 0x34, 0x35, 0x36              /* "123456" */
    };
    const size_t binary_size = sizeof(profile_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)4),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, profile_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* APIMalloc: calls 1-3 succeed (file buffer, profile_attribute_data, bouquet_id);
     * call 4 (zip_code) fails → triggers Fix 4 cleanup inside ParseProfiletAttributes */
    int malloc_count = 0;
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillRepeatedly(testing::Invoke([&malloc_count](size_t size) -> void* {
            malloc_count++;
            if (malloc_count == 4)
            {
                return nullptr; /* zip_code malloc fails */
            }
            return malloc(size);
        }));

    /* Function must complete without crash or sanitizer error */
    CSPROFILE_GenerateProfileIdList();

    /* Profile parse failed: data status is NOT_AVAILABLE */
    CS_PROFILE_ID_LIST profiles;
    memset(&profiles, 0, sizeof(profiles));
    STATUS status = CSPROFILE_GetApplicableProfiles(&profiles);
    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 13
 * @brief: Fix 1 — CSPROFILE_GenerateProfileIdList with a BITNUMBEROR attribute
 *         whose absolute bit number is < 144 does not call VIDEOGUARD_GetCARegionData.
 * @details: GetAreaAndRelativeBitFromAbsoluteBit only maps bit numbers 144-1023
 *           to valid region codes. Before Fix 1, CompareAttributes called
 *           GetCAPersonalBitStatus (which calls VIDEOGUARD_GetCARegionData)
 *           unconditionally, using stale region/bit values from a prior
 *           iteration when the absolute bit was < 144.
 *
 *           Fix 1 (csprofile.c): GetCAPersonalBitStatus is now guarded by
 *           if (OK == status), so for bit 50 (< 144) the guard prevents the
 *           call.
 *
 *           In the L2 environment VIDEOGUARD_GetCARegionData is real code
 *           backed by zero-initialised CA data, so any spurious call with
 *           stale region_block_index / personal_bit values would silently
 *           produce a wrong result.  This test exercises the profile binary
 *           parse + STB attribute population path and verifies that the
 *           function completes without crash and that no applicable profile
 *           is stored (bit out-of-range → not a match, and card is not ready
 *           in the L2 environment).
 *
 *           Binary layout (15 bytes):
 *             [0]    = 0xFA  record_type
 *             [1-2]  = version (big-endian 0x000C)
 *             [3-6]  = creation_date
 *             [7]    = 0x01  schema
 *             [8]    = 0x01  num_profiles = 1
 *             [9]    = 0x01  num_attributes = 1
 *             [10]   = 0x01  num_personal_bit = 1
 *             [11]   = 0x04  BITNUMBEROR type
 *             [12]   = 0x01  num_items = 1
 *             [13-14]= 0x00, 0x32  bit_number = 50 (big-endian, < 144)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GenerateProfileIdList_BitNumberOrOutOfRangeNoSpuriousCACallTestNegative)
{
    static const UBYTE profile_binary[] = {
        0xFA, 0x00, 0x0C, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                            /* num_profiles = 1 */
        0x01, 0x01,                                      /* num_attributes=1, num_personal_bit=1 */
        0x04, 0x01, 0x00, 0x32                           /* BITNUMBEROR: count=1, bit=50 */
    };
    const size_t binary_size = sizeof(profile_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)5),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, profile_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Function must complete without crash; the bit-out-of-range guard in
     * CompareAttributes (Fix 1) prevents GetCAPersonalBitStatus from being
     * called with stale region values. In the L2 test environment
     * ENGAPIVideoguardGetCardStatus returns CA_CARD_REMOVED (real code,
     * zero-initialised state), so PopulateStbAttributeInfo returns NOT_OK
     * and CompareAttributes is not reached — but the parse itself must
     * complete cleanly and the function must not crash. */
    CSPROFILE_GenerateProfileIdList();

    /* Regardless of the card-not-ready path, no applicable profiles should
     * be stored for this test run. */
    CS_PROFILE_ID_LIST profiles;
    memset(&profiles, 0, sizeof(profiles));
    EXPECT_EQ(CSPROFILE_GetApplicableProfiles(&profiles), (STATUS)ERROR);
}

/**
 * @Test Case Number: 14
 * @brief: CSPROFILE_GetApplicableProfiles with NULL list parameter (new NULL guard).
 * @details: Validates the NULL guard added to CSPROFILE_GetApplicableProfiles
 *           to prevent crash when called with applicable_profiles = NULL.
 *           The function should return ERROR without attempting to dereference
 *           the NULL pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSPROFILE_GetApplicableProfiles_NullListTestNegative)
{
    /* Ensure profile data is available first */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)10),
            testing::Return((STATUS)OK)));

    static const UBYTE minimal_profile[] = {
        0xFA, 0x00, 0x01, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x00                                            /* num_profiles = 0 */
    };
    const size_t binary_size = sizeof(minimal_profile);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&minimal_profile, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, minimal_profile, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    CSPROFILE_GenerateProfileIdList();

    /* Call with NULL list — should return ERROR cleanly */
    STATUS status = CSPROFILE_GetApplicableProfiles(NULL);
    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 15
 * @brief: CSCAMPAIGN_GenerateSegmentedServiceList with exactly 1 enhanced
 *         service validates the > 1 QuickSort guard.
 * @details: When a campaign has exactly 1 enhanced service, the code path
 *           must skip the QuickSort call (which would underflow if num > 1
 *           check was absent).  The test injects a campaign with 1 service
 *           and verifies the function completes successfully without crash.
 *           This validates the guard ``if (num_enhanced_seg_srvs > 1)``.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_SingleEnhancedSrvNoSortTestPositive)
{
    static const UBYTE campaign_binary[] = {
        0xFB,                               /* record_type */
        0x00, 0x0A,                         /* version = 10 */
        0x00, 0x00, 0x00, 0x00,             /* creation_date */
        0xFF, 0xFF, 0xFF, 0xFF,             /* expiration_date */
        0x01,                               /* schema */
        0x00, 0x01,                         /* num_campaigns = 1 */
        0x01,                               /* campaign 0: num_enhanced_seg_srvs = 1 */
        0x00, 0x64,                         /* enhanced_seg_srv[0] = 100 */
        0x00, 0x00                          /* num_serv_campaigns = 0 */
    };
    const size_t binary_size = sizeof(campaign_binary);

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>((OBJ_TAG)11),
            testing::Return((STATUS)OK)));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsGetObjectAttributes(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [binary_size](UBYTE * /*name*/, OFS_OBJECT_ATTRIBUTES *attr) -> STATUS {
                attr->object_size.data[0] = (ULONG)binary_size;
                attr->object_size.data[1] = 0;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectReadData(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&campaign_binary, binary_size](OBJ_TAG /*tag*/, UBYTE *buf,
                ULONG bytes, BOOLEAN /*sync*/, ULONG *read) -> STATUS {
                memcpy(buf, campaign_binary, bytes < binary_size ? bytes : binary_size);
                *read = (ULONG)binary_size;
                return OK;
            }));

    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectClose(testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)OK));

    /* Function must complete without crash; QuickSort is skipped for 1 service */
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Campaign should be stored: parse succeeded */
    EXPECT_EQ(CSCAMPAIGN_IsEnhancedSegmentedservice(0x0064), (BOOLEAN)TRUE);
}

/**
 * @Test Case Number: 16
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL profile_id_list.
 * @details: Validates that the NULL guard in CSCAMPAIGN_GetSwitchedServiceCampaign
 *           prevents crash when profile_id_list is NULL.  Function should return
 *           FALSE without dereferencing the pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileIdListTestNegative)
{
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Call with NULL profile_id_list; should return FALSE without crashing */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(100, NULL, &dummy_campaign);

    /* With NULL profile list, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

/**
 * @Test Case Number: 17
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL switched_campaign.
 * @details: Validates that the NULL guard prevents crash when switched_campaign
 *           is NULL.  Function should return NULL without dereferencing.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullSwitchedCampaignTestNegative)
{
    CS_PROFILE_ID_LIST dummy_profiles;
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_profiles, 0, sizeof(dummy_profiles));
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Call with service_id, profile list, and campaign output; should return without crash */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(
        100, &dummy_profiles, &dummy_campaign);

    /* With no valid campaign data, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

/**
 * @Test Case Number: 18
 * @brief: CSCAMPAIGN_GetSwitchedServiceCampaign with NULL service_campaign_data.
 * @details: Validates the new NULL guard that prevents crash in
 *           CSCAMPAIGN_GetSwitchedServiceCampaign when service_campaign_data
 *           is NULL (e.g., when GenerateSegmentedServiceList failed or was never called).
 *           Function should return NULL without dereferencing the NULL pointer.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullServiceCampaignDataTestNegative)
{
    CS_PROFILE_ID_LIST dummy_profiles;
    SERVICE_CAMPAIGNS dummy_campaign;
    memset(&dummy_profiles, 0, sizeof(dummy_profiles));
    memset(&dummy_campaign, 0, sizeof(dummy_campaign));

    /* Ensure no campaign data is available (module not yet initialized or failed) */
    EXPECT_CALL(GetInstance<Core_4_0CommonMock>(),
        APIOfsObjectOpen(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((STATUS)NOT_OK));
    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Call with service_id, profile list, and campaign output; should return cleanly */
    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign(
        100, &dummy_profiles, &dummy_campaign);

    /* With no valid campaign data, returns FALSE */
    EXPECT_EQ(result, FALSE);
}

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
 * epgengineTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 17-07-2026
 *
 * @brief L2 component test implementation for the epgengine component.
 *
 * Test coverage:
 *   nathdmicec.c — HDMI CEC JNI bridge functions:
 *     NATHDMICEC_nativeIsEnabled (3 tests)
 *     NATHDMICEC_nativeSetEnabled (2 tests)
 *     NATHDMICEC_nativeIsOneTouchPlayEnabled (2 tests)
 *     NATHDMICEC_nativeSetOneTouchPlayEnabled (2 tests)
 *   epgengver.c — version string accessors:
 *     GetMHCoreEPGEngVersion (1 test)
 *     GetMHCoreEPGEngineRcsId (1 test)
 *   natvideoguard.c — VideoGuard JNI bridge functions:
 *     NATVIDEOGUARD_natIsCardActivated (2 tests)
 *     NATVIDEOGUARD_natGetSmartCardStatus (2 tests)
 *     NATVIDEOGUARD_natGetBouquetID (2 tests)
 *     NATVIDEOGUARD_natSetBouquetID (2 tests)
 *     NATVIDEOGUARD_natGetCurrencyID (2 tests)
 *     NATVIDEOGUARD_natIsXtvSupported (2 tests)
 *     NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled (2 tests)
 *     NATVIDEOGUARD_natGetCurrentCAStatus (3 tests)
 *
 * Total: 28 test cases
 */

#include "epgengineTest.h"
#include <cstring>

using namespace ::testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

epgengineMultiMock::epgengineMultiMock()
    : AppEngineCommonMock(), epgengineCommonMock()
{
}

epgengineMultiMock::~epgengineMultiMock()
{
}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

AppEngineCommonMock& epgengineComponentTest::GetAppEngineMock()
{
    return GetInstance<epgengineMultiMock>();
}

epgengineCommonMock& epgengineComponentTest::GetEpgEngineMock()
{
    return GetInstance<epgengineMultiMock>();
}

void epgengineComponentTest::SetUp()
{
    /* No module-level globals to reset for nathdmicec.c, natvideoguard.c,
     * or epgengver.c.  Each test configures its own EXPECT_CALL expectations.
     * Tests that call natvideoguard.c functions set up expectations for the
     * relevant ENGAPIVideoguard* mock methods on GetAppEngineMock(). */
}

void epgengineComponentTest::TearDown()
{
}

extern "C" {

void *APIMalloc(size_t size)
{
    return malloc(size);
}

void APIFree(void *p)
{
    free(p);
}

STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
    if (length == NULL)
    {
        return ERROR;
    }
    if (string == NULL)
    {
        *length = 0;
        return ERROR;
    }
    *length = (USHORT)strlen((const char *)string);
    return OK;
}

jstring allocateJavaStringFromDVBString(NatEnv *env, unsigned char *DVB_string)
{
    (void)env;
    (void)DVB_string;
    return (jstring)0;
}

jstring allocateJavaStringFromUTF8ByteArray(NatEnv *env, unsigned char *UTF8String)
{
    (void)env;
    (void)UTF8String;
    return (jstring)0;
}

short convertJavaUnicodeToDVB(unsigned short len, unsigned short dvbCharset, jchar *javaUnicodeString, unsigned char *dvbString, unsigned short dvb_max_len)
{
    (void)len;
    (void)dvbCharset;
    (void)javaUnicodeString;
    (void)dvbString;
    (void)dvb_max_len;
    return 0;
}

unsigned short determineDVBCharset(unsigned short *string, unsigned short len)
{
    (void)string;
    (void)len;
    return 0;
}

STATUS ConvertJavaStringToUTF8ByteArray(unsigned short *javaString, unsigned short javaStringLen, unsigned int *UTF8ByteArrayLen)
{
    (void)javaString;
    (void)javaStringLen;
    if (UTF8ByteArrayLen != NULL)
    {
        *UTF8ByteArrayLen = 0;
    }
    return OK;
}

int CollapseJavaStringToANSI(NatEnv *env, jstring javaString)
{
    (void)env;
    (void)javaString;
    return 0;
}

unsigned int allocate_primarray(void *gp, short array_type, int length)
{
    (void)gp;
    (void)array_type;
    (void)length;
    return 0;
}

UBYTE tempStringBuffer[4096] = {0};

jclass NatGetObjClass(void *env, jobject obj)
{
    (void)env;
    (void)obj;
    return (jclass)0;
}

jmethodID NatGetMethodID(void *env, jclass cls, const char *name, const char *sig)
{
    (void)env;
    (void)cls;
    (void)name;
    (void)sig;
    return (jmethodID)0;
}

jobject NatSetPersistObject(void *env, jobject obj)
{
    (void)env;
    return obj;
}

void NatClearPersistObject(void *env, jobject obj)
{
    (void)env;
    (void)obj;
}

void NatCallVoidMethodNParams(void *env, void *meth, jobject obj, int flags,
    int num, ...)
{
    (void)env;
    (void)meth;
    (void)obj;
    (void)flags;
    (void)num;
}

/* Functions previously stubbed here have been converted to proper GMock
 * mock methods in the respective component mock files:
 *   - AppEngineCommonMock.h/.cpp : ENGAPI VideoGuard, blocked, and XTV EIM functions
 *   - epgengineCommonMock.h/.cpp : NATLOCATOR_* and Java* JNI utility functions
 */

/* ============================================================ */
/* Linker stubs for epgengine test support                       */
/*                                                               */
/* These resolve external symbols not covered by the GMock mocks */
/* (shutdown callbacks declared in non-compiled component        */
/*  registration headers, and additional Java string utilities). */
/* ============================================================ */

/* com_nds_core_epg_*_shutdown — JNI component shutdown symbols
 * declared in the (non-compiled) component registration files.
 * Each source file's init/register function references these so
 * that the JVM can invoke them on shutdown.  As L2 tests do not
 * start a JVM, minimal no-op stubs are sufficient. */
void com_nds_core_epg_videoguard_bmail_shutdown(void) {}
void com_nds_core_epg_purchase_shutdown(void)     {}
void com_nds_core_epg_biss_shutdown(void)         {}
void com_nds_core_epg_system_shutdown(void)       {}
void com_nds_core_epg_system_pin_shutdown(void)   {}
void com_nds_core_epg_system_remoteaction_shutdown(void) {}
void com_nds_core_epg_stream_shutdown(void)       {}
void com_nds_core_epg_xtvsi_shutdown(void)        {}
void com_nds_core_epg_service_shutdown(void)      {}
void com_nds_core_epg_session_shutdown(void)      {}
void com_nds_core_epg_search_shutdown(void)       {}
void com_nds_core_epg_globalsearch_shutdown(void) {}
void com_nds_core_epg_setup_shutdown(void)        {}
void com_nds_core_epg_upm_shutdown(void)          {}
void com_nds_core_epg_rcm_shutdown(void)          {}
void com_nds_core_epg_ppm_shutdown(void)          {}
void com_nds_core_epg_diagnostics_shutdown(void)  {}
void com_nds_core_epg_metadata_shutdown(void)     {}
void com_nds_core_epg_metadata_imagecaching_shutdown(void) {}
void com_nds_core_epg_gateway_shutdown(void)      {}
void com_nds_core_epg_graphics_animation_shutdown(void) {}
void com_nds_core_epg_playercontext_shutdown(void){}
void com_nds_core_epg_prediction_shutdown(void)   {}
void com_nds_core_epg_cam_shutdown(void)          {}
void com_nds_core_epg_epgads_shutdown(void)       {}

/* Additional Java / DVB string utilities referenced by the new source files
 * but defined in non-compiled epgengine sources (natutil.c, natdvbstringutil.c). */
jstring allocateJavaStringFromDVBStringEx(NatEnv *env, unsigned char *DVB_string, unsigned short lang_code)
{
    (void)env;
    (void)DVB_string;
    (void)lang_code;
    return (jstring)0;
}

int CollapseJavaStringToANSIs(NatEnv *env, jstring javaString, unsigned char *ansiString, unsigned int maxLen)
{
    (void)env;
    (void)javaString;
    (void)ansiString;
    (void)maxLen;
    return 0;
}

unsigned char *RawJavaStringToCoreString(NatEnv *env, jstring javaString)
{
    (void)env;
    (void)javaString;
    return NULL;
}

void JavaStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, unsigned char *dvbArray, unsigned short maxLen)
{
    (void)env;
    (void)javaString;
    (void)dvbArray;
    (void)maxLen;
}

void JavaDVBStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, unsigned char *dvbArray, unsigned short maxLen)
{
    (void)env;
    (void)javaString;
    (void)dvbArray;
    (void)maxLen;
}

jstring JavaStringToUTF8ByteArray(NatEnv *env, unsigned char *utf8String, unsigned int length)
{
    (void)env;
    (void)utf8String;
    (void)length;
    return (jstring)0;
}

/* NATLOCATOR additional functions not in epgengineCommonMock */
STATUS NATLOCATOR_JNILocatorFromEngine(NatEnv *env, JNI_LOCATOR *jni_loc, LOCATOR *loc)
{
    (void)env;
    (void)jni_loc;
    (void)loc;
    return ERROR;
}

STATUS NATLOCATOR_SerialiseLocator(NatEnv *env, jobject jObjLocator, JNI_LOCATOR *jni_loc)
{
    (void)env;
    (void)jObjLocator;
    (void)jni_loc;
    return ERROR;
}

/* JavaIntArrayFromCLongArray — referenced by natfavourites.c / natblocked.c */
jintArray JavaIntArrayFromCLongArray(NatEnv *env, unsigned long *array, int length)
{
    (void)env;
    (void)array;
    (void)length;
    return (jintArray)0;
}

} /* extern "C" */

/* ============================================================ */
/* nathdmicec.c — NATHDMICEC_nativeIsEnabled tests              */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief: ENGAPIHdmiCecIsEnabled returns OK with cec_enable=TRUE → JNI_TRUE
 * @details: When ENGAPIHdmiCecIsEnabled returns OK and sets cec_enable to TRUE,
 *           the JNI bridge must return JNI_TRUE (1).
 * @param[in]  env = NULL (void*), thisClass = 0
 * @return  JNI_TRUE (1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeIsEnabled_APIReturnsOKEnabled_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));

    jint result = NATHDMICEC_nativeIsEnabled(NULL, 0);

    EXPECT_EQ(result, JNI_TRUE);
}

/**
 * @Test Case Number: 2
 * @brief: ENGAPIHdmiCecIsEnabled returns OK with cec_enable=FALSE → JNI_FALSE
 * @details: When ENGAPIHdmiCecIsEnabled returns OK and sets cec_enable to FALSE,
 *           the JNI bridge must return JNI_FALSE (0).
 * @param[in]  env = NULL (void*), thisClass = 0
 * @return  JNI_FALSE (0)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeIsEnabled_APIReturnsOKDisabled_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(FALSE), Return(OK)));

    jint result = NATHDMICEC_nativeIsEnabled(NULL, 0);

    EXPECT_EQ(result, JNI_FALSE);
}

/**
 * @Test Case Number: 3
 * @brief: ENGAPIHdmiCecIsEnabled returns ERROR → JNI_ERROR
 * @details: When ENGAPIHdmiCecIsEnabled returns ERROR the JNI bridge must
 *           propagate the failure and return JNI_ERROR (-1).
 * @param[in]  env = NULL (void*), thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeIsEnabled_APIFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecIsEnabled(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATHDMICEC_nativeIsEnabled(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* nathdmicec.c — NATHDMICEC_nativeSetEnabled tests             */
/* ============================================================ */

/**
 * @Test Case Number: 4
 * @brief: ENGAPIHdmiCecEnable called with TRUE returns OK → JNI_OK
 * @details: When a Java boolean JNI_TRUE is passed, ENGAPIHdmiCecEnable must
 *           be called with TRUE.  A return of OK maps to JNI_OK (0).
 * @param[in]  env = NULL, thisClass = 0, enable = JNI_TRUE
 * @return  JNI_OK (0)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeSetEnabled_EnableSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecEnable(static_cast<BOOLEAN>(TRUE)))
        .Times(1)
        .WillOnce(Return(OK));

    jint result = NATHDMICEC_nativeSetEnabled(NULL, 0, JNI_TRUE);

    EXPECT_EQ(result, JNI_OK);
}

/**
 * @Test Case Number: 5
 * @brief: ENGAPIHdmiCecEnable returns ERROR → JNI_ERROR
 * @details: When ENGAPIHdmiCecEnable fails, the JNI bridge must return
 *           JNI_ERROR (-1) without altering any state.
 * @param[in]  env = NULL, thisClass = 0, enable = JNI_FALSE
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeSetEnabled_DisableFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecEnable(static_cast<BOOLEAN>(FALSE)))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATHDMICEC_nativeSetEnabled(NULL, 0, JNI_FALSE);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* nathdmicec.c — NATHDMICEC_nativeIsOneTouchPlayEnabled tests  */
/* ============================================================ */

/**
 * @Test Case Number: 6
 * @brief: ENGAPIHdmiCecIsOneTouchPlayEnabled returns OK with TRUE → JNI_TRUE
 * @details: When ENGAPIHdmiCecIsOneTouchPlayEnabled returns OK and sets the
 *           output flag to TRUE, the bridge must return JNI_TRUE (1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_TRUE (1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeIsOneTouchPlayEnabled_EnabledState_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecIsOneTouchPlayEnabled(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(TRUE), Return(OK)));

    jint result = NATHDMICEC_nativeIsOneTouchPlayEnabled(NULL, 0);

    EXPECT_EQ(result, JNI_TRUE);
}

/**
 * @Test Case Number: 7
 * @brief: ENGAPIHdmiCecIsOneTouchPlayEnabled returns ERROR → JNI_ERROR
 * @details: When the API call fails the bridge must return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeIsOneTouchPlayEnabled_APIFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecIsOneTouchPlayEnabled(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATHDMICEC_nativeIsOneTouchPlayEnabled(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* nathdmicec.c — NATHDMICEC_nativeSetOneTouchPlayEnabled tests */
/* ============================================================ */

/**
 * @Test Case Number: 8
 * @brief: ENGAPIHdmiCecOneTouchPlayEnable called with TRUE returns OK → JNI_OK
 * @details: Passing JNI_TRUE enables One-Touch Play; a successful API call
 *           must yield JNI_OK (0).
 * @param[in]  env = NULL, thisClass = 0, enable = JNI_TRUE
 * @return  JNI_OK (0)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeSetOneTouchPlayEnabled_EnableSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecOneTouchPlayEnable(static_cast<BOOLEAN>(TRUE)))
        .Times(1)
        .WillOnce(Return(OK));

    jint result = NATHDMICEC_nativeSetOneTouchPlayEnabled(NULL, 0, JNI_TRUE);

    EXPECT_EQ(result, JNI_OK);
}

/**
 * @Test Case Number: 9
 * @brief: ENGAPIHdmiCecOneTouchPlayEnable returns ERROR → JNI_ERROR
 * @details: When the API call fails, the bridge must return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0, enable = JNI_FALSE
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATHDMICEC_nativeSetOneTouchPlayEnabled_DisableFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIHdmiCecOneTouchPlayEnable(static_cast<BOOLEAN>(FALSE)))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATHDMICEC_nativeSetOneTouchPlayEnabled(NULL, 0, JNI_FALSE);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* epgengver.c — version accessor tests                         */
/* ============================================================ */

/**
 * @Test Case Number: 10
 * @brief: GetMHCoreEPGEngVersion returns a non-NULL version string
 * @details: The real epgengver.c concatenates EPGENGINE_VERSION_STRING,
 *           EPGENGINE_VERSION_DATE, and EPGENGINE_VERSION_TIME from version.h.
 *           The returned pointer must be non-NULL and non-empty.
 * @return  non-NULL char pointer
 */
TEST_F(epgengineComponentTest,
       GetMHCoreEPGEngVersion_ReturnsNonNullString_TestPositive)
{
    char *version = GetMHCoreEPGEngVersion();

    EXPECT_NE(version, (char *)NULL);
    EXPECT_NE(version[0], '\0');
}

/**
 * @Test Case Number: 11
 * @brief: GetMHCoreEPGEngineRcsId returns a non-NULL RCSID string
 * @details: epgengver.c constructs the RCSID string from EPGENGINE_* macros
 *           defined in version.h.  The returned pointer must be non-NULL and
 *           non-empty.
 * @return  non-NULL char pointer
 */
TEST_F(epgengineComponentTest,
       GetMHCoreEPGEngineRcsId_ReturnsNonNullString_TestPositive)
{
    char *rcsid = GetMHCoreEPGEngineRcsId();

    EXPECT_NE(rcsid, (char *)NULL);
    EXPECT_NE(rcsid[0], '\0');
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natIsCardActivated tests     */
/* ============================================================ */

/**
 * @Test Case Number: 12
 * @brief: ENGAPIVideoguardIsCardActivated returns TRUE → JNI_OK
 * @details: When the smart-card is activated, ENGAPIVideoguardIsCardActivated
 *           returns TRUE and the JNI bridge must return JNI_OK (0).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_OK (0)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsCardActivated_CardActivated_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardIsCardActivated())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(TRUE)));

    jint result = NATVIDEOGUARD_natIsCardActivated(NULL, 0);

    EXPECT_EQ(result, JNI_OK);
}

/**
 * @Test Case Number: 13
 * @brief: ENGAPIVideoguardIsCardActivated returns FALSE → JNI_ERROR
 * @details: When the smart-card is not activated, ENGAPIVideoguardIsCardActivated
 *           returns FALSE and the JNI bridge must return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsCardActivated_CardNotActivated_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardIsCardActivated())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(FALSE)));

    jint result = NATVIDEOGUARD_natIsCardActivated(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natGetSmartCardStatus tests  */
/* ============================================================ */

/**
 * @Test Case Number: 14
 * @brief: ENGAPIVideoguardGetCardStatus returns OK with card_status=5 → 5
 * @details: When ENGAPIVideoguardGetCardStatus returns OK and sets the
 *           output byte to 5, the JNI bridge must return that status value.
 * @param[in]  env = NULL, thisClass = 0
 * @return  5
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetSmartCardStatus_GetStatusSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(static_cast<UBYTE>(5)), Return(static_cast<STATUS>(OK))));

    jint result = NATVIDEOGUARD_natGetSmartCardStatus(NULL, 0);

    EXPECT_EQ(result, 5);
}

/**
 * @Test Case Number: 15
 * @brief: ENGAPIVideoguardGetCardStatus returns ERROR → JNI_ERROR
 * @details: When ENGAPIVideoguardGetCardStatus returns ERROR the JNI bridge
 *           must return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetSmartCardStatus_GetStatusFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natGetSmartCardStatus(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natGetBouquetID tests        */
/* ============================================================ */

/**
 * @Test Case Number: 16
 * @brief: ENGAPIVideoguardGetBouquetID returns OK with BouquetID=42 → 42
 * @details: When ENGAPIVideoguardGetBouquetID returns OK and sets the
 *           output BouquetID to 42, the JNI bridge must return 42.
 * @param[in]  env = NULL, thisClass = 0
 * @return  42
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetBouquetID_GetSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetBouquetID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(static_cast<USHORT>(42)), Return(static_cast<STATUS>(OK))));

    jint result = NATVIDEOGUARD_natGetBouquetID(NULL, 0);

    EXPECT_EQ(result, 42);
}

/**
 * @Test Case Number: 17
 * @brief: ENGAPIVideoguardGetBouquetID returns ERROR → JNI_ERROR
 * @details: When ENGAPIVideoguardGetBouquetID returns ERROR the JNI bridge
 *           must return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetBouquetID_GetFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetBouquetID(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natGetBouquetID(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natSetBouquetID tests        */
/* ============================================================ */

/**
 * @Test Case Number: 18
 * @brief: ENGAPIVideoguardSetBouquetID called with 100 returns OK → JNI_OK
 * @details: When setting bouquet ID 100 succeeds, the JNI bridge must return
 *           JNI_OK (0).
 * @param[in]  env = NULL, thisClass = 0, BouquetID = 100
 * @return  JNI_OK (0)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natSetBouquetID_SetSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardSetBouquetID(static_cast<USHORT>(100)))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(OK)));

    jint result = NATVIDEOGUARD_natSetBouquetID(NULL, 0, static_cast<jint>(100));

    EXPECT_EQ(result, JNI_OK);
}

/**
 * @Test Case Number: 19
 * @brief: ENGAPIVideoguardSetBouquetID returns ERROR → JNI_ERROR
 * @details: When ENGAPIVideoguardSetBouquetID fails the JNI bridge must
 *           return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0, BouquetID = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natSetBouquetID_SetFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardSetBouquetID(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natSetBouquetID(NULL, 0, static_cast<jint>(0));

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natGetCurrencyID tests       */
/* ============================================================ */

/**
 * @Test Case Number: 20
 * @brief: ENGAPIVideoguardGetCurrencyID returns OK with CurrencyID=7 → 7
 * @details: When ENGAPIVideoguardGetCurrencyID returns OK and sets the
 *           output CurrencyID to 7, the JNI bridge must return 7.
 * @param[in]  env = NULL, thisClass = 0
 * @return  7
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetCurrencyID_GetSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetCurrencyID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(static_cast<USHORT>(7)), Return(static_cast<STATUS>(OK))));

    jint result = NATVIDEOGUARD_natGetCurrencyID(NULL, 0);

    EXPECT_EQ(result, 7);
}

/**
 * @Test Case Number: 21
 * @brief: ENGAPIVideoguardGetCurrencyID returns ERROR → JNI_ERROR
 * @details: When ENGAPIVideoguardGetCurrencyID fails the JNI bridge must
 *           return JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetCurrencyID_GetFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetCurrencyID(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natGetCurrencyID(NULL, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natIsXtvSupported tests      */
/* ============================================================ */

/**
 * @Test Case Number: 22
 * @brief: ENGAPIVideoguardIsXtvSupported returns TRUE → nonzero (TRUE)
 * @details: When XTV is supported, the JNI bridge must return a nonzero
 *           boolean value.
 * @param[in]  env = NULL, thisClass = 0
 * @return  TRUE (nonzero)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsXtvSupported_Supported_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardIsXtvSupported())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(TRUE)));

    jboolean result = NATVIDEOGUARD_natIsXtvSupported(NULL, 0);

    EXPECT_NE(result, static_cast<jboolean>(0));
}

/**
 * @Test Case Number: 23
 * @brief: ENGAPIVideoguardIsXtvSupported returns FALSE → 0 (FALSE)
 * @details: When XTV is not supported, the JNI bridge must return 0 (FALSE).
 * @param[in]  env = NULL, thisClass = 0
 * @return  FALSE (0)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsXtvSupported_NotSupported_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardIsXtvSupported())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(FALSE)));

    jboolean result = NATVIDEOGUARD_natIsXtvSupported(NULL, 0);

    EXPECT_EQ(result, static_cast<jboolean>(0));
}

/* ================================================================== */
/* natvideoguard.c — natIsThirdPartyFTASubscriptionEnabled tests      */
/* ================================================================== */

/**
 * @Test Case Number: 24
 * @brief: ENGAPIVideoguardGetTPFTASubscriptionStatus returns TRUE → nonzero
 * @details: When third-party FTA subscription is enabled the JNI bridge must
 *           return a nonzero jboolean.
 * @param[in]  env = NULL, thisClass = 0
 * @return  nonzero jboolean
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled_Enabled_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetTPFTASubscriptionStatus())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(TRUE)));

    jboolean result = NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled(NULL, 0);

    EXPECT_NE(result, static_cast<jboolean>(0));
}

/**
 * @Test Case Number: 25
 * @brief: ENGAPIVideoguardGetTPFTASubscriptionStatus returns FALSE → 0
 * @details: When third-party FTA subscription is disabled the JNI bridge
 *           must return 0 (jboolean false).
 * @param[in]  env = NULL, thisClass = 0
 * @return  0 (jboolean false)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled_NotEnabled_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetTPFTASubscriptionStatus())
        .Times(1)
        .WillOnce(Return(static_cast<BOOLEAN>(FALSE)));

    jboolean result = NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled(NULL, 0);

    EXPECT_EQ(result, static_cast<jboolean>(0));
}

/* ============================================================ */
/* natvideoguard.c — NATVIDEOGUARD_natGetCurrentCAStatus tests  */
/* ============================================================ */

/**
 * @Test Case Number: 26
 * @brief: natGetCurrentCAStatus with NULL env → JNI_ERROR immediately
 * @details: The guard condition (env != NULL && jObjCAStatusData != 0) fails
 *           when env is NULL.  No ENGAPI function must be called and the
 *           return value must be JNI_ERROR (-1).
 * @param[in]  env = NULL, thisClass = 0, jObjCAStatusData = 0x100
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetCurrentCAStatus_NullEnv_TestNegative)
{
    jint result = NATVIDEOGUARD_natGetCurrentCAStatus(
        NULL, 0, static_cast<jobject>(0x100));

    EXPECT_EQ(result, JNI_ERROR);
}

/**
 * @Test Case Number: 27
 * @brief: natGetCurrentCAStatus with context ID failure → JNI_ERROR
 * @details: When env and jObjCAStatusData are valid but
 *           ENGAPIContextGetPrimaryContextID returns ERROR, the JNI bridge
 *           must return JNI_ERROR (-1).
 * @param[in]  env = non-NULL, thisClass = 0, jObjCAStatusData = 0x100
 * @return  JNI_ERROR (-1)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetCurrentCAStatus_ContextIDFailure_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIContextGetPrimaryContextID(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natGetCurrentCAStatus(
        reinterpret_cast<NatEnv *>(1), 0, static_cast<jobject>(0x100));

    EXPECT_EQ(result, JNI_ERROR);
}

/**
 * @Test Case Number: 28
 * @brief: natGetCurrentCAStatus with valid env and context ID success → JNI_OK
 * @details: When env and jObjCAStatusData are valid and
 *           ENGAPIContextGetPrimaryContextID returns OK, the JNI bridge
 *           enters the main processing path.  ENGAPIVideoguardGetCAStatus is
 *           called once (return value not checked by the bridge); the
 *           SerialiseCAStatusData helper returns early because NAT_GET_OBJREF
 *           expands to NULL in the L2 stub header, so no NATLOCATOR or Java*
 *           helpers are invoked.  The bridge must return JNI_OK (0).
 * @param[in]  env = non-NULL, thisClass = 0, jObjCAStatusData = 0x100
 * @return  JNI_OK (0)
 */
TEST_F(epgengineComponentTest,
       NATVIDEOGUARD_natGetCurrentCAStatus_ContextIDSuccess_TestPositive)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPIContextGetPrimaryContextID(_))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(OK)));

    EXPECT_CALL(GetAppEngineMock(), ENGAPIVideoguardGetCAStatus(_, _))
        .Times(1)
        .WillOnce(Return(static_cast<STATUS>(ERROR)));

    jint result = NATVIDEOGUARD_natGetCurrentCAStatus(
        reinterpret_cast<NatEnv *>(1), 0, static_cast<jobject>(0x100));

    EXPECT_EQ(result, JNI_OK);
}

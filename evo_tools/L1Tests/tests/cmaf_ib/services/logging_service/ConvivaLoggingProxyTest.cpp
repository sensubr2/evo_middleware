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
 * @file ConvivaLoggingProxyTest.cpp
 * @brief L1 unit tests for ConvivaLoggingProxy::handleCrashEvent().
 *        Covers positive/negative scenarios: card-id paths, app-version
 *        paths, memset_s failure, timer lifecycle (create/reuse/active),
 *        and boundary conditions on the app_version field length.
 * @author [Generated Test]
 * @date [03-06-2026]
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <QCoreApplication>
#include <QTimer>
#include <QTest>
#include <QDebug>
#include <QString>
#include <cerrno>
#include <cstring>

/* Production headers */
#include "ConvivaPlatformIntegration.h"
#include "ConvivaLoggingProxy.h"
#include "LoggingService.h"

/* Mock headers */
#include "ConvivaCCLMock.h"
#include "ciscosafecCommonMock.h"

using namespace ::testing;

/*
 * Combined mock that aggregates ConvivaCCLMock and ciscosafecCommonMock
 * into a single type stored in _evo_moduleMocks.
 * dynamic_cast<ConvivaCCLMock*>() and dynamic_cast<ciscosafecCommonMock*>()
 * both succeed at runtime because ConvivaLoggingProxyMocks inherits from both.
 * ConvivaCCLMock is listed first so its subobject shares the base address,
 * ensuring address equality for GMock's internal registry lookups.
 */
class ConvivaLoggingProxyMocks
    : public ConvivaCCLMock
    , public ciscosafecCommonMock
{
public:
    virtual ~ConvivaLoggingProxyMocks() {}
};

class ConvivaLoggingProxyTest : public ::testing::Test
{
public:
    ConvivaLoggingProxyTest()
        : m_pLoggingProxy(nullptr)
        , m_pPlatform(nullptr)
        , m_pMocks(nullptr)
    {}

    ~ConvivaLoggingProxyTest() {}

    /* Static setup / teardown — shared across all tests in the suite */
    static void SetUpTestSuite()
    {
        qDebug() << "SetUpTestSuite: Initialising shared objects";

        /* Initialise QCoreApplication for Qt event loop / QTimer support */
        if (!QCoreApplication::instance()) {
            static int argc = 1;
            static char* argv[] =
                {(char*)"ConvivaLoggingProxyTest", nullptr};
            s_pQApp = new QCoreApplication(argc, argv);
            qDebug() << "QCoreApplication created for QTimer support";
        }

        /* Create shared LoggingService mock */
        s_pLoggingService = new LoggingService();

        /*
         * Obtain the ConvivaLoggingProxy singleton.
         * The constructor connects signals from the LoggingService parent
         * and fetches ConvivaPlatform::GetInstance() internally.
         * No CCL / SafeC mock calls are made during construction.
         */
        s_pLoggingProxy =
            ConvivaLoggingProxy::GetInstance(s_pLoggingService);

        qDebug() << "SetUpTestSuite: ConvivaLoggingProxy singleton obtained";
    }

    static void TearDownTestSuite()
    {
        qDebug() << "TearDownTestSuite: Cleaning up shared objects";

        s_pLoggingProxy = nullptr;

        if (s_pLoggingService) {
            delete s_pLoggingService;
            s_pLoggingService = nullptr;
        }

        s_pQApp = nullptr;

        qDebug() << "TearDownTestSuite: Done";
    }

    void SetUp() override
    {
        /* Create a fresh combined mock for each test and store it in
         * _evo_moduleMocks so GetInstance<ConvivaCCLMock>() and
         * GetInstance<ciscosafecCommonMock>() both resolve correctly.  */
        m_pMocks = new ConvivaLoggingProxyMocks();
        _evo_moduleMocks.reset(m_pMocks);

        /* Default: CCL cat_* functions succeed */
        ON_CALL(*m_pMocks, cat_start_tracker(_, _))
            .WillByDefault(Return(CAT_SUCCESS));
        ON_CALL(*m_pMocks, cat_set_application_info(_))
            .WillByDefault(Return(CAT_SUCCESS));
        ON_CALL(*m_pMocks, cat_track_application_error(_))
            .WillByDefault(Return(CAT_SUCCESS));
        ON_CALL(*m_pMocks, cat_stop_tracker())
            .WillByDefault(Return(CAT_SUCCESS));

        /* Default: memset_s performs the actual zeroing and returns success (0) */
        ON_CALL(*m_pMocks, memset_s(_, _, _, _))
            .WillByDefault(
                [](void *dest, size_t /*dmax*/, int c, size_t n) -> int {
                    memset(dest, c, n);
                    return 0;
                });

        /* Resolve shared objects into per-test pointers */
        m_pLoggingProxy = s_pLoggingProxy;
        m_pPlatform     = ConvivaPlatform::GetInstance();

        /* Reset state so tests are independent */
        m_pLoggingProxy->testSetCardId("");
        m_pPlatform->testSetAppVersion("");

        /* Stop crash-event timer leftover from a previous test */
        QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
        if (t && t->isActive()) {
            t->stop();
        }
    }

    void TearDown() override
    {
        /* Stop the crash-event timer so it does not fire after the test */
        QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
        if (t && t->isActive()) {
            t->stop();
        }

        /* Release combined mock so GetInstance<>() throws cleanly between
         * tests, preventing accidental cross-test mock interactions.       */
        _evo_moduleMocks.reset();
        m_pMocks = nullptr;

        qDebug() << "TearDown: test complete";
    }

protected:
    /* Per-test pointers (point to shared singletons) */
    ConvivaLoggingProxy*     m_pLoggingProxy;
    ConvivaPlatform*         m_pPlatform;
    ConvivaLoggingProxyMocks* m_pMocks;

    /* Shared across the whole suite */
    static ConvivaLoggingProxy* s_pLoggingProxy;
    static LoggingService*      s_pLoggingService;
    static QCoreApplication*    s_pQApp;
};

/* Static member definitions */
ConvivaLoggingProxy* ConvivaLoggingProxyTest::s_pLoggingProxy  = nullptr;
LoggingService*      ConvivaLoggingProxyTest::s_pLoggingService = nullptr;
QCoreApplication*    ConvivaLoggingProxyTest::s_pQApp           = nullptr;

/*****************************************************************************
 * Unit test functions for ConvivaLoggingProxy::handleCrashEvent()
 *
 * Focus: crash-event reporting to Conviva App Tracker (cat_* APIs)
 *        and crash-event QTimer lifecycle.
 *****************************************************************************/

/**
* @Test Case Number: 1
* @brief: handleCrashEvent with valid card-id and valid app-version
* @details: Verify that when m_cardId is non-empty and getAppVersion()
*           returns a valid string, cat_start_tracker is called with a
*           non-null user_id, cat_set_application_info is called once with
*           build/version info, cat_track_application_error is called once,
*           and the crash-event timer is started.
* @param[in]    :  m_cardId="test-card-123", appVersion="2.5.1"
* @return       :  timer non-null and active
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_WithCardIdAndValidAppVersionTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("test-card-123");
    m_pPlatform->testSetAppVersion("2.5.1");

    EXPECT_CALL(*m_pMocks, cat_start_tracker(StrEq(APP_NAME), StrEq("test-card-123")))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks,
        cat_set_application_info(Truly([](const cat_app_info_t* appInfo) {
            return appInfo != nullptr
                && std::strcmp(appInfo->app_build, APP_BUILD_ID) == 0
                && std::strcmp(appInfo->app_version, "2.5.1") == 0;
        })))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr) << "crash-event timer must be created";
    EXPECT_TRUE(t->isActive()) << "crash-event timer must be active";
}

/**
* @Test Case Number: 2
* @brief: handleCrashEvent with empty card-id and valid app-version
* @details: Verify that when m_cardId is empty, user_id is NULL so
*           cat_start_tracker is still called (with NULL user_id).
*           cat_track_application_error is called once; timer is active.
* @param[in]    :  m_cardId="", appVersion="2.5.1"
* @return       :  timer active
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_WithEmptyCardIdTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("");
    m_pPlatform->testSetAppVersion("2.5.1");

    EXPECT_CALL(*m_pMocks, cat_start_tracker(_, IsNull()))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 3
* @brief: handleCrashEvent with null app-version skips cat_set_application_info
* @details: Verify that when getAppVersion() returns a null QString,
*           cat_set_application_info is NOT called (Times 0), but
*           cat_start_tracker and cat_track_application_error are still
*           called once.  Timer is started.
* @param[in]    :  m_cardId="card1", appVersion=QString() (null)
* @return       :  timer active; cat_set_application_info not called
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_WithNullAppVersionTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card1");
    m_pPlatform->testSetAppVersion(QString()); /* null */

    EXPECT_CALL(*m_pMocks, cat_set_application_info(_)).Times(0);
    EXPECT_CALL(*m_pMocks, cat_start_tracker(_, _))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 4
* @brief: handleCrashEvent with empty app-version skips cat_set_application_info
* @details: Verify that when getAppVersion() returns an empty string,
*           cat_set_application_info is NOT called (Times 0).
*           cat_track_application_error is called once; timer is active.
* @param[in]    :  m_cardId="card1", appVersion=""
* @return       :  timer active; cat_set_application_info not called
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_WithEmptyAppVersionTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card1");
    m_pPlatform->testSetAppVersion("");

    EXPECT_CALL(*m_pMocks, cat_set_application_info(_)).Times(0);
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 5
* @brief: handleCrashEvent continues after cat_set_application_info failure
* @details: Verify that when cat_set_application_info returns CAT_ERROR,
*           the code logs a debug message and continues — specifically
*           cat_track_application_error is still called once and the
*           timer is started.
* @param[in]    :  m_cardId="card-fail", appVersion="2.5.1",
*                  cat_set_application_info returns CAT_ERROR
* @return       :  timer active; cat_track_application_error called once
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_SetApplicationInfoFailureTestNegative)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card-fail");
    m_pPlatform->testSetAppVersion("2.5.1");

    EXPECT_CALL(*m_pMocks, cat_set_application_info(_))
        .Times(1)
        .WillOnce(Return(CAT_ERROR));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 6
* @brief: handleCrashEvent continues after memset_s failure
* @details: Verify that when memset_s returns EINVAL, the function logs
*           a debug message and continues — cat_track_application_error
*           is still called once and the timer is started.
* @param[in]    :  memset_s returns EINVAL
* @return       :  timer active; cat_track_application_error called once
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_MemsetFailureTestNegative)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card1");
    m_pPlatform->testSetAppVersion("");

    EXPECT_CALL(*m_pMocks, memset_s(_, _, _, _))
        .Times(1)
        .WillOnce(Return(EINVAL));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 7
* @brief: handleCrashEvent called twice — timer already active on second call
* @details: After the first call the crash-event timer is active.
*           On the second call the code follows the
*           else-if(isActive()){stop()} branch and then restarts the timer.
*           Both calls must invoke cat_track_application_error exactly once
*           each (2 total).
* @param[in]    :  handleCrashEvent called twice; appVersion="2.5.1"
* @return       :  timer active after second call; cat_track_application_error
*                  called 2 times total
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_TimerAlreadyActiveTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card1");
    m_pPlatform->testSetAppVersion("2.5.1");

    EXPECT_CALL(*m_pMocks, cat_start_tracker(_, _))
        .Times(2)
        .WillRepeatedly(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_set_application_info(_))
        .Times(2)
        .WillRepeatedly(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(2)
        .WillRepeatedly(Return(CAT_SUCCESS));

    /* Act — first call creates and starts timer */
    m_pLoggingProxy->handleCrashEvent();

    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive())
        << "timer must be active between the two handleCrashEvent calls";

    /* Act — second call: timer != nullptr AND isActive() -> stop + restart */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    EXPECT_TRUE(t->isActive())
        << "timer must still be active after second handleCrashEvent call";
}

/**
* @Test Case Number: 8
* @brief: handleCrashEvent called after timer exists but is not active
* @details: After the first call the timer is stopped manually.
*           On the second call the code skips the else-if(isActive()) branch
*           and directly restarts the timer.
*           cat_track_application_error is called 2 times total.
* @param[in]    :  handleCrashEvent called once; timer stopped; called again
* @return       :  timer active after second call
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_TimerExistsButNotActiveTestPositive)
{
    /* Arrange */
    m_pLoggingProxy->testSetCardId("card2");
    m_pPlatform->testSetAppVersion("");

    EXPECT_CALL(*m_pMocks, cat_start_tracker(_, _))
        .Times(2)
        .WillRepeatedly(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(2)
        .WillRepeatedly(Return(CAT_SUCCESS));

    /* Act — first call */
    m_pLoggingProxy->handleCrashEvent();

    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    ASSERT_TRUE(t->isActive());

    /* Manually stop the timer to enter the
     * "timer != nullptr && !isActive()" branch on next call */
    t->stop();
    ASSERT_FALSE(t->isActive()) << "timer must be stopped before second call";

    /* Act — second call */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    EXPECT_TRUE(t->isActive())
        << "timer must be active after second handleCrashEvent call";
}

/**
* @Test Case Number: 9
* @brief: handleCrashEvent with app-version at exact max field length (boundary)
* @details: Verify that an app-version string of exactly
*           CAT_MAX_APP_VERSION_LENGTH - 1 characters (63) fits cleanly
*           into app_info.app_version without truncation.
*           cat_set_application_info is called once; timer is active.
* @param[in]    :  appVersion = 63-char string (CAT_MAX_APP_VERSION_LENGTH - 1)
* @return       :  timer active; cat_set_application_info called once
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_AppVersionExactMaxLengthTestPositive)
{
    /* Arrange — CAT_MAX_APP_VERSION_LENGTH is 64; buffer holds 63 + '\0' */
    const int kLen = CAT_MAX_APP_VERSION_LENGTH - 1; /* 63 chars */
    QString version = QString("A").repeated(kLen);
    ASSERT_EQ(version.length(), kLen);

    m_pLoggingProxy->testSetCardId("card-boundary");
    m_pPlatform->testSetAppVersion(version);

    EXPECT_CALL(*m_pMocks,
        cat_set_application_info(Truly([&version](const cat_app_info_t* appInfo) {
            return appInfo != nullptr
                && std::strcmp(appInfo->app_build, APP_BUILD_ID) == 0
                && std::strcmp(appInfo->app_version, version.toUtf8().constData()) == 0
                && std::strlen(appInfo->app_version) == static_cast<size_t>(version.length());
        })))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    m_pLoggingProxy->handleCrashEvent();

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive());
}

/**
* @Test Case Number: 10
* @brief: handleCrashEvent with app-version exceeding max field length (boundary)
* @details: Verify that an app-version string longer than
*           CAT_MAX_APP_VERSION_LENGTH is safely truncated by snprintf without
*           a buffer overflow.  cat_set_application_info is called once; timer
*           is active and the test completes cleanly.
* @param[in]    :  appVersion = 74-char string (CAT_MAX_APP_VERSION_LENGTH + 10)
* @return       :  timer active; cat_set_application_info called once; no crash
**/
TEST_F(ConvivaLoggingProxyTest,
    handleCrashEvent_AppVersionExceedsMaxLengthTestPositive)
{
    /* Arrange — CAT_MAX_APP_VERSION_LENGTH is 64; use 74-char string */
    const int kLen = CAT_MAX_APP_VERSION_LENGTH + 10; /* 74 chars */
    QString version = QString("B").repeated(kLen);
    ASSERT_EQ(version.length(), kLen);

    m_pLoggingProxy->testSetCardId("card-overflow");
    m_pPlatform->testSetAppVersion(version);

    EXPECT_CALL(*m_pMocks,
        cat_set_application_info(Truly([&version](const cat_app_info_t* appInfo) {
            const QByteArray expectedVersion =
                version.left(CAT_MAX_APP_VERSION_LENGTH - 1).toUtf8();
            return appInfo != nullptr
                && std::strcmp(appInfo->app_build, APP_BUILD_ID) == 0
                && std::strcmp(appInfo->app_version, expectedVersion.constData()) == 0
                && std::strlen(appInfo->app_version)
                    == static_cast<size_t>(CAT_MAX_APP_VERSION_LENGTH - 1);
        })))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));
    EXPECT_CALL(*m_pMocks, cat_track_application_error(_))
        .Times(1)
        .WillOnce(Return(CAT_SUCCESS));

    /* Act */
    EXPECT_NO_THROW(m_pLoggingProxy->handleCrashEvent())
        << "handleCrashEvent must not throw on oversized app-version";

    /* Assert */
    QTimer* t = m_pLoggingProxy->testGetCrashEventTimer();
    ASSERT_NE(t, nullptr);
    EXPECT_TRUE(t->isActive())
        << "timer must be active after handling oversized app-version";
}

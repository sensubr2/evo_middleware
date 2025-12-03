/*****************************************************************************
*  Copyright (c) 2022 : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           :
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/*
IRIS_TEST_BEGIN
IRIS_IMPL_TEST_S03_T01_VerifySetLiveEventsHandlerAPI
    S1 : Verifies the live event Handler by passing the Event followed by NULL
IRIS_IMPL_TEST_S03_T02_VerifyBasicLivePositiveCase
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event is notified for Audio and Video components
    S4 : Verifies notification on E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED
    S5 : Verifies that component control event is notified for Audio and Video components
    S6 : Verifies that selected component info updated event is notified for audio and video(with parameter update) components
    S7 : Verifies that substitution control event is notified on enabling substitution
    S8 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconXconStop
    S9 : Verifies that selected component info updated event is notified for audio and video components
    S10 : Verifies that service stop event is notified
    S11 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed
    S12 : Verifies notification on live event Handler by passing NULL
    S13 : Gets live info and stores it in a structure variable and compares it with the test values
    S14 : Passes NULL to IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo and verifies status as IRIS_IMPL_STATUS_INVALID_PARAM
IRIS_IMPL_TEST_S03_T03_VerifyLiveIrisDisabledService
    S1 : Verifies the live event Handler by passing the Event
    S2 : Sets the IRIS Live service to False
    S3 : Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S4 : Verifies that service start event is notified with no event is received
    S5 : Verifies that no event received is notified on component selected event, component control event, component info updated event for Audio and Video components and on service stop event
    S6 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and on live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T04_VerifyNonSatelliteLive
    S1 : Verifies the live event Handler by passing the Event
    S2 : Sets the IRIS Live service to True
    S3 : Creates a new XCONN with front-end as non-satellite and receives notification on XCONN coniguration
    S4 : Verifies that service start event is notified with no event is received
    S5 : Verifies that no event received is notified on component selected event, component control event, component info updated event for Audio and Video components and on service stop event
    S6 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and on live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T05_VerifyLiveChannelChange
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components and service stop event are notified
    S4 : Creates a new XConn and destroys existing Xconn, verifies notification on service start and all the events again
    S5 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and on live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T06_VerifyDestroyedFromCreate
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite
    S2 : Destroys the XCONN and verifies no event is received
    S3 : Verifies the live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T07_VerifyFreeFromConfigured
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies Notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconFree
    S3 : Verifies No event is received on XConn destroy
    S4 : Verifies the live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T08_VerifyFreeBeforeConfigured
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite
    S2 : Verifies Notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconFree
    S3 : Verifies No event is received on XConn destroy
    S4 : Verifies the live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T09_VerifyMissedXconCreate
    S1 : Verifies the live event Handler by passing the Event, Sets the IRIS Live service to True and Verifies Notification on XConnection Configuration
    S2 : Verifies that service start event is notified with no event is received
    S3 : Verifies that no event received is notified on component selected event, component control event, component info updated event for Audio and Video components and on service stop event
    S4 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and on live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T10_VerifyPmtUpdate
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S4 : Verifies the service info updated event notification on PMT Update
    S5 : Verifies notification on IRIS_IMPL_TEST_MOCK_TriggerOnXconXconStop
    S6 : Verifies that selected component info updated event is notified for audio and video(with parameter update) components
    S7 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
IRIS_IMPL_TEST_S03_T11_VerifyAudioVideoPidChange
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S4 : Updates Audio and Video PID and verifies component info updated event is notified
    S5 : Verifies that selected component info updated event is notified for audio and video(with parameter update) components
    S6 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
IRIS_IMPL_TEST_S03_T12_VerifySignalLossRecovery
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S4 : Notifies SIGNAL_LOSS and verifies SUBST_CONTROL_STATUS is DISABLED
    S5 : Runs XCONN to recover SIGNAL_LOSS and verifies SUBST_CONTROL_STATUS is ENABLED
    S6 : Verifies that selected component info updated event is notified for audio and video(with parameter update) components
    S7 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
IRIS_IMPL_TEST_S03_T13_VerifyLiveOpMode_HARDWARE
    S1 : Verifies the live event Handler by passing the Event
    S2 : Sets the IRIS Live service to True
    S3 : Terminates Iris-sdk, sets OP Mode to Hardware and Initializes Iris-sdk.
    S4 : Creates a new XCONN by assuming front-end as satellite and receives notification on XCONN coniguration
    S5 : Verifies no event is received on service start
    S6 : Verifies that no event received is notified on component selected event, component control event, component info updated event for Audio and Video components and on service stop event
    S7 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
IRIS_IMPL_TEST_S03_T14_VerifyLiveOpMode_SOFTWARE
    S1 : Verifies the live event Handler by passing the Event
    S2 : Sets the IRIS Live service to True
    S3 : Terminates Iris-sdk, sets OP Mode to Software and Initializes Iris-sdk.
    S4 : Creates a new XCONN by assuming front-end as satellite and receives notification on XCONN coniguration
    S5 : Verifies that service start event is notified
    S6 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S7 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
TEST_T15_VerifyControlLiveInputAPI
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S4 : Verifies the notification received from IRIS_MPL_LIVE_ControlLiveInput on E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND for component type Audio and Video
    S5 : Verifies the notification received from IRIS_MPL_LIVE_ControlLiveInput on E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME for component type Audio and Video
    S6 : Verifies notification received by XConnStopped
    S7 : Verifies that selected component info updated event is notified for audio and video components
    S8 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
TEST_T16_VerifyControlLiveInputApiFromTsHandler :
    S1 : Verifies the live event Handler by passing the Event, Creates a new XCONN with front-end as satellite and receives notification on XCONN coniguration
    S2 : Verifies that service start event is notified
    S3 : Verifies that component selected event, component control event, component info updated event is notified for Audio and Video components
    S4 : Waits for about 20ms and verifies the notification received from IRIS_MPL_LIVE_ControlLiveInput on E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND from TSHandler. Resets and verifies some data is being written and read
    S5 : Waits for about 20ms and verifies the notification received from IRIS_MPL_LIVE_ControlLiveInput on E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME from TSHandler. Resets and verifies some data is being written and read
    S6 : Verifies notification received by XConnStopped
    S7 : Verifies that selected component info updated event is notified for audio and video components
    S8 : Verifies that service stop event, IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed and live event Handler by passing NULL are notified
TEST_T17_Verify_GetDisplayPTS_API
    S1 : Verifies the live event Handler by passing the Event
    S2 : Verifies status from IRIS_MPL_LIVE_GetDisplayPTS after live tuning, FramePresented, during ValidLivePTSHandling, setting clockSTC by considering differences between PTS and STC and during Live Destroy
    S3 : Verifies the live event Handler by passing NULL
IRIS_IMPL_TEST_S03_T18_VerifySteadyStateDelayTimerUsecase
    S1 : Verifies the live event Handler by passing the Event
    S2 : Verifies the E_IRIS_SUBST_CONTROL_STATUS_ENABLED once frame present event notified.
    S3 : Verifies no leak in timer if channel change perfomred before timer expiry
IRIS_TEST_END
*/

#include <unistd.h>     /* For sleep() */

#include "iris-mpl-live.h"
#include "iris-mpl-live-ext.h"
#include "iris-mpl-live-tspush.h"

#include "iris-mpl-live-impl.h"

#include "iris-impl-types.h"

#include "iris-impl-test-suite.h"

#include "systemitc_api.h"      /* For SYSTEMITC_* */

#include "iris-impl-test-xcon-mock.h"
#include "iris-impl-test-irisapi-mock.h"
#include "cmcf-systemconfig-mock.h"
#include "cdi-mock.h"

#include "iris-impl-api.h"
#include "iris-impl-util-pts-utils.h"
#include "iris-mpl-data-serv-disc.h"
#include "api_4_0_mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
typedef enum _E_TEST_EVENT_TYPE
{
    E_TEST_EVENT_TYPE_NONE = 0,
    E_TEST_EVENT_TYPE_CTRL_INPUT_DONE_IN_TS_HANDLER,
    E_TEST_EVENT_TYPE_LIVE_EVENT,
} E_TEST_EVENT_TYPE;

typedef struct _CONTROL_INPUT_IN_TS_HANDLER_EVENT
{
    IRIS_IMPL_STATUS result;
} CONTROL_INPUT_IN_TS_HANDLER_EVENT;

typedef struct
{
    E_TEST_EVENT_TYPE type;

    union
    {
        CONTROL_INPUT_IN_TS_HANDLER_EVENT ctrl_input_in_ts_handler;
        E_IRIS_MPL_LIVE_EVENT_TYPE        live_event_type;
    } u;
} TEST_EVENT;

/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */
static const char *f_p_suite_name;
static bool f_nit_update=FALSE;
static SYSTEMITC_API_QUEUE f_test_event_queue;

static IRIS_MPL_LIVE_EVENT f_last_event_recvd;
static bool f_is_event_pending = false; /* event received but not yet verified */

static E_IRIS_MPL_LIVE_INPUT_CTRL f_ts_handler_control_input =
                                            E_IRIS_MPL_LIVE_INPUT_CTRL_LAST;
static IRIS_MPL_TAG f_live_tag;
static int f_tspush_handler_call_count = 0;
static int f_tspush_handler_bytes_processed = 0;
static OS_EVENT* f_sync_sem;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S03_T01_VerifySetLiveEventsHandlerAPI(void);
static void IRIS_IMPL_TEST_S03_T02_VerifyBasicLivePositiveCase(void);
static void IRIS_IMPL_TEST_S03_T03_VerifyLiveIrisDisabledService(void);
static void IRIS_IMPL_TEST_S03_T13_VerifyLiveOpMode_HARDWARE(void);
static void IRIS_IMPL_TEST_S03_T14_VerifyLiveOpMode_SOFTWARE(void);
static void IRIS_IMPL_TEST_S03_T04_VerifyNonSatelliteLive(void);
static void IRIS_IMPL_TEST_S03_T05_VerifyLiveChannelChange(void);
static void IRIS_IMPL_TEST_S03_T06_VerifyDestroyedFromCreate(void);
static void IRIS_IMPL_TEST_S03_T07_VerifyFreeFromConfigured(void);
static void IRIS_IMPL_TEST_S03_T08_VerifyFreeBeforeConfigured(void);
static void IRIS_IMPL_TEST_S03_T09_VerifyMissedXconCreate(void);
static void IRIS_IMPL_TEST_S03_T10_VerifyPmtUpdate(void);
static void IRIS_IMPL_TEST_S03_T11_VerifyAudioVideoPidChange(void);
static void IRIS_IMPL_TEST_S03_T12_VerifySignalLossRecovery(void);
static void TEST_T15_VerifyControlLiveInputAPI(void);
static void TEST_T16_VerifyControlLiveInputApiFromTsHandler(void);
static void TEST_T17_Verify_GetDisplayPTS_API(void);
static void IRIS_IMPL_TEST_S03_T18_VerifySteadyStateDelayTimerUsecase(void);

static void IrisImplTest_MplLiveEventHandler(
                                const IRIS_MPL_LIVE_EVENT* const p_event);

static IRIS_IMPL_STATUS Test_DoTuneLive(XCONNECTION* p_xcon,
                                E_IRIS_MPL_COMP_ENCODING_TYPE vid_encoding_type,
                                E_IRIS_MPL_COMP_ENCODING_TYPE aud_encoding_type);
static IRIS_IMPL_STATUS Test_NotifyFramePresented(XCONNECTION xcon);
static IRIS_IMPL_STATUS Test_DoStopFreeDestroyLive(XCONNECTION xcon);

static IRIS_IMPL_STATUS IrisImplTest_VerifyEventRecvd(
                                    const IRIS_MPL_LIVE_EVENT* p_expected_event);
static IRIS_IMPL_STATUS IrisImplTest_VerifyNoEventRecvd(void);
static IRIS_IMPL_STATUS WaitForEventRecvd(
                                   const IRIS_MPL_LIVE_EVENT* p_expected_event);
static IRIS_MPL_STATUS Test_TspushHandlerControlLiveInput(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes);
static IRIS_IMPL_STATUS Test_CheckControlInputInTsHandler(
                                    E_IRIS_MPL_LIVE_INPUT_CTRL req_input_ctrl,
                                    IRIS_IMPL_STATUS expected_result);
static int32_t GetTestEventTimeout(void);
static IRIS_IMPL_STATUS Test_WaitForEvent(TEST_EVENT *p_test_event);
static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void);
static void IRIS_TriggerValidD1andWait(void);
static void IRIS_DisableD1(void);
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

    {
        ret = 0;
    }

    TEST_LOG_SUITE_END(f_p_suite_name);

    return ret;
}

static void TestSetUp(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS irisw_stat;

    f_sync_sem = OSSemCreate(0);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);
    IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode(LIVE_OP_MODE_DEFAULT);

    sys_stat = SYSTEMITC_API_CreateEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL_FATAL(sys_stat, SYSTEMITC_OK);

    irisw_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(irisw_stat, IRIS_IMPL_STATUS_OK);

    IRIS_TriggerValidD1andWait();
}

static void TestTearDown(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS irisw_stat;

    irisw_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(irisw_stat, IRIS_IMPL_STATUS_OK);

    sys_stat = SYSTEMITC_API_DeleteEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL(sys_stat, SYSTEMITC_OK);

    IRIS_DisableD1();
    (void) OSSemDestroy(f_sync_sem);
}

/* Function to add all tests for Suite01 which verifies Init/Term handling */
CU_ErrorCode IRIS_IMPL_Suite03_LiveEvents(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T01_VerifySetLiveEventsHandlerAPI),
            IRIS_IMPL_TEST_S03_T01_VerifySetLiveEventsHandlerAPI
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T02_VerifyBasicLivePositiveCase),
            IRIS_IMPL_TEST_S03_T02_VerifyBasicLivePositiveCase
        },

        /* Test IRIS Disabled service */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T03_VerifyLiveIrisDisabledService),
           IRIS_IMPL_TEST_S03_T03_VerifyLiveIrisDisabledService
        },

        /* Test is_satellite = false */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T04_VerifyNonSatelliteLive),
            IRIS_IMPL_TEST_S03_T04_VerifyNonSatelliteLive
        },

        /* Test channel change */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T05_VerifyLiveChannelChange),
            IRIS_IMPL_TEST_S03_T05_VerifyLiveChannelChange
        },

        /* Create followed by Destroyed */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T06_VerifyDestroyedFromCreate),
            IRIS_IMPL_TEST_S03_T06_VerifyDestroyedFromCreate
        },

        /* Create, Configured followed by Free, Destroyed */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T07_VerifyFreeFromConfigured),
            IRIS_IMPL_TEST_S03_T07_VerifyFreeFromConfigured
        },

        /* Create followed by Free, Destroyed */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T08_VerifyFreeBeforeConfigured),
            IRIS_IMPL_TEST_S03_T08_VerifyFreeBeforeConfigured
        },

        /* Test missed Create */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T09_VerifyMissedXconCreate),
            IRIS_IMPL_TEST_S03_T09_VerifyMissedXconCreate
        },

        /* Test PMT (SERVICE_INFO) update */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T10_VerifyPmtUpdate),
            IRIS_IMPL_TEST_S03_T10_VerifyPmtUpdate
        },

        /* Test AUDIO/VIDEO PID change */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T11_VerifyAudioVideoPidChange),
            IRIS_IMPL_TEST_S03_T11_VerifyAudioVideoPidChange
        },

        /* Test SignalLossRecovery */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T12_VerifySignalLossRecovery),
            IRIS_IMPL_TEST_S03_T12_VerifySignalLossRecovery
        },

        /* Test with LIVE_OPERATION_MODE config set to "HARDWARE" */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T13_VerifyLiveOpMode_HARDWARE),
            IRIS_IMPL_TEST_S03_T13_VerifyLiveOpMode_HARDWARE
        },

        /* Test with LIVE_OPERATION_MODE config set to "SOFTWARE" */
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T14_VerifyLiveOpMode_SOFTWARE),
            IRIS_IMPL_TEST_S03_T14_VerifyLiveOpMode_SOFTWARE
        },

        /* Test IRIS_MPL_LIVE_ControlLiveInput() API */
        {
            STRINGIZER(TEST_T15_VerifyControlLiveInputAPI),
            TEST_T15_VerifyControlLiveInputAPI
        },

        /* Test IRIS_MPL_LIVE_ControlLiveInput() API call from TSPUSH Handler */
        {
            STRINGIZER(TEST_T16_VerifyControlLiveInputApiFromTsHandler),
            TEST_T16_VerifyControlLiveInputApiFromTsHandler
        },

        /* Test IRIS_MPL_LIVE_GetDisplayPTS() API */
        {
            STRINGIZER(TEST_T17_Verify_GetDisplayPTS_API),
            TEST_T17_Verify_GetDisplayPTS_API
        },

        /* Test to verify the steady state delay timer use case.*/
        {
            STRINGIZER(IRIS_IMPL_TEST_S03_T18_VerifySteadyStateDelayTimerUsecase),
            IRIS_IMPL_TEST_S03_T18_VerifySteadyStateDelayTimerUsecase
        },

        /* TODO: cover below scenarios in error handling user stories */
        /* Test InvalidEventParams */
        /* Test ChannelLockSequence */
        /* Test CardRemoval */
        /* Test ServiceOffAir */
        /* Test CaError */
        /* Test AspectRatio/Resolution change */
        /* Test XCON events after IRIS_MPL_LIVE_SetLiveEventsHandler(NULL) */
    };

    /* Store suite name for future reference */
    f_p_suite_name = p_suite_info->pName;

    p_suite_info->pInitFunc = SuiteSetUp;
    p_suite_info->pCleanupFunc = SuiteTearDown;

    p_suite_info->pSetUpFunc = TestSetUp;
    p_suite_info->pTearDownFunc = TestTearDown;

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Test verifies that InitSDK() followed by TermSDK() call works fine.
 */
static void IRIS_IMPL_TEST_S03_T01_VerifySetLiveEventsHandlerAPI(void)
{
    IRIS_MPL_STATUS mpl_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T02_VerifyBasicLivePositiveCase(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;
    IRIS_MPL_LIVE_STREAM_INFO live_stream_info = {0};

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);

    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(&live_stream_info);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(live_stream_info.onid, TEST_ONID);
    CU_ASSERT_EQUAL(live_stream_info.tsid, TEST_TSID);
    CU_ASSERT_EQUAL(live_stream_info.sid, TEST_SERVICEID);
    CU_ASSERT_EQUAL(live_stream_info.is_service_in_cwt, true);
    CU_ASSERT_EQUAL(live_stream_info.pcr_pid, TEST_PCR_PID);
    CU_ASSERT_EQUAL(live_stream_info.audio_pid, TEST_AUDIO_PID);
    CU_ASSERT_EQUAL(live_stream_info.video_pid, TEST_VIDEO_PID);
    CU_ASSERT_EQUAL(live_stream_info.player_operation_mode, E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE);
    CU_ASSERT_EQUAL(live_stream_info.resolution, E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i);
    CU_ASSERT_EQUAL(live_stream_info.aspect_ratio, E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3);
    CU_ASSERT_EQUAL(live_stream_info.audio_comp_state, E_IRIS_MPL_COMP_STATUS_STOPPED);
    CU_ASSERT_EQUAL(live_stream_info.video_comp_state, E_IRIS_MPL_COMP_STATUS_STOPPED);
    CU_ASSERT_EQUAL(live_stream_info.audio_encoding_type, E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3);
    CU_ASSERT_EQUAL(live_stream_info.video_encoding_type, E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC);
    CU_ASSERT_EQUAL(live_stream_info.audio_stream_type, TEST_AUDIO_STREAM_TYPE);
    CU_ASSERT_EQUAL(live_stream_info.video_stream_type, TEST_VIDEO_STREAM_TYPE);

    mpl_stat = IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T03_VerifyLiveIrisDisabledService(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ false);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T13_VerifyLiveOpMode_HARDWARE(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode("HARDWARE");

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T14_VerifyLiveOpMode_SOFTWARE(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ false);

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode("SOFTWARE");

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T04_VerifyNonSatelliteLive(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(/* is_satellite =*/ false, &curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T05_VerifyLiveChannelChange(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;
    XCONNECTION         new_xcon = XCONNECTION_INVALID;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&new_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(new_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(new_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) new_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);


    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(new_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) new_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(new_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) new_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(new_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(new_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(new_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(new_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(new_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(new_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(new_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(new_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(new_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(new_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T06_VerifyDestroyedFromCreate(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T07_VerifyFreeFromConfigured(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T08_VerifyFreeBeforeConfigured(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T09_VerifyMissedXconCreate(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = 2;
    IRIS_IMPL_STATUS iris_stat;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);

    /* Consider that ON_XCONN_CREATE event is missed */

    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T10_VerifyPmtUpdate(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that PMT update notifies SERVICE_INFO_UPDATED */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconPmtUpdate(curr_xcon,
                                             TEST_UPDATED_PCR_PID,
                                             TEST_UPDATED_SPLICE_PID);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_INFO_UPDATED;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.serv_info_update.pcr_pid = TEST_UPDATED_PCR_PID;
    expected_event.u.serv_info_update.splice_pid = TEST_UPDATED_SPLICE_PID;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T11_VerifyAudioVideoPidChange(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* Change AUDIO PID */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    /* Change VIDEO PID */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_S03_T12_VerifySignalLossRecovery(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);


    /* Notify SIGNAL_LOSS and verify no events received since no SERVICE_START */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconFail(curr_xcon,
                            E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    /* Recover from SIGNAL_LOSS and go to XCON RUNNING state */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_4_3;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_SD_576_i;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* Notify SIGNAL_LOSS and verify SUBST_CONTROL_STATUS DISABLED */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconFail(curr_xcon,
                            E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "signalLoss";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                        E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    /* Run XCONN to recover SIGNAL_LOSS and verify SUBST_CONTROL_STATUS ENABLED */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(curr_xcon);
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    /* Cleanup */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void TEST_T15_VerifyControlLiveInputAPI(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_ControlLiveInput((IRIS_MPL_TAG) curr_xcon,
                                        E_IRIS_MPL_COMP_TYPE_VIDEO,
                                        E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_ControlLiveInput((IRIS_MPL_TAG) curr_xcon,
                                        E_IRIS_MPL_COMP_TYPE_AUDIO,
                                        E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_ControlLiveInput((IRIS_MPL_TAG) curr_xcon,
                                        E_IRIS_MPL_COMP_TYPE_VIDEO,
                                        E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_ControlLiveInput((IRIS_MPL_TAG) curr_xcon,
                                        E_IRIS_MPL_COMP_TYPE_AUDIO,
                                        E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop((IRIS_MPL_TAG) curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void TEST_T16_VerifyControlLiveInputApiFromTsHandler(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;
    CDI_MOCK_STATS cdi_stats;

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(
                                        Test_TspushHandlerControlLiveInput);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(&curr_xcon);
    f_live_tag = (IRIS_MPL_TAG) curr_xcon;
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(curr_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(curr_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(curr_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    iris_stat = Test_CheckControlInputInTsHandler(
                                E_IRIS_MPL_LIVE_INPUT_CTRL_SUSPEND,
                                /* expected_result= */ IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* verify that some data is being read and written after Reset */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    iris_stat = Test_CheckControlInputInTsHandler(
                                E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME,
                                /* expected_result= */ IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* verify that some data is being read and written after Reset */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);
    CU_ASSERT_EQUAL(f_tspush_handler_bytes_processed,
                    cdi_stats.demuxoutput_bytes_read);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop((IRIS_MPL_TAG) curr_xcon);
    iris_stat = IrisImplTest_VerifyNoEventRecvd();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    /* verify that no further data is being read and written after Stop() */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than polling interval */
    IRIS_IMPL_TEST_SleepMilli(200);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_EQUAL(cdi_stats.demuxoutput_bytes_read, 0);
    CU_ASSERT_EQUAL(cdi_stats.chunkinput_bytes_written, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_call_count, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_bytes_processed, 0);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);

    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

static void TEST_T17_Verify_GetDisplayPTS_API(void)
{
    IRIS_MPL_STATUS mpl_stat;
    XCONNECTION curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_PTS_t iris_pts;

    TEST_LOG_START();


    /* setup */
    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);


    iris_stat = Test_DoTuneLive(&curr_xcon,
                                   E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC,
                                   E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 0));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_NOT_AVAILABLE);


    iris_stat = Test_NotifyFramePresented(curr_xcon);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 2700));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 0);
    CU_ASSERT_EQUAL(iris_pts.low, 2700);

    /* high field having '0x80000000' means driver does not have PTS yet but
     * this will only work when IRIS_LIVE_PTS_HIGH_INVALID_HANDLING not set */
#if !defined(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0x80000000, 90));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_NOT_AVAILABLE);
#endif

    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 1);
    CU_ASSERT_EQUAL(iris_pts.low, 0xFFFFFFF0);

#if defined(IRIS_LIVE_PTS_HIGH_INVALID_HANDLING)
    /* Since STC has high field set to 1, PTS high field will be adjusted */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0x80000000, 90));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 90));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 1);
    CU_ASSERT_EQUAL(iris_pts.low, 90);

    /* Since STC has high field set to 1, PTS high field will be adjusted */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0x80000000, 90));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 95));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 1);
    CU_ASSERT_EQUAL(iris_pts.low, 90);

    /* Since STC has high field set to 0, PTS high field will be adjusted */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 45));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 95));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 0);
    CU_ASSERT_EQUAL(iris_pts.low, 45);

    /* Since STC has high field set to 0, PTS high field will be adjusted */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0x80000001, 90));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 45));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 0);
    CU_ASSERT_EQUAL(iris_pts.low, 90);

    /* Since STC and PTS are close, no adjustment expected */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFF0));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 1);
    CU_ASSERT_EQUAL(iris_pts.low, 0xFFFFFFF0);

    /* Since STC and PTS are close (considering wrap), no adjustment expected */
    CDI_MOCK_SetDisplayPTS(IRIS_IMPL_UTIL_PTS_FROM_U32(0, 90));
    CDI_MOCK_SetClockSTC(IRIS_IMPL_UTIL_PTS_FROM_U32(1, 0xFFFFFFFF));
    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(iris_pts.high, 0);
    CU_ASSERT_EQUAL(iris_pts.low, 90);
#endif


    iris_stat = Test_DoStopFreeDestroyLive(curr_xcon);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);


    mpl_stat = IRIS_MPL_LIVE_GetDisplayPTS((IRIS_MPL_TAG) curr_xcon, &iris_pts);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_FAILURE);


    /* cleanup */
    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/*---------------------------------------------------------------------------*/
static void IRIS_IMPL_TEST_S03_T18_VerifySteadyStateDelayTimerUsecase (void)
{
    IRIS_MPL_STATUS     mpl_stat;
    XCONNECTION         curr_xcon = XCONNECTION_INVALID;
    IRIS_IMPL_STATUS    iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;
    int                 loop_count;
 
    TEST_LOG_START();

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_SYSCFG_MOCK_SteadyStateTimerValue (50); /* milli second unit */

    IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(/* is_iris_live_service =*/ true);
    IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode(LIVE_OP_MODE_DEFAULT);

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_TriggerValidD1andWait();

    /* setup */
    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(IrisImplTest_MplLiveEventHandler);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* loop count = 0 and 49, to verify the timer expired and subst enabled status.
     * loop count = 1 to 48, to verify there is no leak in timer cancel and
     * subst not enabled.
     */
    for (loop_count = 0; loop_count < 50; loop_count++)
    {
        iris_stat = Test_DoTuneLive(&curr_xcon,
                                       E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC,
                                       E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3);
        CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

        IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(curr_xcon);

        if ((0 == loop_count) || (49 == loop_count))
        {
            expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
            expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
            expected_event.u.subst_ctrl.subst_ctrl_status =
                                                E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
            expected_event.u.subst_ctrl.p_reason_code_str = "NA";
            iris_stat = WaitForEventRecvd (&expected_event);
            CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
        }
        else
        {
            iris_stat = IrisImplTest_VerifyNoEventRecvd();
            CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
        }

        IRIS_IMPL_TEST_MOCK_TriggerOnXconStop((IRIS_MPL_TAG) curr_xcon);

        if ((0 == loop_count) || (49 == loop_count))
        {
            expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
            expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
            expected_event.u.subst_ctrl.subst_ctrl_status =
                                                E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
            expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
            iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
            CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
        }
        else
        {
            iris_stat = IrisImplTest_VerifyNoEventRecvd();
            CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
        }

        IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_VIDEO,
                                                E_XCONN_DAI_SESSION_CONTROL_STOP);
        exp_vid_evnt.event_type =
                            E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
        exp_vid_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
        exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
        exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
        exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
        exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                    E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
        exp_vid_evnt.u.selected_comp_info.comp_status =
                                    E_IRIS_MPL_COMP_STATUS_STOPPED;
        exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                    E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
        exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                    E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
        iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
        CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

        IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(curr_xcon, CT_AUDIO,
                                                E_XCONN_DAI_SESSION_CONTROL_STOP);
        exp_aud_evnt.event_type =
                            E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
        exp_aud_evnt.live_tag = (IRIS_MPL_TAG) curr_xcon;
        exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
        exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
        exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
        exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                    E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
        exp_aud_evnt.u.selected_comp_info.comp_status =
                                    E_IRIS_MPL_COMP_STATUS_STOPPED;
        iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
        CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

        IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(curr_xcon);
        expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
        expected_event.live_tag = (IRIS_MPL_TAG) curr_xcon;
        iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
        CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

        IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(curr_xcon);
    }

    /* cleanup */
    mpl_stat = IRIS_MPL_LIVE_SetLiveEventsHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_SYSCFG_MOCK_SteadyStateTimerValue (IRIS_IMPL_TEST_STEADY_STATE_TIMER_DEFAULT);

    TEST_LOG_END();
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_DoTuneLive(XCONNECTION* p_xcon,
                                E_IRIS_MPL_COMP_ENCODING_TYPE vid_encoding_type,
                                E_IRIS_MPL_COMP_ENCODING_TYPE aud_encoding_type)
{
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(p_xcon);
    f_live_tag = (IRIS_MPL_TAG) *p_xcon;
    IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(*p_xcon);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(*p_xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START;
    expected_event.live_tag = (IRIS_MPL_TAG) *p_xcon;
    expected_event.u.service_start.onid = TEST_ONID;
    expected_event.u.service_start.tsid = TEST_TSID;
    expected_event.u.service_start.sid = TEST_SERVICEID;
    expected_event.u.service_start.serv_info.pcr_pid = TEST_PCR_PID;
    expected_event.u.service_start.serv_info.splice_pid = TEST_SPLICE_PID;
    expected_event.u.service_start.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.service_start.subst_ctrl.p_reason_code_str =
                                                        "FrameNotPresented";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(*p_xcon, CT_VIDEO);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) *p_xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(*p_xcon, CT_AUDIO);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) *p_xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(*p_xcon);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(*p_xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(*p_xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_START);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STARTED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    return iris_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_NotifyFramePresented(XCONNECTION xcon)
{
    IRIS_IMPL_STATUS iris_stat = IRIS_IMPL_STATUS_OK;
    IRIS_MPL_LIVE_EVENT expected_event;

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.live_tag = (IRIS_MPL_TAG) xcon;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_ENABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "NA";
    iris_stat = WaitForEventRecvd (&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    return iris_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_DoStopFreeDestroyLive(XCONNECTION xcon)
{
    IRIS_IMPL_STATUS iris_stat;
    IRIS_MPL_LIVE_EVENT expected_event;
    IRIS_MPL_LIVE_EVENT exp_vid_evnt;
    IRIS_MPL_LIVE_EVENT exp_aud_evnt;

    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop((IRIS_MPL_TAG) xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS;
    expected_event.live_tag = (IRIS_MPL_TAG) xcon;
    expected_event.u.subst_ctrl.subst_ctrl_status =
                                        E_IRIS_SUBST_CONTROL_STATUS_DISABLED;
    expected_event.u.subst_ctrl.p_reason_code_str = "userStopped";
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(xcon, CT_VIDEO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_vid_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_vid_evnt.live_tag = (IRIS_MPL_TAG) xcon;
    exp_vid_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    exp_vid_evnt.u.selected_comp_info.comp_espid = TEST_VIDEO_PID;
    exp_vid_evnt.u.selected_comp_info.pmt_stream_type = TEST_VIDEO_STREAM_TYPE;
    exp_vid_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    exp_vid_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    exp_vid_evnt.u.selected_comp_info.u.video.aspect_ratio =
                                E_IRIS_MPL_VIDEO_ASPECT_RATIO_UNDEFINED;
    exp_vid_evnt.u.selected_comp_info.u.video.resolution =
                                E_IRIS_MPL_VIDEO_RESOLUTION_UNDEFINED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_vid_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(xcon, CT_AUDIO,
                                            E_XCONN_DAI_SESSION_CONTROL_STOP);
    exp_aud_evnt.event_type =
                        E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED;
    exp_aud_evnt.live_tag = (IRIS_MPL_TAG) xcon;
    exp_aud_evnt.u.selected_comp_info.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    exp_aud_evnt.u.selected_comp_info.comp_espid = TEST_AUDIO_PID;
    exp_aud_evnt.u.selected_comp_info.pmt_stream_type = TEST_AUDIO_STREAM_TYPE;
    exp_aud_evnt.u.selected_comp_info.comp_encoding_type =
                                E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    exp_aud_evnt.u.selected_comp_info.comp_status =
                                E_IRIS_MPL_COMP_STATUS_STOPPED;
    iris_stat = IrisImplTest_VerifyEventRecvd(&exp_aud_evnt);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(xcon);
    expected_event.event_type = E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP;
    expected_event.live_tag = (IRIS_MPL_TAG) xcon;
    iris_stat = IrisImplTest_VerifyEventRecvd(&expected_event);
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xcon);

    return iris_stat;
}

/* ISSUE: If XCON given as XCONNECTION_INVALID to Configured, then it allocates entry */

/*---------------------------------------------------------------------------*/
static void IrisImplTest_MplLiveEventHandler(
                                    const IRIS_MPL_LIVE_EVENT* const p_event)
{
    TEST_LOG_MIL("Received EVENT_TYPE %d", p_event->event_type);

    if (f_is_event_pending)
    {
        TEST_LOG_FATAL("Skipping EVENT_TYPE %d as previous EVENT_TYPE %d not "
                       "yet verified !!!",
                       p_event->event_type, f_last_event_recvd.event_type);
    }
    else
    {
        f_last_event_recvd = *p_event;
        f_is_event_pending = true;

        if ((E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS == p_event->event_type) &&
           (E_IRIS_SUBST_CONTROL_STATUS_ENABLED == p_event->u.subst_ctrl.subst_ctrl_status))
        {
            TEST_EVENT test_event = {0};

            test_event.type = E_TEST_EVENT_TYPE_LIVE_EVENT;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_test_event_queue,
                                            test_event.type,
                                            &test_event, sizeof(test_event))))
            {
                TEST_LOG_FATAL("SYSTEMITC_API_PostEvent(E_TEST_EVENT_TYPE_LIVE_EVENT) FAILED");
            }
        }
    }
}


/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifyServiceInfo(
                            const IRIS_MPL_LIVE_SERVICE_INFO* p_expected,
                            const IRIS_MPL_LIVE_SERVICE_INFO* p_actual)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (p_expected->pcr_pid != p_actual->pcr_pid)
    {
        TEST_LOG_ERROR("PCR_PID Expected: %d , Actual: %d !!",
                        p_expected->pcr_pid, p_actual->pcr_pid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->splice_pid != p_actual->splice_pid)
    {
        TEST_LOG_ERROR("SPLICE_PID Expected: %d , Actual: %d !!",
                        p_expected->splice_pid,
                        p_actual->splice_pid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifySubstCtrlInfo(
                            const IRIS_MPL_LIVE_SUBST_CONTROL_INFO* p_expected,
                            const IRIS_MPL_LIVE_SUBST_CONTROL_INFO* p_actual)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (p_expected->subst_ctrl_status != p_actual->subst_ctrl_status)
    {
        TEST_LOG_ERROR("SUBST_CTRL_STATUS Expected: %d , Actual: %d !!",
                        p_expected->subst_ctrl_status,
                        p_actual->subst_ctrl_status);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    /* TODO: SafeC */
    if (0 != strcmp(p_expected->p_reason_code_str, p_actual->p_reason_code_str))
    {
        TEST_LOG_ERROR("SUBST_CTRL REASON Expected: %s , Actual: %s !!",
                        p_expected->p_reason_code_str,
                        p_actual->p_reason_code_str);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifyServiceStart(
                            const IRIS_MPL_LIVE_SERVICE_START_INFO* p_expected,
                            const IRIS_MPL_LIVE_SERVICE_START_INFO* p_actual)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (p_expected->onid != p_actual->onid)
    {
        TEST_LOG_ERROR("ONID Expected: %u , Actual: %u !!",
                        p_expected->onid, p_actual->onid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->tsid != p_actual->tsid)
    {
        TEST_LOG_ERROR("TSID Expected: %u , Actual: %u !!",
                        p_expected->tsid, p_actual->tsid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->sid != p_actual->sid)
    {
        TEST_LOG_ERROR("SERVICEID Expected: %u , Actual: %u !!",
                        p_expected->sid, p_actual->sid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (!IRIS_SYSTEM_STATUS_IS_OK(IrisImplTest_VerifyServiceInfo(
                                                    &p_expected->serv_info,
                                                    &p_actual->serv_info)
                                    )
                            )
    {
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (!IRIS_SYSTEM_STATUS_IS_OK(IrisImplTest_VerifySubstCtrlInfo(
                                                    &p_expected->subst_ctrl,
                                                    &p_actual->subst_ctrl)
                                    )
                            )
    {
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifyServCompInfo(
                            const IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_expected,
                            const IRIS_MPL_LIVE_SELECTED_COMP_INFO* p_actual)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (p_expected->comp_type != p_actual->comp_type)
    {
        TEST_LOG_ERROR("COMP_TYPE Expected: %u , Actual: %u !!",
                        p_expected->comp_type, p_actual->comp_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->comp_espid != p_actual->comp_espid)
    {
        TEST_LOG_ERROR("COMP_ESPID Expected: %u , Actual: %u !!",
                        p_expected->comp_espid, p_actual->comp_espid);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->pmt_stream_type != p_actual->pmt_stream_type)
    {
        TEST_LOG_ERROR("PMT_STREAM_TYPE Expected: %u , Actual: %u !!",
                        p_expected->pmt_stream_type,
                        p_actual->pmt_stream_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->comp_encoding_type != p_actual->comp_encoding_type)
    {
        TEST_LOG_ERROR("COMP_ENCODING_TYPE Expected: %u , Actual: %u !!",
                        p_expected->comp_encoding_type,
                        p_actual->comp_encoding_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (p_expected->comp_status != p_actual->comp_status)
    {
        TEST_LOG_ERROR("COM_STATUS Expected: %u , Actual: %u !!",
                        p_expected->comp_status, p_actual->comp_status);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (E_IRIS_MPL_COMP_TYPE_VIDEO == p_expected->comp_type)
    {
        if (p_expected->u.video.aspect_ratio != p_actual->u.video.aspect_ratio)
        {
            TEST_LOG_ERROR("ASPECT_RATIO Expected: %u , Actual: %u !!",
                            p_expected->u.video.aspect_ratio,
                            p_actual->u.video.aspect_ratio);
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }

        if (p_expected->u.video.resolution != p_actual->u.video.resolution)
        {
            TEST_LOG_ERROR("RESOLUTION Expected: %u , Actual: %u !!",
                            p_expected->u.video.resolution,
                            p_actual->u.video.resolution);
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifyEventRecvd(
                                    const IRIS_MPL_LIVE_EVENT* p_expected_event)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (false == f_is_event_pending)
    {
        TEST_LOG_ERROR("No EVENT received but expected EVENT_TYPE %d !!!",
                        p_expected_event->event_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
    else if (p_expected_event->event_type != f_last_event_recvd.event_type)
    {
        TEST_LOG_ERROR("EVENT_TYPE Expected: %d , Actual: %d !!!",
                        p_expected_event->event_type,
                        f_last_event_recvd.event_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
    else if (p_expected_event->live_tag != f_last_event_recvd.live_tag)
    {
        TEST_LOG_ERROR("LIVE_TAG Expected: %u , Actual: %u !!!",
                        p_expected_event->live_tag,
                        f_last_event_recvd.live_tag);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        switch (p_expected_event->event_type)
        {
            case E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_START:
                ret_stat = IrisImplTest_VerifyServiceStart(
                                        &p_expected_event->u.service_start,
                                        &f_last_event_recvd.u.service_start);
                break;

            case E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_INFO_UPDATED:
                ret_stat = IrisImplTest_VerifyServiceInfo(
                                        &p_expected_event->u.serv_info_update,
                                        &f_last_event_recvd.u.serv_info_update);
                break;

            case E_IRIS_MPL_LIVE_EVENT_TYPE_SELECTED_COMP_INFO_UPDATED:
                ret_stat = IrisImplTest_VerifyServCompInfo(
                                        &p_expected_event->u.selected_comp_info,
                                        &f_last_event_recvd.u.selected_comp_info);
                break;

            case E_IRIS_MPL_LIVE_EVENT_TYPE_SERVICE_STOP:
                /* Nothing else to verify */
                ret_stat = IRIS_IMPL_STATUS_OK;
                break;

            case E_IRIS_MPL_LIVE_EVENT_TYPE_SUBST_CONTROL_STATUS:
                ret_stat = IrisImplTest_VerifySubstCtrlInfo(
                                        &p_expected_event->u.subst_ctrl,
                                        &f_last_event_recvd.u.subst_ctrl);
                break;

            case E_IRIS_MPL_LIVE_EVENT_TYPE_UNDEF:
            case E_IRIS_MPL_LIVE_EVENT_TYPE_LAST:
            default:
                TEST_LOG_ERROR("UNHANDLED EVENT_TYPE %d !!",
                                p_expected_event->event_type);
                ret_stat = IRIS_IMPL_STATUS_FAILED;
                break;

        }
    }

    f_is_event_pending = false;

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS IrisImplTest_VerifyNoEventRecvd(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (f_is_event_pending)
    {
        TEST_LOG_ERROR("EVENT %d received but NOT expected !!!",
                        f_last_event_recvd.event_type);
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    f_is_event_pending = false;

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS WaitForEventRecvd(
                                   const IRIS_MPL_LIVE_EVENT* p_expected_event)
{
    TEST_EVENT       test_event = {0};
    IRIS_IMPL_STATUS iris_stat;

    if (!IRIS_SYSTEM_STATUS_IS_OK(Test_WaitForEvent(&test_event)))
    {
        iris_stat = IRIS_IMPL_STATUS_FAILED;
    }
    else if (E_TEST_EVENT_TYPE_LIVE_EVENT != test_event.type)
    {
        iris_stat = IRIS_IMPL_STATUS_FAILED;
        TEST_LOG_ERROR("test_event.type: expected %d, actual %d",
                        E_TEST_EVENT_TYPE_LIVE_EVENT, test_event.type);
    }

    iris_stat = IrisImplTest_VerifyEventRecvd(p_expected_event);

    return iris_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_MPL_STATUS Test_TspushHandlerControlLiveInput(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes)
{
    f_tspush_handler_call_count++;
    f_tspush_handler_bytes_processed +=
                (p_live_src_buf->buffer_size + p_live_src_buf->buffer_size_aux);

    if (E_IRIS_MPL_LIVE_INPUT_CTRL_LAST != f_ts_handler_control_input)
    {
        IRIS_IMPL_STATUS op_result = IRIS_IMPL_STATUS_FAILED;
        TEST_EVENT test_event = {0};

        if (IRIS_MPL_STATUS_OK != IRIS_MPL_LIVE_ControlLiveInput(f_live_tag,
                                            E_IRIS_MPL_COMP_TYPE_VIDEO,
                                            f_ts_handler_control_input))
        {
            TEST_LOG_FATAL("IRIS_MPL_LIVE_ControlLiveInput(VIDEO, %d) FAILED",
                            f_ts_handler_control_input);
        }
        else if (IRIS_MPL_STATUS_OK != IRIS_MPL_LIVE_ControlLiveInput(f_live_tag,
                                            E_IRIS_MPL_COMP_TYPE_AUDIO,
                                            f_ts_handler_control_input))
        {
            TEST_LOG_FATAL("IRIS_MPL_LIVE_ControlLiveInput(AUDIO, %d) FAILED",
                            f_ts_handler_control_input);
        }
        else if (IRIS_MPL_STATUS_OK != IRIS_MPL_LIVE_ControlLiveInput(f_live_tag,
                                            E_IRIS_MPL_COMP_TYPE_VIDEO,
                                            E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME))
        {
            TEST_LOG_FATAL("IRIS_MPL_LIVE_ControlLiveInput(VIDEO, RESUME) FAILED");
        }
        else if (IRIS_MPL_STATUS_OK != IRIS_MPL_LIVE_ControlLiveInput(f_live_tag,
                                            E_IRIS_MPL_COMP_TYPE_AUDIO,
                                            E_IRIS_MPL_LIVE_INPUT_CTRL_RESUME))
        {
            TEST_LOG_FATAL("IRIS_MPL_LIVE_ControlLiveInput(AUDIO, RESUME) FAILED");
        }
        else
        {
            op_result = IRIS_IMPL_STATUS_OK;
        }

        test_event.type = E_TEST_EVENT_TYPE_CTRL_INPUT_DONE_IN_TS_HANDLER;
        test_event.u.ctrl_input_in_ts_handler.result = op_result;
        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_test_event_queue,
                                        test_event.type,
                                        &test_event, sizeof(test_event))))
        {
            TEST_LOG_FATAL("SYSTEMITC_API_PostEvent(CTRL_INPUT_DONE_IN_TS_HANDLER) FAILED");
        }

        f_ts_handler_control_input = E_IRIS_MPL_LIVE_INPUT_CTRL_LAST;
    }

    *p_injected_bytes = 0u;

    return IRIS_MPL_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_CheckControlInputInTsHandler(
                                    E_IRIS_MPL_LIVE_INPUT_CTRL req_input_ctrl,
                                    IRIS_IMPL_STATUS expected_result)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    TEST_EVENT test_event = {0};

    f_ts_handler_control_input = req_input_ctrl;

    if (!IRIS_SYSTEM_STATUS_IS_OK(Test_WaitForEvent(&test_event)))
    {
        TEST_LOG_ERROR("Test_WaitForEvent(RESET_DONE_IN_TS_HANDLER) FAILED");
    }
    else if (E_TEST_EVENT_TYPE_CTRL_INPUT_DONE_IN_TS_HANDLER != test_event.type)
    {
        TEST_LOG_ERROR("test_event.type: expected %d, actual %d",
                        E_TEST_EVENT_TYPE_CTRL_INPUT_DONE_IN_TS_HANDLER,
                        test_event.type);
    }
    else if (expected_result != test_event.u.ctrl_input_in_ts_handler.result)
    {
        TEST_LOG_ERROR("ctrl_input_in_ts_handler.result: expected 0x%08X, actual 0x%08X",
                        expected_result,
                        test_event.u.ctrl_input_in_ts_handler.result);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static int32_t GetTestEventTimeout(void)
{
    if (TEST_IsDebuggerAttached())
    {
        return SYSTEMITC_API_PEND_FOREVER;
    }
    else
    {
        return TEST_EVENT_WAIT_TIMEOUT_MS;
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_WaitForEvent(TEST_EVENT *p_test_event)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS sys_stat;
    uintptr_t event_type;
    size_t payload_size = sizeof(TEST_EVENT);

    sys_stat = SYSTEMITC_API_PendEvent(&f_test_event_queue, GetTestEventTimeout());
    if (SYSTEM_STATUS_IS_OK(sys_stat))
    {
        sys_stat = SYSTEMITC_API_ReadEvent(&f_test_event_queue, &event_type,
                                    (void*) p_test_event, &payload_size);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            TEST_LOG_WARN("SYSTEMITC_API_ReadEvent failed with status 0x%X", sys_stat);
        }
        else
        {
            ret_stat = IRIS_IMPL_STATUS_OK;
        }
    }
    else
    {
        TEST_LOG_WARN("SYSTEMITC_API_PendEvent failed with status 0x%X", sys_stat);
    }

    return ret_stat;
}

/* EOF */

static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void)
{
    f_nit_update = TRUE;
    (void) OSSemPost(f_sync_sem);
    TEST_LOG_INFO("NIT Update available callback called");
}

static void IRIS_TriggerValidD1andWait(void)
{
    UBYTE os_err = 0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(TRUE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    OSSemPend(f_sync_sem, OS_NO_TIMEOUT, &os_err);


    CU_ASSERT_EQUAL(f_nit_update, TRUE);
}

static void IRIS_DisableD1(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    ReterieveD1Descriptor(FALSE);
    f_nit_update = FALSE;

    IRIS_MPL_DATA_UnRegister_NIT_UpdateListener();
}


/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_test.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*Added this define to Enable PMON and SMON Debug verification code.
  By default this define is disabled because everytime no need to verify the PMON and SMON prints
  Uncomment the define whenever the verification is required*/
#if 0
#define ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION
#endif

#define ASM_TEST_WAIT_TIME              (30U)

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SYSTEMUTIL_CTX_Context           AsmTestContext;
static SYSTEMUTIL_THR_Thread_t          AsmTestThreadID     = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE              AsmTestThreadQueue;
static MEMMAN_API_MemoryPoolHandle*     AsmTestMempoolHandle= NULL;

static uint32_t                         serviceKey          =   1U;
static SYSTEMLOCATOR_Handle             srcLocator          =   SYSTEMLOCATOR_NULL_HANDLE;
static SYSTEMLOCATOR_Handle             destLocator         =   SYSTEMLOCATOR_NULL_HANDLE;
static ASM_COMMON_SESSION_HANDLE        asmSessionHandle    =   ASM_COMMON_SESSION_HANDLE_INVALID;
static ASM_TYPES_SESSION_PBAG_HANDLE    asmSessionPBag      =   ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
static ASM_TYPES_SESSION_TYPE           asmSessionType      =   E_ASM_TYPES_SESSION_TYPE_LIVE;
static MCM_MEDIACONN_HANDLE             hMediaConnection    =   (uint32_t)0x123;
static ASMLIB_SUBSCRIPTION_STATUS       AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED;
static bool                             AsmSessionDestroyCallbackReceived = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void*            AsmTestMalloc(uint32_t size);
static void*            AsmTestThread(void* args);
static int              AsmTestPrintMsg(char *msg);
static int              AsmTestPrintError(char *msg);
static void             AsmTestInitDevicemanSessionPlaylist();
static void             AsmTestFunctionality();
static SYSTEM_STATUS    AsmTestMemoryPoolCreate();
static SYSTEM_STATUS    AsmTestFree(void *ptr);
static SYSTEM_STATUS    AsmTestInitRequest();
static SYSTEM_STATUS    AsmTestRunRequest();
static SYSTEM_STATUS    AsmTestShutdownRequest();
static SYSTEM_STATUS    AsmTestHandleSessionState(ASM_TEST_SESSION asmSessionState);
static SYSTEM_STATUS    AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN asmDevicemanState);
static SYSTEM_STATUS    AsmTestSessionCreateVrmPleSession();
static SYSTEM_STATUS    AsmTestCreateLocators();
static SYSTEM_STATUS    AsmTestMSOCreateSCI();
static SYSTEM_STATUS    ASM_TEST_WaitforDestroyCallback();
static void             ASM_TEST_SessionDestroyCallback(ASM_COMMON_SESSION_HANDLE hSession,
                                                        SYSTEM_STATUS nStatus,
                                                        void* pUserData);

#ifdef ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION
static void             ASM_Test_Verify_PMON_Debugs(void);
static void             ASM_Test_Verify_SMON_Debugs(void);
#endif /*ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void* AsmTestMalloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(AsmTestMempoolHandle,size);
}

static SYSTEM_STATUS AsmTestFree(void *ptr)
{
    return MEMMAN_API_FreeStaticP(AsmTestMempoolHandle,ptr);
}

static int AsmTestPrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("AsmPrintMsg");
    ASM_LOG_LOW_REPORT_1("%s", msg);
    return 0;
}

static int AsmTestPrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("AsmPrintError");
    ASM_LOG_ERROR_1("%s", msg);
    return 0;
}

static SYSTEM_STATUS AsmTestMemoryPoolCreate()
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestMemoryPoolCreate");
    ASM_LOG_FN_ENTRY();

    /* create memory pool */
    status = MEMMAN_API_MemoryPoolCreateP(&AsmTestMempoolHandle,
                                        ASM_TEST_POOL_NAME,
                                        0U,                         /* flags, reserved for future use */
                                        NULL,                       /* use the default memory space */
                                        ASM_TEST_POOL_MAX_SIZE,
                                        ASM_TEST_POOL_GROW_SIZE,
                                        MEMMAN_API_MEMORY_POOL_NO_LIMIT);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_LOW_REPORT_4("created memory pool for [%s] flags: 0x%x, initialSize: %d, chunkSize: %d",
                              ASM_TEST_POOL_NAME,
                              0U,
                              ASM_TEST_POOL_MAX_SIZE,
                              ASM_TEST_POOL_GROW_SIZE);
        status = ASM_COMMON_STATUS_OK;
    }
    else
    {
        ASM_LOG_ERROR_0("Fail to create memory pool for ASM TEST");
        status = ASM_COMMON_STATUS_FAILURE;
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION
/*
** Test function to verify the PMON debug prints
** return void
*/
static void ASM_Test_Verify_PMON_Debugs(void)
{
    xint64_t number = i64zero;
    DIAG_DECLARE_FUNCTION("ASM_Test_Verify_PMON_Debugs");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("Verify ASM PMON Debug Prints..");

    /*Total Number of PMON Debugs in ASM = 23 (3 duplicates)
      see ASM_LOG_MIL_DYNAMIC_SPLICE_INDEX
          ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE
          ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO in asm_debug.h)
      Call all PMONs and make sure all prints are coming in the Logs*/
    ASM_LOG_MIL_DYNAMIC_READ_SPLICE_INFO_UPDATE(1);
    ASM_LOG_MIL_DYNAMIC_SCTE_SPLICE_MSG(1,1);
    ASM_LOG_MIL_DYNAMIC_SCTE35_RULE(1,1,1);
    ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_START(1);
    ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_STOP(1);
    ASM_LOG_MIL_DYNAMIC_ENABLED();
    ASM_LOG_MIL_DYNAMIC_DISABLED();
    ASM_LOG_MIL_DYNAMIC_START_LOOKAHEAD_MODE(1);
    ASM_LOG_MIL_DYNAMIC_STOP_LOOKAHEAD_MODE(1);
    ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_START(1);
    ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_STOP(1);
    ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_START(1);
    ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_STOP(1);
    ASM_LOG_MIL_DYNAMIC_RB_SUBST_SESSION_START(1);
    ASM_LOG_MIL_DYNAMIC_RB_SUBST_SESSION_STOP(1);
    ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_START(1);
    ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_STOP(1);
    ASM_LOG_MIL_DYNAMIC_SPLICE_INDEX(1,number,number);
    ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO(1,number,number);
    ASM_LOG_MIL_DYNAMIC_SUBST_ITEM_EVENT(1,1,1,1,ASM_LOG_PMON_DYNAMIC_SUBST_ITEM_START_DISPLAY,number,1);
}

/*
** Test function to verify the SMON debug prints
** return void
*/
static void ASM_Test_Verify_SMON_Debugs(void)
{
    DIAG_DECLARE_FUNCTION("ASM_Test_Verify_SMON_Debugs");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("Verify ASM SMON Debug Prints..");

    /*Total Number of SMON Debugs in ASM = 01 (see asm_debug.h)
      Call all SMONs and make sure all the prints are coming in the Logs*/
    ASM_LOG_MIL_DYNAMIC_SPLICEPOINT_TOOLATE(1,1,1);
}
#endif /*ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION*/

static void* AsmTestThread(void* args)
{
    uint32_t        payload [(SYSTEMITC_API_MAX_PAYLOAD_SIZE/sizeof(uint32_t)) + 1u];
    SYSTEM_STATUS   status = ASM_COMMON_STATUS_FAILURE;
    uint32_t        event;
    uint32_t        payload_size;
    bool            loop = true;

    DIAG_DECLARE_FUNCTION("AsmTestThread");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("Start running ASM Test Thread...");

    while(loop)
    {
    /* wait for event */
    status = SYSTEMITC_API_PendEvent(&AsmTestThreadQueue, SYSTEMITC_API_PEND_FOREVER);

    if (status == SYSTEMITC_OK)
    {
      /* read event */
      payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
      status = SYSTEMITC_API_ReadEvent(&AsmTestThreadQueue, &event, &payload[0], &payload_size);
      if (status == SYSTEMITC_OK)
      {
        switch(event)
        {
          case E_ASM_TEST_MSG_CLASS_ACTION_INIT:
            ASM_LOG_LOW_REPORT_0("Start Initializing ASM Deviceman, Session, Playlist..");
            AsmTestInitDevicemanSessionPlaylist();
            ASM_LOG_LOW_REPORT_0("End Initializing ASM Deviceman, Session, Playlist..");
          break;

          case E_ASM_TEST_MSG_CLASS_ACTION_RUN:
            ASM_LOG_LOW_REPORT_0("Start Testing ASM Functionality..");
            AsmTestFunctionality();
            ASM_LOG_LOW_REPORT_0("End Testing ASM Functionality..");
#ifdef ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION
            ASM_Test_Verify_PMON_Debugs();
            ASM_Test_Verify_SMON_Debugs();
#endif /*ENABLE_ASM_TEST_PMON_SMON_DEBUG_VERIFICATION*/
            break;

          case E_ASM_TEST_MSG_CLASS_ACTION_SHUTDOWN:
            loop = false;
            break;

          default:
            ASM_LOG_ERROR_1("Unknown ASM Test event %d",event);
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
          ASM_LOG_ERROR_1("Status is 0x%x", status);
        }
      }
      else
      {
        ASM_LOG_ERROR_1("ReadEvent failed 0x%x", status);
      }
    }
    }

    SYSTEMUTIL_THR_Exit(NULL);
    return (NULL);
}

static SYSTEM_STATUS AsmTestInitRequest(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    ASM_TEST_MSG  msg;

    DIAG_DECLARE_FUNCTION("AsmTestInitRequest");
    ASM_LOG_FN_ENTRY();

    status = MEMMAN_API_Init();
    ASM_ERR_OK_GO(status);

    status = AsmTestMemoryPoolCreate();
    ASM_ERR_OK_GO(status);

    status = SYSTEMITC_API_Init();
    ASM_ERR_OK_GO(status);

    status = SYSTEMUTIL_THR_Init();
    ASM_ERR_OK_GO(status);

    /*create context*/
    status = SYSTEMUTIL_CTX_ContextCreate(&AsmTestContext, AsmTestMalloc, AsmTestFree, AsmTestPrintMsg, AsmTestPrintError);
    ASM_ERR_OK_GO(status);

    /*create event queue*/
    status = SYSTEMITC_API_CreateEventQueue(&AsmTestThreadQueue);
    ASM_ERR_OK_GO(status);

    /*Set stack size and Priority in the thread context*/
    status = SYSTEMUTIL_THR_SetStackSize(&AsmTestThreadID, ASM_TEST_THREAD_STACKSIZE);
    ASM_ERR_OK_GO(status);

    /*Set stack size and Priority in the thread context*/
    status = SYSTEMUTIL_THR_SetPriority(&AsmTestThreadID, ASM_TEST_THREAD_PRIORITY);
    ASM_ERR_OK_GO(status);

    status = SYSTEMUTIL_THR_SetDetachState(&AsmTestThreadID, SYSTEMUTIL_THR_STATE_JOINABLE);
    ASM_ERR_OK_GO(status);

    /*create Thread*/
    status = SYSTEMUTIL_THR_Create(&AsmTestThreadID, ASM_TEST_THREAD_NAME, AsmTestThread, NULL, AsmTestContext);
    ASM_ERR_OK_GO(status);

    /*Post Init Request to ASM Test Thread*/
    ASM_LOG_LOW_REPORT_0("Post Init Request to ASM Test Thread");

    msg.msg_class = E_ASM_TEST_MSG_CLASS_ACTION_INIT;
    status = SYSTEMITC_API_PostEvent(&AsmTestThreadQueue, (uint32_t)msg.msg_class, &msg, (uint32_t)sizeof(ASM_TEST_MSG));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestRunRequest()
{
    SYSTEM_STATUS   status  = ASM_COMMON_STATUS_OK;
    ASM_TEST_MSG    msg;

    DIAG_DECLARE_FUNCTION("AsmTestRunRequest");
    ASM_LOG_FN_ENTRY();

    /*Post RUN Request to ASM Test Thread*/
    ASM_LOG_LOW_REPORT_0("Post RUN Request to ASM Test Thread");

    msg.msg_class = E_ASM_TEST_MSG_CLASS_ACTION_RUN;
    status = SYSTEMITC_API_PostEvent(&AsmTestThreadQueue, (uint32_t)msg.msg_class, &msg, (uint32_t)sizeof(ASM_TEST_MSG));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestShutdownRequest()
{
    SYSTEM_STATUS   status  = ASM_COMMON_STATUS_OK;
    ASM_TEST_MSG    msg;

    DIAG_DECLARE_FUNCTION("AsmTestShutdownRequest");
    ASM_LOG_FN_ENTRY();

    /*Post Shutdown Request to ASM Test Thread*/
    ASM_LOG_LOW_REPORT_0("Post Shutdown Request to ASM Test Thread");

    msg.msg_class = E_ASM_TEST_MSG_CLASS_ACTION_SHUTDOWN;
    status = SYSTEMITC_API_PostEvent(&AsmTestThreadQueue, (uint32_t)msg.msg_class, &msg, (uint32_t)sizeof(ASM_TEST_MSG));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestMSOCreateSCI(SYSTEMOBJECT_TYPE objectType, SYSTEMOBJECT_HANDLE *liveSciHandle)
{
    SYSTEM_STATUS           status          =   ASM_COMMON_STATUS_FAILURE;
    SYSTEM_STATUS           temp_status     =   ASM_COMMON_STATUS_OK;
    SYSTEMOBJECT_HANDLE     esiMsoHandle    =   SYSTEMOBJECT_HANDLE_INVALID;
    uint32_t                esiObjectIndex  =   0U;
    uint32_t                pidProp[3]      =   {SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
                                                 SYSTEMOBJECT_ESI_PROPID_I_SPLICE_INSERT_PID,
                                                 SYSTEMOBJECT_ESI_PROPID_I_RULES_PID};
    uint32_t                pidValue[3]     =   {ASM_TEST_MPEG_2_VIDEO_PID,
                                                 ASM_TEST_SCTE35_SPLICE_PID,
                                                 ASM_TEST_SCTE35_RULES_PID};
    uint32_t                streamType[3]   =   {SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO,
                                                 SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO,
                                                 SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES};

    DIAG_DECLARE_FUNCTION("AsmTestMSOCreateSCI");
    ASM_LOG_FN_ENTRY();

    /*Create an SCI Object*/
    ASM_LOG_LOW_REPORT_0("Create an SCI Object...");
    if(SYSTEMOBJECT_Create(objectType, liveSciHandle) != SYSTEMOBJECT_STATUS_OK)
    {
        ASM_LOG_ERROR_0("Failed create an SCI Object");
    }/*Set Service Components as Available*/
    else if(SYSTEMOBJECT_SetInteger(*liveSciHandle,
                                    SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS,
                                    SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE) != SYSTEMOBJECT_STATUS_OK)
    {
        ASM_LOG_ERROR_1("Set Service Components as Available in 0x%x handle",*liveSciHandle);
    }
    else
    {
        ASM_LOG_LOW_REPORT_1("SCI Object is created successfully handle=0x%x",*liveSciHandle);

        /*Create 3 ESI Objects and add them as a child to main SCI Object.
                  #1 ESI is for SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO
                  #2 ESI is for SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO
                  #3 ESI is for SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES*/
        for(esiObjectIndex = 0U; esiObjectIndex < ASM_TEST_MAX_ESI_OBJECTS; esiObjectIndex++)
        {
            esiMsoHandle = SYSTEMOBJECT_HANDLE_INVALID;
            ASM_LOG_LOW_REPORT_2("Create ESI Object for Stream Type = 0x%x, PID Value = 0x%x",streamType[esiObjectIndex],pidValue[esiObjectIndex]);

            /*====Create ESI Object====*/
            if(SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI, &esiMsoHandle) != SYSTEMOBJECT_STATUS_OK)
            {
                ASM_LOG_ERROR_1("Failed create an ESI Object for esiObjectIndex = %d",esiObjectIndex);
            } /*Set Stream type in ESI Object*/
            else if(SYSTEMOBJECT_SetInteger(esiMsoHandle,
                                            SYSTEMOBJECT_ESI_PROPID_I_TYPE,
                                            streamType[esiObjectIndex]) != SYSTEMOBJECT_STATUS_OK)
            {
                ASM_LOG_ERROR_2("Failed to set SYSTEMOBJECT_ESI_PROPID_I_TYPE for index = %d and type = 0x%x",esiObjectIndex,streamType[esiObjectIndex]);
            } /*Set PID Value in ESI Object*/
            else if(SYSTEMOBJECT_SetInteger(esiMsoHandle,
                                            pidProp[esiObjectIndex],
                                            pidValue[esiObjectIndex]) != SYSTEMOBJECT_STATUS_OK)
            {
                ASM_LOG_ERROR_2("Failed to set pidProp[%d] - Value = 0x%x",esiObjectIndex,pidValue[esiObjectIndex]);
            }
            else if((*liveSciHandle == SYSTEMOBJECT_HANDLE_INVALID) && (esiMsoHandle == SYSTEMOBJECT_HANDLE_INVALID))
            {
                ASM_LOG_ERROR_3("Objects are Invalid SCI = 0x%x, ESI = 0x%x -- Index = %d",*liveSciHandle,esiMsoHandle,esiObjectIndex);
            }
            else
            {
                /*Add ESI as a child to the Main SCI Object*/
                if(SYSTEMOBJECT_AddChild(*liveSciHandle,esiMsoHandle) != SYSTEMOBJECT_STATUS_OK)
                {
                    ASM_LOG_ERROR_3("Failed to add child for index = %d, ESI = 0x%x, SCI = 0x%x",esiObjectIndex, esiMsoHandle, *liveSciHandle);

                    /*Delete the ESI Object*/
                    if(SYSTEMOBJECT_Delete(esiMsoHandle) != SYSTEMOBJECT_HANDLE_INVALID)
                    {
                        ASM_LOG_ERROR_2("Failed to delete ESI Object index = %d, ESI = 0x%x",esiObjectIndex, esiMsoHandle);
                    }
                }
                else
                {
                    ASM_LOG_LOW_REPORT_3("Successfully Added the ESI Child object(0x%x) to SCI Object(0x%x) for index = %d",esiMsoHandle,
                                                                                                                            *liveSciHandle,
                                                                                                                            esiObjectIndex);
                    status = ASM_COMMON_STATUS_OK;
                }
            }
        }
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestCreateLocators()
{
    SYSTEM_STATUS status    =   ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestCreateLocators");
    ASM_LOG_FN_ENTRY();

    /*Create Source Locator*/
    ASM_LOG_LOW_REPORT_0("Create Source Locator...");
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_XSI,SYSTEMLOCATOR_TYPE_SERVICE,&srcLocator))
    {
        ASM_LOG_ERROR_0("Failed create service locator!!");
        status = ASM_COMMON_STATUS_FAILURE;
    }
    else
    {
        /*Set Service Key Property*/
        ASM_LOG_LOW_REPORT_2("Set Service Key=%d for locator=0x%x",serviceKey,srcLocator);
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(srcLocator,SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,serviceKey))
        {
            ASM_LOG_ERROR_2("Failed to set service key=%d for locator=0x%x",serviceKey,srcLocator);
            status = ASM_COMMON_STATUS_FAILURE;
        }
    }

    /*Create Destination Locator*/
    ASM_LOG_LOW_REPORT_0("Create Source Locator...");
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION,&destLocator))
    {
        ASM_LOG_ERROR_0("Failed create service locator!!");
        status = ASM_COMMON_STATUS_FAILURE;
    }
    else
    {
        ASM_LOG_LOW_REPORT_0("Destination Locator created...");
    }

    ASM_LOG_LOW_REPORT_2("Source Locator = 0x%x, Destination Locator = 0x%x",srcLocator,destLocator);

    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestSessionCreateVrmPleSession()
{
    SYSTEM_STATUS       status              =   ASM_COMMON_STATUS_OK;
    SYSTEMOBJECT_HANDLE initialSciHandle    =   SYSTEMOBJECT_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("AsmTestSessionCreateVrmPleSession");
    ASM_LOG_FN_ENTRY();

    /*create asm session pbag*/
    ASM_LOG_LOW_REPORT_0("Create ASM session Pbag....");
    status = ASM_SESSION_PBagCreate(&asmSessionPBag);
    ASM_ERR_OK_GO(status);
    ASM_LOG_LOW_REPORT_1("ASM session Pbag Handle = 0x%x",asmSessionPBag);

    /*set asm session type as Live in pbag*/
    ASM_LOG_LOW_REPORT_2("Set Asm session type in Pbag: Pbag Handle = 0x%x, session Type = %d",asmSessionPBag,asmSessionType);
    status = ASM_SESSION_PBagSetSessionType(asmSessionPBag, asmSessionType);
    ASM_ERR_OK_GO(status);

    /*Create Service Locator*/
    status = AsmTestCreateLocators();
    ASM_ERR_OK_GO(status);

    /*source locator is the service locator for live, vfile locator for playback/rb playback*/
    ASM_LOG_LOW_REPORT_2("Set Service locator in Pbag: Pbag Handle = 0x%x, source_locator = 0x%x",asmSessionPBag,srcLocator);
    status = ASM_SESSION_PBagSetSource(asmSessionPBag, srcLocator);
    ASM_ERR_OK_GO(status);

    /* Only required for LIVE sessions when their Live Job did not initially create a live session */
    if((E_ASM_TYPES_SESSION_TYPE_LIVE == asmSessionType) && (SYSTEMOBJECT_HANDLE_INVALID != initialSciHandle))
    {
        ASM_LOG_LOW_REPORT_2("Set SCI Object in Pbag: Pbag Handle = 0x%x, SCI Object Handle = 0x%x",asmSessionPBag,initialSciHandle);
        status = ASM_SESSION_PBagSetSCISystemObject(asmSessionPBag, initialSciHandle);
        ASM_ERR_OK_GO(status);
    }

    /*create ASM session */
    ASM_LOG_LOW_REPORT_0("Create ASM session....");
    status = ASM_SESSION_Create(asmSessionPBag, &asmSessionHandle);
    ASM_ERR_OK_GO(status);
    ASM_LOG_LOW_REPORT_2("ASM session Created: Pbag Handle = 0x%x, ASM Session Handle = 0x%x",asmSessionPBag,asmSessionHandle);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static void ASM_TEST_SessionDestroyCallback(ASM_COMMON_SESSION_HANDLE hSession,
                                            SYSTEM_STATUS nStatus,
                                            void* pUserData)
{
    DIAG_DECLARE_FUNCTION("ASM_TEST_SessionDestroyCallback");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("ASM Session Destroy callback is received...");
    AsmSessionDestroyCallbackReceived = true;

    ASM_LOG_FN_EXIT(ASM_COMMON_STATUS_OK);
}

static SYSTEM_STATUS ASM_TEST_WaitforDestroyCallback()
{
    SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_TEST_WaitforDestroyCallback");
    ASM_LOG_FN_ENTRY();

    /*Wait only if callback is not received yet*/
    if(AsmSessionDestroyCallbackReceived == false)
    {
        ASM_LOG_LOW_REPORT_1("Waiting for %d sec to receive ASM_TEST_SessionDestroyCallback..",ASM_TEST_WAIT_TIME);
        sleep(ASM_TEST_WAIT_TIME);

        if(AsmSessionDestroyCallbackReceived)
        {
            ASM_LOG_LOW_REPORT_0("Session Destroy callback is received...!");
        }
        else
        {
            ASM_LOG_ERROR_0("Timeout in receiving Session Destroy Callback..!");
            status = ASM_COMMON_STATUS_FAILURE;
        }
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN asmDevicemanState)
{
    SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestHandleDevicemanState");
    ASM_LOG_FN_ENTRY();

    switch(asmDevicemanState)
    {
        /*Initialize Deviceman*/
        case ASM_TEST_DEVICEMAN_INIT:
            ASM_LOG_LOW_REPORT_0("Start Initialize Deviceman....");
            status = ASM_DEVICEMAN_Init();
            ASM_ERR_OK_GO(status);

            ASM_LOG_LOW_REPORT_0("Register MSO Listener....");
            status = ASM_DEVICEMAN_RegisterListenerMso(NULL);
            ASM_ERR_OK_GO(status);

            ASM_LOG_LOW_REPORT_0("Register Activity Response Listener....");
            status = ASM_DEVICEMAN_RegisterActivityResponseListener(NULL);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Initialize Deviceman is success");
            break;

        /*Open Deviceman*/
        case ASM_TEST_DEVICEMAN_OPEN:
            ASM_LOG_LOW_REPORT_0("Start Open ASM Deviceman....");
            uint32_t xconnLive;
            xconnLive = XCGetLiveXconnectionValue();

            hMediaConnection = xconnLive;
            status = ASM_DEVICEMAN_Open(hMediaConnection,
                                        MCM_MEDIACONN_HANDLE_INVALID,
                                        MCM_MEDIACONN_TYPE_LIVEVIEWING,
                                        srcLocator,
                                        destLocator);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Open ASM Deviceman is success");
            break;

        /*Prepare Deviceman*/
        case ASM_TEST_DEVICEMAN_PREPARE:
            ASM_LOG_LOW_REPORT_0("Start Prepare ASM Deviceman....");
            status = ASM_DEVICEMAN_Prepare(hMediaConnection,
                                           ASM_DEVICEMAN_ActivityPrepareASM);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Prepare ASM Deviceman is success");
            break;

        /*Run Deviceman*/
        case ASM_TEST_DEVICEMAN_RUN:
            ASM_LOG_LOW_REPORT_0("Start Run ASM Deviceman....");
            status = ASM_DEVICEMAN_Run(hMediaConnection);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Run ASM Deviceman is success");
            break;

        default:
            ASM_LOG_ERROR_1("%d deviceman state is Not supported...!!!!",asmDevicemanState);
            status = ASM_COMMON_STATUS_NOT_SUPPORTED;
            break;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsmTestHandleSessionState(ASM_TEST_SESSION asmSessionState)
{
    SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestHandleDevicemanState");
    ASM_LOG_FN_ENTRY();

    switch(asmSessionState)
    {
        /*Initialize ASM Session*/
        case ASM_TEST_SESSION_INIT:
            ASM_LOG_LOW_REPORT_0("Start Initializing ASM Session....");
            status = ASM_SESSION_Init();
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Initializing ASM Session is success");
            break;

        /*Create ASM Session*/
        case ASM_TEST_SESSION_CREATE:
            ASM_LOG_LOW_REPORT_0("Start Creating ASM Session....");
            status = AsmTestSessionCreateVrmPleSession();
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Create ASM Session is success");
            break;

        /*Resume ASM Session*/
        case ASM_TEST_SESSION_RESUME:
            ASM_LOG_LOW_REPORT_1("Start Resume ASM session, handle = 0x%x",asmSessionHandle);
            status = ASM_SESSION_Resume(asmSessionHandle);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Resume ASM Session is success");
            break;

        /*Attach ASM Session*/
        case ASM_TEST_SESSION_ATTACH:
            ASM_LOG_LOW_REPORT_0("Start Attach ASM Session....");
            status = ASM_SESSION_Attach(asmSessionHandle, hMediaConnection);
            ASM_ERR_OK_GO(status);
            ASM_LOG_LOW_REPORT_0("Attach ASM Session is success");
            break;

        /*Destroy ASM Session*/
        case ASM_TEST_SESSION_DESTROY:
            ASM_LOG_LOW_REPORT_0("Start Destroy ASM Session....");
            status = ASM_SESSION_Destroy(asmSessionHandle, ASM_TEST_SessionDestroyCallback, NULL);
            ASM_ERR_OK_GO(status);
            break;

        default:
            ASM_LOG_ERROR_1("%d Session state is Not supported...!!!!",asmSessionState);
            status = ASM_COMMON_STATUS_NOT_SUPPORTED;
            break;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

static void AsmTestInitDevicemanSessionPlaylist()
{
    SYSTEM_STATUS status=ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestInitDevicemanSessionPlaylist");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_0("Initialize ASM Deviceman....");
    status = AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN_INIT);
    ASM_ERR_OK_GO(status);

    ASM_LOG_LOW_REPORT_0("Initialize ASM Session....");
    status = AsmTestHandleSessionState(ASM_TEST_SESSION_INIT);
    ASM_ERR_OK_GO(status);

    ASM_LOG_LOW_REPORT_0("Initialize ASM Playlist....");
    status = ASM_PLAYLIST_Init();
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return;
}

static void AsmTestFunctionality()
{
    SYSTEM_STATUS       status          =   ASM_COMMON_STATUS_OK;
    SYSTEMOBJECT_HANDLE liveSciHandle   =   SYSTEMOBJECT_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("AsmTestFunctionality");
    ASM_LOG_FN_ENTRY();

    /*Create ASM Session*/
    ASM_LOG_LOW_REPORT_0("Create ASM Session....");
    status = AsmTestHandleSessionState(ASM_TEST_SESSION_CREATE);
    ASM_ERR_OK_GO(status);

    /*Resume ASM Session*/
    ASM_LOG_LOW_REPORT_0("Resume ASM Session....");
    status = AsmTestHandleSessionState(ASM_TEST_SESSION_RESUME);
    ASM_ERR_OK_GO(status);

    /*Open ASM Deviceman*/
    ASM_LOG_LOW_REPORT_0("Open ASM Deviceman..");
    status = AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN_OPEN);
    ASM_ERR_OK_GO(status);

    /*Attach ASM Session*/
    ASM_LOG_LOW_REPORT_0("Attach ASM Session....");
    status = AsmTestHandleSessionState(ASM_TEST_SESSION_ATTACH);
    ASM_ERR_OK_GO(status);

    /*Create MSO for SCI Object type*/
    ASM_LOG_LOW_REPORT_0("Create MSO for SCI Object type....");
    status = AsmTestMSOCreateSCI(SYSTEMOBJECT_TYPE_SCI,&liveSciHandle);
    ASM_ERR_OK_GO(status);

    /*Update Media Selection Object*/
    ASM_LOG_LOW_REPORT_0("Update Media Selection Object....");
    status = ASM_DEVICEMAN_UpdateMediaSelectionObject(hMediaConnection, liveSciHandle);
    ASM_ERR_OK_GO(status);

    /*Update Live Session SCI*/
    ASM_LOG_LOW_REPORT_0("Update Live Session SCI....");
    status = ASM_SESSION_UpdateLiveSessionSCI(asmSessionHandle, liveSciHandle);
    ASM_ERR_OK_GO(status);

    /*Prepare ASM Deviceman*/
    ASM_LOG_LOW_REPORT_0("Prepare ASM Deviceman..");
    status = AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN_PREPARE);
    ASM_ERR_OK_GO(status);

    /*Run ASM Deviceman*/
    ASM_LOG_LOW_REPORT_0("Run ASM Deviceman..");
    status = AsmTestHandleDevicemanState(ASM_TEST_DEVICEMAN_RUN);
    ASM_ERR_OK_GO(status);

    /*Send Callback to process RULE data after 20 seconds*/
    sleep(20U);
    ASM_LOG_LOW_REPORT_0("Send Rules Event from ASM Test Thread...");
    ASM_TEST_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_TEST_SFM_SECTION_RULE_REQUEST_HANDLE);

    /*Send Callback to process SPLICE data after 4 seconds*/
    sleep(4U);
    ASM_LOG_LOW_REPORT_0("Send Splice Event from ASM Test Thread...");
    ASM_TEST_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_TEST_SFM_SECTION_SPLICE_REQUEST_HANDLE);

    /*Destroy ASM Session*/
    ASM_LOG_LOW_REPORT_0("Destroy ASM Session....");
    status = AsmTestHandleSessionState(ASM_TEST_SESSION_DESTROY);
    ASM_ERR_OK_GO(status);

    /*Wait for ASM Session Destroy callback*/
    status = ASM_TEST_WaitforDestroyCallback();
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return;
}

SYSTEM_STATUS ASM_TEST_SFM_API_MPEG_DeleteSection(void)
{
    return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS ASM_TEST_SFM_API_MPEG_GetSection(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
                                               uint32_t *section_length,
                                               uint8_t **section_data)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t      index  = 0U;

    DIAG_DECLARE_FUNCTION("ASM_TEST_SFM_API_MPEG_GetSection");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_1("Received Request type : %d",hSectionRequest);

    switch((uint32_t)hSectionRequest)
    {
        case ASM_TEST_SFM_SECTION_RULE_REQUEST_HANDLE:
            *section_length = ASM_TEST_SFM_RULE_SECTION_LENGTH;
            *section_data = AsmTestRuleSectionData;
            ASM_LOG_LOW_REPORT_2("RULE SECTION DATA : hSectionRequest=%d, nSectionLength=%d", hSectionRequest, *section_length);
            break;

        case ASM_TEST_SFM_SECTION_SPLICE_REQUEST_HANDLE:
            *section_length = ASM_TEST_SFM_SPLICE_SECTION_LENGTH;
            *section_data = AsmTestSpliceSectionData;
            ASM_LOG_LOW_REPORT_2("SPLICE SECTION DATA : hSectionRequest=%d, nSectionLength=%d", hSectionRequest, *section_length);
            break;

        default:
            ASM_LOG_ERROR_1("Unknown hSectionRequest=%d",hSectionRequest);
            status = ASM_COMMON_STATUS_FAILURE;
            break;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}

MCM_MEDIACONN_HANDLE ASM_TEST_Get_MediaConnection(void)
{
    return hMediaConnection;
}

SYSTEM_STATUS ASM_TEST_Request(ASM_TEST_REQUEST action)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_TEST_Request");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_1("Start ASM_TEST_Request for Request type : %d",action);

    switch(action)
    {
        case ASM_TEST_REQUEST_INIT:
            status = AsmTestInitRequest();
            ASM_ERR_OK_GO(status);
            break;

        case ASM_TEST_REQUEST_RUN:
            status = AsmTestRunRequest();
            ASM_ERR_OK_GO(status);
            break;

        case ASM_TEST_REQUEST_SHUTDOWN:
            status = AsmTestShutdownRequest();
            ASM_ERR_OK_GO(status);
            break;

        default:
            ASM_LOG_ERROR_1("Unknown ASM Test Request = %d",action);
            break;
    }

ASM_EXIT_POINT
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_0("ASM_TEST_Request Failed..!");
        status = ASM_COMMON_STATUS_FAILURE;
    }
    else
    {
        ASM_LOG_LOW_REPORT_0("ASM_TEST_Request success....");
        status = ASM_COMMON_STATUS_OK;
    }
    ASM_LOG_FN_EXIT(status);
    return status;
}


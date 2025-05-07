
#ifdef __cplusplus

extern "C" {

#endif

#ifndef __MHC_TEST_INTERNAL_H__
#define __MHC_TEST_INTERNAL_H__


#include "apimhc.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "CUError.h"
#include "type.h"
#include "diag_log.h"
#include "mhc_internal.h"
#include "mhc_mock_pmt.h"

/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/

#define MHC_MAX_CLIENTS  4
#define MHC_MAX_SESSIONS 4
#define MHC_MAX_MODULES  1

#define MHC_CUNIT_EVENT         (0x48000000 + 0x35)
#define MHC_CUNIT_TRIGGER_SUITE (0x48000000 + 0x36)

#define  MHC_APPLICATION_ID             (0x01u)
#define  MHC_APPLICATION_PID            (0x7bu)
#define  MHC_MODULE_ID                  (0u)
#define  MHC_MAX_OPEN_FILES             (2)
#define  CUNIT_MHC_CLIENT_NAME          "TEST-CLIENT"
#define  CUNIT_MHC_MONITOR_UPDATE_FILE   NULL
#define  CUNIT_MHC_NON_EXSITING_SCTYPE   MHC_API_SC_TYPE_OFFERS

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/


/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/
#define CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num) \
                snprintf(cunit_suite_no,sizeof(cunit_suite_no),"suite");

/* CUNIT macros */
#define MHC_ASSERT_EQUAL(actual,expected)       \
    do{                                         \
        if ((actual) != (expected))             \
        {                                       \
            MHC_LOG_ERROR(("MHC_ASSERT_EQUAL: CU_ASSERT_EQUAL(%s(0x%08X), %s(0x%08X))", \
                           #actual, (actual), #expected, (expected))); \
        }                                       \
        CU_ASSERT_EQUAL((actual), (expected));  \
    }while (0)

#define MHC_ASSERT_NOT_EQUAL(actual,expected)       \
    do{                                         \
        if ((actual) == (expected))             \
        {                                       \
            MHC_LOG_ERROR(("MHC_ASSERT_NOT_EQUAL: CU_ASSERT_NOT_EQUAL(%s(0x%08X), %s(0x%08X))", \
                           #actual, (actual), #expected, (expected))); \
        }                                       \
        CU_ASSERT_NOT_EQUAL((actual), (expected));  \
    }while (0)

#define MHC_TEST_LOG_TRACE  MHC_LOG_ERROR

/* Macro to supress misra warnings about unused parameters */
#define MHC_TEST_UNREFERENCED_PARAMETER(param)  (param) = (param)

/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

typedef struct
{
    MHC_API_EVENT mhc_event;
    MHC_API_HANDLE_TYPE mhc_handle_type;
    MHC_API_HANDLE mhc_handle;
    MHC_API_TAG * payload;
} MHC_CUNIT_PL_MHC_EVENT;

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/
extern DIAG_LOG_uiSegmentId_t g_mhc_cuint_logging_id;
extern bool                   g_enable_fast_update_flag;

/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/

void ProcessCunitListener(void *data);

/**
 * @brief Lock session semaphore.
 *
 * @param[in] timeout_in_milliseconds
 *
 * @retval  #MHC_API_STATUS_OK      Semaphore lock successful.
 * @retval  #MHC_API_STATUS_NOT_OK  Semaphore lock failed.
 */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockSessionEventSem(USHORT timeout_in_milliseconds);

/**
 * @brief Lock client semaphore.
 *
 * @param[in] timeout_in_milliseconds
 * @retval  #MHC_API_STATUS_OK      Semaphore lock successful.
 * @retval  #MHC_API_STATUS_NOT_OK  Semaphore lock failed.
 */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockClientEventSem(USHORT timeout_in_milliseconds);

/**
 * @brief Lock module event semaphore.
 *
 * @param[in] timeout_in_milliseconds
 * @retval  #MHC_API_STATUS_OK      Semaphore lock successful.
 * @retval  #MHC_API_STATUS_NOT_OK  Semaphore lock failed.
 */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(USHORT timeout_in_milliseconds);

/**
 * @brief Unlock session semaphore.
 */
void MHC_TEST_COMMON_INTERFACE_UnLockSessionEventSem(void);

/**
 * @brief Unlock client semaphore.
 */
void MHC_TEST_COMMON_INTERFACE_UnLockClientEventSem(void);

/**
 * @brief Unlock module event semaphore.
 */
void MHC_TEST_COMMON_INTERFACE_UnLockModuleEventSem(void);

/* Common test interface initialisation */
/**
 * @brief Initialise required data structures for common test interface.
 */
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_Init(void);
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent(void);
MHC_API_STATUS MHC_TEST_COMMON_INTERFACE_Term(void);

void MHC_Test_Harness_cunit_application(USHORT n_suites, USHORT suite_from, USHORT suite_to);
void MHC_Run_Tests(void);
void MHC_Set_Result_Format(char* test_suite_no);

int suite_dummy_init_func(void);
int suite_dummy_cleanup_func(void);

int suitecommon_init_func(void);
int suitecommon_cleanup_func(void);
USHORT suite_client_session_init_func(void);
USHORT suite_client_session_cleanup_func(void);
int suite_client_session_with_AC_init_func(void);

int suite3_init_func(void);
int suite3_cleanup_func(void);

int suite4_init_func(void);
int suite4_cleanup_func(void);

int suite5_init_func(void);
int suite5_cleanup_func(void);

int suite6_init_func(void);
int suite6_cleanup_func(void);

int suite7_init_func(void);
int suite7_cleanup_func(void);

int suite8_init_func(void);
int suite8_cleanup_func(void);

int suite9_init_func(void);
int suite9_cleanup_func(void);

int suite10_init_func(void);
int suite10_cleanup_func(void);

int suite11_init_func(void);
int suite11_cleanup_func(void);

int suite12_init_func(void);
int suite12_cleanup_func(void);

int suite13_init_func(void);
int suite13_cleanup_func(void);

int suite14_init_func(void);
int suite14_cleanup_func(void);

int suite15_init_func(void);
int suite15_cleanup_func(void);

int suite16_init_func(void);
int suite16_cleanup_func(void);

int suite17_init_func(void);
int suite17_cleanup_func(void);

int suite18_init_func(void);
int suite18_cleanup_func(void);

int suite19_init_func(void);
int suite19_cleanup_func(void);

int suite20_init_func(void);
int suite20_cleanup_func(void);

int suite21_init_func(void);
int suite21_cleanup_func(void);

int suite22_init_func(void);
int suite22_cleanup_func(void);

int suite23_init_func(void);
int suite23_cleanup_func(void);

int suite24_init_func(void);
int suite24_cleanup_func(void);

int suite25_init_func(void);
int suite25_cleanup_func(void);

int suite26_init_func(void);
int suite26_cleanup_func(void);

int suite27_init_func(void);
int suite27_cleanup_func(void);

int suite28_init_func(void);
int suite28_cleanup_func(void);

int suite29_init_func(void);
int suite29_cleanup_func(void);

int suite30_init_func(void);
int suite30_cleanup_func(void);

int suite31_init_func(void);
int suite31_cleanup_func(void);

int suite32_init_func(void);
int suite32_cleanup_func(void);

int suite33_init_func(void);
int suite33_cleanup_func(void);

int suite34_init_func(void);
int suite34_cleanup_func(void);

int suite35_init_func(void);
int suite35_cleanup_func(void);

int suite36_init_func(void);
int suite36_cleanup_func(void);

int suite37_init_func(void);
int suite37_cleanup_func(void);

int suite38_init_func(void);
int suite38_cleanup_func(void);

int suite39_init_func(void);
int suite39_cleanup_func(void);

int suite40_init_func(void);
int suite40_cleanup_func(void);

int suite41_init_func(void);
int suite41_cleanup_func(void);

int suite42_init_func(void);
int suite42_cleanup_func(void);

int suite43_init_func(void);
int suite43_cleanup_func(void);

int suite44_init_func(void);
int suite44_cleanup_func(void);

int suite45_init_func(void);
int suite45_cleanup_func(void);

int suite46_init_func(void);
int suite46_cleanup_func(void);

int suite47_init_func(void);
int suite47_cleanup_func(void);

int suite48_init_func(void);
int suite48_cleanup_func(void);

int suite49_init_func(void);
int suite49_cleanup_func(void);

int suite50_init_func(void);
int suite50_cleanup_func(void);

int suite51_init_func(void);
int suite51_cleanup_func(void);

int suite52_init_func(void);
int suite52_cleanup_func(void);

int suite53_init_func(void);
int suite53_cleanup_func(void);

int suite54_init_func(void);
int suite54_cleanup_func(void);

int suite55_init_func(void);
int suite55_cleanup_func(void);

int suite56_init_func(void);
int suite56_cleanup_func(void);

int suite57_init_func(void);
int suite57_cleanup_func(void);

int suite58_init_func(void);
int suite58_cleanup_func(void);

int suite59_init_func(void);
int suite59_cleanup_func(void);

int suite60_init_func(void);
int suite60_cleanup_func(void);

int suite61_init_func(void);
int suite61_cleanup_func(void);

int suite62_init_func(void);
int suite62_cleanup_func(void);

int suite63_init_func(void);
int suite63_cleanup_func(void);

int suite64_init_func(void);
int suite64_cleanup_func(void);


CU_ErrorCode CUNIT_MHC_Suite1(void);
CU_ErrorCode CUNIT_MHC_Suite2(void);
CU_ErrorCode CUNIT_MHC_Suite3(void);
CU_ErrorCode CUNIT_MHC_Suite4(void);
CU_ErrorCode CUNIT_MHC_Suite5(void);
CU_ErrorCode CUNIT_MHC_Suite6(void);
CU_ErrorCode CUNIT_MHC_Suite7(void);
CU_ErrorCode CUNIT_MHC_Suite8(void);
CU_ErrorCode CUNIT_MHC_Suite9(void);
CU_ErrorCode CUNIT_MHC_Suite10(void);
CU_ErrorCode CUNIT_MHC_Suite11(void);
CU_ErrorCode CUNIT_MHC_Suite12(void);
CU_ErrorCode CUNIT_MHC_Suite13(void);
CU_ErrorCode CUNIT_MHC_Suite14(void);
CU_ErrorCode CUNIT_MHC_Suite15(void);
CU_ErrorCode CUNIT_MHC_Suite16(void);
CU_ErrorCode CUNIT_MHC_Suite17(void);
CU_ErrorCode CUNIT_MHC_Suite18(void);
CU_ErrorCode CUNIT_MHC_Suite19(void);
CU_ErrorCode CUNIT_MHC_Suite20(void);
CU_ErrorCode CUNIT_MHC_Suite21(void);
CU_ErrorCode CUNIT_MHC_Suite22(void);
CU_ErrorCode CUNIT_MHC_Suite23(void);
CU_ErrorCode CUNIT_MHC_Suite24(void);
CU_ErrorCode CUNIT_MHC_Suite25(void);
CU_ErrorCode CUNIT_MHC_Suite26(void);
CU_ErrorCode CUNIT_MHC_Suite27(void);
CU_ErrorCode CUNIT_MHC_Suite28(void);
CU_ErrorCode CUNIT_MHC_Suite29(void);
CU_ErrorCode CUNIT_MHC_Suite30(void);
CU_ErrorCode CUNIT_MHC_Suite31(void);
CU_ErrorCode CUNIT_MHC_Suite32(void);
CU_ErrorCode CUNIT_MHC_Suite33(void);
CU_ErrorCode CUNIT_MHC_Suite34(void);
CU_ErrorCode CUNIT_MHC_Suite35(void);
CU_ErrorCode CUNIT_MHC_Suite36(void);
CU_ErrorCode CUNIT_MHC_Suite37(void);
CU_ErrorCode CUNIT_MHC_Suite38(void);
CU_ErrorCode CUNIT_MHC_Suite39(void);
CU_ErrorCode CUNIT_MHC_Suite40(void);
CU_ErrorCode CUNIT_MHC_Suite41(void);
CU_ErrorCode CUNIT_MHC_Suite42(void);
CU_ErrorCode CUNIT_MHC_Suite43(void);
CU_ErrorCode CUNIT_MHC_Suite44(void);
CU_ErrorCode CUNIT_MHC_Suite45(void);
CU_ErrorCode CUNIT_MHC_Suite46(void);
CU_ErrorCode CUNIT_MHC_Suite47(void);
CU_ErrorCode CUNIT_MHC_Suite48(void);
CU_ErrorCode CUNIT_MHC_Suite49(void);
CU_ErrorCode CUNIT_MHC_Suite50(void);
CU_ErrorCode CUNIT_MHC_Suite51(void);
CU_ErrorCode CUNIT_MHC_Suite52(void);
CU_ErrorCode CUNIT_MHC_Suite53(void);
CU_ErrorCode CUNIT_MHC_Suite54(void);
CU_ErrorCode CUNIT_MHC_Suite55(void);
CU_ErrorCode CUNIT_MHC_Suite56(void);
CU_ErrorCode CUNIT_MHC_Suite57(void);
CU_ErrorCode CUNIT_MHC_Suite58(void);
CU_ErrorCode CUNIT_MHC_Suite59(void);
CU_ErrorCode CUNIT_MHC_Suite60(void);
CU_ErrorCode CUNIT_MHC_Suite61(void);
CU_ErrorCode CUNIT_MHC_Suite62(void);
CU_ErrorCode CUNIT_MHC_Suite63(void);
CU_ErrorCode CUNIT_MHC_Suite64(void);





void MHC_Get_Module_Payload(MHC_API_MODULE_DATA *payload);
void MHC_Module_Set_Updated_Event(MHC_API_EVENT event_status);
void MHC_Get_MediaConn(MHC_API_MEDIA_CONNECTION *media_conn);
void MHC_Set_Monitor_Module_Notify_Payload(MHC_API_TAG payload);
void MHC_Get_Monitor_Module_Notify_Payload(
                MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO *   payload);

void MHC_Set_Client_Handle(MHC_API_HANDLE client_handle);
void MHC_Get_Client_Handle(MHC_API_HANDLE *client_handle);
void MHC_Set_Session_Handle(MHC_API_HANDLE session_handle);
void MHC_Get_Session_Handle(MHC_API_HANDLE* session_handle);
void MHC_Get_Updated_Event(MHC_API_EVENT *event_status);
void MHC_Set_Updated_Event(MHC_API_EVENT event_status);
void MHC_Get_Updated_session_Event(MHC_API_EVENT *session_event_status);
void MHC_Set_Updated_session_Event(MHC_API_EVENT session_event_status);
void MHC_Get_Updated_Client_Event(MHC_API_EVENT *event_status);
void MHC_Set_Updated_Client_Event(MHC_API_EVENT event_status);
void MHC_Get_EventPayload(uint32_t   *p_event_payload);
void MHC_Get_Module_Open_Payload(MHC_API_MODULE_DATA *p_module_payload);

/*
 * Helper functions for testing session, client & other events
 * signalled from MHC.
 */
/**
 * @brief Waits on session event for given timeout & return event received.
 *
 * @param[in] timeout   Semaphore timeout.
 * @param[in] p_reason  Reason for semaphore wait.
 *
 * @return  event_received.
 */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(USHORT timeout, char *p_reason);

/**
 * @brief Waits on client event for given timeout & return event received.
 *
 * @param[in] timeout   Semaphore timeout.
 * @param[in] p_reason  Reason for semaphore wait.
 */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(USHORT timeout, char *p_reason);

/**
 * @brief Waits on event for given timeout & return event received.
 *
 * @param[in] timeout   Semaphore timeout.
 * @param[in] p_reason  Reason for semaphore wait.
 */
MHC_API_EVENT MHC_TEST_COMMON_INTERFACE_WaitForEvent(USHORT timeout, char *p_reason);

/* interested unit test can get payload with this function call */
void MHC_Get_session_event_payload(
                MHC_API_EVENT   session_event,
                uint32_t*       payload);

void CUNIT_Testing_Listener(
                                uint32_t            user_contex,
                                MHC_API_HANDLE_TYPE handle_type,
                                MHC_API_HANDLE      handle,
                                MHC_API_EVENT       event,
                                MHC_API_TAG         payload );

/**
 * @brief Listener used for handling MHC event notifications.
 *
 * @param[in] user_context      User context passed while creating the client.
 * @param[in] handle_type       Handle type (client,session,module).
 * @param[in] handle            Handle.
 * @param[in] event             MHC API event.
 * @param[in] payload           Event payload.
 */
void Test_MHC_Scenario_Listener(
                                uint32_t            user_contex,
                                MHC_API_HANDLE_TYPE handle_type,
                                MHC_API_HANDLE      handle,
                                MHC_API_EVENT       event,
                                MHC_API_TAG         payload);

void Test_MHC_Client_create(void);
void Test_MHC_Max_Client_Create(void);
void Test_MHC_Same_Client(void);
void Test_MHC_Client_Invalid_Handle(void);
void Test_Invalid_Appname(void);

void Test_MHC_Assign_Newlistener(void);
void Test_MHC_Unassign_Listener(void);
void Test_MHC_Invalid_Handle(void);

void Test_MHC_Get_App_Info(void);
void Test_MHC_Get_App_Invalid_Handle(void);
void Test_MHC_Invalid_App_info(void);

void Test_MHC_Destroy_Client(void);
void Test_MHC_Destroy_Invalid_Handle(void);

void Test_MHC_Session_Create(void);
void Test_MHC_Session_Max_Create(void);
void Test_MHC_Session_Client_Max_Create(void);
void Test_MHC_Session_Invalid_Handle(void);
void Test_MHC_Session_Invalid_MediaConn(void);
void Test_MHC_Session_Invalid_Client_Handle(void);

void Test_MHC_Session_AssignConn(void);
void Test_MHC_Session_Assign_Invalid_MediaConn(void);
void Test_MHC_Session_Assign_Invalid_Session(void);
void Test_MHC_Session_Resume_Session_McNotAvailable(void);

void Test_MHC_Session_SuspendSession(void);
void Test_MHC_Session_Suspend_Invalid_Handle(void);
void Test_MHC_Session_ReSuspend(void);
void Test_MHC_Session_Suspend_resumed_Session(void);
void Test_MHC_Session_Suspend_Destroyed_Session(void);

void Test_MHC_Session_ResumeSession(void);
void Test_MHC_Session_Resume_Invalid_Handle(void);
void Test_MHC_Session_Resume_Before_Suspend(void);
void Test_MHC_Session_Resume_twice_On_Same_Session(void);

void Test_MHC_Session_DestroySession(void);
void Test_MHC_Session_Destroy_Invalid_Handle(void);
void Test_MHC_Session_Destroy_Twice(void);

void Test_MHC_Module_Request_RAM_Storage(void);
void Test_MHC_Module_Request_XTV_Storage(void);
void Test_MHC_Module_Request_BFS_Storage(void);
void Test_MHC_Module_Session_Invalid_Handle(void);
void Test_MHC_Module_Null_Info(void);
void Test_MHC_Module_Invalid_Info(void);
void Test_MHC_Session_Create_Max_Modules(void);

void Test_MHC_Module_Close(void);
void Test_MHC_Module_Close_Invalid_Handle(void);
void Test_MHC_Module_Close_Twices(void);

void Test_MHC_Module_Delete(void);
void Test_MHC_Module_Delete_Invalid_Handle(void);
void Test_MHC_Module_Delete_Twices(void);
void Test_MHC_Module_Delete_BFS_Module(void);

void Test_MHC_Module_Monitor_Enable(void);
void Test_MHC_Module_Monitor_Invalid_Handle(void);
void Test_MHC_Module_Monitor_Invalid_Filepath(void);
void Test_MHC_Module_Monitor_While_Delete(void);
void Test_MHC_Module_Monitor_Twice(void);
void Test_MHC_Module_Monitor_Disable(void);
void Test_MHC_Module_Monitor_Disable_Without_Monitor(void);

void Test_MHC_Module_Version_Monitor_Enable(void);
void Test_MHC_Module_Version_Monitor_Invalid_Handle(void);
void Test_MHC_Module_Version_Monitor_Invalid_Filepath(void);
void Test_MHC_Module_Version_Monitor_While_Delete(void);
void Test_MHC_Module_Version_Monitor_Twice(void);
void Test_MHC_Module_Version_Monitor_Disable(void);
void Test_MHC_Module_Version_Monitor_Disable_Without_Monitor(void);
void Test_MHC_Module_Version_Monitor_Notify(void);
void Test_MHC_Module_Version_Monitor_Notify_Disable(void);
void Test_MHC_Module_Version_Monitor_Notify_Disable_Without_Monitor(void);
void Test_MHC_Module_Version_Monitor_Notify_Twice(void);
void Test_MHC_Module_Version_Monitor_Before_AC(void);
void Test_MHC_Module_Version_Monitor_Handle_JunkSections(void);
void Test_MHC_Module_Version_Monitor_Last_section_First_false(void);
void Test_MHC_Module_Version_Monitor_Handle_MoreSections(void);
void Test_MHC_Module_Version_Monitor_ByAC(void);

void Test_MHC_Module_Get_Count(void);
void Test_MHC_Module_Invalid_Handle_Get_Count(void);
void Test_MHC_Module_Invalid_SCtype_Get_Count(void);
void Test_MHC_Module_Invalid_Get_Count(void);
void Test_MHC_Module_Get_Count_SCtype(void);

void Test_MHC_Module_Get_Info(void);
void Test_MHC_Module_Get_Info_Count(void);
void Test_MHC_Module_Invalid_Handle_Get_Info(void);
void Test_MHC_Module_Invalid_SCtype_Get_Info(void);
void Test_MHC_Module_Invalid_SCinfo_Buffer(void);
void Test_MHC_Module_Invalid_total_count(void);

/*check this ... id and length is wrong...*/
void Test_MHC_Module_GetData_by_Id(void);
void Test_MHC_Module_GetData_by_Id_Invalid_Handle(void);
void Test_MHC_Module_GetData_by_Id_Invalid_Buffer(void);

void Test_MHC_Module_GetData_by_Type(void);
void Test_MHC_Module_GetData_by_Type_Invalid_Handle(void);
void Test_MHC_Module_GetData_by_Type_Invalid_Buffer(void);

void Test_MHC_Module_Info_By_Index(void);
void Test_MHC_Module_Info_By_Start_Index(void);
void Test_MHC_Module_Info_By_Index_Invalid_Handle(void);
void Test_MHC_Module_Info_By_Index_Invalid_Buffer(void);

void Test_MHC_Module_Info_By_Name(void);
void Test_MHC_Module_Info_By_Name_Invalid_Handle(void);
void Test_MHC_Module_Info_By_Name_Invalid_Storage_Path(void);
void Test_MHC_Module_Info_By_Name_Invalid_Storage_Type(void);
void Test_MHC_Module_Info_By_Name_Invalid_Module_Name(void);
void Test_MHC_Module_Info_By_Name_ModuleTimeout(void);
void Test_MHC_Module_Info_By_Name_ModuleTimeoutAfterFirstSection(void);

void Test_MHC_Trigger_01_01(void);
void Test_MHC_Trigger_01_02(void);
void Test_MHC_Trigger_01_03(void);
void Test_MHC_Trigger_01_04(void);

void Test_MHC_Trigger_02_01(void);
void Test_MHC_Trigger_02_02(void);
void Test_MHC_Trigger_02_03(void);
void Test_MHC_Trigger_02_04(void);
void Test_MHC_Trigger_02_05(void);

void Test_MHC_Trigger_03_01(void);
void Test_MHC_Trigger_03_02(void);
void Test_MHC_Trigger_03_03(void);
void Test_MHC_Trigger_03_04(void);
void Test_MHC_Trigger_03_05(void);
void Test_MHC_Trigger_03_06(void);

void Test_MHC_Trigger_04_01(void);
void Test_MHC_Trigger_04_02(void);

void Test_MHC_Trigger_20_01 (void);
void Test_MHC_Trigger_20_02(void);
void Test_MHC_Trigger_20_03(void);

void Test_MHC_Module_AcqRAM_30_01(void);
void Test_MHC_Module_AcqRAM_30_02(void);
void Test_MHC_Module_AcqRAM_30_03(void);
void Test_MHC_Module_AcqRAM_30_04(void);
void Test_MHC_Module_AcqRAM_30_05(void);
void Test_MHC_Module_AcqRAM_30_06(void);
void Test_MHC_Module_AcqRAM_30_07(void);

void Test_MHC_Module_AcqRAM_31_01(void);
void Test_MHC_Module_AcqRAM_31_02(void);
void Test_MHC_Module_AcqRAM_31_03(void);
void Test_MHC_Module_AcqRAM_31_04(void);
void Test_MHC_Module_AcqRAM_31_05(void);
void Test_MHC_Module_AcqRAM_31_06(void);
void Test_MHC_Module_AcqRAM_31_07(void);

void Test_MHC_Module_AcqRAM_32_01(void);
void Test_MHC_Module_AcqRAM_32_02(void);
void Test_MHC_Module_AcqRAM_32_03(void);
void Test_MHC_Module_AcqRAM_32_04(void);
void Test_MHC_Module_AcqRAM_32_05(void);
void Test_MHC_Module_AcqRAM_32_06(void);
void Test_MHC_Module_AcqRAM_32_07(void);

void Test_MHC_Module_AcqRAM_33_01(void);
void Test_MHC_Module_AcqRAM_33_02(void);
void Test_MHC_Module_AcqRAM_33_03(void);
void Test_MHC_Module_AcqRAM_33_04(void);
void Test_MHC_Module_AcqRAM_33_05(void);
void Test_MHC_Module_AcqRAM_33_06(void);
void Test_MHC_Module_AcqRAM_33_07(void);

void Test_MHC_Module_AcqRAM_34_01(void);
void Test_MHC_Module_AcqRAM_34_02(void);
void Test_MHC_Module_AcqRAM_34_03(void);
void Test_MHC_Module_AcqRAM_34_04(void);
void Test_MHC_Module_AcqRAM_34_05(void);
void Test_MHC_Module_AcqRAM_34_06(void);
void Test_MHC_Module_AcqRAM_34_07(void);

void Test_MHC_Module_AcqRAM_35_01(void);
void Test_MHC_Module_AcqRAM_35_02(void);
void Test_MHC_Module_AcqRAM_35_03(void);
void Test_MHC_Module_AcqRAM_35_04(void);
void Test_MHC_Module_AcqRAM_35_05(void);
void Test_MHC_Module_AcqRAM_35_06(void);
void Test_MHC_Module_AcqRAM_35_07(void);

void Test_MHC_Module_AcqRAM_130_01(void);
void Test_MHC_Module_AcqRAM_130_02(void);
void Test_MHC_Module_AcqRAM_130_03(void);
void Test_MHC_Module_AcqRAM_130_04(void);
void Test_MHC_Module_AcqRAM_130_05(void);
void Test_MHC_Module_AcqRAM_130_06(void);
void Test_MHC_Module_AcqRAM_130_07(void);

void Test_MHC_Module_AcqRAM_131_01(void);
void Test_MHC_Module_AcqRAM_131_02(void);
void Test_MHC_Module_AcqRAM_131_03(void);
void Test_MHC_Module_AcqRAM_131_04(void);
void Test_MHC_Module_AcqRAM_131_05(void);
void Test_MHC_Module_AcqRAM_131_06(void);
void Test_MHC_Module_AcqRAM_131_07(void);

void Test_MHC_Module_AcqRAM_132_01(void);
void Test_MHC_Module_AcqRAM_132_02(void);
void Test_MHC_Module_AcqRAM_132_03(void);
void Test_MHC_Module_AcqRAM_132_04(void);
void Test_MHC_Module_AcqRAM_132_05(void);
void Test_MHC_Module_AcqRAM_132_06(void);
void Test_MHC_Module_AcqRAM_132_07(void);

void Test_MHC_Module_AcqRAM_133_01(void);
void Test_MHC_Module_AcqRAM_133_02(void);
void Test_MHC_Module_AcqRAM_133_03(void);
void Test_MHC_Module_AcqRAM_133_04(void);
void Test_MHC_Module_AcqRAM_133_05(void);
void Test_MHC_Module_AcqRAM_133_06(void);
void Test_MHC_Module_AcqRAM_133_07(void);

void Test_MHC_Module_AcqRAM_134_01(void);
void Test_MHC_Module_AcqRAM_134_02(void);
void Test_MHC_Module_AcqRAM_134_03(void);
void Test_MHC_Module_AcqRAM_134_04(void);
void Test_MHC_Module_AcqRAM_134_05(void);
void Test_MHC_Module_AcqRAM_134_06(void);
void Test_MHC_Module_AcqRAM_134_07(void);

void Test_MHC_Module_AcqRAM_135_01(void);
void Test_MHC_Module_AcqRAM_135_02(void);
void Test_MHC_Module_AcqRAM_135_03(void);
void Test_MHC_Module_AcqRAM_135_04(void);
void Test_MHC_Module_AcqRAM_135_05(void);
void Test_MHC_Module_AcqRAM_135_06(void);
void Test_MHC_Module_AcqRAM_135_07(void);

void Test_MHC_ModuleID_Change_Scenario(void);
void Test_MHC_ModuleID_Change_Scenario_With_Monitoring(void);
void Test_MHC_Appl_ID_Appl_PID_Change_Scenario(void);
void Test_MHC_CreateSession_With_SameRoot_From_Diff_Mc(void);

void Test_MHC_Session_AC_Scenario(void);
void Test_MHC_Module_AC_Scenario(void);
void Test_MHC_Module_Scenario(void);
MHC_API_STATUS MHC_Delete_Module(MHC_API_HANDLE module_handle);
MHC_API_STATUS MHC_Open_ModuleByNameEx(MHC_API_HANDLE *module_handle,
                                       uint16_t    application_id,
                                       uint16_t    module_id,
                                       uint8_t     version_number,
                                       uint32_t    last_section_number,
                                       uint16_t    section_block_size);
MHC_API_STATUS MHC_Open_ModuleByName(MHC_API_HANDLE *module_handle);
void Test_MHC_Open_Module_Scenario(void);
void Test_MHC_Resume_Scenario(void);
void Test_MHC_Monitor_Scenario(void);
void Test_MHC_MonitorOnce_Scenario(void);
void Test_MHC_MonitorEnableDisable_Scenario(void);
void Test_MHC_MonitorEnableWithMcChange_Scenario(void);
void Test_MHC_MonitorOnce_OnceDisable(void);
void Test_Monitor_OnceAgianWithInvalidModule(void);
void Test_Monitor_OnceOpenData(void);
void Test_MHC_MonitorOnceWithMcChange_Scenario(void);
void Test_MHC_Session_Cancel_Scenario(void);
void Test_MHC_Session_SC_Info_Scenario(void);
void Test_MHC_Suspend_Scenario(void);
void Test_MHC_Module_Suspend_OpenModule_Resume_Scenario(void);
void Test_MHC_Module_Suspend_OpenMultipleModule_Resume_Scenario(void);
void Test_MHC_Module_Suspend_Close_Delete_Resume_Scenario(void);
void Test_MHC_Module_Suspend_Monitor_Resume_Scenario(void);
void Test_MHC_Module_Suspend_Enable_Disable_Resume_Scenario(void);
void Test_MHC_Module_Suspend_Delete_Open_Resume_Scenario(void);
MHC_API_STATUS MHC_Client_Session_With_ACflag(bool Set_ACflag);
MHC_API_STATUS MHC_Client_Session_Cleanup(void);
void Test_MHC_Suspend_over_resume(void);
void Test_MHC_Module_Extra_Module_Info(void);
void Test_MHC_Module_Extra_Module_Info_Wrong_Name();
void Test_MHC_Module_Extra_Module_Info_Non_Compressed();

void Test_MHC_Software_filtering_Normal(void);
void Test_MHC_Software_filtering_SetProperty(void);
void Test_MHC_Set_MC_And_Appl_ID_SessionProperty(void);
void Test_MHC_Set_Reset_OpenFilter_Flag_SessionProperty(void);
void Test_MHC_SessionProperty_FailureCases(void);
void Test_MHC_Update_Monitoring_AC_Acq_First (void);
void Test_MHC_Update_Monitoring_Module_Acq_First (void);
void Test_MHC_Module_Version_Mismatch_with_AC(void);
void Test_MHC_Module_Update_Monitoring_By_AC(void);
void Test_MHC_Module_Validate_Module_Length(void);
void Test_MHC_ModuleVersionInAC(void);

void Test_MHC_Open_Large_Module_Scenario(void);
void Test_MHC_Open_Large_Module_While_Session_Suspended(void);

void Test_MHC_AC_Caching(void);
void Test_MHC_Module_Count_during_AC_Caching(void);

void Test_MHC_Session_Resume_After_PMT(void);
void Test_MHC_Module_Update_Before_AC(void);
void Test_MHC_Module_Update_Before_AC_with_suspend_resume(void);

void Test_MHC_Running_Multiple_Sessions (void);
void Test_MHC_Session_AC_Verion_Update_Scenario(void);


void Test_MHC_Module_Open_Root_Module_With_Same_Section_Repeated(void);

void MHC_TEST_Send_PMTUpdate(
                uint8_t                     pmt_version,
                uint32_t                    media_connection,
                uint16_t                    pmt_program_number,
                MHC_MOCK_PMT_STREAM_TYPE    test_stream_type);

void MHC_TEST_Send_PMT_and_ROOT(
        uint32_t mc,
        uint8_t app_id,
        uint16_t app_block_size);

void MHC_TEST_Send_PMT_and_CreateRoot( uint32_t h_mc,
                                       uint8_t  app_id,
                                       uint16_t app_size,
                                       uint8_t  *p_root_section,
                                       uint16_t *p_root_length);

void Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Module_Handle(void);

void Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Progress_Info(void);

void Test_MHC_MODULE_GetDownloadProgressInfo_Scenario(void);


#endif /* __MHC_TEST_INTERNAL_H__ */

#ifdef __cplusplus

}

#endif




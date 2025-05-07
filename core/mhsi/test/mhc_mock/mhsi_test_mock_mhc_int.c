/* General Includes */
#include <stdio.h>
#include <string.h>


/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhc.h"
#include "apimhsi.h"
#include "bfs.h"

/* Intermodule Includes */
//#include "mhsi_test_internal.h" /* BB: testing commented while moving to latest baseline */
#include "mhsi_test_mhc_internal.h"
#include "mhsi_log.h"

#define MOCK_MHC_TASK_PRIORITY             (201)
#define MOCK_MHC_QUE_SIZE                  (100)
#define MOCK_MHC_STACK_SIZE                (1024 *5)
#define MOCK_MHC_MAX_PAYLOAD_SIZE          (255U)
#define MOCK_MHC_TIMEOUT_IN_MSEC           (2000)
#define MOCK_MHC_MONITOR_TIMEOUT_IN_MSEC   (50000)

MHC_FILE_DETAILS g_mhc_file_details[20];

MHC_FILE_DETAILS g_mhc_file_details_for_monitoring[12];

static uint32_t f_mhc_file_count;

static uint32_t f_mhc_file_count_for_monitoring;

static uint32_t f_mock_task_stack[MOCK_MHC_STACK_SIZE / 4];

static bool f_monitor_on = false;

MHC_TEST_FILE_MODIFICATION_REASON g_file_details = MHC_TEST_FILE_MODIFICATION_REASON_ADDED;

SYSTEMITC_API_QUEUE   f_mock_mhc_event_queue;

MHC_API_CLIENT_LISTENER f_mhc_client_listener;

static MHC_API_STATUS MHC_SetAlarmForFileAcquisition(uint32_t file_index);

static MHC_API_STATUS MHC_SetAlarmForMonitoringFileAcquisition(uint32_t file_index);

static MHC_API_STATUS MHC_MOCK_Acquire(int8_t* file_name, int8_t* storage_filename);

static int8_t f_monitor_filename[64];

static int8_t f_monitor_strg_filename[64];

static void ModuleAdded_Callbk(
                        SYSTEMALARM_ALARM_HANDLE handle,
                        uint32_t user_data_handle);

static void ModuleOpen_ForMonitor_Callbk(
                        SYSTEMALARM_ALARM_HANDLE handle,
                        uint32_t user_data_handle);

static void MOCK_MHC_Task(void);

MHC_API_STATUS MOCK_MHC_Initialise(void)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;
    static uint32_t handle = 0x100;

    MHSI_DECLARE_FUNCTION("MOCK_MHC_Initialise");
    MHSI_LOG_FN_ENTRY();

    strcpy(g_mhc_file_details[0].filename,"directory.db");
    g_mhc_file_details[0].cycle_time = 10;
    g_mhc_file_details[0].handle = handle++;
    g_mhc_file_details[0].version = 0;
    g_mhc_file_details[0].alarm_handle = 0;
    g_mhc_file_details[0].is_alarm_set = false;
    g_mhc_file_details[0].is_file_acquired = false;

    strcpy(g_mhc_file_details[1].filename,"services.db-v00000.zlib");
    g_mhc_file_details[1].cycle_time = 10;
    g_mhc_file_details[1].handle = handle++;
    g_mhc_file_details[1].version = 0;
    g_mhc_file_details[1].alarm_handle = 0;
    g_mhc_file_details[1].is_alarm_set = false;
    g_mhc_file_details[1].is_file_acquired = false;

    strcpy(g_mhc_file_details[2].filename,"events-segment0.db-v00000.zlib");
    g_mhc_file_details[2].cycle_time = 10;
    g_mhc_file_details[2].handle = handle++;
    g_mhc_file_details[2].version= 0;
    g_mhc_file_details[2].alarm_handle = 0;
    g_mhc_file_details[2].is_alarm_set = false;
    g_mhc_file_details[2].is_file_acquired = false;

    strcpy(g_mhc_file_details[3].filename,"eng-strings-segment0.db-v00000.zlib");
    g_mhc_file_details[3].cycle_time = 10;
    g_mhc_file_details[3].handle = handle++;
    g_mhc_file_details[3].version= 0;
    g_mhc_file_details[3].alarm_handle = 0;
    g_mhc_file_details[3].is_alarm_set = false;
    g_mhc_file_details[3].is_file_acquired = false;

    strcpy(g_mhc_file_details[4].filename,"events-segment1.db-v00000.zlib");
    g_mhc_file_details[4].cycle_time = 10;
    g_mhc_file_details[4].handle = handle++;
    g_mhc_file_details[4].version= 0;
    g_mhc_file_details[4].alarm_handle = 0;
    g_mhc_file_details[4].is_alarm_set = false;
    g_mhc_file_details[4].is_file_acquired = false;

    strcpy(g_mhc_file_details[5].filename,"eng-strings-segment1.db-v00000.zlib");
    g_mhc_file_details[5].cycle_time = 10;
    g_mhc_file_details[5].handle = handle++;
    g_mhc_file_details[5].version= 0;
    g_mhc_file_details[5].alarm_handle = 0;
    g_mhc_file_details[5].is_alarm_set = false;
    g_mhc_file_details[5].is_file_acquired = false;

    strcpy(g_mhc_file_details[6].filename,"events-segment2.db-v00000.zlib");
    g_mhc_file_details[6].cycle_time = 10;
    g_mhc_file_details[6].handle = handle++;
    g_mhc_file_details[6].version= 0;
    g_mhc_file_details[6].alarm_handle = 0;
    g_mhc_file_details[6].is_alarm_set = false;
    g_mhc_file_details[6].is_file_acquired = false;

    strcpy(g_mhc_file_details[7].filename,"eng-strings-segment2.db-v00000.zlib");
    g_mhc_file_details[7].cycle_time = 10;
    g_mhc_file_details[7].handle = handle++;
    g_mhc_file_details[7].version= 0;
    g_mhc_file_details[7].alarm_handle = 0;
    g_mhc_file_details[7].is_alarm_set = false;
    g_mhc_file_details[7].is_file_acquired = false;

    strcpy(g_mhc_file_details[8].filename,"events-segment3.db-v00000.zlib");
    g_mhc_file_details[8].cycle_time = 10;
    g_mhc_file_details[8].handle = handle++;
    g_mhc_file_details[8].version= 0;
    g_mhc_file_details[8].alarm_handle = 0;
    g_mhc_file_details[8].is_alarm_set = false;
    g_mhc_file_details[8].is_file_acquired = false;

    strcpy(g_mhc_file_details[9].filename,"eng-strings-segment3.db-v00000.zlib");
    g_mhc_file_details[9].cycle_time = 10;
    g_mhc_file_details[9].handle = handle++;
    g_mhc_file_details[9].version= 0;
    g_mhc_file_details[9].alarm_handle = 0;
    g_mhc_file_details[9].is_alarm_set = false;
    g_mhc_file_details[9].is_file_acquired = false;


    strcpy(g_mhc_file_details[10].filename,"events-segment4.db-v00000.zlib");
    g_mhc_file_details[10].cycle_time = 10;
    g_mhc_file_details[10].handle = handle++;
    g_mhc_file_details[10].version= 0;
    g_mhc_file_details[10].alarm_handle = 0;
    g_mhc_file_details[10].is_alarm_set = false;
    g_mhc_file_details[10].is_file_acquired = false;

    strcpy(g_mhc_file_details[11].filename,"eng-strings-segment4.db-v00000.zlib");
    g_mhc_file_details[11].cycle_time = 10;
    g_mhc_file_details[11].handle = handle++;
    g_mhc_file_details[11].version= 0;
    g_mhc_file_details[11].alarm_handle = 0;
    g_mhc_file_details[11].is_alarm_set = false;
    g_mhc_file_details[11].is_file_acquired = false;


    strcpy(g_mhc_file_details[12].filename,"events-segment5.db-v00000.zlib");
    g_mhc_file_details[12].cycle_time = 10;
    g_mhc_file_details[12].handle = handle++;
    g_mhc_file_details[12].version= 0;
    g_mhc_file_details[12].alarm_handle = 0;
    g_mhc_file_details[12].is_alarm_set = false;
    g_mhc_file_details[12].is_file_acquired = false;

    strcpy(g_mhc_file_details[13].filename,"eng-strings-segment5.db-v00000.zlib");
    g_mhc_file_details[13].cycle_time = 10;
    g_mhc_file_details[13].handle = handle++;
    g_mhc_file_details[13].version= 0;
    g_mhc_file_details[13].alarm_handle = 0;
    g_mhc_file_details[13].is_alarm_set = false;
    g_mhc_file_details[13].is_file_acquired = false;

    strcpy(g_mhc_file_details[14].filename,"events-segment6.db-v00000.zlib");
    g_mhc_file_details[14].cycle_time = 10;
    g_mhc_file_details[14].handle = handle++;
    g_mhc_file_details[14].version= 0;
    g_mhc_file_details[14].alarm_handle = 0;
    g_mhc_file_details[14].is_alarm_set = false;
    g_mhc_file_details[14].is_file_acquired = false;

    strcpy(g_mhc_file_details[15].filename,"eng-strings-segment6.db-v00000.zlib");
    g_mhc_file_details[15].cycle_time = 10;
    g_mhc_file_details[15].handle = handle++;
    g_mhc_file_details[15].version= 0;
    g_mhc_file_details[15].alarm_handle = 0;
    g_mhc_file_details[15].is_alarm_set = false;
    g_mhc_file_details[15].is_file_acquired = false;

    strcpy(g_mhc_file_details[16].filename,"group.db-v00000.zlib");
    g_mhc_file_details[16].cycle_time = 10;
    g_mhc_file_details[16].handle = handle++;
    g_mhc_file_details[16].version = 0;
    g_mhc_file_details[16].alarm_handle = 0;
    g_mhc_file_details[16].is_alarm_set = false;
    g_mhc_file_details[16].is_file_acquired = false;






#if 0
    strcpy(g_mhc_file_details[8].filename,"hin-strings-segment0.db-v00000.zlib");
    g_mhc_file_details[8].cycle_time = 10;
    g_mhc_file_details[8].handle = handle++;
    g_mhc_file_details[8].version= 11;
    g_mhc_file_details[8].alarm_handle = 0;
    g_mhc_file_details[8].is_alarm_set = false;
    g_mhc_file_details[8].is_file_acquired = false;

    strcpy(g_mhc_file_details[9].filename,"hin-strings-segment1.db-v00000.zlib");
    g_mhc_file_details[9].cycle_time = 44;
    g_mhc_file_details[9].handle = handle++;
    g_mhc_file_details[9].version= 6;
    g_mhc_file_details[9].alarm_handle = 0;
    g_mhc_file_details[9].is_alarm_set = false;
    g_mhc_file_details[9].is_file_acquired = false;

    strcpy(g_mhc_file_details[10].filename,"hin-strings-segment2.db-v00000.zlib");
    g_mhc_file_details[10].cycle_time = 10;
    g_mhc_file_details[10].handle = handle++;
    g_mhc_file_details[10].version= 40;
    g_mhc_file_details[10].alarm_handle = 0;
    g_mhc_file_details[10].is_alarm_set = false;
    g_mhc_file_details[10].is_file_acquired = false;
#endif

    f_mhc_file_count = 17;

    strcpy(g_mhc_file_details_for_monitoring[0].filename,"directory.db");
    g_mhc_file_details_for_monitoring[0].cycle_time = 10;
    g_mhc_file_details_for_monitoring[0].handle = 0x100;
    g_mhc_file_details_for_monitoring[0].version = 0;
    g_mhc_file_details_for_monitoring[0].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[0].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[0].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[1].filename,"services.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[1].cycle_time = 10;
    g_mhc_file_details_for_monitoring[1].handle = handle++;
    g_mhc_file_details_for_monitoring[1].version = 0;
    g_mhc_file_details_for_monitoring[1].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[1].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[1].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[2].filename,"events-segment0.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[2].cycle_time = 10;
    g_mhc_file_details_for_monitoring[2].handle = handle++;
    g_mhc_file_details_for_monitoring[2].version= 19;
    g_mhc_file_details_for_monitoring[2].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[2].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[2].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[3].filename,"eng-strings-segment0.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[3].cycle_time = 10;
    g_mhc_file_details_for_monitoring[3].handle = handle++;
    g_mhc_file_details_for_monitoring[3].version= 19;
    g_mhc_file_details_for_monitoring[3].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[3].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[3].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[4].filename,"events-segment1.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[4].cycle_time = 10;
    g_mhc_file_details_for_monitoring[4].handle = handle++;
    g_mhc_file_details_for_monitoring[4].version= 48;
    g_mhc_file_details_for_monitoring[4].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[4].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[4].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[5].filename,"eng-strings-segment1.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[5].cycle_time = 10;
    g_mhc_file_details_for_monitoring[5].handle = handle++;
    g_mhc_file_details_for_monitoring[5].version= 48;
    g_mhc_file_details_for_monitoring[5].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[5].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[5].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[6].filename,"events-segment2.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[6].cycle_time = 10;
    g_mhc_file_details_for_monitoring[6].handle = handle++;
    g_mhc_file_details_for_monitoring[6].version= 44;
    g_mhc_file_details_for_monitoring[6].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[6].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[6].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[7].filename,"eng-strings-segment2.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[7].cycle_time = 10;
    g_mhc_file_details_for_monitoring[7].handle = handle++;
    g_mhc_file_details_for_monitoring[7].version= 44;
    g_mhc_file_details_for_monitoring[7].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[7].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[7].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[8].filename,"hin-strings-segment0.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[8].cycle_time = 10;
    g_mhc_file_details_for_monitoring[8].handle = handle++;
    g_mhc_file_details_for_monitoring[8].version= 11;
    g_mhc_file_details_for_monitoring[8].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[8].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[8].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[9].filename,"hin-strings-segment1.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[9].cycle_time = 44;
    g_mhc_file_details_for_monitoring[9].handle = handle++;
    g_mhc_file_details_for_monitoring[9].version= 6;
    g_mhc_file_details_for_monitoring[9].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[9].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[9].is_file_acquired = false;

    strcpy(g_mhc_file_details_for_monitoring[10].filename,"hin-strings-segment2.db-v00000.zlib");
    g_mhc_file_details_for_monitoring[10].cycle_time = 10;
    g_mhc_file_details_for_monitoring[10].handle = handle++;
    g_mhc_file_details_for_monitoring[10].version= 40;
    g_mhc_file_details_for_monitoring[10].alarm_handle = 0;
    g_mhc_file_details_for_monitoring[10].is_alarm_set = false;
    g_mhc_file_details_for_monitoring[10].is_file_acquired = false;

    f_mhc_file_count_for_monitoring = 11;

    MHSI_LOG_FN_EXIT(MHC_API_STATUS_OK);
}

#if 1 /* BB: testing commented for new mock */
void MHC_UpdateClientListener(MHC_API_CLIENT_LISTENER listener)
{
    MHSI_DECLARE_FUNCTION("MHC_UpdateClientListener");
    MHSI_LOG_FN_ENTRY();

    f_mhc_client_listener = listener;

    MHSI_LOG_FN_EXIT(MHC_API_STATUS_OK);
}

/******************************************************************************
 *  Function Name : Create_MOCK_MHC_Task
 *****************************************************************************/
 /*!
 *  \brief          This interface will create mock MHC task
 *
 *  \param[in]      None
 *
 *  \return         Status
 *
 *****************************************************************************/
MHC_API_STATUS Create_MOCK_MHC_Task (void)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS           status;
    SYSTEMUTIL_THR_Thread_t mock_mhc_thread;

    status = SYSTEMITC_API_CreateEventQueue(&f_mock_mhc_event_queue);

    /* Set the stack Size */
    status = SYSTEMUTIL_THR_SetStack(
                                     &mock_mhc_thread,
                                     MOCK_MHC_STACK_SIZE,
                                     f_mock_task_stack);

    /* Set the Priority */
    status = SYSTEMUTIL_THR_SetPriority(
                                        &mock_mhc_thread,
                                        MOCK_MHC_TASK_PRIORITY );

    /* Create the Thread */
    status = SYSTEMUTIL_THR_Create(
                                   &mock_mhc_thread,
                                   "MOCK_MHC_Task",
                                   MOCK_MHC_Task,
                                   NULL,
                                   NULL);

    if(status == SYSTEMUTIL_STATUS_OK)
    {
        return_status = MHC_API_STATUS_OK;
    }

    return(return_status);
}

/******************************************************************************
 *  Function Name : MOCK_MHC_Task
 *****************************************************************************/
 /*!
 *  \brief          MHC MOCK task to process all events
 *
 *
 *  \param[in]      payload
 *****************************************************************************/
static void MOCK_MHC_Task(void)
{
    SYSTEM_STATUS       status;
    static int8_t       event_payload_data[255];
    uint32_t            event;
    int8_t*             event_payload;
    uint32_t            payload_length;
    bool                flag = true;
    MHC_API_MODULE_DATA mod_payload;
    uint32_t            file_handle;
    MHC_API_TAG         payload_status;
    MHC_API_INTERNAL_DATA* open_payload;
    MHC_API_MODULE_ACQUIRE_DATA *acquire_payload;
    MHC_API_STATUS      return_status;

    MHSI_DECLARE_FUNCTION("MOCK_MHC_Task");
    MHSI_LOG_FN_ENTRY();

    while (flag)
    {
        event_payload = event_payload_data;
        status = SYSTEMITC_API_PendEvent(&f_mock_mhc_event_queue,0);

        if(status == SYSTEMITC_OK)
        {
            payload_length = MOCK_MHC_MAX_PAYLOAD_SIZE;

            status  = SYSTEMITC_API_ReadEvent(
                                          &f_mock_mhc_event_queue,
                                          &event,
                                          event_payload,
                                          &payload_length);

            if(status == SYSTEMITC_OK)
            {
                switch(event)
                {
                    case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_CLIENT_APPLICATION_FOUND"));

                        f_mhc_client_listener(
								0,
                                MHC_API_HANDLE_TYPE_CLIENT,
                                0,
                                event,
                                0);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_ACQUIRE_INT:
                    {
                        acquire_payload = (MHC_API_MODULE_ACQUIRE_DATA*)event_payload;
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_MODULE_ACQUIRE_INT for file %s",acquire_payload->file_name));
                        return_status = MHC_AcquireModule(
                                          acquire_payload->file_name,
                                          acquire_payload->storage_filename,
                                          acquire_payload->file_index);
                    }
                    break;

                    case MHC_API_EVENT_SESSION_AC_ACQUIRED:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_SESSION_AC_ACQUIRED"));

                        f_mhc_client_listener(
								0,
                                MHC_API_HANDLE_TYPE_SESSION,
                                0,
                                event,
                                0);
                    }
                    break;

                    case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_SESSION_AC_VERSION_CHANGED"));

                        f_mhc_client_listener(
								0,
                                MHC_API_HANDLE_TYPE_SESSION,
                                0,
                                event,
                                0);
                    }
                    break;

                    case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"));

                        f_mhc_client_listener(
							0,
                            MHC_API_HANDLE_TYPE_SESSION,
                            0,
                            event,
                            MHC_API_STATUS_OK);

                    }
                    break;

                    case MHC_API_EVENT_SESSION_SUSPENDED:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_SESSION_SUSPENDED"));

                        f_mhc_client_listener(
							0,
                                        MHC_API_HANDLE_TYPE_SESSION,
                                        0,
                                        event,
                                        NULL);
                    }
                    break;

                    case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS"));

                        f_mhc_client_listener(
							0,
                                        MHC_API_HANDLE_TYPE_SESSION,
                                        0,
                                        event,
                                        NULL);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_OPENED:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_MODULE_OPENED"));

                        open_payload = (MHC_API_INTERNAL_DATA*)event_payload;

                        file_handle = open_payload->handle;

                        mod_payload.version = open_payload->version;

                        f_mhc_client_listener(
							0,
                                MHC_API_HANDLE_TYPE_MODULE,
                                file_handle,
                                event,
                                &mod_payload);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS 0x%X",
                            ((MHC_API_DELETE_MOD_DATA*)(event_payload))->handle));

                        file_handle = ((MHC_API_DELETE_MOD_DATA*)(event_payload))->handle;
                        payload_status = ((MHC_API_DELETE_MOD_DATA*)(event_payload))->status;

                        f_mhc_client_listener(
							0,
                                MHC_API_HANDLE_TYPE_MODULE,
                                file_handle,
                                event,
                                payload_status);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
                    {
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_MODULE_ACQUISITION_FAILED 0x%X",
                            ((MHC_API_DELETE_MOD_DATA*)(event_payload))->handle));

                        file_handle = ((MHC_API_DELETE_MOD_DATA*)(event_payload))->handle;
                        f_mhc_client_listener(
							0,
                                MHC_API_HANDLE_TYPE_MODULE,
                                file_handle,
                                event,
                                NULL);
                    }
                    break;

                    case MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS:
                    {
                        acquire_payload = (MHC_API_MODULE_ACQUIRE_DATA*)event_payload;
                        MHSI_LOG_INFO1(("MOCK_MHC_Task: MHC_API_EVENT_MODULE_MONITOR"));
                        return_status = MHC_AcquireModuleForMonitoring(
                                          acquire_payload->file_name,
                                          acquire_payload->storage_filename,
                                          acquire_payload->file_index);
                    }
                    break;

                    default:
                    break;
                }
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);
}
#endif

MHC_API_STATUS PostEventToMockMHCTask(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length)
{
    SYSTEM_STATUS status;
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("PostEventToMockMHCTask");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1((" event 0x%X payload 0x%X len 0x%X\n",event,payload,payload_length));
    /* Post the event to MOCK MHC Task */
    status = SYSTEMITC_API_PostEvent (
                                      &f_mock_mhc_event_queue,
                                      event,
                                      payload,
                                      payload_length);

    if(status == SYSTEMITC_OK)
    {
        return_status = MHC_API_STATUS_OK;
    }
    else
    {
        MHSI_LOG_FATAL(("Posting of event 0x%X to MOCK MHC task failed with status 0x%X",
            event,
            status));
    }

    MHSI_LOG_FN_EXIT(status);

    return(return_status);
}


MHC_API_HANDLE* MHC_GetFileHandleBasedOnIndex(uint32_t file_index)
{
    if(f_monitor_on == false)
    {
        return(g_mhc_file_details[file_index].handle);
    }
    else
    {
    return(g_mhc_file_details_for_monitoring[file_index].handle);
    }
}

MHC_API_STATUS MHC_GetAlarmDetailsBasedOnIndex(
                                               uint32_t  file_index,
                                               bool*     is_alarm_set,
                                               uint32_t* alarm_handle)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;

    if(f_monitor_on == false)
    {
        if(g_mhc_file_details[file_index].is_alarm_set == true)
        {
            *is_alarm_set = true;
            *alarm_handle = g_mhc_file_details[file_index].alarm_handle;
        }
    }
    else
    {
        if(g_mhc_file_details_for_monitoring[file_index].is_alarm_set == true)
        {
            *is_alarm_set = true;
            *alarm_handle = g_mhc_file_details_for_monitoring[file_index].alarm_handle;
        }
    }

    return(status);
}

MHC_API_STATUS MHC_SetAlarmDetailsBasedOnIndex(
                                               uint32_t  file_index,
                                               bool      alarm_set)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;

    if(f_monitor_on == false)
    {
        g_mhc_file_details[file_index].is_alarm_set = alarm_set;
    }
    else
    {
        g_mhc_file_details_for_monitoring[file_index].is_alarm_set = alarm_set;
    }

    return(status);
}

MHC_API_STATUS MOCK_MHC_DumpFileToBFS(int8_t* file_name, int8_t* storage_fname)
{
    BFS_FILE *out_fp;
    FILE *in_fp;
    UBYTE *ptr = NULL;
    int8_t in_filename[64];
    MHC_API_STATUS status = MHC_API_STATUS_OK;
    BFS_STATUS bfs_status;
    int32_t size;

    MHSI_DECLARE_FUNCTION("MOCK_MHC_DumpFileToBFS");
    MHSI_LOG_FN_ENTRY();

#if 0
    sprintf(in_filename, "/NDS/bin/MHSI_Files/""%s", file_name);
#endif /* #if 0*/

    if(f_monitor_on == false)
    {
        sprintf(in_filename, "/NDS/bin/MHSI_Files2/""%s", file_name);
    }
    else
    {
        printf("Monitor dump %s %s\n",file_name,storage_fname);
        sprintf(in_filename, "/NDS/bin/MHSI_Files3/""%s", file_name);
    }

    in_fp =fopen(in_filename, "rb");

    MHSI_LOG_INFO1(("input fname %s opened with ptr 0x%X",in_filename,in_fp));
    if(in_fp != NULL)
    {
        fseek (in_fp, 0, SEEK_END);
        size = ftell(in_fp);
        fseek(in_fp, 0,SEEK_SET);

        ptr = APIMalloc(size);
        MHSI_LOG_INFO1(("inptu file size 0x%X", size));
        if ( ptr )
        {
            out_fp = BFS_API_Open( storage_fname, READWRITE_WRITE_FROM_BEGINNING);

            MHSI_LOG_INFO1(("output fname %s opened with ptr 0x%X",storage_fname,out_fp));
            if(out_fp != NULL)
            {
                fread_unlocked( ptr, 1, size, in_fp );

                bfs_status = BFS_API_Write(ptr, size, out_fp);
                MHSI_LOG_INFO1(("BFS write status 0x%X",bfs_status));

                APIFree(ptr);

                bfs_status = BFS_API_Close(out_fp);
                MHSI_LOG_INFO1(("BFS close status 0x%X",bfs_status));
                status = MHC_API_STATUS_OK;
            }
            else
            {
                MHSI_LOG_INFO1(("MOCK_MHC_DumpFileToBFS: openeing output file %s failed\n",
                            storage_fname));
            }
        }
        fclose(in_fp);
    }
    else
    {
        MHSI_LOG_INFO1(("MOCK_MHC_DumpFileToBFS: openeing input file %s from path failed\n",
                file_name,in_filename));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

static MHC_API_STATUS MHC_MOCK_Acquire(int8_t* file_name, int8_t* storage_filename)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;
    BFS_FILE* bfs_file_handle;

    MHSI_DECLARE_FUNCTION("MHC_MOCK_Acquire");
    MHSI_LOG_FN_ENTRY();

    /* Dump the file in BFS */
    status = MOCK_MHC_DumpFileToBFS(file_name,storage_filename);

#if 0
    BFS_DUMP_FILE_X_TO_DISK(storage_filename,"/NDS/bin/dir.db");
#endif /* #if 0*/

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

#if 1
MHC_API_STATUS MOCK_MHC_GetFileDetailsBasedOnModuleName(
                                          int8_t*     file_name,
                                          uint32_t* in_file_handle,
                                          uint32_t* file_index)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    uint32_t file_count;

    MHSI_DECLARE_FUNCTION("MOCK_MHC_GetFileDetailsBasedOnModuleName");
    MHSI_LOG_FN_ENTRY();

    if(f_monitor_on == false)
    {
        for(file_count = 0; file_count < f_mhc_file_count; file_count++)
        {
            {
                printf("%s %s\n",g_mhc_file_details[file_count].filename,file_name);
                if(strcmp(
                    (g_mhc_file_details[file_count].filename),
                    file_name) == 0)
                {
                    *in_file_handle = g_mhc_file_details[file_count].handle;
                    *file_index = file_count;
                    printf("MOCK_MHC_GetFileDetailsBasedOnModuleName 0x%X",*in_file_handle);
                    status = MHC_API_STATUS_OK;
                    break;
                }
            }
        }
    }
    else
    {
        for(file_count = 0; file_count < f_mhc_file_count_for_monitoring; file_count++)
        {
            {
                if(strcmp(
                    (g_mhc_file_details_for_monitoring[file_count].filename),
                    file_name) == 0)
                {
                    *in_file_handle = g_mhc_file_details_for_monitoring[file_count].handle;
                    *file_index = file_count;
                    printf("MOCK_MHC_GetFileDetailsBasedOnModuleName 0x%X",*in_file_handle);
                    status = MHC_API_STATUS_OK;
                    break;
                }
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}
#endif

MHC_API_STATUS MOCK_MHC_GetFileDetailsBasedOnModuleHandle(
                                                uint32_t module_handle,
                                                int8_t*     file_name,
                                                uint32_t* file_index)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    uint32_t file_count;

    MHSI_DECLARE_FUNCTION("MOCK_MHC_GetFileDetailsBasedOnModuleHandle");
    MHSI_LOG_FN_ENTRY();

    if(f_monitor_on == false)
    {
        for(file_count = 0; file_count < f_mhc_file_count; file_count++)
        {
            if(module_handle == g_mhc_file_details[file_count].handle)
            {
                strcpy(
                    file_name,
                    (g_mhc_file_details[file_count].filename));
                *file_index = file_count;

                MHSI_LOG_INFO1(("Get details: File name %s File Handle 0x%X file Index 0x%X",
                    file_name,
                    module_handle,
                    *file_index));

                status = MHC_API_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        for(file_count = 0; file_count < f_mhc_file_count_for_monitoring; file_count++)
        {
            if(module_handle == g_mhc_file_details_for_monitoring[file_count].handle)
            {
                strcpy(
                    file_name,
                    (g_mhc_file_details_for_monitoring[file_count].filename));
                *file_index = file_count;

                MHSI_LOG_INFO1(("File name %s File Handle 0x%X file Index 0x%X",
                    file_name,
                    module_handle,
                    *file_index));

                status = MHC_API_STATUS_OK;
                break;
            }
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

MHC_API_STATUS MHC_SetAlarmForFileToBeAdded(void)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_INFO         alarm_info;
    SYSTEMALARM_ALARM_HANDLE       alarm_handle;

    MHSI_DECLARE_FUNCTION("MHC_SetAlarmForFileToBeAdded");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMALARM_Init();

    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.callback = ModuleAdded_Callbk;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.timeout = MOCK_MHC_TIMEOUT_IN_MSEC;
    alarm_info.alarm_data.rel_info.user_data = 0;

    sys_status = SYSTEMALARM_Set(&alarm_info,&alarm_handle);
    if(sys_status == SYSTEMALARM_STATUS_OK)
    {
        status = MHC_API_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


MHC_API_STATUS MHC_AcquireModule(
                                int8_t* filename,
                                int8_t* storage_filename,
                                uint32_t file_index)
{
    MHC_API_STATUS                status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHC_AcquireModule");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("file_name %s storage_filename %s ",
                        filename,
                     (int8_t *)storage_filename));

    printf("Monitor %d\n",f_monitor_on);

    if(f_monitor_on == false)
    {
        {
            /*
             * Set the Alarm so that on the expiry of the same :
             * if the file is acquired the File Acqd notification
             * is sent to MHSI
             */
            MHC_SetAlarmForFileAcquisition(file_index);
            status = MHC_MOCK_Acquire(filename,(int8_t *)storage_filename);
            if(status == MHC_API_STATUS_OK)
            {
                g_mhc_file_details[file_index].is_file_acquired = true;
            }
        }
    }
    else
    {
        /*
         * Set the Alarm so that on the expiry of the same :
         * if the file is acquired the File Acqd notification
         * is sent to MHSI
         */
        MHC_SetAlarmForFileAcquisition(file_index);
        status = MHC_MOCK_Acquire(filename,(int8_t *)storage_filename);
        if(status == MHC_API_STATUS_OK)
        {
            g_mhc_file_details_for_monitoring[file_index].is_file_acquired = true;
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return (status);

}

MHC_API_STATUS MHC_AcquireModuleForMonitoring(
                                int8_t* filename,
                                int8_t* storage_filename,
                                uint32_t file_index)
{
    MHC_API_STATUS                status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHC_AcquireModuleForMonitoring");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("file_name %s storage_filename %s ",
                        filename,
                     (int8_t *)storage_filename));

    printf("MHC_AcquireModuleForMonitoring \n");

    /*
     * Set the Alarm so that on the expiry of the same :
     * if the file is acquired the File Acqd notification
     * is sent to MHSI
     */
    MHC_SetAlarmForMonitoringFileAcquisition(file_index);

    strcpy(f_monitor_filename,filename);
    strcpy(f_monitor_strg_filename,storage_filename);

    MHSI_LOG_FN_EXIT(status);

    return (status);

}

static void ModuleOpen_ForMonitor_Callbk(
                        SYSTEMALARM_ALARM_HANDLE handle,
                        uint32_t user_data_handle)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    MHC_API_INTERNAL_DATA open_payload;
    uint32_t failed_payload;
    uint32_t file_index;
    int8_t file_name[64];
    MHC_API_DELETE_MOD_DATA       payload;

    MHSI_DECLARE_FUNCTION("ModuleOpen_ForMonitor_Callbk");
    MHSI_LOG_FN_ENTRY();

    f_monitor_on = true;
    status = MHC_MOCK_Acquire(f_monitor_filename,(int8_t *)f_monitor_strg_filename);
    if(status == MHC_API_STATUS_OK)
    {
        g_mhc_file_details_for_monitoring[0].is_file_acquired = true;
    }

    status = MOCK_MHC_GetFileDetailsBasedOnModuleHandle(
                                                    user_data_handle,
                                                    file_name,
                                                    &file_index);

    if(status == MHC_API_STATUS_OK)
    {
        if(
            (g_mhc_file_details_for_monitoring[file_index].alarm_handle == handle) &&
            (g_mhc_file_details_for_monitoring[file_index].is_alarm_set == true))
        {
            if(g_mhc_file_details_for_monitoring[file_index].is_file_acquired == true)
            {
                g_mhc_file_details_for_monitoring[file_index].is_alarm_set = false;
                open_payload.handle = g_mhc_file_details_for_monitoring[file_index].handle;
                open_payload.version = g_mhc_file_details_for_monitoring[file_index].version;

                MHSI_LOG_INFO1(("Post event MHC_API_EVENT_MODULE_OPENED for filehandle 0x%X to MHC Mock Task",
                    open_payload.handle));

                status = PostEventToMockMHCTask(
                                            MHC_API_EVENT_MODULE_OPENED,
                                            &open_payload,
                                            sizeof(MHC_API_INTERNAL_DATA));
            }
            else
            {
                g_mhc_file_details_for_monitoring[file_index].is_alarm_set = false;
                failed_payload = g_mhc_file_details_for_monitoring[file_index].handle;

                g_file_details = MHC_TEST_FILE_MODIFICATION_REASON_START;

                MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_ACQUISITION_FAILED for filehandle 0x%X to MHC Mock Task",
                    failed_payload));

                status = PostEventToMockMHCTask(
                                            MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                                            &failed_payload,
                                            sizeof(uint32_t));

                MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS for filehandle 0x%X to MHC Mock Task",
                    failed_payload));

                payload.status = MHC_API_STATUS_OK;
                payload.handle = g_mhc_file_details_for_monitoring[file_index].handle;

                status = PostEventToMockMHCTask(
                                MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                                &payload,
                                sizeof(MHC_API_DELETE_MOD_DATA));
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);
}

void ModuleOpen_Callbk(
                        SYSTEMALARM_ALARM_HANDLE handle,
                        uint32_t user_data_handle)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    MHC_API_INTERNAL_DATA open_payload;
    uint32_t failed_payload;
    uint32_t file_index;
    int8_t file_name[64];
    MHC_API_DELETE_MOD_DATA       payload;

    MHSI_DECLARE_FUNCTION("ModuleOpen_Callbk");
    MHSI_LOG_FN_ENTRY();

    status = MOCK_MHC_GetFileDetailsBasedOnModuleHandle(
                                                    user_data_handle,
                                                    file_name,
                                                    &file_index);

    if(status == MHC_API_STATUS_OK)
    {
        if(f_monitor_on == false)
        {
            if(
                (g_mhc_file_details[file_index].alarm_handle == handle) &&
                (g_mhc_file_details[file_index].is_alarm_set == true))
            {
                if(g_mhc_file_details[file_index].is_file_acquired == true)
                {
                    g_mhc_file_details[file_index].is_alarm_set = false;
                    open_payload.handle = g_mhc_file_details[file_index].handle;
                    open_payload.version = g_mhc_file_details[file_index].version;

                    MHSI_LOG_INFO1(("Post event MHC_API_EVENT_MODULE_OPENED for filehandle 0x%X to MHC Mock Task",
                        open_payload.handle));

                    status = PostEventToMockMHCTask(
                                                MHC_API_EVENT_MODULE_OPENED,
                                                &open_payload,
                                                sizeof(MHC_API_INTERNAL_DATA));
                }
                else
                {
                    g_mhc_file_details[file_index].is_alarm_set = false;
                    failed_payload = g_mhc_file_details[file_index].handle;

                    g_file_details = MHC_TEST_FILE_MODIFICATION_REASON_START;

                    MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_ACQUISITION_FAILED for filehandle 0x%X to MHC Mock Task",
                        failed_payload));

                    status = PostEventToMockMHCTask(
                                                MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                                                &failed_payload,
                                                sizeof(uint32_t));

                    MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS for filehandle 0x%X to MHC Mock Task",
                        failed_payload));

                    payload.status = MHC_API_STATUS_OK;
                    payload.handle = g_mhc_file_details[file_index].handle;

                    status = PostEventToMockMHCTask(
                                    MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                                    &payload,
                                    sizeof(MHC_API_DELETE_MOD_DATA));
                }
            }
        }
        else
        {
            if(
                (g_mhc_file_details_for_monitoring[file_index].alarm_handle == handle) &&
                (g_mhc_file_details_for_monitoring[file_index].is_alarm_set == true))
            {
                if(g_mhc_file_details_for_monitoring[file_index].is_file_acquired == true)
                {
                    g_mhc_file_details_for_monitoring[file_index].is_alarm_set = false;
                    open_payload.handle = g_mhc_file_details_for_monitoring[file_index].handle;
                    open_payload.version = g_mhc_file_details_for_monitoring[file_index].version;

                    MHSI_LOG_INFO1(("Post event MHC_API_EVENT_MODULE_OPENED for filehandle 0x%X to MHC Mock Task",
                        open_payload.handle));

                    status = PostEventToMockMHCTask(
                                                MHC_API_EVENT_MODULE_OPENED,
                                                &open_payload,
                                                sizeof(MHC_API_INTERNAL_DATA));
                }
                else
                {
                    g_mhc_file_details_for_monitoring[file_index].is_alarm_set = false;
                    failed_payload = g_mhc_file_details_for_monitoring[file_index].handle;

                    g_file_details = MHC_TEST_FILE_MODIFICATION_REASON_START;

                    MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_ACQUISITION_FAILED for filehandle 0x%X to MHC Mock Task",
                        failed_payload));

                    status = PostEventToMockMHCTask(
                                                MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                                                &failed_payload,
                                                sizeof(uint32_t));

                    MHSI_LOG_INFO1(("Posted event MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS for filehandle 0x%X to MHC Mock Task",
                        failed_payload));

                    payload.status = MHC_API_STATUS_OK;
                    payload.handle = g_mhc_file_details_for_monitoring[file_index].handle;

                    status = PostEventToMockMHCTask(
                                    MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                                    &payload,
                                    sizeof(MHC_API_DELETE_MOD_DATA));
                }
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);
}

static MHC_API_STATUS MHC_SetAlarmForFileAcquisition(uint32_t file_index)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_INFO         alarm_info;
    SYSTEMALARM_ALARM_HANDLE       alarm_handle;

    MHSI_DECLARE_FUNCTION("MHC_SetAlarmForFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMALARM_Init();

    if(f_monitor_on == false)
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.callback = ModuleOpen_Callbk;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.timeout = MOCK_MHC_TIMEOUT_IN_MSEC;
        alarm_info.alarm_data.rel_info.user_data = g_mhc_file_details[file_index].handle;

        sys_status = SYSTEMALARM_Set(&alarm_info,&alarm_handle);
        if(sys_status == SYSTEMALARM_STATUS_OK)
        {
            g_mhc_file_details[file_index].alarm_handle = alarm_handle;
            g_mhc_file_details[file_index].is_alarm_set = true;
            status = MHC_API_STATUS_OK;
        }
    }
    else
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.callback = ModuleOpen_Callbk;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.timeout = MOCK_MHC_TIMEOUT_IN_MSEC;
        alarm_info.alarm_data.rel_info.user_data = g_mhc_file_details_for_monitoring[file_index].handle;

        sys_status = SYSTEMALARM_Set(&alarm_info,&alarm_handle);
        if(sys_status == SYSTEMALARM_STATUS_OK)
        {
            g_mhc_file_details_for_monitoring[file_index].alarm_handle = alarm_handle;
            g_mhc_file_details_for_monitoring[file_index].is_alarm_set = true;
            status = MHC_API_STATUS_OK;
        }
    }


    MHSI_LOG_FN_EXIT(status);

    return(status);
}

static MHC_API_STATUS MHC_SetAlarmForMonitoringFileAcquisition(uint32_t file_index)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_INFO         alarm_info;
    SYSTEMALARM_ALARM_HANDLE       alarm_handle;

    MHSI_DECLARE_FUNCTION("MHC_SetAlarmForMonitoringFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMALARM_Init();

    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.callback = ModuleOpen_ForMonitor_Callbk;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.timeout = MOCK_MHC_MONITOR_TIMEOUT_IN_MSEC;

    printf("Monitor Alarm: %d\n",alarm_info.alarm_data.rel_info.timeout);
    alarm_info.alarm_data.rel_info.user_data = g_mhc_file_details_for_monitoring[file_index].handle;

    sys_status = SYSTEMALARM_Set(&alarm_info,&alarm_handle);
    if(sys_status == SYSTEMALARM_STATUS_OK)
    {
        g_mhc_file_details_for_monitoring[file_index].alarm_handle = alarm_handle;
        g_mhc_file_details_for_monitoring[file_index].is_alarm_set = true;
        status = MHC_API_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

MHC_API_STATUS MHC_CancelAlarm(uint32_t alarm_handle)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;

    MHSI_DECLARE_FUNCTION("MHC_CancelAlarm");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMALARM_Cancel(alarm_handle);
    if(sys_status == SYSTEMALARM_STATUS_OK)
    {
        status = MHC_API_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

void ModuleAdded_Callbk(
                        SYSTEMALARM_ALARM_HANDLE handle,
                        uint32_t user_data_handle)
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("ModuleAdded_Callbk");
    MHSI_LOG_FN_ENTRY();

    g_file_details = MHC_TEST_FILE_MODIFICATION_REASON_ADDED;
    status = PostEventToMockMHCTask(
                                MHC_API_EVENT_SESSION_AC_VERSION_CHANGED,
                                NULL,
                                0U);

    MHSI_LOG_FN_EXIT(status);
}


/* BB: testing not used, need to have proper implementation */
#if 0
MHC_API_STATUS MOCK_MHC_Term ( MHC_API_TAG data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    /* Set the variable to indicate the MHC is not initialized */
    g_mhc_initialised = false;

    return return_status;
}
#endif

/*****************************************************************************
 *	File name : mhsi_test_suite_dependency_notifications.c
 *	Purpose	  : This file contains suite definitions for tests to
 *              verify arrival of dependency notifications.
 *
 *
 *****************************************************************************/
#include "mhsi_test_bb_updates.h"

#define TEST_MHSI_PU_DEFAULT_DEPTH (168U)
#define TEST_MHSI_PU_TIMEOUT       (60U)
#define TEST_BB_DIR_DB_HANDLE      (0x100U)


#define TEST_MHSI_PU_RAM_SIZE_DEFAULT          (20800U)
#define TEST_MHSI_PU_RAM_PATH                  ("/NDS/MHSI/")
#define TEST_MHSI_PU_DISK_PATH                  ("/NDS/etc/")
#define TEST_MHSI_PU_APPLICATION_PID           (141U)
#define TEST_MHSI_PU_NUM_SEGMENTS_IN_PARTITION (255U)


#define TEST_MHSI_PU_DAY_1_DB_PATH              ("/NDS/test/upc_db/partition/db/1/")
#define TEST_MHSI_PU_DAY_1_PU1_DB_PATH          ("/NDS/test/upc_db/partition/db/1.0-1-2/")
#define TEST_MHSI_PU_DAY_1_PU2_DB_PATH          ("/NDS/test/upc_db/partition/db/1.0-2-3/")
#define TEST_MHSI_PU_DAY_2_DB_PATH              ("/NDS/test/upc_db/partition/db/2/")
#define TEST_MHSI_PU_DAY_2_PU_DB_PATH           ("/NDS/test/upc_db/partition/db/2.0-1-2/")

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_pu_dual_storage[] =
{
    {
        MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
        MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
        TEST_MHSI_PU_RAM_SIZE_DEFAULT,
        (uint8_t*)TEST_MHSI_PU_RAM_PATH,
        1U,
    },
    {
        MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
        MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
        TEST_MHSI_PU_RAM_SIZE_DEFAULT * 10U,
        (uint8_t*)TEST_MHSI_PU_DISK_PATH,
        TEST_MHSI_PU_NUM_SEGMENTS_IN_PARTITION,
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_pu_dual_memory =
{
    2U,
    &f_mhsi_pu_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_pu_dual_path =
{
    TEST_MHSI_PU_APPLICATION_PID,
    96,
    96,
    &f_mhsi_pu_dual_memory
};

static MHSI_API_SERVICE_REF f_test_mhsi_pu_service_ref =
{
    26933,
    1,
    1
};

static void TEST_MHSI_PU_VerifySchedule_Day1(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_VerifySchedule_Day1");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(96,
                                            "/NDS/test/upc_db/partition/db/1/directory.db",
                                            &f_test_mhsi_pu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(96,
                                                    "/NDS/test/upc_db/partition/db/1/directory.db",
                                                    &f_test_mhsi_pu_service_ref);

    Test_mhsi_partition_GetEventList();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void TEST_MHSI_PU_VerifySchedule_Day2(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_VerifySchedule_Day2");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(96,
                                            "/NDS/test/upc_db/partition/db/2/directory.db",
                                            &f_test_mhsi_pu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(96,
                                                    "/NDS/test/upc_db/partition/db/2/directory.db",
                                                    &f_test_mhsi_pu_service_ref);

    Test_mhsi_partition_GetEventList();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void TEST_MHSI_PU_VerifySchedule_Day1_ND(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_VerifySchedule_Day1");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(24,
                                            "/NDS/test/upc_db/partition/db/1/directory.db",
                                            &f_test_mhsi_pu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(96,
                                                    "/NDS/test/upc_db/partition/db/1/directory.db",
                                                    &f_test_mhsi_pu_service_ref);

    Test_mhsi_partition_GetEventList();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void TEST_MHSI_PU_VerifySchedule_Day2_ND(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_VerifySchedule_Day2");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(24,
                                            "/NDS/test/upc_db/partition/db/2/directory.db",
                                            &f_test_mhsi_pu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(96,
                                                    "/NDS/test/upc_db/partition/db/2/directory.db",
                                                    &f_test_mhsi_pu_service_ref);

    Test_mhsi_partition_GetEventList();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static int TEST_MHSI_PU_Init(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_Init");
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                        (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    Test_Updates_AddServiceLineup();

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return (int)status;
}

static int TEST_MHSI_PU_Term(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_PU_Term");
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return (int)status;
}

#if 0
static void Test_MHSI_PU_FullUpdate(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_FullUpdate");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/show/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/show/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/show/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}
#endif

/* Disk available throughout partial update. Partial Update after FTC */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 1 */
static void Test_MHSI_PU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;


    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk available throughout partial update. Partial Update during FTC */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 2 */
static void Test_MHSI_PU_DFTC(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_DFTC");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day1;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk down during partial update and again arrives later */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test cases Nos: 3, 5 */
static void Test_MHSI_PU_NDDPUAL(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_NDDPUAL");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH; /*0-1-2 means partial update on seg 0,1,2*/
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;


    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;


/******************************** need to verify events here ************************/
    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20U;   /* important: sleep for 20 sec before setting */
    commands[ii].params = (void*)&part_avai;
    ii++;

/******************** update code will send a 'disk_finished' even if disk was not available
********************* throughout the update. maybe a bug. so will have to do this step.*/
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day1;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}

/* no disk when partial update starts and arrives later */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test cases Nos: 4, 5 */
static void Test_MHSI_PU_NDSPUAL(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_NDSPUAL");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH; /*0-1-2 means partial update on seg 0,1,2*/
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


/************************** no further events will arrive until partition is made available ********/
/************************** so wait for a few sec and verify ram updates ************/

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20U;
    commands[ii].params = (void*)&part_avai;
    ii++;

/******************** update code will send a 'disk_finished' even if disk was not available
********************* throughout the update. maybe a bug. so will have to do this step.*/
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day1;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk available throughout partial update. FTC -> Partial Update during Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 7 */
static void Test_MHSI_PU_UPUP(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_1_PU2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = TEST_MHSI_PU_DAY_1_PU2_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day1;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk not available after FTC. FTC -> Disk Down -> Partial Update during Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 6, 8 */
static void Test_MHSI_PU_UPUP_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_1_PU2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = TEST_MHSI_PU_DAY_1_PU2_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day1;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk available throughout partial update. FTC -> Full Update During Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 3 */
static void Test_MHSI_PU_UPUP_FUDPU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_FUDPU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day2;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk not available after FTC. FTC -> Disk down -> Full Update During Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 6 */
static void Test_MHSI_PU_UPUP_FUDPU_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_FUDPU_ND");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = TEST_MHSI_PU_DAY_1_PU1_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day2_ND;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk available throughout. FTC -> Partial Update During Full Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 1 */
static void Test_MHSI_PU_UPUP_PUDFU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_PUDFU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig.dbs_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_2_PU_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig2.dbs_path = TEST_MHSI_PU_DAY_2_PU_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day2;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk not available for updates. FTC -> Disk down -> Partial Update During Full Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 4 */
static void Test_MHSI_PU_UPUP_PUDFU_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE verif;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_PUDFU_ND");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_pu_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = TEST_MHSI_PU_DAY_1_DB_PATH;
    strt_param.langs = "eng";
    strt_param.upd_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;


    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig.dbs_path = TEST_MHSI_PU_DAY_2_DB_PATH;
    trig.langs = "eng";
    trig.upd_path = TEST_MHSI_PU_DAY_2_PU_DB_PATH;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    trig2.dbs_path = TEST_MHSI_PU_DAY_2_PU_DB_PATH;
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;


    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    verif.verify_schedule = TEST_MHSI_PU_VerifySchedule_Day2_ND;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&verif;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ShowEventList,
 * Tests for retreiving event list using show_id
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_PartialUpdates(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[Partial Updates]Partial Upd after FTC",                         Test_MHSI_PU},
        { "[Partial Updates]Partial Upd during FTC",                        Test_MHSI_PU_DFTC},
        { "[Partial Updates]Disk down and up during Partial Upd",           Test_MHSI_PU_NDDPUAL},
        { "[Partial Updates]Disk down during FTC - up during Partial Upd",  Test_MHSI_PU_NDSPUAL},
        { "[Partial Updates]Partial update - Update during Update",         Test_MHSI_PU_UPUP},
        { "[Partial Updates]Partial update - Update during Update - No disk",  Test_MHSI_PU_UPUP_ND},
        { "[Partial Updates]Full update During Partial Update",             Test_MHSI_PU_UPUP_FUDPU},
        { "[Partial Updates]Full update During Partial Update - No Disk",   Test_MHSI_PU_UPUP_FUDPU_ND},
        { "[Partial Updates]Partial Update during Full Update",             Test_MHSI_PU_UPUP_PUDFU},
        { "[Partial Updates]Partial Update during Full Update - No Disk",   Test_MHSI_PU_UPUP_PUDFU_ND},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_PartialUpdates", TEST_MHSI_PU_Init, TEST_MHSI_PU_Term, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_PartialUpdates"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


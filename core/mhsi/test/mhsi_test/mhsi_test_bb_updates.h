#include "mhsi_test_bb.h"

typedef enum TEST_MHSI_BB_UPD_STEP_TYPE
{
    TEST_MHSI_BB_UPD_STEP_CONFIGURE = 0,                    /* Configure MHSI. Use #TEST_MHSI_BB_UPD_PARAM_CONFIGURE */
    TEST_MHSI_BB_UPD_STEP_START_MHSI,                       /* Start MHSI. Use #TEST_MHSI_BB_UPD_PARAM_START_MHSI */
    TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE,          /* Use #TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE */
    TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE, /* Use #TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_FORCED_UNAVAILABLE */
    TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST,            /* Use #TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST */
    TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED,           /* Use #TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED */
    TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE,       /* Use #TEST_MHSI_BB_UPD_PARAM_SERVICE_DB_WAIT */
    TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT,              /* Set the number of segment requests to wait on. Use #TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT */
    TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG,                     /* Wait till the above number of seg requests arrive. Use #TEST_MHSI_BB_UPD_PARAM_WAIT_NUM_SEG */
    TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE,               /* Wait till acqu completes. Use #TEST_MHSI_BB_UPD_PARAM_WAIT_ACQU_COMPLETE */
    TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE,                   /* Trigger an update. Use #TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE */
    TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE,                  /* Query MHSI to verify event props. Use #TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE */
    TEST_MHSI_BB_UPD_STEP_SLEEP,                            /* Sleep. Use #TEST_MHSI_BB_UPD_PARAM_SLEEP */
    TEST_MHSI_BB_UPD_STEP_STOP_MHSI,                        /* Stop MHSI. Use #TEST_MHSI_BB_UPD_PARAM_STOP_MHSI */
} TEST_MHSI_BB_UPD_STEP;


typedef void (*TEST_MHSI_BB_UPD_VerifySchedule)(void);

typedef struct TEST_MHSI_BB_UPD_PARAM_STEP_CONFIGURE_TYPE
{
   TEST_MHSI_ACQUISITION_CONFIG    *acqu_config;
   const char *                    preferred_si_language;
} TEST_MHSI_BB_UPD_PARAM_CONFIGURE;

typedef struct TEST_MHSI_BB_UPD_PARAM_START_MHSI_TYPE
{
    char *dbs_path;
    char *langs;
    char *upd_path;
}TEST_MHSI_BB_UPD_PARAM_START_MHSI;

typedef struct TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE_TYPE
{
    uint32_t partition_indx;
}TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE;

typedef struct TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_FORCED_UNAVAILABLE_TYPE
{
    uint32_t partition_indx;
}TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_FORCED_UNAVAILABLE;

typedef struct TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST_TYPE
{
    uint32_t partition_indx;
}TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST;

typedef struct TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED_TYPE
{
    uint32_t partition_indx;
}TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED;

/*
typedef struct TEST_MHSI_BB_UPD_PARAM_SERVICE_DB_WAIT_TYPE
{
    bool wait_for_svc_db;
}TEST_MHSI_BB_UPD_PARAM_SERVICE_DB_WAIT;
*/

typedef struct TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT_TYPE
{
    uint32_t num_seg_to_wait;
}TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT;

/* Currently not used
typedef struct TEST_MHSI_BB_UPD_PARAM_WAIT_NUM_SEG_TYPE
{

}TEST_MHSI_BB_UPD_PARAM_WAIT_NUM_SEG;
*/

/* Currently not used
typedef struct TEST_MHSI_BB_UPD_PARAM_WAIT_ACQU_COMPLETE_TYPE
{
}TEST_MHSI_BB_UPD_PARAM_WAIT_ACQU_COMPLETE;
*/

typedef struct TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE_TYPE
{
    char *dbs_path;
    char *langs;
    char *upd_path;
}TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE;


typedef struct TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE_TYPE
{
    TEST_MHSI_BB_UPD_VerifySchedule verify_schedule;
}TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE;

typedef struct TEST_MHSI_BB_UPD_PARAM_SLEEP_TYPE
{
    uint32_t sleep_time;
}TEST_MHSI_BB_UPD_PARAM_SLEEP;

/*
typedef struct TEST_MHSI_BB_UPD_PARAM_STOP_MHSI_TYPE
{

}TEST_MHSI_BB_UPD_PARAM_STOP_MHSI;
*/


typedef struct TEST_MHSI_BB_UPD_COMMAND_TYPE
{
    uint32_t sleep_time;
    TEST_MHSI_BB_UPD_STEP step;
    void *params;
}TEST_MHSI_BB_UPD_COMMAND;


typedef struct TEST_MHSI_BB_UPD_COMMAND_LIST_TYPE
{
    uint32_t num_commands;
    TEST_MHSI_BB_UPD_COMMAND *commands;
}TEST_MHSI_BB_UPD_COMMAND_LIST;


MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_Init(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_StartSequence(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_PerformCommands(TEST_MHSI_BB_UPD_COMMAND_LIST *command_list);
MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_ReportErrors(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_EndSequence(void);
MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_Term(void);


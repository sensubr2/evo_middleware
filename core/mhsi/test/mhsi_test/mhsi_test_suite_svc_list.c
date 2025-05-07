/*******************************************************************************
 *	File name : mhsi_test_suite_svc_extract.c
 *	Purpose	  : This file contains test cases related to service information
 *              extraction using generic API.
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"

#include "apimhsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_test_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_cc_iftoqc.h"
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"
#include "mhsi_test_bb.h"

#define TEST_MHSI_SVC_LIST_NUM_FILES            (14U)
#define TEST_MHSI_SVC_LIST_SRC_FILE_PATH        ("/NDS/test/upc_db/service_db/")
#define TEST_MHSI_SVC_LIST_UPDT_SRC_FILE_PATH   ("/NDS/test/upc_db/service_db/update/")
#define TEST_MHSI_SVC_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_SVC_NUM_SEG_IN_DIR_DB         (4U)
#define TEST_MHSI_SVC_SVC_ID                    (102U)
#define TEST_MHSI_SVC_TS_ID                     (65501U)
#define TEST_MHSI_SVC_NET_ID                    (1U)

#define TEST_MHSI_SVC_RAM_SIZE_DEFAULT          (1185000U)
#define TEST_MHSI_SVC_RAM_PATH                  ("/NDS/MHSI/")

#define TEST_MHSI_SVC_HDD_SIZE_DEFAULT          (1185000U)
#define TEST_MHSI_SVC_HDD_PATH                  ("/NDS/etc/")

#define TEST_MHSI_SVC_APPLICATION_PID           (141U)
#define TEST_MHSI_SVC_NUM_SERVICES              (3U)
#define TEST_MHSI_SVC_MAX_RESULTS_REQD          (3U)
#define TEST_MHSI_SVC_NUM_PB_PARAMS             (1U)
#define TEST_MHSI_SVC_MAX_SEG                   (0xFFU)

/* Variable to keep tarck of the number of complete notification */
uint8_t g_schedule_info_complete_count;

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_svc_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SVC_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SVC_RAM_PATH,
      TEST_MHSI_SVC_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SVC_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SVC_HDD_PATH,
      TEST_MHSI_SVC_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_svc_dual_memory =
{
    2U,
    &f_mhsi_svc_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_svc_dual_path =
{
    TEST_MHSI_SVC_APPLICATION_PID,
    TEST_MHSI_SVC_DEFAULT_DEPTH,
    TEST_MHSI_SVC_DEFAULT_DEPTH,
    &f_mhsi_svc_dual_memory
};

static MHSI_API_SERVICE_REF service_reference[] =
{
    {
        3U,
        3U,
        1U
    },
    {
        7U,
        7U,
        1U
    },
    {
        1U,
        1U,
        1U
    }
};

static uint32_t svc_group_ids[] = {1,2,3,4,5};

static MHSI_API_IN_PARAM_SERVICE_GROUP_IDS service_group_ids[] =
{
    {
      &svc_group_ids[0],
      5
    }
};

static void TEST_example_SvcListCheckOutput(const MHSI_API_OUTPUT_SERVICE_INFO *output );

void ServiceList_TestCase_Init(void);
void ServiceList_TestCase_Term( void );
static void Test_MHSISvcListScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info);

void  TEST_TestCase_GetAllServiceInformationServiceList(void);

static MHSI_CUNIT_STATUS Test_mhsi_ConfigAcqu_OpenModuleByName(void);

static MHSI_CUNIT_STATUS Test_mhsi_ConfigAcqu_OpenModuleByName_SvcUpdate(void);

static TEST_MHSI_START_PARAMS  f_mhsi_svc_dual_path_params =
{
    Test_MHSISvcListScheduleInfoListener,
    &f_mhsi_svc_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_MHSISvcServiceAcquisitionListener
};

static sem_t           mhsi_cunit_semaphore;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_service_status;

static bool test_svc_acq_callback = false;

static bool             f_test_mhsi_update_now = false;
static uint32_t                              f_test_mhsi_num_updated_files = 0U;

static bool f_check_version = false;
static uint32_t f_version_no_to_be_checked = 0U;

#define TEST_EXAMPLE_MAX_IN_PARAM_BAGS  (10)

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSISvcListScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_MHSISvcListScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSISvcListScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));

            /* Incrementing the complete notification count */
            f_test_mhsi_service_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post (&mhsi_cunit_semaphore);

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));

           break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSISvcServiceAcquisitionListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
void Test_MHSISvcServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSISvcServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            MHSI_CUNIT_LOG_INFO(("Version Number: 0x%x", svc_acquisition_info->version_number));
			if (f_check_version == true)
			{
				f_check_version = false;
    			TEST_ASSERT_EQUAL(svc_acquisition_info->version_number,f_version_no_to_be_checked);
			}

            /* Incrementing the complete notification count */
            if (test_svc_acq_callback == true)
            {
                f_test_mhsi_service_status = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED;
                sem_post (&mhsi_cunit_semaphore);
            }

            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

static int TEST_WaitForResponse(sem_t      *p_sem,
                                int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_WaitForResponse"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        MHSI_CUNIT_LOG_ERR(("clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(p_sem, &ts) == 0)
        {
            rv = 0;
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED"));
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(rv);

    return rv;
}




/******************************************************************************/
void  TEST_TestCase_GetAllServiceInformationServiceList(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    //MHSI_API_INPUT_SERVICE_INFO input;
    MHSI_API_OUTPUT_SERVICE_INFO output;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[TEST_MHSI_SVC_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;
    uint32_t max_result_req = 17;
    MHSI_API_LIST_HANDLE handle;
    MHSI_API_INPUT_SERVICE_LIST input;
    MHSI_API_INPUT_SERVICE_LIST_RETRIEVE retrieval_criteria;
    bool flag = true;
    uint32_t actual_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_TestCase_GetAllServiceInformationServiceList"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_InitMemCheck();

    input.request_fields  = MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_LCN;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_KEY;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_URI;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;

    service_ref.service_reference = (MHSI_API_SERVICE_REF *)&service_reference;
    service_ref.num_of_service_refs = 3U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 2;

    input.in_param_bag = in_param_bag;

    input.num_of_params = TEST_MHSI_SVC_NUM_PB_PARAMS;

    output.info_param_bag = results;

    request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
    request_fields.request.service = MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET;
    request_fields.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_LCN;
    request_fields.request.service  |= MHSI_API_SERVICE_REQUEST_FIELDS_KEY;
    request_fields.request.service  |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    request_fields.request.service  |= MHSI_API_SERVICE_REQUEST_FIELDS_URI;
    request_fields.request.service  |= MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);


    status = MHSI_API_ServiceListCreate(&input, &handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    //MEM_DEBUGGER_CheckAllNode(__FILE__,__func__,__LINE__);
    do
    {
        //retrieval_criteria.memory_chunk = (uint8_t *)malloc(max_result_req * memory_chunk_value);
        retrieval_criteria.memory_chunk = (uint8_t *)MHSI_Test_MemMalloc((max_result_req * memory_chunk_value));
        retrieval_criteria.memory_size = max_result_req * memory_chunk_value;
        retrieval_criteria.num_of_results = max_result_req;
        status = MHSI_API_ServiceListRetrieveNext(handle, &retrieval_criteria, &output);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

        if ((MHSI_API_STATUS_OK != status) ||
            (max_result_req > output.numResults))
        {
            flag = false;
        }

        if (MHSI_API_STATUS_OK == status)
        {
            actual_results += output.numResults;
            TEST_example_SvcListCheckOutput(&output);
        }
        if ( NULL != retrieval_criteria.memory_chunk)
        {
            MHSI_Test_MemFree(retrieval_criteria.memory_chunk);
            retrieval_criteria.memory_chunk = NULL;
        }
    }while(flag);
    status = MHSI_API_ServiceListDestroy(handle);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    //MEM_DEBUGGER_CheckAllNode(__FILE__,__func__,__LINE__);
    if ( NULL != retrieval_criteria.memory_chunk)
        MHSI_Test_MemFree(retrieval_criteria.memory_chunk);

    if(0 != Test_MHSI_BB_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

    //MEM_DEBUGGER_CheckAllNode(__FILE__,__func__,__LINE__);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}





/******************************************************************************/
static int ServiceListInfo_Init_Func(void)
/******************************************************************************/
{

    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceListInfo_Init_Func"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&mhsi_cunit_semaphore, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }

    MHSI_Test_BB_RemoveSvcBinxmlSupport(0U,
                                        (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    return (SuiteCommonInitFunc());
}

/******************************************************************************/
static int ServiceListInfo_CleanUp_Func(void)
/******************************************************************************/
{
    (void)sem_destroy(&mhsi_cunit_semaphore);

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    return (SuiteCommonCleanUpFunc());
}

static void Test_mhsi_SvcList_MonitorModuleListener(void * arg, uint32_t num_args)
{
    bool *update = (bool *) arg;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_SvcList_MonitorModuleListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Asking permission to trigger update"));

    *update = false;

    if(true == f_test_mhsi_update_now)
    {
        *update = true;
        f_test_mhsi_update_now = false;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("TRIGGERING UPDATE"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static MHSI_CUNIT_STATUS Test_mhsi_ConfigAcqu_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_SVC_LIST_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_SVC_LIST_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00009.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00008.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00004.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 4;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"binxml-serviceGroup-v00002.nsa");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 2;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment2.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment2.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"binxml-service-v00005.nsa");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;

    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}


static MHSI_CUNIT_STATUS Test_mhsi_ConfigAcqu_OpenModuleByName_SvcUpdate(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;
	MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_OpenModuleByName_SvcUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_SVC_LIST_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_SVC_LIST_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 2;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00009.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00008.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00004.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 4;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    //strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"binxml-service-v00006.nsa");
    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"binxml-service-v00005.nsa");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment2.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment2.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    //strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"binxml-service-v00006.nsa");
    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"binxml-serviceGroup-v00002.nsa");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;

    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

	/* Configure MonitorEx*/
    mon_params.num_ev_args = 1U;
    mon_params.tc_listener = Test_mhsi_SvcList_MonitorModuleListener;
    mon_params.num_updates = 1U;

    mon_params.file_details_cfg.file_count = 1U;

    MHSI_CUNIT_LOG_INFO(("f_test_mhsi_updates_src_path = %s\n",TEST_MHSI_SVC_LIST_UPDT_SRC_FILE_PATH));
    strcpy(mon_params.file_details_cfg.src_storage_path, TEST_MHSI_SVC_LIST_UPDT_SRC_FILE_PATH);

    strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");
    mon_params.file_details_cfg.file_info[0].file_handle = open_mod_byname_param.file_details_cfg.file_info[0].file_handle;
    mon_params.file_details_cfg.file_info[0].version = 0;
    mon_params.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

    mon_params.mm_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
    mon_params.mm_ev_cfg[0].ver_no = 202;
    mon_params.mm_ev_cfg[0].delay_in_ms = 10000;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}

static MHSI_API_STATUS Test_MHSI_SchInfoListConfigStart(TEST_MHSI_START_PARAMS *params)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_SchInfoListConfigAndStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Register for service acquisition listener */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterServiceAcquisitionListener()"));
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(params->svc_acquisition_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.min_schedule_depth_hours = 0U;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = 0U;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = params->acqu_config->sched_acqu_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));


    /* Start the MHSI component */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Start()"));
    mhsi_status = MHSI_API_Start(params->preferred_si_language, MHSI_CUNIT_TEMP_XCONNECTION);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}


static MHSI_API_STATUS Test_MHSI_SvcList_ReConfigMHSI(TEST_MHSI_START_PARAMS *params)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_SvcList_ReConfigMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    test_svc_acq_callback = false;

    /* Register for schedule info listener(for Service type) */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterScheduleInfoListener()"));
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                        params->schedule_info_listener,
                                        MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));

    /* Register for service acquisition listener */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterServiceAcquisitionListener()"));
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(params->svc_acquisition_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = params->acqu_config->pid;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = params->acqu_config->max_depth_hours;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = params->acqu_config->sched_acqu_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));


    /* Start the MHSI component */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Start()"));
    mhsi_status = MHSI_API_Start(params->preferred_si_language, MHSI_CUNIT_TEMP_XCONNECTION);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

    TEST_WaitForResponse(&mhsi_cunit_semaphore,
                         120);

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);

}

static void Test_MHSI_SvcList_ConfigAndRestartMHSI(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_SvcList_ConfigAndRestartMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(Test_mhsi_ConfigAcqu_OpenModuleByName_SvcUpdate);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
    	Test_MHSI_SvcList_ReConfigMHSI(&f_mhsi_svc_dual_path_params);
   	}

}


static void Test_mhsi_ConfigAcqu_StartMHSI(TEST_MHSI_START_PARAMS               *start_params,
                                           TEST_MHSI_OPEN_MODULE_BY_NAME        open_module_by_name,
                                           MHSI_API_SCHEDULE_INFO_NOTIFICATION  expected_status)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_StartMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(open_module_by_name);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigStart(start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    TEST_WaitForResponse(&mhsi_cunit_semaphore,
                         60);

    TEST_ASSERT_EQUAL(f_test_mhsi_service_status, expected_status);
}


void ServiceList_TestCase_Init(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceList_TestCase_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Initialize mem pool */
    mhsi_status = MHSI_Test_CreateMemPool();

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    test_svc_acq_callback = true;
    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_svc_dual_path_params,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

    (void)sleep(10);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


void ServiceList_TestCase_StopMHSI(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceList_TestCase_StopMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Stop the MHSI component */
	MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
	mhsi_status = MHSI_API_Stop();
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

	/* delay added after MHSI_API_Stop() so that enough time to cancel all the
	* request given to collect the files
	*/
	sleep(35); /* 30sec delay */
}


void ServiceList_Config_RestartMHSI(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceList_Config_RestartMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();
}


void ServiceList_TestCase_Term( void )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceList_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Stop the MHSI component */
	MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
	mhsi_status = MHSI_API_Stop();
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

	/* delay added after MHSI_API_Stop() so that enough time to cancel all the
	* request given to collect the files
	*/
	sleep(35); /* 30sec delay */
    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_svc_dual_path_params.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterServiceAcquisitionListener(f_mhsi_svc_dual_path_params.svc_acquisition_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

	/* Destroy mem pool */
    mhsi_status = MHSI_Test_DestroyMemPool();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
}

static void TEST_TestCase_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties[3];
    uint32_t ii;
    MHSI_API_STATUS  mhsi_status;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_TestCase_AddServiceLineup"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                              MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 3U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.network_id = service_reference[ii].network_id;
        service_properties[ii].service_reference.ts_id = service_reference[ii].ts_id;
        service_properties[ii].service_reference.service_id = service_reference[ii].service_id;

        mhsi_status = MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);
}

/******************************************************************************/
void  TEST_TestCase_SvcListGetAllServiceInformation(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_SERVICE_INFO input;
    MHSI_API_OUTPUT_SERVICE_INFO output;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[TEST_MHSI_SVC_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_TestCase_GetAllServiceInformation"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_InitMemCheck();

    input.request_fields  = MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_URI;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_KEY;

    service_ref.service_reference = (MHSI_API_SERVICE_REF *)&service_reference;
    service_ref.num_of_service_refs = 3U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input.in_param_bag = in_param_bag;

    input.num_of_params = TEST_MHSI_SVC_NUM_PB_PARAMS;
    input.num_of_results = TEST_MHSI_SVC_MAX_RESULTS_REQD;

    output.info_param_bag = results;

    request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
    request_fields.request.service = MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID;
    request_fields.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS;
    request_fields.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_URI;
    request_fields.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_KEY;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    input.memory_chunk = (uint8_t *)MHSI_Test_MemMalloc(TEST_MHSI_SVC_MAX_RESULTS_REQD * memory_chunk_value);
    input.memory_size = TEST_MHSI_SVC_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetServiceInfo(&input, &output);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_SvcListCheckOutput(&output);

    if ( NULL != input.memory_chunk)
        MHSI_Test_MemFree(input.memory_chunk);

    if(0 != Test_MHSI_BB_CheckMemLeak())
    {
        TEST_ASSERT_EQUAL(0, 1);
    }

	/* trigger update */
    f_test_mhsi_update_now = true;
    f_test_mhsi_num_updated_files = 0U;
	f_check_version = true;
	f_version_no_to_be_checked = 2;
	sleep(80);

	TEST_TestCase_GetAllServiceInformationServiceList();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/******************************************************************************/
void  TEST_TestCase_SvcListGetServiceQueryInformation(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_SERVICE_INFO input;
    MHSI_API_OUTPUT_SERVICE_INFO output;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO results[TEST_MHSI_SVC_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    MHSI_API_IN_PARAM_SERVICE_GROUP_IDS svc_grp_ids;
    uint32_t memory_chunk_value = 0;
    MHSI_API_MEMORY_COMPUTATION_INPUTS request_fields;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_TestCase_SvcListGetServiceQueryInformation"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    input.request_fields  = MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT;
    input.request_fields  |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET;

    service_ref.service_reference = (MHSI_API_SERVICE_REF *)&service_reference;
    service_ref.num_of_service_refs = 3U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    svc_grp_ids.service_group_ids = service_group_ids[0].service_group_ids;
    svc_grp_ids.num_service_group_ids = service_group_ids[0].num_service_group_ids;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.aggr_data.pdata = &svc_grp_ids;
    in_param_bag[1].element.aggr_data.data_len = sizeof (MHSI_API_IN_PARAM_SERVICE_GROUP_IDS);

    input.in_param_bag = in_param_bag;

    input.num_of_params = 2U;
    input.num_of_results = TEST_MHSI_SVC_MAX_RESULTS_REQD;

    output.info_param_bag = results;

    request_fields.request_type = MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE;
    request_fields.request.service = MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT;
    request_fields.request.service |= MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET;

    status = MHSI_API_ComputeSingleResultMemorySize(&request_fields,
                                                    &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    input.memory_chunk = (uint8_t *)MHSI_Test_MemMalloc(TEST_MHSI_SVC_MAX_RESULTS_REQD * memory_chunk_value);
    input.memory_size = TEST_MHSI_SVC_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetServiceInfo(&input, &output);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_SvcListCheckOutput(&output);

    if ( NULL != input.memory_chunk)
        MHSI_Test_MemFree(input.memory_chunk);


    MHSI_CUNIT_LOG_FN_EXIT(0);
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ServiceInformation,
 * Get Service Informaion test cases
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_ServiceList(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[ServiceInformation - List]Init MHSI ",                         ServiceList_TestCase_Init},

        { "[ServiceInformation - List]Service Lineup ",                    TEST_TestCase_AddServiceLineup},

        { "[ServiceInformation - List]All ServiceInformation ServiceList",             TEST_TestCase_GetAllServiceInformationServiceList},

        {"[ServiceInformation - List]All ServiceInformation ServiceList_2", TEST_TestCase_GetAllServiceInformationServiceList},

        { "[ServiceInformation - List]Stop MHSI ",             ServiceList_TestCase_StopMHSI},

        { "[ServiceInformation - List]ConfigAndRestartMHSI ",             Test_MHSI_SvcList_ConfigAndRestartMHSI},

        { "[ServiceInformation - List]ServiceQueryResult ",             TEST_TestCase_SvcListGetServiceQueryInformation},

        { "[ServiceInformation - List]Get All Service Info ",             TEST_TestCase_SvcListGetAllServiceInformation},

        /*{ "[ServiceInformation]Invalid Input ",                     TEST_TestCase_GetServiceInformationInvalidInput},*/

        { "[ServiceInformation - List]Term MHSI",                          ServiceList_TestCase_Term},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_ServiceListInformation", ServiceListInfo_Init_Func, ServiceListInfo_CleanUp_Func, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_ServiceList"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);

    MHSI_CUNIT_LOG_INFO(("Calling Register"));
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);

    MHSI_CUNIT_LOG_INFO(("Formatting Result"));
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);


    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


/*---------------------------------------------------------------------------------
 * This API prints the information stored inside the output param bag
 *--------------------------------------------------------------------------------*/
static void TEST_example_SvcListCheckOutput(const MHSI_API_OUTPUT_SERVICE_INFO *output )
{
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO *results;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t param_count;
    uint32_t length,service_count;
    uint32_t count;
    uint32_t num_of_results = 1U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_CheckOutput"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    num_of_results = output->numResults;
    MHSI_CUNIT_LOG_INFO(("Total number of Services : %u",num_of_results));
    for ( service_count = 0U; service_count< num_of_results; ++service_count)
    {
        results =&(output->info_param_bag[service_count]);
        MHSI_CUNIT_LOG_INFO(("################################## Service Count: %u",service_count+1));

        for ( param_count = 0U; param_count< results->num_of_result_params; ++param_count )
        {
            MHSI_CUNIT_LOG_INFO(("Param Num: %u",param_count+1));
            output_param_bag = &(results->result_param_bag[param_count]);

            /* ===== Service ID ==== */
            if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_TRIPLET )
            {

                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SERVICE_TRIPLET"));
                if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                {
                    MHSI_API_SERVICE_REF * offerIds;

                    offerIds = (MHSI_API_SERVICE_REF *)output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("Service ID  %u Network ID %u TS ID %u",
                                        offerIds->service_id,
                                        offerIds->network_id,
                                        offerIds->ts_id));
                }
                else
                {
                    MHSI_CUNIT_LOG_INFO(("Service triplet is invalid"));
                    break;
                }
            }

            /* ===== Service Flags ==== */
            if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS )
            {

                MHSI_CUNIT_LOG_INFO(("\nMHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS"));
                if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                {
                    MHSI_API_SERVICE_FLAGS service_flags;

                    service_flags = output_param_bag->element.int_value;

                    MHSI_CUNIT_LOG_INFO(("Service Flags set for this service:"));

                    if(service_flags & MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE)
                    {
                        MHSI_CUNIT_LOG_INFO((" HIDDEN_SERVICE "));
                    }

                    if(service_flags & MHSI_API_SERVICE_FLAGS_HAS_STORE)
                    {
                        MHSI_CUNIT_LOG_INFO((" HAS_STORE "));
                    }

                    if(service_flags & MHSI_API_SERVICE_FLAGS_HAS_RELATED)
                    {
                        MHSI_CUNIT_LOG_INFO((" HAS_RELATED "));
                    }

                    if(service_flags & MHSI_API_SERVICE_FLAGS_ADULT_SERVICE)
                    {
                        MHSI_CUNIT_LOG_INFO((" ADULT_SERVICE "));
                    }

                    if(service_flags & MHSI_API_SERVICE_FLAGS_HAS_CATCHUP)
                    {
                        MHSI_CUNIT_LOG_INFO((" HAS_RELATED "));
                    }

                }
                else
                {
                    MHSI_CUNIT_LOG_INFO(("Parameter type SERVICE_FLAGS is Invalid for this service"));
                }
            }

            /* ===== Offer ID ==== */
            if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID )
            {

                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID"));
                if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                {
                    MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS* offerIds;

                    offerIds = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("Offer ID Count %u",offerIds->numOfferIds));

                    for ( count=0U; count< offerIds->numOfferIds; ++count)
                    {
                        MHSI_CUNIT_LOG_INFO(("Offer ID[%d] => %u", count,offerIds->offerIds[count]));
                    }
                }
                else
                {
                    MHSI_CUNIT_LOG_INFO(("Parameter type OFFER_ID list is Invalid for this service"));
                }
            }


            /* ===== Service Logo URI ==== */
            if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI )
            {
                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI"));
                if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                {
                    MHSI_API_STRING_DATA *logo;

                    logo = &(output_param_bag->element.string_data);

                    if (MHSI_API_STRING_TYPE_PLAINSTRING == logo->string_type )
                    {
                        if(logo->string_element.plain_string.string_length)
                        {
                            MHSI_CUNIT_LOG_INFO(("Logo URI => %s ",logo->string_element.plain_string.string));
                        }
                        else
                        {
                            MHSI_CUNIT_LOG_INFO(("Empty URI string "));
                        }
                    }
                    else
                    {
                         MHSI_CUNIT_LOG_INFO(("Unsupported string type"));

                    }
                }
                else
                {
                    MHSI_CUNIT_LOG_INFO(("Parameter type SERVICE_LOGO_URI is Invalid for this service"));
                }
            }

            /* ===== LCN ===== */
            if (output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_LCN)
            {
                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SERVICE_LCN"));

                MHSI_CUNIT_LOG_INFO(("LCN for this service: %u", output_param_bag->element.int_value));
            }

            /* ===== Service group query  =====*/
            if (output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SVC_QUERY_RESULT)
            {
                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SVC_QUERY_RESULT"));

                switch(output_param_bag->element.int_value)
                {
                    case MHSI_API_SVC_QUERY_RESULT_SVC_PRESENT_IN_SVC_GROUPS:
                    MHSI_CUNIT_LOG_INFO(("Service present in provided service group IDs"));
                    break;

                    case MHSI_API_SVC_QUERY_RESULT_SVC_NOT_PRESENT_IN_SVC_GROUPS:
                    MHSI_CUNIT_LOG_INFO(("Service NOT present in provided service group IDs"));
                    break;

                    default:
                    MHSI_CUNIT_LOG_INFO(("Invalid value for service query result"));
                    break;
                }

            }

            if (output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY)
            {
                MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY"));
                if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                {
                    MHSI_API_STRING_DATA *key;

                    key = &(output_param_bag->element.string_data);

                    if (MHSI_API_STRING_TYPE_PLAINSTRING == key->string_type )
                    {
                        if(key->string_element.plain_string.string_length)
                        {
                            MHSI_CUNIT_LOG_INFO(("KEY => %s ",key->string_element.plain_string.string));
                        }
                        else
                        {
                            MHSI_CUNIT_LOG_INFO(("Empty KEY string "));
                        }
                    }
                    else
                    {
                         MHSI_CUNIT_LOG_INFO(("Unsupported string type"));

                    }
                }
                else
                {
                    MHSI_CUNIT_LOG_INFO(("Parameter type SERVICE_KEY is Invalid for this service"));
                }
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
    return;
}


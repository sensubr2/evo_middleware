
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/* system includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"
#include "sfm_api.h"
#include "sfm_api_mpeg.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"

/* MHC unit test includes */
#include "mhc_mock_pmt.h"
#include "mhc_mock_section.h"
#include "mhc_mock_container.h"
#include "mhc_test_internal.h"
#include "mhc_mock_sfm.h"
#include "mhc_mock_internal.h"

/*******************************************************************************
 *  TYPEDEFS AND MACROS                                                        *
 ******************************************************************************/
#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

#define MHC_TEST_TRIGGER_DEFAULT_SECTION_TIMEOUT         (500u)       /* Default section timeout. */
#define MHC_TEST_TRIGGER_INVALID_SECTION_INDEX           (0xFFFFu)    /* Invalid section index from section buffer array */

#define MHC_MOCK_USE_CUNIT

#define MHC_MOCK_USLEEP_VALUE    (10000) /* In micro seconds */

#undef MHC_MOCK_LOG_ENABLE

#ifdef MHC_MOCK_LOG_ENABLE
#define MML(__X__) printf("MHC-MOCK: %s() at %05d Msg: ", __FUNCTION__, __LINE__); printf __X__
#define MML_INFO(__X__) MML (__X__)
#else
#define MML(__X__)
#define MML_INFO(__X__)
#endif

/*******************************************************************************
 *  GLOBAL VARIABLES & FUNCTIONS
 ******************************************************************************/
extern void MHC_CUNIT_Init (void);
extern void MHC_CUNIT_Trigger(USHORT start_suite_number, USHORT end_suite_number);

extern void MHC_TRIGGER_DBG_PrintDetails();
extern uint32_t MHC_TRIGGER_DBG_McGetCount();
extern uint32_t MHC_TRIGGER_DBG_McGetNumber(uint32_t mc_index);
extern uint32_t MHC_TRIGGER_DBG_ServiceGetCount(uint32_t mc);
extern uint32_t MHC_TRIGGER_DBG_ServiceGetId(uint32_t mc, uint32_t service_start_index);
extern uint32_t MHC_TRIGGER_DBG_RootGetCount(uint32_t mc, uint32_t service_id);
extern uint32_t MHC_TRIGGER_DBG_RootGetPid(uint32_t mc, uint32_t service_id, uint32_t root_start_index);
extern uint32_t MHC_TRIGGER_DBG_GetSessionBlockSize(MHC_API_HANDLE session_handle);

/*******************************************************************************
 *  LOCAL VARIABLES                                                            *
 ******************************************************************************/
static bool                f_client_app_found = false;
static MHC_API_HANDLE      f_module_handle = MHC_API_INVALID_HANDLE;
static uint32_t            f_module_user_context = 0;
static uint32_t            f_module_status = 0;
static uint32_t            f_module_size = 0;
static uint32_t            last_section_number[] = {0, 2, 4, 6, 8, 10, 12};
static uint32_t            section_block_size[] = {1, 20, 82};
static uint32_t            last_section_number_div_factor[] = {1, 2};
static uint32_t            flag_bits[] = {0x00, 0x07};

/* Section data to be used for mock SFM */
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_trigger_section_data;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_trigger_root_container;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_trigger_root_update_container;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_trigger_app_container;
static uint8_t                f_mhc_test_trigger_section_number;
static uint8_t                f_mhc_test_trigger_max_sections;
static bool                   f_mhc_test_trigger_ac_sent;

/*******************************************************************************
 *  SFM MOCK Helper functions                                                  *
 ******************************************************************************/

/**
 * @brief SFM mock function for user request.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_trigger_UserRequestHandler(SFM_API_REQUEST_HANDLE                 request_handle,
                                                MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                uint32_t                              *p_total_items,
                                                MHC_MOCK_SFM_SECTION                  *p_sections)
{
    MHC_INT_SECTION_HEADER  section_header;
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                bits_processed = 0u;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_trigger_UserRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_TRIGGER_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    if (0u == app_id)
                    {
                        if ((0u == module_id) &&
                            (0u != f_p_mhc_test_trigger_root_container->section_size))
                        {
                            p_sections[0].p_section_data = f_p_mhc_test_trigger_root_container->section_data;
                            p_sections[0].section_length = f_p_mhc_test_trigger_root_container->section_size;
                            p_sections[0].status         = SFM_API_STATUS_OK;

                            /* Reset section length to prevent sending the section again */
                            f_p_mhc_test_trigger_root_container->section_size = 0u;
                        }
                    }
                    else
                    {
                        switch (module_id)
                        {
                            case 0u:
                                if (false == f_mhc_test_trigger_ac_sent)
                                {
                                    f_mhc_test_trigger_ac_sent = true;

                                    p_sections[0].section_length = f_p_mhc_test_trigger_app_container->section_size;
                                    p_sections[0].p_section_data = f_p_mhc_test_trigger_app_container->section_data;
                                    p_sections[0].status         = SFM_API_STATUS_OK;
                                }
                                break;

                            case 11u:
                                if (true == f_mhc_test_trigger_ac_sent)
                                {
                                    if (f_mhc_test_trigger_section_number < f_mhc_test_trigger_max_sections)
                                    {
                                        /* Get section header & compare against expected */
                                        MHC_UTILS_ExtractSectionInfo(&f_p_mhc_test_trigger_section_data[f_mhc_test_trigger_section_number].section_data[0],
                                                                     &bits_processed,
                                                                     &section_header);

                                        if ((section_header.app_id == app_id) &&
                                            (section_header.module_id == module_id))
                                        {
                                            p_sections[0].p_section_data = f_p_mhc_test_trigger_section_data[f_mhc_test_trigger_section_number].section_data;
                                            p_sections[0].section_length = f_p_mhc_test_trigger_section_data[f_mhc_test_trigger_section_number].section_size;
                                            p_sections[0].status         = SFM_API_STATUS_OK;

                                            f_mhc_test_trigger_section_number++;
                                        }
                                    }
                                }
                                break;

                            default:
                                break;
                        }
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief SFM mock function for user request.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_trigger_MultipleRootRequestHandler(SFM_API_REQUEST_HANDLE                 request_handle,
                                                        MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                        SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                        uint32_t                              *p_total_items,
                                                        MHC_MOCK_SFM_SECTION                  *p_sections)
{
    MHC_INT_SECTION_HEADER  section_header;
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                bits_processed = 0u;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_trigger_MultipleRootRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_TRIGGER_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    if (0u == app_id)
                    {
                        if (0u == module_id)
                        {
                            /* Get section header & compare against expected */
                            if (0u != f_p_mhc_test_trigger_root_container->section_size)
                            {
                                MHC_UTILS_ExtractSectionInfo(&f_p_mhc_test_trigger_root_container->section_data[0],
                                                             &bits_processed,
                                                             &section_header);
                                p_sections[0].p_section_data = f_p_mhc_test_trigger_root_container->section_data;
                                p_sections[0].section_length = f_p_mhc_test_trigger_root_container->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;

                                /* Reset section length to prevent sending the section again */
                                f_p_mhc_test_trigger_root_container->section_size = 0u;
                            }
                            else
                            {
                                if (0u != f_p_mhc_test_trigger_root_update_container->section_size)
                                {
                                    MHC_UTILS_ExtractSectionInfo(&f_p_mhc_test_trigger_root_update_container->section_data[0],
                                                                 &bits_processed,
                                                                 &section_header);
                                    p_sections[0].p_section_data = f_p_mhc_test_trigger_root_update_container->section_data;
                                    p_sections[0].section_length = f_p_mhc_test_trigger_root_update_container->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;

                                    /* Give sometime until PMT for this root container is sent */
                                    p_sections[0].ms_delay       = 3000u;

                                    /* Reset section length to prevent sending the section again */
                                    f_p_mhc_test_trigger_root_update_container->section_size = 0u;
                                }
                                else
                                {
                                    /*
                                     * Signal timeout notifications with more delays
                                     * so that valid sections are delivered before
                                     * timeout notification.
                                     */
                                    p_sections[0].ms_delay = 5000u;
                                }
                            }
                        }
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Helper function for testing AC & module acquisitions.
 *
 * @param[in] isRAM                 Storage type.
 * @param[in] test_name             Test case name.
 * @param[in] last_section_number   Last section number.
 * @param[in] section_block_size    Section payload size.
 * @param[in] last_section_size     Last section size.
 * @param[in] alternate_sections    Alternate section numbers while creating mock sections.
 * @param[in] duplicate_sections    Include duplicate sections.
 * @param[in] last_section_first    Store last section in index 0.
 */
static void MHC_MOCK_UC_10_XX (
                bool        isRAM,
                char *      test_name,
                uint32_t    last_section_number,
                uint16_t    section_block_size,
                uint16_t    last_section_size,
                bool        alternate_sections,
                bool        duplicate_sections,
                bool        last_section_first )
{
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_SESSION_INFO    session_info;
    MHC_API_MODULE_INFO     module_info;
    MHC_API_STATUS          return_status;
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_HANDLE          client_handle;
    MHC_API_HANDLE          session_handle;
    MHC_API_HANDLE          module_handle = MHC_API_INVALID_HANDLE;
    uint32_t                block_size = section_block_size; // Max Block Size: 4084;
    char *                  file_path = "mhc_file_data.txt";
    bool                    AC_Ver_Change_flag;
    bool                    Mod_ID_Change_flag;
    MHC_API_EVENT           event_received;
    USHORT                  module_timeout;
    uint32_t                max_sections;

    MHC_LOG_FN_ENTRY("MHC_MOCK_UC_10_XX");

    do
    {
        /* Initialise local structure variables */
        memset(&session_info, 0, sizeof(MHC_API_SESSION_INFO));
        memset(&data, 0, sizeof(MHC_API_SESSION_EXTRA_DATA));
        memset(&module_info, 0, sizeof(MHC_API_MODULE_INFO));

        f_module_handle = MHC_API_INVALID_HANDLE;
        f_module_user_context = 0;
        f_module_status = 0;
        f_module_size = 0;

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, test_name);

        client_info.user_context = 2;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(
                                &client_info,
                                &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("%s MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", test_name, return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_trigger_section_data);
        if (NULL == f_p_mhc_test_trigger_section_data)
        {
            MHC_LOG_ERROR(("Failed to get section buffer"));
            CU_FAIL("Failed to get section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_trigger_app_container);
        if (NULL == f_p_mhc_test_trigger_app_container)
        {
            MHC_LOG_ERROR(("Failed to get AC buffer"));
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_trigger_app_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_trigger_app_container->section_data[0],
                                                     &f_p_mhc_test_trigger_app_container->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xEEu,
                                          NULL,
                                          5u,
                                          last_section_number,
                                          section_block_size,
                                          last_section_size,
                                          alternate_sections,
                                          duplicate_sections,
                                          last_section_first,
                                          &f_p_mhc_test_trigger_section_data[0],
                                          &max_sections);

        f_mhc_test_trigger_section_number = 0u;
        f_mhc_test_trigger_max_sections   = max_sections;
        f_mhc_test_trigger_ac_sent        = false;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        session_info.app_id                = 1u;
        session_info.app_pid               = 0x200u;
        session_info.media_connection      = 10u;
        session_info.extra_data            = &data;
        session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data->data      = 0u;

        return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                      &session_handle,
                                                      &session_info);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("%s MHC_API_SESSION_CreateSession() Failed -> status: %d\n", test_name, return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_ACQUIRED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

        module_info.module_id             = 11u;
        module_info.block_size            = block_size;
        module_info.section_timeout_in_ms = 20000u;
        module_info.total_timeout_in_ms   = module_info.section_timeout_in_ms * max_sections;
        module_info.size.msb              = 0u;
        module_info.size.lsb              = (last_section_number * module_info.block_size) + last_section_size;
        if (isRAM)
        {
            /* RAM Modules */
            /* Open module by name */
            return_status = MHC_API_ACNM_OpenModuleByName(
                                        session_handle,
                                        &module_handle,
                                        (uint8_t *)"MODULE_ONE",
                                        MHC_API_MODULE_STORAGE_TYPE_RAM,
                                        "");
            MHC_CUNIT_CHECK_ASSERT(return_status);
        }
        else
        {
            /* Open module by name */
            return_status = MHC_API_ACNM_OpenModuleByName(
                                        session_handle,
                                        &module_handle,
                                        (uint8_t *)"MODULE_ONE",
                                        MHC_API_MODULE_STORAGE_TYPE_BFS,
                                        file_path);
            MHC_CUNIT_CHECK_ASSERT(return_status);
        }

        module_timeout = (((last_section_number + 1u) * 2u) * 1000u);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(module_timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_trigger_app_container);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_trigger_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        MML(("%s Test case PASSED\n", test_name));
    }while(false);

    return_status = MHC_API_CLIENT_DestroyClient(client_handle);
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

    event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                  "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_01_01(void)
{
    /*
     * Precondition:    PMT notification without ROOT data
     * New Data:        PMT for new MC & new service
     * Expected:        No new MC slot or service slot should be added.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc = 0;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_01_01");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Close media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_01_02(void)
{
    /*
     * Precondition:    PMT notification without ROOT data
     * New Data:        PMT for existing MC and new service
     * Expected:        No new service should be added to existing service list for given MC.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc = 0;
    uint32_t            service_count = 0;
    uint32_t            service_id = 0;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_01_02");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x511;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 10)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get the service count */
        service_count = MHC_TRIGGER_DBG_ServiceGetCount(mc);
        if (service_count != 1)
        {
            MML(("Test case FAILED service count not valid [%d]\n", service_count));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service id for given MC, it should fail */
        service_id = MHC_TRIGGER_DBG_ServiceGetId(mc, 0);
        if (service_id != 0x411)
        {
            MML(("Test case FAILED service ID not valid [%d]\n", service_id));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connection */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_01_03(void)
{
    /*
     * Precondition:    PMT notification without ROOT data
     * New Data:        PMT for exiting MC and existing service
     * Expected:        Current root slot and service slot should be deleted.
     *                  Delete session and module associated with all the roots of this service.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc = 0;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_01_03");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connection */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        /* Nothing to clean */

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_01_04(void)
{
    /*
     * Precondition:    PMT notification without ROOT data
     * New Data:        PMT for new MC and existing service (on other MC, rare case)
     * Expected:        No new MC slot should be created and do not touch the existing service on other MC.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc = 0;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_01_04");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_02_01(void)
{
    /*
     * Precondition:    PMT notification with single ROOT data
     * New Data:        PMT for new MC & new service
     * Expected:        New MC slot should be added.
     *                  New service slot within MC should be added.
     *                  New root node should be added.
     *                  New session and module request should be made.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_02_01");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10 && mc1 != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10 && mc2 != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x611);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x611, 0);
        MHC_ASSERT_EQUAL(root1, 0xAC);

        /* Send the ROOT data */

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_02_02(void)
{
    /*
     * Precondition:    PMT notification with single ROOT data
     * New Data:        PMT for existing MC, existing service and same ROOT PID.
     * Expected:        No action, ignore the notification.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_02_02");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 31, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_02_03(void)
{
    /*
     * Precondition:    PMT notification with single ROOT data
     * New Data:        PMT for existing MC, existing service and new ROOT PID.
     * Expected:        Update PMT data.
     *                  Delete existing session and module.
     *                  Update the existing ROOT node.
     *                  New session and module request should be made.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1, root2;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_02_03");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 2)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        MHC_ASSERT_EQUAL(root1, 0xAB);

        root2 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 1);
        MHC_ASSERT_EQUAL(root2, 0xAC);

        if (root1 == root2)
        {
            MML(("Test case FAILED root PIDs not valid [%d] [%d]\n", root1, root2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check clean up status */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Clean up failed mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 8
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_02_04(void)
{
    /*
     * Precondition:    PMT notification with single ROOT data
     * New Data:        PMT for exiting MC and new service
     * Expected:        Add new service in service list for given MC.
     *                  New root node should be added.
     *                  New session and module request should be made.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            service_index;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_02_04");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Check service count */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 2)
        {
            MML(("Test case FAILED service count not valid [%d]\n", service_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x611);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x611, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check clean up status */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 1)
        {
            MML(("Clean up failed mc count not valid [%d]\n", service_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 9
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_02_05(void)
{
    /*
     * Precondition:    PMT notification with single ROOT data
     * New Data:        PMT for new MC and existing service (on other MC, rare case)
     * Expected:        Create a new MC slot.
     *                  Create a new service under this new MC.
     *                  New root node should be added.
     *                  New session & module request should be made.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            service_index;
    uint32_t            service;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_02_04");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10 && mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10 && mc2 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 32, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_01(void)
{
    /*
     * Precondition:    PMT notification with multiple ROOT data
     * New Data:        PMT for new MC, new service and new ROOT PID list.
     * Expected:        New MC slot should be added.
     *                  New service slot within MC should be added.
     *                  New root nodes should be added. There shall not be two ROOT node
     *                      with same ROOT PID i.e., ignore duplicate ROOT PID's with in service.
     *                  New session and module request should be made for each root node.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            root1, root2;
    uint32_t            service_index;
    uint32_t            service;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_01");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10 && mc1 != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10 && mc2 != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(10, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(11);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 11));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(11, 0);
        if (service != 0x611)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, 11));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x611);
        if (root_index != 2)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x611, 0);
        MHC_ASSERT_EQUAL(root1, 0xAC);

        root2 = MHC_TRIGGER_DBG_RootGetPid(11, 0x611, 1);
        MHC_ASSERT_EQUAL(root2, 0xAB);

        if (root1 == root2)
        {
            MML(("Test case FAILED root pids not valid [%d] [%d]\n", root1, root2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 0)
        {
            MML(("Clean up failed mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 11
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_02(void)
{
    /*
     * Precondition:    PMT notification with multiple ROOT data
     * New Data:        PMT for existing MC, new service and new ROOT PID list.
     * Expected:        New service slot within MC should be added.
     *                  New root nodes should be added. There shall not be two
     *                      ROOT node with same ROOT PID i.e., ignore duplicate
     *                      ROOT PID's with in service.
     *                  New session and module request should be made for each root node.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1, root2;
    uint32_t            service_index;
    uint32_t            service1, service2;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_01");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 11)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 2)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service1 = MHC_TRIGGER_DBG_ServiceGetId(10, 0);
        if (service1 != 0x411 && service1 != 0x611)
        {
            MML(("Test case FAILED service ID not valid [%d] [%d]\n", service1, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service2 = MHC_TRIGGER_DBG_ServiceGetId(10, 1);
        if (service2 != 0x411 && service2 != 0x611)
        {
            MML(("Test case FAILED service ID not valid [%d] [%d]\n", service1, service2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        if (service1 == service2)
        {
            MML(("Test case FAILED service IDs not valid [%d] [%d]\n", service1, service2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x611);
        if (root_index != 2)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x611, 0);
        MHC_ASSERT_EQUAL(root1, 0xAC);

        root2 = MHC_TRIGGER_DBG_RootGetPid(10, 0x611, 1);
        MHC_ASSERT_EQUAL(root2, 0xAB);

        if (root1 == root2)
        {
            MML(("Test case FAILED root pids not valid [%d] [%d]\n", root1, root2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        pmt_info.program_number = 0x611;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 0)
        {
            MML(("Clean up failed mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 12
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_03(void)
{
    /*
     * Precondition:    PMT notification with multiple ROOT data
     * New Data:        PMT for existing MC, existing service and all ROOT PIDs are same.
     * Expected:        No action, ignore the notification.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1, root2;
    uint32_t            service_index;
    uint32_t            service1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_03");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service1 = MHC_TRIGGER_DBG_ServiceGetId(10, 0);
        if (service1 != 0x411)
        {
            MML(("Test case FAILED service ID not valid [%d] [%d]\n", service1, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 2)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        MHC_ASSERT_EQUAL(root1, 0xAC);

        root2 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 1);
        MHC_ASSERT_EQUAL(root2, 0xAB);

        if (root1 == root2)
        {
            MML(("Test case FAILED root pids not valid [%d] [%d]\n", root1, root2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 0)
        {
            MML(("Clean up failed mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 13
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_04(void)
{
    /*
     * Precondition:    PMT notification with multiple ROOT data
     * New Data:        PMT for existing MC, existing service and some of ROOT PIDs removed.
     * Expected:        Update PMT data.
     *                  Delete session and module for the ROOT node which were
     *                      removed (i.e., for R5 & R20).
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1;
    uint32_t            service_index;
    uint32_t            service1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_03");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service1 = MHC_TRIGGER_DBG_ServiceGetId(10, 0);
        if (service1 != 0x411)
        {
            MML(("Test case FAILED service ID not valid [%d] [%d]\n", service1, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 0)
        {
            MML(("Clean up failed mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 14
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_05(void)
{
    /*
     * Precondition:    PMT notification with multiple ROOT data
     * New Data:        PMT for existing MC, existing service and new ROOT PIDs added.
     * Expected:        New root node(s) should be added.
     *                  New session and module request should be made for
     *                      each new root node (i.e., R5, R10).
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0;
    uint32_t            root_index;
    uint32_t            root1, root2;
    uint32_t            service_index;
    uint32_t            service1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_05");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check post condition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count not valid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Test case FAILED mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(10);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service1 = MHC_TRIGGER_DBG_ServiceGetId(10, 0);
        if (service1 != 0x411)
        {
            MML(("Test case FAILED service ID not valid [%d] [%d]\n", service1, 10));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 2)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        MHC_ASSERT_EQUAL(root1, 0xAB);

        root2 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 1);
        MHC_ASSERT_EQUAL(root2, 0xAC);

        if (root1 == root2)
        {
            MML(("Test case FAILED root pids not valid [%d] [%d]\n", root1, root2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 0)
        {
            MML(("Clean up failed mc number not valid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 30, Testcase 15
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_03_06(void)
{
    /*
     * Precondition:    PMT notification without ROOT data
     * New Data:        PMT for new MC and existing service (on other MC, rare case)
     * Expected:        Create a new MC slot.
     *                  Create a new service under this new MC.
     *                  New root nodes should be added. There shall not be two
     *                      ROOT node with same ROOT PID i.e., ignore duplicate ROOT PID's with in service.
     *                  New session and module request should be made for each root node.
     *                  Once acquired, notify all the clients according to new ROOT data.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            service_index;
    uint32_t            service;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_03_06");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10 && mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10 && mc2 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 33, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_04_01(void)
{
    /*
     * Precondition:    There MC with one service and one root.
     * New Data:        Media connection running
     * Expected:        No action from MHC, till PMT notification comes.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            service_index;
    uint32_t            service;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_04_01");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send MC update as running for new MC */
        MHC_MOCK_MC_SendUpdate(12, 1, 4);
        OSTimeDly(10);

        MHC_TRIGGER_DBG_PrintDetails();

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        MHC_ASSERT_EQUAL(mc_index, 3u);
        if (mc_index != 3)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        mc2 = MHC_TRIGGER_DBG_McGetNumber(2);
        if (mc2 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index == 0)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send MC update as running for existing MC */
        MHC_MOCK_MC_SendUpdate(11, 1, 4);

        MHC_TRIGGER_DBG_PrintDetails();

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 3)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        mc2 = MHC_TRIGGER_DBG_McGetNumber(2);
        if (mc2 != 10)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);

        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Cleanup media connections */
        MHC_MOCK_MC_SendUpdate(12, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(11, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10, 0, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 33, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_04_02(void)
{
    /*
     * Precondition:    There MC with one service and one root.
     * New Data:        Media connection destroyed / lost.
     * Expected:        Search for MC slot for this media connection.
     *                  For each service and for each root node within service:
     *                      a. Delete session and module for root node.
     *                      b. Delete root node.
     *                      c. Notify affected clients with application not found and reason as MC lost.
     *                      d. Once all root nodes is delete, delete service slot.
     *                  Finally delete MC slot.
     */
    uint8_t             pmt[2048];
    MHC_MOCK_PMT_INFO   pmt_info;
    MHC_API_STATUS      return_status;
    uint16_t            section_length;
    uint32_t            mc_index = 0;
    uint32_t            mc1 = 0, mc2 = 0;
    uint32_t            root_index;
    uint32_t            service_index;
    uint32_t            service;
    uint32_t            root1;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_04_02");
    do
    {
        MML(("Test case started\n"));
        MHC_TRIGGER_DBG_PrintDetails();

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Set the precondition */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(10, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check if precondition is met */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Precondition failed for mc count [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10)
        {
            MML(("Precondition failed for mc number [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(10, 0x411);
        if (root_index != 1)
        {
            MML(("Precondition failed root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(10, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Precondition failed root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(11, 0, 1u);

        /* Send test case data */
        pmt_info.program_number = 0x411;
        pmt_info.version_number = 0x0B;
        pmt_info.section_number = 0;
        pmt_info.last_section_number = 0;
        pmt_info.pcr_pid = 0x322;
        pmt_info.program_info_length = 0x0A;
        pmt_info.program_info_data = 0xBB;
        pmt_info.testcase_id = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;
        MHC_MOCK_PMT_CreateSection(
                &pmt_info,
                &pmt[0],
                &section_length );
        (void)MHC_MOCK_PMT_SendUpdate(11, 0, section_length, pmt, 0x0B);
        OSTimeDly(10);
        MHC_TRIGGER_DBG_PrintDetails();

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 2)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 10 && mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        mc2 = MHC_TRIGGER_DBG_McGetNumber(1);
        if (mc2 != 10 && mc2 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        if (mc1 == mc2)
        {
            MML(("Test case FAILED mc numbers not valid [%d] [%d]\n", mc1, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc2);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc2, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc2));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send MC update as stop for old MC */
        MHC_MOCK_MC_SendUpdate(10, 1, 5);

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 1)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get mc, details */
        mc1 = MHC_TRIGGER_DBG_McGetNumber(0);
        if (mc1 != 11)
        {
            MML(("Test case FAILED mc number invalid [%d]\n", mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get service details */
        service_index = MHC_TRIGGER_DBG_ServiceGetCount(mc1);
        if (service_index != 1)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service_index, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        service = MHC_TRIGGER_DBG_ServiceGetId(mc1, 0);
        if (service != 0x411)
        {
            MML(("Test case FAILED service count not valid [%d] [%d]\n", service, mc1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Get ROOT details for new MC */
        root_index = MHC_TRIGGER_DBG_RootGetCount(11, 0x411);
        if (root_index != 1)
        {
            MML(("Test case FAILED root count not valid [%d]\n", root_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        root1 = MHC_TRIGGER_DBG_RootGetPid(11, 0x411, 0);
        if (root1 != 0xAC)
        {
            MML(("Test case FAILED root PID not valid [%d]\n", root1));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send MC update as running for existing MC */
        MHC_MOCK_MC_SendUpdate(11, 1, 7);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check for MC */
        mc_index = MHC_TRIGGER_DBG_McGetCount();
        if (mc_index != 0)
        {
            MML(("Test case FAILED mc count invalid [%d]\n", mc_index));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Clean up */
        /* Nothing to do */

        MML(("Test Case PASSED\n"));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 34, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Trigger_20_01 (void)
{
    /*
     * Precondition:    None
     * New Data:        Create a new client, send pmt data and root data.
     * Expected:        Create a new MC slot.
     *                  Create a new service under this new MC.
     *                  New root node should be added.
     *                  New session and module request should be made for each root node.
     *                  Once acquired, client FOUND notification is expected.
     */

    MHC_MOCK_SECTION_INFO   section_info;
    MHC_API_STATUS          return_status;
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_HANDLE          client_handle;
    MHC_API_EVENT           event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_20_01");

    do
    {
        f_module_handle = MHC_API_INVALID_HANDLE;
        f_module_user_context = 0;
        f_module_status = 0;
        f_module_size = 0;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_trigger_root_container);
        if (NULL == f_p_mhc_test_trigger_root_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for root"));
            CU_FAIL("Failed to get buffer for root");
            break;
        }

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Send PMT update */
        {
            uint8_t                         app_name[] = "TestRoot";
            MHC_MOCK_ROOT_CONTAINER_INFO    rc_info;
            uint8_t                         rc[1024];
            uint16_t                        rc_length = 0;
            uint8_t                         pmt[2048];
            MHC_MOCK_PMT_INFO               pmt_info;
            uint16_t                        section_length;

            rc_info.next = NULL;
            rc_info.name = &app_name[0];
            rc_info.component_tag = 0;
            rc_info.id = 0xDD;
            rc_info.block_size = 0x123;
            MHC_MOCK_MHC_CreateRootContainer(&rc_info, rc, &rc_length);

            memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

            /* Push the ROOT data */
            section_info.application_id      = 0;
            section_info.section_number      = 0;
            section_info.last_section_number = 0;
            section_info.module_id           = 0;
            section_info.section_length      = rc_length;
            section_info.version_number      = 6;
            section_info.section_data_ptr    = rc;

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d\n",
                section_info.section_number,
                section_info.last_section_number,
                section_info.section_length));

            f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &f_p_mhc_test_trigger_root_container->section_data[0],
                                       &f_p_mhc_test_trigger_root_container->section_size);

            f_mhc_test_trigger_section_number = 0u;
            f_mhc_test_trigger_max_sections   = 1u;
            f_mhc_test_trigger_ac_sent        = true;

            /* Setup MHC mock for sending root container */
            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

            pmt_info.program_number      = 0x411u;
            pmt_info.version_number      = 0x0Bu;
            pmt_info.section_number      = 0u;
            pmt_info.last_section_number = 0u;
            pmt_info.pcr_pid             = 0x322u;
            pmt_info.program_info_length = 0x0Au;
            pmt_info.program_info_data   = 0xBBu;
            pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

            MHC_MOCK_PMT_CreateSection(&pmt_info,
                                       &pmt[0],
                                       &section_length);

            (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);
        }

        /*
         * Wait for Application found notification. Section will be sent through
         * mock SFM user request handler.
         */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Clean up */
        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_DestroyClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);

        /* Send MC update as stop for old MC */
        MHC_MOCK_MC_SendUpdate(10, 1, 5);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        if (MHC_TRIGGER_DBG_McGetCount() != 0)
        {
            MML(("Test case FAILED mc count invalid\n"));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_trigger_root_container);
        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        MML(("Test case PASSED\n"));
    }while(false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 34, Test case 2
 *------------------------------------------------------------------------------
 */
void Test_MHC_Trigger_20_02(void)
{
    /*
     * Precondition:    None
     * New Data:        Create a new client, send pmt data and root data with 2 application names.
     * Expected:        Create a new MC slot.
     *                  Create a new service under this new MC.
     *                  New root node should be added.
     *                  New session and module request should be made for each root node.
     *                  Once acquired, client FOUND notification is expected after searching
     *                  from second application entry.
     */

    MHC_API_STATUS          return_status;
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_HANDLE          client_handle;
    MHC_MOCK_SECTION_INFO   section_info;
    MHC_API_EVENT           event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_20_02");

    do
    {
        f_module_handle = MHC_API_INVALID_HANDLE;
        f_module_user_context = 0;
        f_module_status = 0;
        f_module_size = 0;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_trigger_root_container);
        if (NULL == f_p_mhc_test_trigger_root_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for root"));
            CU_FAIL("Failed to get buffer for root");
            break;
        }

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot_2");
        client_info.user_context = 2;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Send PMT update */
        {
            MHC_MOCK_ROOT_CONTAINER_INFO    rc_info[2];
            uint8_t                         rc[1024];
            uint16_t                        rc_length = 0;
            uint8_t                         pmt[2048];
            MHC_MOCK_PMT_INFO               pmt_info;
            uint16_t                        section_length;

            rc_info[0].name          = (uint8_t *)"TestRoot_1";
            rc_info[0].component_tag = 0u;
            rc_info[0].id            = 0xDDu;
            rc_info[0].block_size    = 0x123u;
            rc_info[0].next          = &rc_info[1];

            rc_info[1].name          = (uint8_t *)"TestRoot_2";
            rc_info[1].component_tag = 0u;
            rc_info[1].id            = 0xDEu;
            rc_info[1].block_size    = 0x123u;
            rc_info[1].next          = NULL;

            MHC_MOCK_MHC_CreateRootContainer(&rc_info[0], rc, &rc_length);

            memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

            /* Push the ROOT data */
            section_info.application_id      = 0;
            section_info.section_number      = 0;
            section_info.last_section_number = 0;
            section_info.module_id           = 0;
            section_info.section_length      = rc_length;
            section_info.version_number      = 6;
            section_info.section_data_ptr    = rc;

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d\n",
                section_info.section_number,
                section_info.last_section_number,
                section_info.section_length));

            f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &f_p_mhc_test_trigger_root_container->section_data[0],
                                       &f_p_mhc_test_trigger_root_container->section_size);

            f_mhc_test_trigger_section_number = 0u;
            f_mhc_test_trigger_max_sections   = 1u;
            f_mhc_test_trigger_ac_sent        = true;

            /* Setup MHC mock for sending root container */
            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

            pmt_info.program_number      = 0x411u;
            pmt_info.version_number      = 0x0Bu;
            pmt_info.section_number      = 0u;
            pmt_info.last_section_number = 0u;
            pmt_info.pcr_pid             = 0x322u;
            pmt_info.program_info_length = 0x0Au;
            pmt_info.program_info_data   = 0xBBu;
            pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

            MHC_MOCK_PMT_CreateSection(&pmt_info,
                                       &pmt[0],
                                       &section_length);

            (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);
        }

        /*
         * Wait for Application found notification. Section will be sent through
         * mock SFM user request handler.
         */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Clean up */
        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_DestroyClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);

        /* Send MC update as stop for old MC */
        MHC_MOCK_MC_SendUpdate(10, 1, 5);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        if (MHC_TRIGGER_DBG_McGetCount() != 0)
        {
            MML(("Test case FAILED mc count invalid\n"));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_trigger_root_container);
        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        MML(("Test case PASSED\n"));
    }while(false);
}

/**
 * @brief Test for application found notification for scenario explained below.
 *        1. Send PMT for service A.
 *        2. Send PMT for service B.
 *        3. Signal root container for PID specified in service A.
 *        4. Send PMT update for service A with 1 root added.
 *        5. Signal root container for PID specified in service B.
 */
void Test_MHC_Trigger_20_03(void)
{
    uint8_t                      pmt[2048];
    uint8_t                      rc[1024];
    MHC_MOCK_SECTION_INFO        section_info;
    MHC_API_STATUS               return_status;
    MHC_API_CLIENT_INFO          client_info;
    MHC_API_HANDLE               client_handle;
    MHC_API_HANDLE               client_handle_1;
    MHC_API_EVENT                event_received;
    MHC_MOCK_PMT_INFO            pmt_info;
    uint8_t                      app_name[] = "TestRoot_1";
    uint8_t                      app_name1[] = "TestRoot_2";
    MHC_MOCK_ROOT_CONTAINER_INFO rc_info[2];
    uint16_t                     rc_length = 0u;
    uint16_t                     section_length;

    MHC_LOG_FN_ENTRY("Test_MHC_Trigger_20_03");

    do
    {
        /* Get root container buffer for second app (TestRoot_2) */
        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_trigger_root_container);
        if (NULL == f_p_mhc_test_trigger_root_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for root"));
            CU_FAIL("Failed to get buffer for root");
            break;
        }

        /* Get root container for second app (TestRoot_2) */
        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_trigger_root_update_container);
        if (NULL == f_p_mhc_test_trigger_root_update_container)
        {
            MHC_LOG_ERROR(("Failed to get module buffer"));
            CU_FAIL("Failed to get buffer for root update");
            break;
        }

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot_1");
        client_info.user_context = 0xDEAD;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Send PMT update */
        rc_info[0].next = NULL;
        rc_info[0].name = &app_name[0];
        rc_info[0].component_tag = 0;
        rc_info[0].id = 0xDD;
        rc_info[0].block_size = 0x123;

        MHC_MOCK_MHC_CreateRootContainer(&rc_info[0], rc, &rc_length);

        memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

        /* Push the ROOT data */
        section_info.application_id      = 0;
        section_info.section_number      = 0;
        section_info.last_section_number = 0;
        section_info.module_id           = 0;
        section_info.section_length      = rc_length;
        section_info.version_number      = 5u;
        section_info.section_data_ptr    = rc;

        f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &f_p_mhc_test_trigger_root_container->section_data[0],
                                   &f_p_mhc_test_trigger_root_container->section_size);

        rc_info[0].name = &app_name1[0];
        rc_info[0].component_tag = 0;
        rc_info[0].id = 0xDE;

        rc_length = 0u;
        memset(&rc[0], 0, sizeof(rc));
        MHC_MOCK_MHC_CreateRootContainer(&rc_info[0], rc, &rc_length);

        memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

        /* Push the ROOT data */
        section_info.application_id      = 0u;
        section_info.section_number      = 0u;
        section_info.last_section_number = 0u;
        section_info.module_id           = 0u;
        section_info.section_length      = rc_length;
        section_info.version_number      = 6u;
        section_info.section_data_ptr    = rc;

        f_p_mhc_test_trigger_root_update_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &f_p_mhc_test_trigger_root_update_container->section_data[0],
                                   &f_p_mhc_test_trigger_root_update_container->section_size);

        /* Setup MHC mock for sending root container */
        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_MultipleRootRequestHandler);

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        /* Send first PMT */
        pmt_info.program_number      = 0x411u;
        pmt_info.version_number      = 0x0Bu;
        pmt_info.section_number      = 0u;
        pmt_info.last_section_number = 0u;
        pmt_info.pcr_pid             = 0x322u;
        pmt_info.program_info_length = 0x0Au;
        pmt_info.program_info_data   = 0xBBu;
        pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

        MHC_MOCK_PMT_CreateSection(&pmt_info,
                                   &pmt[0],
                                   &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);

        /* Send second PMT */
        memset(&pmt[0], 0, sizeof(pmt));
        pmt_info.program_number      = 0x412u;
        pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1_AUDIO_1MHC_PID2;

        MHC_MOCK_PMT_CreateSection(&pmt_info,
                                   &pmt[0],
                                   &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);

        /* Wait for Application found notification for TestRoot_1. */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Send updated PMT for APP 1 */
        pmt_info.program_number      = 0x411u;
        pmt_info.version_number      = 0x0Du;
        pmt_info.section_number      = 0u;
        pmt_info.last_section_number = 0u;
        pmt_info.pcr_pid             = 0x322u;
        pmt_info.program_info_length = 0x0Au;
        pmt_info.program_info_data   = 0xBBu;
        pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC;

        MHC_MOCK_PMT_CreateSection(&pmt_info,
                                   &pmt[0],
                                   &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Du);

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot_2");
        client_info.user_context = 0xABEC;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle_1);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            break;
        }

        /* Wait for second APP found notification */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(10000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Clean up */
        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                          "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
        }

        /* Clean up */
        return_status = MHC_API_CLIENT_DestroyClient(client_handle_1);
        if (MHC_API_STATUS_OK == return_status)
        {
            event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                          "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
        }

        /* Send MC update as stop for old MC */
        MHC_MOCK_MC_SendUpdate(10, 1, 5);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_trigger_root_update_container);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_trigger_root_container);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_trigger_MultipleRootRequestHandler);

        MML(("Test case PASSED\n"));
    }while(false);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 35, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_30_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_30_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 36, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_31_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_31_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 37, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_32_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_32_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 38, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_33_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_33_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_01", /* Only 16 characters */
        last_section_number[msn_index],
        (section_block_size[sbs_index]/last_section_number_div_factor[lsndf_index]), /* Only One section is present */
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 39, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_34_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_34_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_01", /* Only 16 characters */
        last_section_number[msn_index],
        (section_block_size[sbs_index]/last_section_number_div_factor[lsndf_index]),    /* Only One section is present */
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 40, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_35_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 0;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_35_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 41, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_130_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 0;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_130_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 42, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_131_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_131_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 43, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_132_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_132_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_01", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 44, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_133_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 0;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = section_block_size[sbs_index];

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_133_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_01", /* Only 16 characters */
        last_section_number[msn_index],
        (section_block_size[sbs_index]/last_section_number_div_factor[lsndf_index]),    /* Only One section is present */
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 45, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_134_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 1;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_134_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_01(void)
{
    uint8_t  msn_index = 0;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_01", /* Only 16 characters */
        last_section_number[msn_index],
        (section_block_size[sbs_index]/last_section_number_div_factor[lsndf_index]),    /* Only One section is present */
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_02(void)
{
    uint8_t  msn_index = 1;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_02", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_03(void)
{
    uint8_t  msn_index = 2;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_03", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_04(void)
{
    uint8_t  msn_index = 3;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_04", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_05(void)
{
    uint8_t  msn_index = 4;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_05", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_06(void)
{
    uint8_t  msn_index = 5;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_06", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 46, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AcqRAM_135_07(void)
{
    uint8_t  msn_index = 6;
    uint8_t  sbs_index = 2;
    uint8_t  lsndf_index = 1;
    uint8_t  fb_index = 1;
    uint32_t last_section_size = 0;

    last_section_size = (uint32_t)(section_block_size[sbs_index] / last_section_number_div_factor[lsndf_index]);

    MHC_MOCK_UC_10_XX(
        true,
        "AcqRAM_135_07", /* Only 16 characters */
        last_section_number[msn_index],
        section_block_size[sbs_index],
        last_section_size,
        ((flag_bits[fb_index] & 0x04) >> 2),
        ((flag_bits[fb_index] & 0x02) >> 1),
        (flag_bits[fb_index] & 0x01));
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 48, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Appl_ID_Appl_PID_Change_Scenario(void)
{
    uint8_t                         pmt[2048];
    uint8_t                         rc[1024];
    MHC_MOCK_PMT_INFO               pmt_info;
    MHC_MOCK_SECTION_INFO           section_info;
    uint8_t                         app_name[] = "TestRoot";
    MHC_MOCK_ROOT_CONTAINER_INFO    rc_info;
    uint16_t                        section_length;
    uint16_t                        rc_length = 0;
    MHC_API_STATUS                  return_status;
    MHC_API_CLIENT_INFO             client_info;
    MHC_API_HANDLE                  client_handle;
    MHC_API_SESSION_INFO            session_info;
    MHC_API_SESSION_EXTRA_DATA      data;
    MHC_API_HANDLE                  session_handle;
    MHC_API_EVENT                   event_received;
    bool                            AC_Ver_Change_flag;
    bool                            Mod_ID_Change_flag;

    MHC_LOG_FN_ENTRY("Test_MHC_Appl_ID_Appl_PID_Change_Scenario");

    do
    {
        /* Create ROOT container */
        rc_info.next          = NULL;
        rc_info.name          = &app_name[0];
        rc_info.component_tag = 0u;
        rc_info.id            = 1u;
        rc_info.block_size    = 0x123u;
        MHC_MOCK_MHC_CreateRootContainer(&rc_info, rc, &rc_length);

        memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

        section_info.application_id      = 0u;
        section_info.section_number      = 0u;
        section_info.last_section_number = 0u;
        section_info.module_id           = 0u;
        section_info.section_length      = rc_length;
        section_info.version_number      = 6u;
        section_info.section_data_ptr    = rc;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_trigger_root_container);
        if (NULL == f_p_mhc_test_trigger_root_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for root"));
            CU_FAIL("Failed to get buffer for root");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_trigger_app_container);
        if (NULL == f_p_mhc_test_trigger_app_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for AC"));
            CU_FAIL("Failed to get buffer for AC");
            break;
        }

        f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        f_p_mhc_test_trigger_app_container->section_size  = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        f_mhc_test_trigger_ac_sent                     = false;
        f_mhc_test_trigger_section_number              = 0u;
        f_mhc_test_trigger_max_sections                = 0u;

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &f_p_mhc_test_trigger_root_container->section_data[0],
                                   &f_p_mhc_test_trigger_root_container->section_size);

        /* Create NM AC */
        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_trigger_app_container->section_data[0],
                                                     &f_p_mhc_test_trigger_app_container->section_size);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2u;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        session_info.app_id                = MHC_API_INVALID_APPLICATION_ID;
        session_info.app_pid               = MHC_API_INVALID_PID;
        session_info.max_open_files        = MHC_MAX_OPEN_FILES;
        session_info.media_connection      = 10u;
        session_info.extra_data_count      = 1u;
        session_info.extra_data            = &data;
        session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data->data      = (MHC_API_TAG)60000;
        session_info.flags                 = MHC_API_SESSION_FLAG_APP_ID_INVALID;
        session_info.flags                |= MHC_API_SESSION_FLAG_APP_PID_INVALID;
        session_info.flags                |= MHC_API_SESSION_FLAG_ACQUIRE_AC;

        return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                      &session_handle,
                                                      &session_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /*
         * With invalid PID information & no PMT, session created will be suspended by MHC.
         * On getting application found notification, the client should resume the session.
         */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPENDED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10, 0, 1u);

        pmt_info.program_number      = 0x411u;
        pmt_info.version_number      = 0x0Bu;
        pmt_info.section_number      = 0u;
        pmt_info.last_section_number = 0u;
        pmt_info.pcr_pid             = 0x322u;
        pmt_info.program_info_length = 0x0Au;
        pmt_info.program_info_data   = 0xBBu;
        pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

        MHC_MOCK_PMT_CreateSection(&pmt_info,
                                   &pmt[0],
                                   &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Resume the session for acquiring AC */
        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_ACQUIRED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

        /* Clean up */
        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);

        /* Send MC update as stop for old MC */
        MHC_MOCK_MC_SendUpdate(10, 1, 5);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Check if precondition is met */
        if (MHC_TRIGGER_DBG_McGetCount() != 0)
        {
            MML(("Test case FAILED mc count invalid\n"));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_trigger_app_container);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_trigger_root_container);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        MML(("Test case PASSED\n"));
    }while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 48, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_CreateSession_With_SameRoot_From_Diff_Mc(void)
{

    uint8_t                         pmt[2048];
    uint8_t                         rc[1024];
    MHC_MOCK_PMT_INFO               pmt_info;
    MHC_MOCK_SECTION_INFO           section_info;
    uint8_t                         app_name[] = "TestRoot";
    MHC_MOCK_ROOT_CONTAINER_INFO    rc_info;
    MHC_API_MEDIA_CONNECTION        media_connection[] = {10u, 11u, 12u};
    uint16_t                        section_length;
    uint16_t                        rc_length = 0;
    MHC_API_STATUS                  return_status;
    MHC_API_CLIENT_INFO             client_info;
    MHC_API_HANDLE                  client_handle;
    MHC_API_SESSION_INFO            session_info;
    MHC_API_SESSION_EXTRA_DATA      data;
    MHC_API_HANDLE                  session_handle;
    MHC_API_EVENT                   event_received;
    uint32_t                        input_block_size[] = {0x123u, 0x456u, 0u};
    uint32_t                        block_size;
    uint32_t                        loopvar;
    uint16_t                        root_container_size;

    MHC_LOG_FN_ENTRY("Test_MHC_CreateSession_With_SameRoot_From_Diff_Mc");

    do
    {
        /* Create ROOT container */
        rc_info.next          = NULL;
        rc_info.name          = &app_name[0];
        rc_info.component_tag = 0u;
        rc_info.id            = 1u;
        rc_info.block_size    = input_block_size[0];
        MHC_MOCK_MHC_CreateRootContainer(&rc_info, rc, &rc_length);

        memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

        section_info.application_id      = 0u;
        section_info.section_number      = 0u;
        section_info.last_section_number = 0u;
        section_info.module_id           = 0u;
        section_info.section_length      = rc_length;
        section_info.version_number      = 6u;
        section_info.section_data_ptr    = rc;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_trigger_root_container);
        if (NULL == f_p_mhc_test_trigger_root_container)
        {
            MHC_LOG_ERROR(("Failed to get buffer for root"));
            CU_FAIL("Failed to get buffer for root");
            break;
        }

        f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        f_mhc_test_trigger_ac_sent                        = true;
        f_mhc_test_trigger_section_number                 = 0u;
        f_mhc_test_trigger_max_sections                   = 0u;

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &f_p_mhc_test_trigger_root_container->section_data[0],
                                   &f_p_mhc_test_trigger_root_container->section_size);

        root_container_size = f_p_mhc_test_trigger_root_container->section_size;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_trigger_UserRequestHandler);

        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2u;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (return_status != MHC_API_STATUS_OK)
        {
            MML(("MHC_API_CLIENT_CreateClient() Failed -> status: %d\n", return_status));
            MHC_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(10u, 0u, 1u);
        MHC_MOCK_MC_SendUpdate(11u, 0u, 1u);

        pmt_info.program_number      = 0x411u;
        pmt_info.version_number      = 0x0Bu;
        pmt_info.section_number      = 0u;
        pmt_info.last_section_number = 0u;
        pmt_info.pcr_pid             = 0x322u;
        pmt_info.program_info_length = 0x0Au;
        pmt_info.program_info_data   = 0xBBu;
        pmt_info.testcase_id         = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

        MHC_MOCK_PMT_CreateSection(&pmt_info,
                                   &pmt[0],
                                   &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(10u, 0u, section_length, pmt, 0x0Bu);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Update block size to different value from other root */
        rc_info.block_size = input_block_size[1];
        MHC_MOCK_MHC_CreateRootContainer(&rc_info, rc, &rc_length);

        /* Send PMT for second media connection */
        f_p_mhc_test_trigger_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &f_p_mhc_test_trigger_root_container->section_data[0],
                                   &f_p_mhc_test_trigger_root_container->section_size);

        (void)MHC_MOCK_PMT_SendUpdate(11u, 0u, section_length, pmt, 0x0Bu);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* Test for block size for sessions created from 2 media connections */
        for (loopvar = 0u; loopvar < 3u; loopvar++)
        {
            session_info.app_id                = MHC_API_INVALID_APPLICATION_ID;
            session_info.app_pid               = MHC_API_INVALID_PID;
            session_info.max_open_files        = MHC_MAX_OPEN_FILES;
            session_info.media_connection      = media_connection[loopvar];
            session_info.extra_data_count      = 1u;
            session_info.extra_data            = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data      = (MHC_API_TAG)60000;
            session_info.flags                 = MHC_API_SESSION_FLAG_APP_ID_INVALID;
            session_info.flags                |= MHC_API_SESSION_FLAG_APP_PID_INVALID;
            session_info.flags                |= MHC_API_SESSION_FLAG_ACQUIRE_AC;

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

            block_size = MHC_TRIGGER_DBG_GetSessionBlockSize(session_handle);
            MHC_ASSERT_EQUAL(block_size, input_block_size[loopvar]);

            /*
             * Wait for session suspended event with session media
             * connection not available yet.
             */
            if (loopvar == 2u)
            {
                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                               "MHC_API_EVENT_SESSION_SUSPENDED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);
            }

            return_status = MHC_API_SESSION_DestroySession(session_handle);
            MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                           "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);
        }

        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(2000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);

        MHC_MOCK_MC_SendUpdate(11u, 0u, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(10u, 0u, 5u);
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_trigger_root_container);
    } while (false);

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Create PMT & root containers. Send PMT update & return root section
 * information.
 *
 * @param[in]   h_mc            Media connection handle.
 * @param[in]   app_id          Application id to be used within root container.
 * @param[in]   app_size        Application block size.
 * @param[in]   p_root_section  Root section buffer.
 * @param[in]   p_root_length   Root section length.
 */
void MHC_TEST_Send_PMT_and_CreateRoot( uint32_t h_mc,
                                       uint8_t  app_id,
                                       uint16_t app_size,
                                       uint8_t  *p_root_section,
                                       uint16_t *p_root_length)
{

    uint8_t                         app_name[] = "TestRoot";

    /* pmt data */
    uint8_t                         pmt[2048];  /* size 2k */
    MHC_MOCK_PMT_INFO               pmt_info;
    uint16_t                        section_length;

    /* root data  */
    MHC_MOCK_ROOT_CONTAINER_INFO    rc_info;
    uint8_t                         rc[1024]; /* size 1k */
    uint16_t                        rc_length = 0;
    MHC_MOCK_SECTION_INFO           section_info;

    MHC_LOG_FN_ENTRY("MHC_TEST_Send_PMT_and_ROOT");

    /* Signal media connection available before sending PMT */
    MHC_MOCK_MC_SendUpdate(h_mc, 0, 1u);

    do
    {
        /* ---------------Send PMT update ---------------------------*/

        /* hard code fixed values for pmt */
        pmt_info.section_number         = 0;
        pmt_info.last_section_number    = 0;
        pmt_info.pcr_pid                = 0x322;
        pmt_info.program_info_length    = 0x0A;
        pmt_info.program_info_data      = 0xBB;
        pmt_info.testcase_id            = MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1;

        /* load customised values */
        pmt_info.version_number         = 0x0B;     /* PMT version */
        pmt_info.program_number         = 0x411;    /* service id */

        (void)MHC_MOCK_PMT_CreateSection(&pmt_info,
                                         &pmt[0],
                                         &section_length);

        (void)MHC_MOCK_PMT_SendUpdate(h_mc,
                                      0,
                                      section_length,
                                      pmt,
                                      0x0B);

        /* -------------- Create root section -----------------------------*/
        rc_info.next          = NULL;
        rc_info.name          = &app_name[0];
        rc_info.component_tag = 0;
        rc_info.id            = app_id;
        rc_info.block_size    = app_size;

        MHC_MOCK_MHC_CreateRootContainer(&rc_info, rc, &rc_length);

        memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));
        section_info.application_id      = 0u;
        section_info.section_number      = 0u;
        section_info.last_section_number = 0u;
        section_info.module_id           = 0u;
        section_info.section_length      = rc_length;
        section_info.version_number      = 6u;
        section_info.section_data_ptr    = rc;

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   p_root_section,
                                   p_root_length);
    }while(0);

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 * Function to send pmt update according to the given pmt information
 *****************************************************************************/
void MHC_TEST_Send_PMTUpdate(
                uint8_t                     pmt_version,
                uint32_t                    media_connection,
                uint16_t                    pmt_program_number,
                MHC_MOCK_PMT_STREAM_TYPE    test_stream_type)
{
    /* pmt data */
    uint8_t                         pmt[2048];  /* size 2k */
    MHC_MOCK_PMT_INFO               pmt_info;
    uint16_t                        section_length;

    /* ------- before sending root reset the below values ------*/
    f_client_app_found      = false;
    f_module_handle         = MHC_API_INVALID_HANDLE;
    f_module_user_context   = 0;
    f_module_status         = 0;
    f_module_size           = 0;

    /* ---------------Send PMT update ---------------------------*/

    /* hard code fixed values for pmt */
    pmt_info.section_number         = 0;
    pmt_info.last_section_number    = 0;
    pmt_info.pcr_pid                = 0x322;
    pmt_info.program_info_length    = 0x0A;
    pmt_info.program_info_data      = 0xBB;

    /* load customised values */
    pmt_info.version_number         = pmt_version;          /* PMT version */
    pmt_info.program_number         = pmt_program_number;   /* service id */
    pmt_info.testcase_id            = (uint16_t)test_stream_type;

    (void)MHC_MOCK_PMT_CreateSection(&pmt_info,&pmt[0],&section_length );
    (void)MHC_MOCK_PMT_SendUpdate(media_connection, 0, section_length, pmt, pmt_info.version_number);

    OSTimeDly(10);
    MHC_TRIGGER_DBG_PrintDetails();

    return;
}


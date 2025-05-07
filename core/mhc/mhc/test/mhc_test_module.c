
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "semaphore.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_utils.h"
#include "mhc_test_internal.h"
#include "mhc_mock_section.h"
#include "mhc_mock_internal.h"
#include "mhc_mock_sfm.h"
#include "bfs.h"
#include "coredbg.h"

#include "sfm_api_mpeg.h"

/*******************************************************************************
 *  TYPEDEFS AND MACROS                                                        *
 ******************************************************************************/
#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

#define MHC_TEST_MODULE_DEFAULT_SECTION_TIMEOUT         (500u)       /* Default section timeout */
#define MHC_TEST_MODULE_INVALID_VERSION_NUMBER          (0xFFFF)

/*******************************************************************************
 *  GLOBAL VARIABLES & FUNCTIONS
 ******************************************************************************/
extern void MHC_TEST_ResetClientNotificationNode(
                    uint32_t client_handle,
                    uint32_t media_connection);

extern bool BFS_MOCK_IsFileClosed(char *p_file_name);

/*******************************************************************************
 *  LOCAL VARIABLES                                                            *
 ******************************************************************************/
/* Sections are stored in this buffer & sent through mock SFM user request callback */
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_module_section_data;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_module_ac_data;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_module_root_container;

static uint32_t               f_mhc_test_module_section_number = 0u;
static uint32_t               f_mhc_test_module_max_sections;
static bool                   f_mhc_test_module_ac_update_sent = false;
static bool                   f_mhc_test_module_version_update_sent = false;
static bool                   f_mhc_test_module_root_container_sent = false;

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
static void MHC_test_module_UserRequestHandler(SFM_API_REQUEST_HANDLE                 request_handle,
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

    MHC_LOG_FN_ENTRY("MHC_test_module_UserRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);

    /* Done on purpose */
    p_filter_params = p_filter_params;

    p_sections[0].ms_delay       = MHC_TEST_MODULE_DEFAULT_SECTION_TIMEOUT;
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
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_module_ac_update_sent)
                            {
                                f_mhc_test_module_ac_update_sent = true;
                                p_sections[0].p_section_data     = f_p_mhc_test_module_ac_data->section_data;
                                p_sections[0].section_length     = f_p_mhc_test_module_ac_data->section_size;

                                p_sections[0].status             = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:
                            if (true == f_mhc_test_module_ac_update_sent)
                            {
                                if (f_mhc_test_module_section_number < f_mhc_test_module_max_sections)
                                {
                                    /* Get section header & compare against expected */
                                    MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_data,
                                                                 &bits_processed,
                                                                 &section_header);

                                    if ((section_header.app_id == app_id) &&
                                        (section_header.module_id == module_id))
                                    {
                                        p_sections[0].p_section_data = f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_data;
                                        p_sections[0].section_length = f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_size;
                                        p_sections[0].status         = SFM_API_STATUS_OK;

                                        f_mhc_test_module_section_number++;
                                    }
                                }
                            }
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    MHC_LOG_INFO(("Invalid table id request 0x%X", table_id));
                    break;
            }
            break;

        default:
            MHC_LOG_INFO(("Negative version requests are not handled"));
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief SFM mock function for user request with monitor requests enabled.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_module_UserRequestHandlerVersionUpdate(SFM_API_REQUEST_HANDLE                 request_handle,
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

    MHC_LOG_FN_ENTRY("MHC_test_module_UserRequestHandlerVersionUpdate");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);

    /* Done on purpose */
    p_filter_params = p_filter_params;

    p_sections[0].ms_delay       = MHC_TEST_MODULE_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    /* Check for which request the request is made before providing the section */
                    switch (module_id)
                    {
                        case 0u:        /* AC */
                            if (false == f_mhc_test_module_ac_update_sent)
                            {
                                f_mhc_test_module_ac_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_module_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_module_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:       /* Module */
                            /* Send module updates only after AC version update is signalled */
                            if (true == f_mhc_test_module_ac_update_sent)
                            {
                                if (f_mhc_test_module_section_number < f_mhc_test_module_max_sections)
                                {
                                    if (f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_size != 0u)
                                    {
                                        /* Get section header & compare against expected */
                                        MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_data,
                                                                     &bits_processed,
                                                                     &section_header);

                                        if ((section_header.app_id    == app_id) &&
                                            (section_header.module_id == module_id))
                                        {
                                            p_sections[0].p_section_data = f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_data;
                                            p_sections[0].section_length = f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_size;
                                            p_sections[0].status         = SFM_API_STATUS_OK;
                                            *p_total_items               = 1u;

                                            f_p_mhc_test_module_section_data[f_mhc_test_module_section_number].section_size = 0u;
                                            f_mhc_test_module_section_number++;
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
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief SFM mock function for user request. This function will send module version update
 * before AC version update. After sending all the sections, AC version update will be sent.
 * Once AC is sent, module version update will be resent.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_module_UserRequestHandlerModuleBeforeAc(SFM_API_REQUEST_HANDLE                 request_handle,
                                                             MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                             SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                             uint32_t                              *p_total_items,
                                                             MHC_MOCK_SFM_SECTION                  *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint16_t                index = MHC_TEST_MODULE_INVALID_VERSION_NUMBER;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_module_UserRequestHandlerModuleBeforeAc");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);

    /* Done on purpose */
    p_filter_params = p_filter_params;

    p_sections[0].ms_delay       = MHC_TEST_MODULE_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if ((true == f_mhc_test_module_version_update_sent) &&
                                (false == f_mhc_test_module_ac_update_sent))
                            {
                                p_sections[0].status         = SFM_API_STATUS_OK;
                                p_sections[0].p_section_data = f_p_mhc_test_module_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_module_ac_data->section_size;

                                f_mhc_test_module_ac_update_sent = true;
                            }
                            break;

                        case 11u:
                            if (false == f_mhc_test_module_version_update_sent)
                            {
                                if (f_mhc_test_module_max_sections == f_mhc_test_module_section_number)
                                {
                                    /* Reset section number to resend module sections */
                                    f_mhc_test_module_section_number = 0u;
                                    f_mhc_test_module_version_update_sent = true;
                                }
                                else
                                {
                                    if (f_mhc_test_module_section_number < f_mhc_test_module_max_sections)
                                    {
                                        index = f_mhc_test_module_section_number;
                                        f_mhc_test_module_section_number++;
                                    }
                                }
                            }
                            else
                            {
                                if (true == f_mhc_test_module_ac_update_sent)
                                {
                                    if (f_mhc_test_module_section_number < f_mhc_test_module_max_sections)
                                    {
                                        index = f_mhc_test_module_section_number;
                                        f_mhc_test_module_section_number++;
                                    }
                                }
                            }

                            if (MHC_TEST_MODULE_INVALID_VERSION_NUMBER != index)
                            {
                                p_sections[0].status         = SFM_API_STATUS_OK;
                                p_sections[0].p_section_data = f_p_mhc_test_module_section_data[index].section_data;
                                p_sections[0].section_length = f_p_mhc_test_module_section_data[index].section_size;
                            }
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    MHC_LOG_ERROR(("Table id 0x%02X not handled", table_id));
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief SFM mock function for user request. This function will send root container.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_module_UserRequestHandlerRootContainer(SFM_API_REQUEST_HANDLE                 request_handle,
                                                            MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                            SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                            uint32_t                              *p_total_items,
                                                            MHC_MOCK_SFM_SECTION                  *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_module_UserRequestHandlerRootContainer");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);

    /* Done on purpose */
    p_filter_params = p_filter_params;

    p_sections[0].ms_delay       = MHC_TEST_MODULE_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id    = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (app_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_module_root_container_sent)
                            {
                                f_mhc_test_module_root_container_sent = true;
                                p_sections[0].p_section_data          = f_p_mhc_test_module_root_container->section_data;
                                p_sections[0].section_length          = f_p_mhc_test_module_root_container->section_size;
                                p_sections[0].status                  = SFM_API_STATUS_OK;
                            }
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 10, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Request_RAM_Storage(void)
{
    MHC_API_HANDLE        session_handle;
    MHC_API_HANDLE        module_handle;
    MHC_API_STATUS        return_status;
    MHC_API_EVENT         event_received;
    uint32_t              max_sections;
    USHORT                timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Request_RAM_Storage");

    do
    {
        MHC_Get_Session_Handle(&session_handle);

        /* Register MHC mock function for returning sections */
        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

        f_mhc_test_module_section_number     = 0u;
        f_mhc_test_module_ac_update_sent     = true;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,     /* App ID */
                                          11u,    /* Mod ID */
                                          0xA5u,  /* Section Byte */
                                          NULL,
                                          5u,     /* Version Number */
                                          5u,     /* Last section number */
                                          2048u,  /* Section block size */
                                          1000u,  /* Last section size */
                                          true,   /* Alternate section */
                                          true,   /* Duplicate section */
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_max_sections = max_sections;
        timeout = (max_sections * 1000u);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(
                                    session_handle,
                                    &module_handle,
                                    (uint8_t *)"MODULE_ONE",
                                    MHC_API_MODULE_STORAGE_TYPE_RAM,
                                    "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);
    } while(false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 10, Testcase 2
 * -----------------------------------------------------------------------
 */
#include "bfs.h"
void Test_MHC_Module_Request_BFS_Storage(void)
{
    MHC_API_HANDLE        session_handle;
    MHC_API_HANDLE        module_handle;
    MHC_API_STATUS        return_status;
    MHC_API_EVENT         event_received;
    uint32_t              max_sections;
    USHORT                timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Request_BFS_Storage");

    do
    {
        MHC_Get_Session_Handle(&session_handle);

        /* Register MHC mock function for returning sections */
        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

        f_mhc_test_module_section_number     = 0u;
        f_mhc_test_module_max_sections       = 6u;
        f_mhc_test_module_ac_update_sent     = true;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,     /* App ID */
                                          11u,    /* Mod ID */
                                          0xA5u,  /* Section Byte */
                                          NULL,
                                          5u,     /* Version Number */
                                          5u,     /* Last section number */
                                          2048u,  /* Section block size */
                                          1000u,  /* Last section size */
                                          true,   /* Alternate section */
                                          true,   /* Duplicate section */
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_max_sections = max_sections;
        timeout = (max_sections * 1000u);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(
                                    session_handle,
                                    &module_handle,
                                    (uint8_t *)"MODULE_ONE",
                                    MHC_API_MODULE_STORAGE_TYPE_BFS,
                                    "test.txt");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        if (MHC_API_EVENT_MODULE_OPENED != event_received)
        {
            MHC_LOG_ERROR(("BFS storage type not supported"));
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
        }
        else
        {
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

            return_status = MHC_API_MODULE_DeleteModule(module_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                    "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);

            BFS_API_Delete("test.txt");
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);
    } while(false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 10, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Session_Invalid_Handle(void)
{
    MHC_API_HANDLE module_handle;
    MHC_API_MODULE_INFO module_info;
    MHC_API_STATUS return_status;

    return_status = MHC_API_MODULE_OpenModule(
                    MHC_API_INVALID_HANDLE,
                    &module_handle,
                    &module_info);
    CU_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 10, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Null_Info(void)
{
    MHC_API_HANDLE module_handle;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;

    MHC_Get_Session_Handle(&session_handle);

    return_status = MHC_API_MODULE_OpenModule(session_handle,&module_handle,NULL);
    CU_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_PARAMETER);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 10, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Invalid_Info(void)
{
    MHC_API_HANDLE module_handle;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_MODULE_INFO module_info;

    MHC_Get_Session_Handle(&session_handle);

    module_info.module_id = 10;
    module_info.block_size = 0;
    module_info.section_timeout_in_ms = 0;
    module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_END;
    module_info.total_timeout_in_ms = 0;

    return_status = MHC_API_MODULE_OpenModule(
                        session_handle,
                        &module_handle,
                        &module_info);
    CU_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_PARAMETER);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 11, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Close(void)
{
    MHC_API_HANDLE module_handle;
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Close");

    do
    {
        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);
    }while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 11, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Close_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_API_MODULE_CloseModule(MHC_API_INVALID_HANDLE);
    CU_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_HANDLE);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 11, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Close_Twices(void)
{
    MHC_API_HANDLE      module_handle;
    MHC_API_STATUS      return_status;
    MHC_API_EVENT       event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Close_Twices");
    do
    {
        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Allow MHC to perform previous close operation */
        OSTimeDly(10);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        if (MHC_API_STATUS_NOT_OK == return_status)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);
    }while (false);
}

 /*------------------------------------------------------------------------
 *  TESTCASE: Suite 12, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Delete(void)
{
    MHC_API_HANDLE module_handle;
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Delete");
    do
    {
        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 12, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Delete_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_API_MODULE_DeleteModule(MHC_API_INVALID_HANDLE);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 12, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Delete_Twices(void)
{
    MHC_API_HANDLE      module_handle;
    MHC_API_STATUS      return_status;
    MHC_API_EVENT       event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Delete_Twices");
    do
    {
        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        if ( (MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS != return_status) &&
             (MHC_API_STATUS_INVALID_HANDLE != return_status))
        {
            return_status = MHC_API_STATUS_NOT_OK;
            CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
            break;
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);
    } while (false);
}

/*------------------------------------------------------------------------
*  TESTCASE: Suite 12, Testcase 4
* -----------------------------------------------------------------------
*/
void Test_MHC_Module_Delete_BFS_Module(void)
{
    MHC_API_HANDLE          module_handle;
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_EVENT           event_received;
    MHC_API_HANDLE          session_handle;
    uint32_t                max_sections;
    USHORT                  timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Delete_BFS_Module");

    do
    {
        MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_BFS,
                                                      "test.txt");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          1u,
                                          1024u,
                                          512u,
                                          true,   /* Alternate section */
                                          true,   /* Duplicate section */
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_ac_update_sent = true;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        timeout                          = (max_sections * 2000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        if (event_received != MHC_API_EVENT_MODULE_OPENED)
        {
            MHC_LOG_ERROR(("BFS storage type not supported"));
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
        }
        else
        {
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

            return_status = MHC_API_MODULE_DeleteModule(module_handle);
            MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                    "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);

            /*********************************************************************
            * If MHC take proper care to close the file then the below BFS file
            * close will fail. which is expected here. But instead if the
            * API returns OK(0) then it means the file is only closed now and not by MHC
            * which is ending in unit test failure
            ***********************************************************************/
            if (true != BFS_MOCK_IsFileClosed("test.txt"))
            {
                CU_FAIL("File not closed by MHC on module delete");
            }

            BFS_API_Delete("test.txt");
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);
    } while (false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Monitor_Enable(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Monitor_Enable");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now create the MHC sections with different version */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,                /* Last section number */
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        f_mhc_test_module_ac_update_sent = false;
        timeout                          = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Wait for monitor enabled notification */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(10000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        /* Wait for AC version update notification. */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(10000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        /* Wait for module version update notification. */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Monitor_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_API_MODULE_MonitorModule(
                        MHC_API_INVALID_HANDLE,
                        true,
                        NULL);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Monitor_Invalid_Filepath(void)
{
    MHC_API_STATUS          return_status;
    MHC_API_HANDLE          module_handle;
    MHC_API_HANDLE          session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Monitor_Invalid_Filepath");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_BFS,
                                                      "test.txt");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_PARAMETER);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Monitor_Twice(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Monitor_Twice");
    do
    {

        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Wait for monitor enabled notification */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_MODULE_ALREADY_MONITORED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 5
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Monitor_Disable(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Monitor_Disable");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,                /* Last section number */
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        f_mhc_test_module_ac_update_sent = false;
        timeout                          = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModule(
                            module_handle,
                            true,
                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        /* Wait for AC version update notification. */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(10000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        /* Wait for module version changed notification */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        /* Disable module */
        return_status = MHC_API_MODULE_MonitorModule(
                            module_handle,
                            false,
                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 13, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Monitor_Disable_Without_Monitor(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Disable module */
        return_status = MHC_API_MODULE_MonitorModule(
                            module_handle,
                            false,
                            NULL);
        if (MHC_API_STATUS_MODULE_NOT_MONITORED != return_status)
        {
            CU_ASSERT_EQUAL(MHC_API_STATUS_NOT_OK, MHC_API_STATUS_OK);
        }

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/* ULive00877918 */
/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Enable(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Enable");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,       /* App ID */
                                          11u,      /* Mod ID */
                                          0xA5u,    /* Section Byte */
                                          NULL,     /* Section data pointer */
                                          6u,       /* Version Number */
                                          3u,       /* Last section number */
                                          2048u,    /* Section block size */
                                          1000u,    /* Last section size */
                                          true,     /* Alternate section */
                                          true,     /* Duplicate section */
                                          true,     /* Last section first */
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_ac_update_sent = false;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        timeout                          = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Invalid_Handle(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_HANDLE  module_handle;

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                            MHC_API_INVALID_HANDLE,
                                            NULL,
                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                            false,
                                            NULL);
        CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);

        /* Give time to mhc to process new sections */
        OSTimeDly(10);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
     } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Invalid_Filepath(void)
{
    MHC_API_STATUS          return_status;
    MHC_API_HANDLE          module_handle;
    MHC_API_HANDLE          session_handle;
    MHC_API_MODULE_INFO     module_info;
    MHC_API_EVENT           event_received;
    uint32_t                max_sections;
    USHORT                  timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Invalid_Filepath");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        module_info.module_id = 10;
        module_info.block_size = 0;
        module_info.size.lsb = 0;
        module_info.size.msb = 0;
        module_info.section_timeout_in_ms = 0;
        module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_BFS;
        module_info.total_timeout_in_ms = 0;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,       /* App ID */
                                          11u,      /* Mod ID */
                                          0xA5u,    /* Section Byte */
                                          NULL,     /* Section data pointer */
                                          5u,       /* Version Number */
                                          3u,       /* Last section number */
                                          2048u,    /* Section block size */
                                          1000u,    /* Last section size */
                                          true,     /* Alternate section */
                                          true,     /* Duplicate section */
                                          true,     /* Last section first */
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_ac_update_sent = true;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        timeout                          = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_BFS,
                                                      "test.txt");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        if (MHC_API_EVENT_MODULE_OPENED != event_received)
        {
            MHC_LOG_ERROR(("BFS storage type not supported"));
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
        }
        else
        {
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

            return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                module_handle,
                                                                NULL,
                                                                MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                                false,
                                                                NULL);
            MHC_ASSERT_EQUAL(return_status,MHC_API_STATUS_INVALID_PARAMETER);

            return_status = MHC_Delete_Module(module_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);
        }


        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Twice(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Twice");
    do
    {

        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                            module_handle,
                                            NULL,
                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                            false,
                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                            module_handle,
                                            NULL,
                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                            false,
                                            NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_MODULE_ALREADY_MONITORED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Disable(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE session_handle;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    uint32_t       max_sections;
    USHORT         timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Disable");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        f_mhc_test_module_ac_update_sent = false;
        timeout                          = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(3000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        /* Disable module */
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_DISABLE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(3000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Disable_Without_Monitor(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_HANDLE  session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Disable_Without_Monitor");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Disable module */
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_DISABLE,
                                                            false,
                                                            NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_MODULE_NOT_MONITORED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 7
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Notify(void)
{
    MHC_API_CLIENT_INFO         client_info;
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              client_handle;
    MHC_API_HANDLE              session_handle;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_MEDIA_CONNECTION    media_conn;
    MHC_API_SESSION_EXTRA_DATA  data;
    MHC_API_EVENT               event_received;
    bool                        AC_Ver_Change_flag;
    bool                        Mod_ID_Change_flag;

    DIAG_DECLARE_FUNCTION("Test_MHC_Module_Version_Monitor_Notify");

    do
    {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_Module_Version_Monitor_Notify"));
        strcpy((char *)client_info.app_name,CUNIT_MHC_CLIENT_NAME );
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);

        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify MHC_API_CLIENT_CreateClient success"));
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;

            session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data = 0;

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_module_ac_data);
            if (NULL == f_p_mhc_test_module_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            /* Now pump the MHC sections */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_module_ac_data->section_data[0],
                                                         &f_p_mhc_test_module_ac_data->section_size);

            f_mhc_test_module_ac_update_sent = false;
            f_mhc_test_module_section_number = 0u;
            f_mhc_test_module_max_sections   = 0u;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify MHC_API_SESSION_CreateSession Sucess"));
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                               f_p_mhc_test_module_ac_data);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);

                return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                    MHC_API_INVALID_HANDLE,
                                                                    (uint8_t *)"MODULE_ONE",
                                                                    MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                    true,
                                                                    NULL);
                if (return_status != MHC_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS);

                    MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                                      &f_p_mhc_test_module_ac_data);
                    if (NULL == f_p_mhc_test_module_ac_data)
                    {
                        CU_FAIL("Failed to get AC buffer");
                        break;
                    }

                    /* Now send updated AC */
                    AC_Ver_Change_flag = true;
                    Mod_ID_Change_flag = false;

                    f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
                    MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                                 Mod_ID_Change_flag,
                                                                 0u,
                                                                 NULL,
                                                                 &f_p_mhc_test_module_ac_data->section_data[0],
                                                                 &f_p_mhc_test_module_ac_data->section_size);

                    f_mhc_test_module_ac_update_sent = false;
                    f_mhc_test_module_section_number = 0u;
                    f_mhc_test_module_max_sections   = 0u;

                    MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                                   "MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                    MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                                   f_p_mhc_test_module_ac_data);

                    MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
                }
                else
                {
                    MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify "
                            "MHC_API_MODULE_MONITOR_MODE_NOTIFY not tested as feature not supported"));

                }

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
            }
            else
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify MHC_API_SESSION_CreateSession failed"));
            }
        }
        else
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify MHC_API_CLIENT_CreateClient failed"));
            return_status = MHC_API_STATUS_NOT_OK;
        }
        MHC_TEST_LOG_TRACE(("End of fun:-Test_MHC_Module_Version_Monitor_Notify retval= %X",return_status));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 8
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Notify_Disable(void)
{
    MHC_API_CLIENT_INFO                     client_info;
    MHC_API_STATUS                          return_status;
    MHC_API_HANDLE                          client_handle;
    MHC_API_HANDLE                          session_handle;
    MHC_API_SESSION_INFO                    session_info;
    MHC_API_MEDIA_CONNECTION                media_conn;
    MHC_API_SESSION_EXTRA_DATA              data;
    MHC_API_EVENT                           event_received;
    bool                                    AC_Ver_Change_flag;
    bool                                    Mod_ID_Change_flag;
    MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO payload;

    DIAG_DECLARE_FUNCTION("Test_MHC_Module_Version_Monitor_Notify_Disable");

    do
    {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_Module_Version_Monitor_Notify_Disable"));
        strcpy((char *)client_info.app_name,CUNIT_MHC_CLIENT_NAME );
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);

        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Disable MHC_API_CLIENT_CreateClient success"));
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;

            session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data = 0;

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_module_ac_data);
            if (NULL == f_p_mhc_test_module_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            /* Now pump the MHC sections */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_module_ac_data->section_data[0],
                                                         &f_p_mhc_test_module_ac_data->section_size);

            f_mhc_test_module_ac_update_sent = false;
            f_mhc_test_module_section_number = 0u;
            f_mhc_test_module_max_sections   = 0u;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                   &session_handle,
                                                   &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Disable MHC_API_SESSION_CreateSession Sucess"));
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                               f_p_mhc_test_module_ac_data);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);

                MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                                  &f_p_mhc_test_module_ac_data);
                if (NULL == f_p_mhc_test_module_ac_data)
                {
                    CU_FAIL("Failed to get AC buffer");
                    break;
                }

                /* Now pump the MHC sections */
                AC_Ver_Change_flag = true;
                Mod_ID_Change_flag = false;

                f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
                MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                             Mod_ID_Change_flag,
                                                             0u,
                                                             NULL,
                                                             &f_p_mhc_test_module_ac_data->section_data[0],
                                                             &f_p_mhc_test_module_ac_data->section_size);

                f_mhc_test_module_ac_update_sent = false;
                f_mhc_test_module_section_number = 0u;
                f_mhc_test_module_max_sections   = 0u;

                MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

                return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                    MHC_API_INVALID_HANDLE,
                                                    (uint8_t *)"MODULE_ONE",
                                                    MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                    true,
                                                    NULL);
                if (return_status != MHC_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);
                }
                else
                {
                    MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Disable "
                            "MHC_API_MODULE_MONITOR_MODE_NOTIFY not tested as feature not supported"));
                }

                MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                               f_p_mhc_test_module_ac_data);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

                /* Disable module */
                return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                    MHC_API_INVALID_HANDLE,
                                                    (uint8_t *)"MODULE_ONE",
                                                    MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY,
                                                    true,
                                                    NULL);
                if (return_status != MHC_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    MHC_CUNIT_CHECK_ASSERT(return_status);
                    OSTimeDly(10);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS);

                    MHC_Get_Monitor_Module_Notify_Payload(&payload);
                    MHC_ASSERT_EQUAL(payload.status, MHC_API_STATUS_OK);
                }

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            else
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Disable MHC_API_SESSION_CreateSession failed"));
            }
        }
        else
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Disable MHC_API_CLIENT_CreateClient failed"));
            return_status = MHC_API_STATUS_NOT_OK;
        }
        MHC_TEST_LOG_TRACE(("End of fun:-Test_MHC_Module_Version_Monitor_Notify_Disable retval= %X",return_status));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 9
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Notify_Disable_Without_Monitor(void)
{
    MHC_API_CLIENT_INFO                     client_info;
    MHC_API_STATUS                          return_status;
    MHC_API_HANDLE                          client_handle;
    MHC_API_HANDLE                          session_handle;
    MHC_API_SESSION_INFO                    session_info;
    MHC_API_MEDIA_CONNECTION                media_conn;
    MHC_API_SESSION_EXTRA_DATA              data;
    MHC_API_EVENT                           event_received;
    bool                                    AC_Ver_Change_flag;
    bool                                    Mod_ID_Change_flag;
    MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO payload;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Notify_Disable_Without_Monitor");

    do
    {
        strcpy((char *)client_info.app_name,CUNIT_MHC_CLIENT_NAME );
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);

        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;

            session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data = 0;

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_module_ac_data);
            if (NULL == f_p_mhc_test_module_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            /* Now pump the MHC sections */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_module_ac_data->section_data[0],
                                                         &f_p_mhc_test_module_ac_data->section_size);

            f_mhc_test_module_ac_update_sent = false;
            f_mhc_test_module_section_number = 0u;
            f_mhc_test_module_max_sections   = 0u;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                   &session_handle,
                                                   &session_info);
            MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                               f_p_mhc_test_module_ac_data);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);

                MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                                  &f_p_mhc_test_module_ac_data);
                if (NULL == f_p_mhc_test_module_ac_data)
                {
                    CU_FAIL("Failed to get AC buffer");
                    break;
                }

                /* Create updated AC */
                AC_Ver_Change_flag = true;
                Mod_ID_Change_flag = false;

                f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
                MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                             Mod_ID_Change_flag,
                                                             0u,
                                                             NULL,
                                                             &f_p_mhc_test_module_ac_data->section_data[0],
                                                             &f_p_mhc_test_module_ac_data->section_size);

                f_mhc_test_module_ac_update_sent = false;
                f_mhc_test_module_section_number = 0u;
                f_mhc_test_module_max_sections   = 0u;

                /* Register SFM user request handler for sending updated AC */
                MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                /* Disable module */
                return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                    MHC_API_INVALID_HANDLE,
                                                                    (uint8_t *)"MODULE_ONE",
                                                                    MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY,
                                                                    true,
                                                                    NULL);
                if (return_status != MHC_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    MHC_CUNIT_CHECK_ASSERT(return_status);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                                   "MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS);

                    MHC_Get_Monitor_Module_Notify_Payload(&payload);
                    CU_ASSERT_EQUAL(payload.status, MHC_API_STATUS_NOT_OK);
                }

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);

                MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                               f_p_mhc_test_module_ac_data);

                MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
            }
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 10
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Notify_Twice(void)
{
    MHC_API_CLIENT_INFO         client_info;
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              client_handle;
    MHC_API_HANDLE              session_handle;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_MEDIA_CONNECTION    media_conn;
    MHC_API_SESSION_EXTRA_DATA  data;
    MHC_API_EVENT               event_received;
    bool                        AC_Ver_Change_flag;
    bool                        Mod_ID_Change_flag;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Notify_Twice");

    do
    {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_Module_Version_Monitor_Notify_Twice"));
        strcpy((char *)client_info.app_name,CUNIT_MHC_CLIENT_NAME );
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_module_ac_data);
            if (NULL == f_p_mhc_test_module_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            /* Now pump the MHC sections */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_module_ac_data->section_data[0],
                                                         &f_p_mhc_test_module_ac_data->section_size);

            f_mhc_test_module_ac_update_sent = false;
            f_mhc_test_module_max_sections   = 0u;
            f_mhc_test_module_section_number = 0u;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandler);

            session_info.app_id                = MHC_APPLICATION_ID;
            session_info.app_pid               = MHC_APPLICATION_PID;
            session_info.max_open_files        = MHC_MAX_OPEN_FILES;
            session_info.media_connection      = media_conn;

            session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data            = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data      = 0;

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Module_Version_Monitor_Notify_Twice MHC_API_SESSION_CreateSession Sucess"));
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                    MHC_API_INVALID_HANDLE,
                                                                    (uint8_t *)"MODULE_ONE",
                                                                    MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                    true,
                                                                    NULL);
                if (return_status != MHC_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                            "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

                    return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                        MHC_API_INVALID_HANDLE,
                                                                        (uint8_t *)"MODULE_ONE",
                                                                        MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                        true,
                                                                        NULL);
                    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_MODULE_ALREADY_MONITORED);

                    /* Stop monitoring before cleanup */
                    return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                        MHC_API_INVALID_HANDLE,
                                                                        (uint8_t *)"MODULE_ONE",
                                                                        MHC_API_MODULE_MONITOR_MODE_DISABLE,
                                                                        true,
                                                                        NULL);
                    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

                    event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                            "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);
                }
                else
                {
                    MHC_TEST_LOG_TRACE(("MHC_API_MODULE_MONITOR_MODE_NOTIFY not tested as feature not supported"));
                }

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            else
            {
                MHC_TEST_LOG_TRACE(("MHC_API_SESSION_CreateSession failed"));
            }

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_module_ac_data);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandler);
        }
        else
        {
            MHC_TEST_LOG_TRACE(("MHC_API_CLIENT_CreateClient failed"));
            return_status = MHC_API_STATUS_NOT_OK;
        }

        MHC_TEST_LOG_TRACE(("End of fun:-Test_MHC_Module_Version_Monitor_Notify retval= %X",return_status));
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 11
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Before_AC(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Before_AC");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          false,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        f_mhc_test_module_ac_update_sent      = false;
        f_mhc_test_module_version_update_sent = false;
        f_mhc_test_module_section_number      = 0u;
        f_mhc_test_module_max_sections        = max_sections;
        timeout                               = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerModuleBeforeAc);

        /* Wait infinitely for all modules to be sent before we receive AC version update */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(0u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerModuleBeforeAc);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 12
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Handle_JunkSections(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections_ver_5;
    uint32_t        max_sections_ver_6;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Handle_JunkSections");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        /* Create module sections with version number not matching AC from index 0 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          0xFu, /* Version number not matching with AC data */
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections_ver_5);

        /* Create module with valid version from index 4 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[max_sections_ver_5],
                                          &max_sections_ver_6);

        f_mhc_test_module_ac_update_sent = false;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = (max_sections_ver_5 + max_sections_ver_6);
        timeout                          = (f_mhc_test_module_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 13
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Last_section_First_false(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections_ver_F;
    uint32_t        max_sections_ver_6;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Last_section_First_false");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                            module_handle,
                                            NULL,
                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                            false,
                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        /* Create module sections with version number not matching AC from index 0 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          0xFu, /* Version number not matching with AC data */
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          false,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections_ver_F);

        /* Create module with valid version from index 4 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          false,
                                          &f_p_mhc_test_module_section_data[max_sections_ver_F],
                                          &max_sections_ver_6);

        f_mhc_test_module_ac_update_sent = false;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = (max_sections_ver_F + max_sections_ver_6);
        timeout                          = (f_mhc_test_module_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 14
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_Handle_MoreSections(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections_ver_F;
    uint32_t        max_sections_ver_6;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_Handle_MoreSections");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            false,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        /* Create module sections with version number not matching AC from index 0 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          0xFu, /* Version number not matching with AC data */
                                          10u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections_ver_F);

        /* Create module with valid version from index 15 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          2048u,
                                          1000u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_module_section_data[max_sections_ver_F],
                                          &max_sections_ver_6);

        f_mhc_test_module_ac_update_sent = false;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = (max_sections_ver_F + max_sections_ver_6);
        timeout                          = (f_mhc_test_module_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}
/*------------------------------------------------------------------------
 *  TESTCASE: Suite 50, Testcase 15
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Monitor_ByAC(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Monitor_ByAC");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                            module_handle,
                                                            NULL,
                                                            MHC_API_MODULE_MONITOR_MODE_ACQUIRE,
                                                            true,
                                                            NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_section_data);
        if (NULL == f_p_mhc_test_module_section_data)
        {
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ac_data);
        if (NULL == f_p_mhc_test_module_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,       /* App Id */
                                          11u,      /* Mod ID */
                                          0xA5u,    /* Sec byte */
                                          NULL,     /* Sec buffer */
                                          6u,       /* Version number */
                                          3u,       /* Last section number */
                                          2048u,    /* Section block size */
                                          1000u,    /* Last section size */
                                          true,     /* Alternate sections */
                                          true,     /* Duplicate sections */
                                          true,     /* Last section first */
                                          &f_p_mhc_test_module_section_data[0],
                                          &max_sections);

        f_mhc_test_module_ac_update_sent = false;
        f_mhc_test_module_section_number = 0u;
        f_mhc_test_module_max_sections   = max_sections;
        timeout                          = (f_mhc_test_module_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        /* On AC update, monitor status will be sent again if the module was not opened already. */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerVersionUpdate);
    } while(false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 62 - ROOT module Acquisition scenarios
 * Test case - 1 Open ROOT module where same section version repeated
 *
 * This test is added to cover below scenario
 * multiple root added for same MC & same PID but with different service
 * which leads duplicate root modules acquisition in MHC SFM layer.
 * where cancel section request & negative filtering request never going to SFM
 * in turn SFM always send all sections from stream and MHC simply storing the
 * section without validating whether the particular version is already acquired
 * or not.
 * -----------------------------------------------------------------------------
 */

void Test_MHC_Module_Open_Root_Module_With_Same_Section_Repeated(void)
{
    MHC_API_STATUS              return_status;
    MHC_API_CLIENT_INFO         client_info;
    MHC_API_HANDLE              client_handle;
    MHC_API_MEDIA_CONNECTION    media_conn;
    MHC_API_EVENT               event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Open_Root_Module_With_Same_Section_Repeated");

    do
    {
        /* ---------------create client  -----------------------*/
        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2;
        client_info.listener = Test_MHC_Scenario_Listener;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_module_root_container);
        if (NULL == f_p_mhc_test_module_root_container)
        {
            CU_FAIL("Failed to get ROOT section buffer");
            break;
        }

        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);
        MHC_Get_MediaConn(&media_conn);

        f_mhc_test_module_root_container_sent = false;

        /* Signal media connection available before sending PMT */
        MHC_MOCK_MC_SendUpdate(media_conn, 0, 1u);

        OSTimeDly(200u);

        MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                         MHC_APPLICATION_ID,
                                         0x12u,
                                         &f_p_mhc_test_module_root_container->section_data[0],
                                         &f_p_mhc_test_module_root_container->section_size);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_UserRequestHandlerRootContainer);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(10000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /*
         * Mock MHC to reset its internal notification node so that
         * Cunit test system will receive the events as first time.
         */
        MHC_TEST_ResetClientNotificationNode(client_handle, media_conn);

        /*
         * Reset root container sent flag again so that same section
         * will be sent from negative version request case.
         */
        f_mhc_test_module_root_container_sent = false;

        MHC_TEST_LOG_TRACE(("Semaphore timeout expected: START"));
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_NOT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);
        MHC_TEST_LOG_TRACE(("Semaphore timeout expected: END"));

        /* RC cleanup */
        MHC_MOCK_MC_SendUpdate(media_conn,1,5); /* XCONN_STATE_STOPPED - 5 */

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_module_root_container);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_UserRequestHandlerRootContainer);
    } while(false);
}



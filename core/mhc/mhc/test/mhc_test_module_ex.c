

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "semaphore.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"

/* MHC unit test includes */
#include "mhc_test_internal.h"

#include "mhc_internal.h"
#include "mhc_utils.h"
#include "coredbg.h"
#include "mhc_mock_section.h"
#include "mhc_mock_internal.h"
#include "mhc_mock_sfm.h"

#include "sfm_api_mpeg.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)
/*******************************************************************************
 *  TYPEDEFS AND MACROS                                                        *
 ******************************************************************************/
#define MHC_TEST_MODULE_EX_DEFAULT_SECTION_TIMEOUT         (500u)       /* Default section timeout */

/*******************************************************************************
 *  LOCAL VARIABLES                                                            *
 ******************************************************************************/
/* Sections are stored in this buffer & sent through mock SFM user request callback */
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_module_ex_section_data;
static MHC_MOCK_SECTION_DATA  *f_p_mhc_test_module_ex_ac_data;

static uint32_t               f_mhc_test_module_ex_section_number = 0u;
static uint32_t               f_mhc_test_module_ex_max_sections;
static bool                   f_mhc_test_module_ex_ac_sent = false;

/*******************************************************************************
 *  Internal interfaces                                                        *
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
static void MHC_test_module_ex_UserRequestHandler(SFM_API_REQUEST_HANDLE                 request_handle,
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

    MHC_LOG_FN_ENTRY("MHC_test_module_ex_UserRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_MODULE_EX_DEFAULT_SECTION_TIMEOUT;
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
                            if (false == f_mhc_test_module_ex_ac_sent)
                            {
                                f_mhc_test_module_ex_ac_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_module_ex_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_module_ex_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:
                        case 13u:
                            if (f_mhc_test_module_ex_section_number < f_mhc_test_module_ex_max_sections)
                            {
                                /* Get section header & compare against expected */
                                MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_module_ex_section_data[f_mhc_test_module_ex_section_number].section_data,
                                                             &bits_processed,
                                                             &section_header);
                                if ((section_header.app_id == app_id) &&
                                    (section_header.module_id == module_id))
                                {
                                    p_sections[0].p_section_data = f_p_mhc_test_module_ex_section_data[f_mhc_test_module_ex_section_number].section_data;
                                    p_sections[0].section_length = f_p_mhc_test_module_ex_section_data[f_mhc_test_module_ex_section_number].section_size;
                                    p_sections[0].status = SFM_API_STATUS_OK;

                                    f_mhc_test_module_ex_section_number++;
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
 * @brief User request handler for sending version updates of AC & modules.
 *
 * @param[in]   request_handle          SFM request handle.
 * @param[in]   media_connection_handle Media connection on which the request is made.
 * @param[in]   p_filter_params         Filter parameters.
 * @param[out]  p_total_items           Total sections returned.
 * @param[out]  p_sections              Section data.
 */
static void MHC_test_module_ex_UserRequestHandlerVersionChange(SFM_API_REQUEST_HANDLE                 request_handle,
                                                               MCM_MEDIACONN_HANDLE                   media_connection_handle,
                                                               SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                               uint32_t                              *p_total_items,
                                                               MHC_MOCK_SFM_SECTION                  *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_module_ex_UserRequestHandlerVersionChange");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_MODULE_EX_DEFAULT_SECTION_TIMEOUT;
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
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_module_ex_ac_sent)
                            {
                                p_sections[0].p_section_data = f_p_mhc_test_module_ex_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_module_ex_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                                p_sections[0].ms_delay       = 200u;
                                f_mhc_test_module_ex_ac_sent = true;
                            }
                            break;

                        default:
                            break;
                    }
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 14, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Get_Count()
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_HANDLE  session_handle;
    uint8_t         sc_count = 0;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SC_GetCount(
                            session_handle,
                            MHC_API_SC_TYPE_INVALID,
                            &sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        CU_ASSERT_EQUAL(sc_count, 3);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 14, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Invalid_Handle_Get_Count()
{
    MHC_API_STATUS  return_status;
    UBYTE           sc_count;

    return_status = MHC_API_SC_GetCount(
                        MHC_API_INVALID_HANDLE,
                        MHC_API_SC_TYPE_APPLICATION_LIST,
                        &sc_count);

    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE,return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 14, Testcase 3
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Invalid_SCtype_Get_Count()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    UBYTE           sc_count;

    MHC_Get_Session_Handle(&session_handle);

    return_status = MHC_API_SC_GetCount(
                        session_handle,
                        MHC_API_SC_TYPE_START,
                        &sc_count);

    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 14, Testcase 4
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Invalid_Get_Count()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;

    MHC_Get_Session_Handle(&session_handle);

    return_status = MHC_API_SC_GetCount(
                            session_handle,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY,
                            NULL);

    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 14, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Get_Count_SCtype()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    UBYTE           sc_count;

    MHC_Get_Session_Handle(&session_handle);

    return_status = MHC_API_SC_GetCount(
                        session_handle,
                        CUNIT_MHC_NON_EXSITING_SCTYPE,
                        &sc_count);

    CU_ASSERT_EQUAL(MHC_API_STATUS_SC_NOT_FOUND, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 1
 * -----------------------------------------------------------------------
 */void Test_MHC_Module_Get_Info()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    USHORT          total_sc_count;
    MHC_API_SC_INFO sc_info;

    MHC_Get_Session_Handle(&session_handle);
    return_status  = MHC_API_SC_GetInfo(
                        session_handle,
                        MHC_API_SC_TYPE_NAMED_MODULES,
                        1,
                        &sc_info,
                        &total_sc_count);

    CU_ASSERT_EQUAL(MHC_API_STATUS_OK, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Get_Info_Count()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    UBYTE           sc_count = 1;
    USHORT          total_sc_count;
    MHC_API_SC_INFO sc_info;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status  = MHC_API_SC_GetInfo(
                                session_handle,
                                MHC_API_SC_TYPE_NAMED_MODULES,
                                sc_count,
                                &sc_info,
                                &total_sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SC_GetCount(
                            session_handle,
                            MHC_API_SC_TYPE_NAMED_MODULES,
                            &sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if (total_sc_count != sc_count)
        {
            CU_ASSERT_EQUAL(MHC_API_STATUS_OK,MHC_API_STATUS_NOT_OK);
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Invalid_Handle_Get_Info()
{
    MHC_API_STATUS  return_status;
    USHORT          sc_count;
    USHORT          total_sc_count;
    MHC_API_SC_INFO sc_info[10];
    MHC_API_SC_TYPE sc_type = MHC_API_SC_TYPE_NAMED_MODULES;

    return_status  = MHC_API_SC_GetInfo(
                            MHC_API_INVALID_HANDLE,
                            sc_type,
                            sc_count,
                            &sc_info[0],
                            &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE, return_status);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Invalid_SCtype_Get_Info()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    USHORT          sc_count;
    USHORT          total_sc_count;
    MHC_API_SC_INFO sc_info[10];

    MHC_Get_Session_Handle(&session_handle);
    return_status  = MHC_API_SC_GetInfo(
                            session_handle,
                            MHC_API_SC_TYPE_START,
                            sc_count,
                            &sc_info[0],
                            &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Invalid_SCinfo_Buffer()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    USHORT          sc_count;
    USHORT          total_sc_count;

    MHC_Get_Session_Handle(&session_handle);

    return_status  = MHC_API_SC_GetInfo(
                            session_handle,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY,
                            sc_count,
                            NULL,
                            &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER,return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 15, Testcase 6
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Invalid_total_count()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    USHORT          sc_count;
    MHC_API_SC_INFO sc_info[10];

    MHC_Get_Session_Handle(&session_handle);

    return_status  = MHC_API_SC_GetInfo(
                            session_handle,
                            MHC_API_SC_TYPE_BINARY_REPOSITORY,
                            sc_count,
                            &sc_info[0],
                            NULL);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 16, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Id()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    USHORT          total_sc_count;
    UBYTE           sc_buffer[1024];

    MHC_Get_Session_Handle(&session_handle);

    return_status = MHC_API_SC_GetDataById(
                        session_handle,
                        1,
                        1024,
                        &sc_buffer[0],
                        &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_OK, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 16, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Id_Invalid_Handle()
{
    MHC_API_STATUS  return_status;
    USHORT          total_sc_count;
    UBYTE           sc_buffer[1024];

    return_status = MHC_API_SC_GetDataById(
                        MHC_API_INVALID_HANDLE,
                        1,
                        1024,
                        &sc_buffer[0],
                        &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE, return_status);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 16, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Id_Invalid_Buffer()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    session_handle;
    USHORT            total_sc_count;

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_SC_GetDataById(
                            session_handle,
                            1,
                            1024,
                            NULL,
                            &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER, return_status);
}

 /*-----------------------------------------------------------------------
 *  TESTCASE: Suite 17, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Type()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    session_handle;
    USHORT            total_sc_count = 0;
    UBYTE             sc_buffer[512];

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SC_GetDataByType(
                            session_handle,
                            MHC_API_SC_TYPE_NAMED_MODULES,
                            sizeof(sc_buffer),
                            &sc_buffer[0],
                            &total_sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if (0 == total_sc_count) {
            CU_ASSERT_EQUAL(MHC_API_STATUS_OK,MHC_API_STATUS_NOT_OK);
            break;
        }
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 17, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Type_Invalid_Handle()
{
    MHC_API_STATUS    return_status;
    USHORT            total_sc_count;
    UBYTE             sc_buffer[100];

    return_status = MHC_API_SC_GetDataByType(
                        MHC_API_INVALID_HANDLE,
                        MHC_API_SC_TYPE_APPLICATION_LIST,
                        sizeof(sc_buffer),
                        &sc_buffer[0],
                        &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 17, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_GetData_by_Type_Invalid_Buffer()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    session_handle;
    USHORT            total_sc_count;

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_SC_GetDataByType(
                        session_handle,
                        MHC_API_SC_TYPE_APPLICATION_LIST,
                        1024,
                        NULL,
                        &total_sc_count);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 18, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Index()
{
    MHC_API_STATUS          return_status;
    MHC_API_HANDLE          session_handle;
    USHORT                  module_count;
    USHORT                  total_module_info;
    MHC_API_NM_MODULE_INFO  nm_module_info;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_ACNM_GetModuleCount(
                            session_handle,
                            &module_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if (module_count == 0)
        {
            CU_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }

        return_status = MHC_API_ACNM_GetModuleInfoByIndex(
                            session_handle,
                            0,
                            1,
                            &nm_module_info,
                            &total_module_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if (3 != module_count)
        {
            CU_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 18, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Start_Index()
{
    MHC_API_STATUS          return_status;
    MHC_API_HANDLE          session_handle;
    USHORT                  total_module_info = 1;/*DUMMY VALUE will be altered in the for loop*/
    MHC_API_NM_MODULE_INFO  nm_module_info;
    USHORT                  module_start_index;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        for ( module_start_index = 0;
              module_start_index < total_module_info;
              module_start_index++)
        {
            return_status = MHC_API_ACNM_GetModuleInfoByIndex(
                                    session_handle,
                                    module_start_index,
                                    1,
                                    &nm_module_info,
                                    &total_module_info);
            MHC_CUNIT_CHECK_ASSERT(return_status);
        }
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 18, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Index_Invalid_Handle()
{
    MHC_API_STATUS          return_status;
    USHORT                  total_module_info;
    MHC_API_NM_MODULE_INFO  nm_module_info;

    return_status = MHC_API_ACNM_GetModuleInfoByIndex(
                        MHC_API_INVALID_HANDLE,
                        0,
                        1,
                        &nm_module_info,
                        &total_module_info);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 18, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Index_Invalid_Buffer()
{
    MHC_API_STATUS  return_status;
    USHORT          total_module_info;
    MHC_API_HANDLE  session_handle;

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_ACNM_GetModuleInfoByIndex(
                        session_handle,
                        0,
                        1,
                        NULL,
                        &total_module_info);
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Name()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    MHC_API_EVENT   event_status;
    MHC_API_HANDLE  module_handle=0;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Info_By_Name");
    do
    {
        MHC_Get_Session_Handle(&session_handle);

        f_mhc_test_module_ex_ac_sent        = true;
        f_mhc_test_module_ex_section_number = 0u;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_ex_section_data);
        if (NULL == f_p_mhc_test_module_ex_section_data)
        {
            MHC_LOG_ERROR(("Failed to get module section buffer"));
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,     /* App ID */
                                          11u,    /* Mod ID */
                                          0xA5u,  /* Section Byte */
                                          NULL,
                                          5u,     /* Version Number */
                                          2u,     /* Last section number */
                                          1024u,  /* Section block size */
                                          500u,   /* Last section size */
                                          true,   /* Alternate section */
                                          true,   /* Duplicate section */
                                          true,
                                          &f_p_mhc_test_module_ex_section_data[0],
                                          &max_sections);

        f_mhc_test_module_ex_max_sections = max_sections;
        timeout                           = (max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                              "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_status, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_ex_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 2
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Info_By_Name_Invalid_Handle()
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;

    return_status = MHC_API_ACNM_OpenModuleByName(
                            MHC_API_INVALID_HANDLE,
                            &module_handle,
                            (uint8_t *)"MODULE_ONE",
                            MHC_API_MODULE_STORAGE_TYPE_RAM,
                            "");
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_HANDLE,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 3
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Module_Info_By_Name_Invalid_Storage_Path()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    module_handle;
    MHC_API_HANDLE    session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Info_By_Name_Invalid_Storage_Path");

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_ACNM_OpenModuleByName(
                        session_handle,
                        &module_handle,
                        (uint8_t *)"MODULE_ONE",
                        MHC_API_MODULE_STORAGE_TYPE_BFS,
                        NULL);
    MHC_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Name_Invalid_Storage_Type()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    module_handle;
    MHC_API_HANDLE    session_handle;

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_ACNM_OpenModuleByName(
                        session_handle,
                        &module_handle,
                        (uint8_t *)"MODULE_ONE",
                        MHC_API_MODULE_STORAGE_TYPE_END,
                        "");
    CU_ASSERT_EQUAL(MHC_API_STATUS_INVALID_PARAMETER,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Name_Invalid_Module_Name()
{
    MHC_API_STATUS    return_status;
    MHC_API_HANDLE    module_handle;
    MHC_API_HANDLE    session_handle;

    MHC_Get_Session_Handle(&session_handle);
    return_status = MHC_API_ACNM_OpenModuleByName(
                            session_handle,
                            &module_handle,
                            (uint8_t *)"XXX",
                            MHC_API_MODULE_STORAGE_TYPE_RAM,
                            "");
    CU_ASSERT_EQUAL(MHC_API_STATUS_NOT_OK,return_status);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 6
 * ----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Name_ModuleTimeout(void)
{
    MHC_API_HANDLE    module_handle;
    MHC_API_HANDLE    session_handle;
    MHC_API_STATUS    return_status;
    MHC_API_EVENT     event_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Info_By_Name_ModuleTimeout");

    MHC_Get_Session_Handle(&session_handle);

    f_mhc_test_module_ex_ac_sent        = true;
    f_mhc_test_module_ex_section_number = 0u;

    /*
     * By default, SFM request handler will send TIMEOUT if no section data is sent.
     * Set max sections to 0 will send timeout for module request made. This will
     * result in MHC reporting MHC_API_EVENT_MODULE_TIMED_OUT.
     */
    f_mhc_test_module_ex_max_sections   = 0u;

    MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

    return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                  &module_handle,
                                                  (uint8_t *)"MODULE_THREE",
                                                  MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                  "");
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

    /* On timeout, MHC will signal moduled timed out & deleted */
    event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(30000u,
                                                          "MHC_API_EVENT_MODULE_TIMED_OUT");

    event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                          "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");

    MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

    MHC_LOG_FN_EXITV();
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 19, Testcase 7
 * ----------------------------------------------------------------------
 */
void Test_MHC_Module_Info_By_Name_ModuleTimeoutAfterFirstSection(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  session_handle;
    MHC_API_EVENT   event_status;
    MHC_API_HANDLE  module_handle = MHC_API_INVALID_HANDLE;
    uint32_t        max_sections;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Info_By_Name_ModuleTimeoutAfterFirstSection");

    do
    {
        MHC_Get_Session_Handle(&session_handle);

        f_mhc_test_module_ex_ac_sent        = true;
        f_mhc_test_module_ex_section_number = 0u;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_module_ex_section_data);
        if (NULL == f_p_mhc_test_module_ex_section_data)
        {
            MHC_LOG_ERROR(("Failed to get module section buffer"));
            CU_FAIL("Failed to get module section buffer");
            break;
        }

        MHC_MOCK_MODULE_CreateSectionData(1u,     /* App ID */
                                          13u,    /* Mod ID */
                                          0xA5u,  /* Section Byte */
                                          NULL,
                                          5u,     /* Version Number */
                                          2u,     /* Last section number */
                                          1024u,  /* Section block size */
                                          500u,   /* Last section size */
                                          true,   /* Alternate section */
                                          false,   /* Duplicate section */
                                          true,   /* Last section first */
                                          &f_p_mhc_test_module_ex_section_data[0],
                                          &max_sections);

        /* Send only 1 valid section from SFM callback & report timeout */
        f_mhc_test_module_ex_max_sections = 1u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_THREE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        /* On timeout, MHC will signal moduled timed out & deleted */
        event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(30000u,
                                                              "MHC_API_EVENT_MODULE_TIMED_OUT");

        event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                              "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");

        /* Confirm only 1 valid section was sent from SFM callback */
        MHC_ASSERT_EQUAL(f_mhc_test_module_ex_section_number, f_mhc_test_module_ex_max_sections);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_module_ex_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);
    } while(false);

    MHC_LOG_FN_EXITV();
}


/* ULive00877273 */
/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 51, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Extra_Module_Info()
{
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              session_handle;
    MHC_API_EXTRA_MODULE_INFO   extra_module_info;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_ACNM_GetExtraModuleInfoByName(session_handle,
                                                              MHC_API_INVALID_HANDLE,
                                                              (uint8_t *)"MODULE_THREE",
                                                              MHC_API_EXTRA_MODULE_INFO_TYPE_UNCOMPRESSED_SIZE,
                                                              &extra_module_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if ((extra_module_info.uncompressed_size.msb != 0xC) &&
            (extra_module_info.uncompressed_size.lsb != 0x4F108AE8))
        {
            CU_ASSERT_EQUAL(MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK);
            break;
        }
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 51, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Extra_Module_Info_Wrong_Name()
{
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              session_handle;
    MHC_API_EXTRA_MODULE_INFO   extra_module_info;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_ACNM_GetExtraModuleInfoByName(session_handle,
                                                              MHC_API_INVALID_HANDLE,
                                                              (uint8_t *)"MODULE_XYZ",
                                                              MHC_API_EXTRA_MODULE_INFO_TYPE_UNCOMPRESSED_SIZE,
                                                              &extra_module_info);
        CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
    } while(false);
}

/*-----------------------------------------------------------------------
 *  TESTCASE: Suite 51, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Extra_Module_Info_Non_Compressed()
{
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              session_handle;
    MHC_API_EXTRA_MODULE_INFO   extra_module_info;

    do
    {
        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_ACNM_GetExtraModuleInfoByName(session_handle,
                                                              MHC_API_INVALID_HANDLE,
                                                              (uint8_t *)"MODULE_ONE",
                                                              MHC_API_EXTRA_MODULE_INFO_TYPE_UNCOMPRESSED_SIZE,
                                                              &extra_module_info);
        CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_NOT_OK);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 56, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_ModuleVersionInAC(void)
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
    USHORT                                  module_count;
    USHORT                                  total_module_info;
    MHC_API_NM_MODULE_INFO                  nm_module_info;

    MHC_LOG_FN_ENTRY("Test_MHC_ModuleVersionInAC");

    do
    {
        f_mhc_test_module_ex_ac_sent = false;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ex_ac_data);
        if (NULL == f_p_mhc_test_module_ex_ac_data)
        {
            MHC_LOG_ERROR(("Failed to get AC buffer data"));
            CU_FAIL("Failed to get AC buffer data");
            break;
        }

        /* Now pump the AC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ex_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_module_ex_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ex_ac_data->section_size);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

        strcpy((char *)client_info.app_name,CUNIT_MHC_CLIENT_NAME );
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);

        MHC_Get_MediaConn(&media_conn);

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
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Session_Handle(session_handle);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_ACQUIRED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

        return_status = MHC_API_ACNM_GetModuleCount(session_handle,
                                                    &module_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_ASSERT_EQUAL(module_count, 3u);

        /* Get the "MODULE_TWO" nm_module_info. In AC Version of this module is 0x46
          After reading the info, version should be 0x06(only 5bits) has to read. */
        return_status = MHC_API_ACNM_GetModuleInfoByIndex(session_handle,
                                                          1u,
                                                          1u,
                                                          &nm_module_info,
                                                          &total_module_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_ASSERT_EQUAL(nm_module_info.version, 6u);
        MHC_TEST_LOG_TRACE(("module Name: %s Module Version: 0x%X",nm_module_info.name,nm_module_info.version));

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ex_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandler);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 58, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_AC_Caching(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint16_t        app_block_size = 0;
    int8_t          loop_count = 5;

    MHC_LOG_FN_ENTRY("Test_MHC_AC_Caching");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ex_ac_data);
        if (NULL == f_p_mhc_test_module_ex_ac_data)
        {
            MHC_LOG_ERROR(("Failed to get AC buffer data"));
            CU_FAIL("Failed to get AC buffer data");
            break;
        }

        f_mhc_test_module_ex_ac_sent = false;

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        /* Create AC container with version update */
        f_p_mhc_test_module_ex_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u,
                                                     &app_block_size,
                                                     &f_p_mhc_test_module_ex_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ex_ac_data->section_size);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandlerVersionChange);

        /* Wait until 1 section of AC is sent */
        while (loop_count >= 0)
        {
            if (false == f_mhc_test_module_ex_ac_sent)
            {
                break;
            }
            OSTimeDly(1u);

            loop_count--;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ex_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandlerVersionChange);

        return_status = MHC_Open_ModuleByNameEx(&module_handle,
                                                1u,
                                                11u,
                                                5u,
                                                5u,
                                                app_block_size);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 58, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Count_during_AC_Caching(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_EVENT   event_received;
    MHC_API_HANDLE  session_handle;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint16_t        module_count = 0u;
    uint16_t        app_block_size = 0;
    int8_t          loop_count = 5;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Count_during_AC_Caching");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_module_ex_ac_data);
        if (NULL == f_p_mhc_test_module_ex_ac_data)
        {
            MHC_LOG_ERROR(("Failed to get AC buffer data"));
            CU_FAIL("Failed to get AC buffer data");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_module_ex_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        f_mhc_test_module_ex_ac_sent = false;

        /* Create AC container with version update */
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u,
                                                     &app_block_size,
                                                     &f_p_mhc_test_module_ex_ac_data->section_data[0],
                                                     &f_p_mhc_test_module_ex_ac_data->section_size);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_module_ex_UserRequestHandlerVersionChange);

        /* Wait until 1 section of AC is sent */
        while (loop_count >= 0)
        {
            if (false == f_mhc_test_module_ex_ac_sent)
            {
                break;
            }
            OSTimeDly(1u);
            loop_count--;
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_module_ex_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_module_ex_UserRequestHandlerVersionChange);

        (void)MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_ACNM_GetModuleCount(session_handle,
                                                    &module_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_NOT_EQUAL(module_count, 0u);

        return_status = MHC_Open_ModuleByNameEx(&module_handle,
                                                1u,
                                                11u,
                                                5u,
                                                5u,
                                                app_block_size);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        return_status = MHC_Client_Session_Cleanup();
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
    } while(false);
}



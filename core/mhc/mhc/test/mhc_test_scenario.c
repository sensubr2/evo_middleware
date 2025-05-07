/* ANSI  includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "semaphore.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"

/* MHC test includes */
#include "mhc_test_internal.h"
#include "mhc_mock_section.h"
#include "bfs.h"

#include "mhc_mock_section.h"
#include "mhc_mock_sfm.h"
#include "mhc_mock_internal.h"
#include "sfm_api.h"
#include "sfm_api_mpeg.h"
#include "mhc_utils.h"

#include "coredbg.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)
void MHC_MOCK_MODULE_SendSpecificSection(MHC_MOCK_SECTION_INFO *section_info);

extern bool MHC_SFM_TEST_CheckForSFMSessionSlot(void);

/*******************************************************************************
 *  TYPEDEFS AND MACROS                                                        *
 ******************************************************************************/
#define MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY          (25)         /* Maximum size of section buffer array */
#define MHC_TEST_SCENARIO_MAX_SECTION_MIN_DATA_ARRAY      (260)        /* Maximum number of array entries for storing
                                                                          minimum section data. */

#define MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT         (500u)       /* Default section timeout */
#define MHC_TEST_SCENARIO_LARGE_SEC_DEFAULT_TIMEOUT       (100u)       /* Timeout for sending sections > 256.*/

#define MHC_TEST_SCENARIO_INVALID_INDEX                   (0xFFFF)

#define MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET           (5u)         /* Version number offset */
#define MHC_TEST_SCENARIO_DEFAULT_AC_VERSION              (5u)         /* AC version for initial request */
#define MHC_TEST_SCENARIO_UPDATED_AC_VERSION              (6u)         /* AC version for updated request */
#define MHC_TEST_SCENARIO_DEFAULT_MODULE_VERSION          (5u)         /* Module version for initial request */
#define MHC_TEST_SCENARIO_UPDATED_MODULE_VERSION          (6u)         /* Module version for updated request */

#define MHC_TEST_SCENARIO_GET_VERSION_NUMBER(section)     ((section[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] >> 1u) & 0x1Fu)

#define MHC_TEST_SCENARIO_SUITE_54_1_AC_TIMEOUT           (20000u)
#define MHC_TEST_SCENARIO_SUITE_54_1_MODULE_TIMEOUT       (15000u)

/*******************************************************************************
 *  LOCAL VARIABLES                                                            *
 ******************************************************************************/
/* Sections are stored in this buffer & sent through mock SFM user request callback */
static MHC_MOCK_SECTION_DATA        *f_p_mhc_test_scenario_module_section_data;
static MHC_MOCK_SECTION_DATA        *f_p_mhc_test_scenario_ac_data;
static MHC_MOCK_SECTION_DATA        *f_p_mhc_test_scenario_updated_ac_data;
static MHC_MOCK_SECTION_DATA        *f_p_mhc_test_scenario_root_container;
static MHC_MOCK_MIN_SECTION_DATA    *f_p_mhc_test_scenario_min_section_data;

/* Flags for controlling section data flow within user request handler */
static uint32_t                     f_mhc_test_scenario_section_number         = 0u;
static uint32_t                     f_mhc_test_scenario_max_sections           = 0u;
static bool                         f_mhc_test_scenario_ac_update_sent         = false;
static bool                         f_mhc_test_scenario_ac_version_update_sent = false;
static bool                         f_mhc_test_scenario_resend_module_update   = false;
static bool                         f_mhc_test_scenario_root_container_sent    = false;
static bool                         f_mhc_test_scenario_ver_5_sent             = false;
static bool                         f_mhc_test_scenario_ver_6_sent             = false;
static uint32_t                     f_mhc_test_scenario_mod_11_init_count;
static uint32_t                     f_mhc_test_scenario_mod_11_max_count;
static uint32_t                     f_mhc_test_scenario_mod_12_init_count;
static uint32_t                     f_mhc_test_scenario_mod_12_max_count;
static uint32_t                     f_mhc_test_scenario_mod_13_init_count;
static uint32_t                     f_mhc_test_scenario_mod_13_max_count;

/*******************************************************************************
 *  Internal interfaces                                                        *
 ******************************************************************************/

/**
 * @brief SFM mock function for user request with monitor requests enabled.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandler(SFM_API_REQUEST_HANDLE request_handle,
                                                 MCM_MEDIACONN_HANDLE media_connection_handle,
                                                 SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                 uint32_t *p_total_items,
                                                 MHC_MOCK_SFM_SECTION *p_sections)
{
    MHC_INT_SECTION_HEADER section_header;
    SFM_API_MPEG_CONTROL filter_control;
    uint16_t bits_processed = 0u;
    uint16_t module_id;
    uint16_t app_id;
    uint8_t table_id;
    uint8_t loopvar;
    uint8_t loopvar_max_value;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandler");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status = SFM_API_STATUS_TIMEOUT;
    *p_total_items = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (f_mhc_test_scenario_ac_update_sent == false) {
                                f_mhc_test_scenario_ac_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_scenario_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_ac_data->section_size;
                                p_sections[0].status = SFM_API_STATUS_OK;
                                loopvar = 0u;
                                loopvar_max_value = 0u;
                            }
                            break;

                        case 11u:
                            loopvar = f_mhc_test_scenario_mod_11_init_count;
                            loopvar_max_value = f_mhc_test_scenario_mod_11_max_count;
                            break;

                        case 12u:
                            loopvar = f_mhc_test_scenario_mod_12_init_count;
                            loopvar_max_value = f_mhc_test_scenario_mod_12_max_count;
                            break;

                        case 13u:
                            loopvar = f_mhc_test_scenario_mod_13_init_count;
                            loopvar_max_value = f_mhc_test_scenario_mod_13_max_count;
                            break;

                        default:
                            loopvar = 0u;
                            loopvar_max_value = 0u;
                            break;
                    }

                    if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                    {
                        for (; loopvar <= loopvar_max_value; loopvar++)
                        {
                            if (f_p_mhc_test_scenario_module_section_data[loopvar].section_size != 0)
                            {
                                break;
                            }
                        }

                        if (loopvar <= loopvar_max_value)
                        {
                            /* Get section header & compare against expected */
                            MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_scenario_module_section_data[loopvar].section_data, &bits_processed, &section_header);

                            if ((section_header.app_id == app_id) && (section_header.module_id == module_id))
                            {
                                p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[loopvar].section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[loopvar].section_size;
                                p_sections[0].status = SFM_API_STATUS_OK;

                                /* Invalidate section length to avoid sending the section again */
                                f_p_mhc_test_scenario_module_section_data[loopvar].section_size = 0u;

                                f_mhc_test_scenario_section_number++;
                            }
                        }
                    }
                    break;

                default:
                    MHC_LOG_INFO(("Table id [0x%08X] not handled", table_id));
            }
            break;

        default:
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
static void MHC_test_scenario_UserRequestHandlerVersionUpdate(SFM_API_REQUEST_HANDLE request_handle,
                                                              MCM_MEDIACONN_HANDLE media_connection_handle,
                                                              SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                              uint32_t *p_total_items,
                                                              MHC_MOCK_SFM_SECTION *p_sections)
{
    MHC_INT_SECTION_HEADER section_header;
    SFM_API_MPEG_CONTROL filter_control;
    uint16_t bits_processed = 0u;
    uint16_t module_id;
    uint16_t app_id;
    uint8_t table_id;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerVersionUpdate");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u: /* AC */
                            if (false == f_mhc_test_scenario_ac_update_sent)
                            {
                                f_mhc_test_scenario_ac_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_scenario_updated_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_updated_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                                p_sections[0].ms_delay       = 100u;

                                f_mhc_test_scenario_section_number = 0u;
                            }
                            break;

                        case 11u: /* Module */
                            /* Send module updates only after AC version update is signalled */
                            if (true == f_mhc_test_scenario_ac_update_sent)
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    /* Get section header & compare against expected */
                                    MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data,
                                                                 &bits_processed,
                                                                 &section_header);

                                    if ((section_header.app_id == app_id) &&
                                        (section_header.module_id == module_id))
                                    {
                                        p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                        p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                        p_sections[0].status         = SFM_API_STATUS_OK;
                                        f_mhc_test_scenario_section_number++;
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
 * @brief SFM mock function for user request with monitor requests enabled.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerModuleIdChange(SFM_API_REQUEST_HANDLE request_handle,
                                                               MCM_MEDIACONN_HANDLE media_connection_handle,
                                                               SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                               uint32_t *p_total_items,
                                                               MHC_MOCK_SFM_SECTION *p_sections)
{
    MHC_INT_SECTION_HEADER section_header;
    SFM_API_MPEG_CONTROL filter_control;
    uint16_t bits_processed = 0u;
    uint16_t module_id;
    uint16_t app_id;
    uint8_t table_id;
    bool    send_module_section = false;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerModuleIdChange");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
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
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (f_mhc_test_scenario_ac_update_sent == false)
                            {
                                p_sections[0].p_section_data = f_p_mhc_test_scenario_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_ac_data->section_size;
                                p_sections[0].status = SFM_API_STATUS_OK;

                                f_mhc_test_scenario_ac_update_sent = true;
                            }
                            break;

                        case 11u:
                        case 12u: /* On AC version update, module id for MODULE_ONE is changed from 11 to 12 */
                        case 13u:
                            if (true == f_mhc_test_scenario_ac_update_sent)
                            {
                                send_module_section = true;
                            }

                            if (true == send_module_section)
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    /* Get section header & compare against expected */
                                    MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data,
                                                                 &bits_processed,
                                                                 &section_header);

                                    if ((section_header.app_id == app_id) && (section_header.module_id == module_id))
                                    {
                                        p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                        p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                        p_sections[0].status = SFM_API_STATUS_OK;

                                        f_mhc_test_scenario_section_number++;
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

        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            /* Once all the module sections are sent, send updated AC. */
                            if (f_mhc_test_scenario_ac_version_update_sent == false)
                            {
                                if ((f_mhc_test_scenario_section_number == f_mhc_test_scenario_max_sections) &&
                                    (f_p_mhc_test_scenario_updated_ac_data->section_size != 0u))
                                {
                                    /* Get section header & compare against expected */
                                    MHC_UTILS_ExtractSectionInfo(&f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                                 &bits_processed,
                                                                 &section_header);

                                    p_sections[0].p_section_data = f_p_mhc_test_scenario_updated_ac_data->section_data;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_updated_ac_data->section_size;
                                    p_sections[0].status = SFM_API_STATUS_OK;

                                    f_p_mhc_test_scenario_updated_ac_data->section_size = 0u;
                                    f_mhc_test_scenario_ac_version_update_sent = true;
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
 * @brief SFM mock function for user request with monitor requests enabled. This function
 * will send all the sections corresponding to given application id irrespective of module id.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerRandomModules(SFM_API_REQUEST_HANDLE request_handle,
                                                              MCM_MEDIACONN_HANDLE media_connection_handle,
                                                              SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                              uint32_t *p_total_items,
                                                              MHC_MOCK_SFM_SECTION *p_sections)
{
    MHC_INT_SECTION_HEADER section_header;
    SFM_API_MPEG_CONTROL   filter_control;
    uint16_t               bits_processed = 0u;
    uint16_t               module_id;
    uint16_t               app_id;
    uint8_t                table_id;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerRandomModules");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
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
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    if (1u == app_id)
                    {
                        switch (module_id)
                        {
                            case 0u:
                            case 11u: /* This is required as we don't have open filter for evolution porting layer */
                                if (false == f_mhc_test_scenario_ac_update_sent)
                                {
                                    f_mhc_test_scenario_ac_update_sent = true;

                                    p_sections[0].p_section_data = f_p_mhc_test_scenario_ac_data->section_data;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_ac_data->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;
                                }
                                else
                                {
                                    if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                    {
                                        MHC_UTILS_ExtractSectionInfo(f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data,
                                                                     &bits_processed,
                                                                     &section_header);

                                        p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                        p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                        p_sections[0].status = SFM_API_STATUS_OK;

                                        f_mhc_test_scenario_section_number++;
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
}

/**
 * @brief SFM mock function for user request with monitor requests enabled. This function
 * will send AC & modules for initial & update requests. Module updates will be sent before
 * AC update & again send module updates once AC is sent.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerAcUpdate(SFM_API_REQUEST_HANDLE request_handle,
                                                         MCM_MEDIACONN_HANDLE media_connection_handle,
                                                         SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                         uint32_t *p_total_items,
                                                         MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;
    uint8_t                *p_section_ptr;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerAcUpdate");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_scenario_ac_update_sent)
                            {
                                f_mhc_test_scenario_ac_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_scenario_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:
                            if (true == f_mhc_test_scenario_ac_update_sent)
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;
                                    f_mhc_test_scenario_section_number++;
                                }
                            }
                            break;

                        case 12u:
                            /* Don't send any sections for module id 12 */
                            *p_total_items = 0u;
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
            break;

        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if ((f_mhc_test_scenario_section_number == f_mhc_test_scenario_max_sections) &&
                                ((false == f_mhc_test_scenario_ac_version_update_sent) &&
                                 (false == f_mhc_test_scenario_resend_module_update)))
                            {
                                f_mhc_test_scenario_ac_version_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_scenario_updated_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_updated_ac_data->section_size;
                                p_sections[0].status = SFM_API_STATUS_OK;

                                /* Reset count for sending module updates */
                                f_mhc_test_scenario_section_number = 0u;
                            }
                            break;

                        case 11u:
                            if ((true == f_mhc_test_scenario_ac_version_update_sent) ||
                                (true == f_mhc_test_scenario_resend_module_update))
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    p_section_ptr = &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data[0];

                                    /* Increment version number field */
                                    if (0x5u == ((p_section_ptr[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] & 0x3E) >> 1u))
                                    {
                                        p_section_ptr[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] += 0x2u;
                                    }

                                    p_sections[0].p_section_data = p_section_ptr;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                    p_sections[0].status = SFM_API_STATUS_OK;

                                    f_mhc_test_scenario_section_number++;
                                }
                                else
                                {
                                    /* Reset the count if */
                                    if (true == f_mhc_test_scenario_resend_module_update)
                                    {
                                        f_mhc_test_scenario_resend_module_update = false;
                                    }
                                }
                            }
                            break;

                        case 12u:
                            /* Don't send any sections for module id 12 */
                            *p_total_items = 0u;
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
 * @brief Send modules with version not matching with AC data. Again send modules with proper
 * module version matching found in AC.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerModuleVerMismatch(SFM_API_REQUEST_HANDLE request_handle,
                                                                  MCM_MEDIACONN_HANDLE media_connection_handle,
                                                                  SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                                  uint32_t *p_total_items,
                                                                  MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;
    uint8_t                 *p_section_data;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerModuleVerMismatch");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 11u:
                            /*
                             * Reset resend_module_update flag to false & section index for sending
                             * proper module version.
                             */
                            if ((f_mhc_test_scenario_section_number == f_mhc_test_scenario_max_sections) &&
                                (true == f_mhc_test_scenario_resend_module_update))
                            {
                                f_mhc_test_scenario_section_number = 0u;
                                f_mhc_test_scenario_resend_module_update = false;
                            }

                            if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                            {
                                p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;

                                if (false == f_mhc_test_scenario_resend_module_update)
                                {
                                    /* Decrement version number for sending proper version number */
                                    p_section_data = &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data[0];
                                    p_section_data[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] -= 0x2u;
                                }
                                f_mhc_test_scenario_section_number++;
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
 * @brief Sends modules (version: 6) streamlined with version not matching AC. Once AC update is sent, re-send
 *        module again with same version (version: 6) matching AC.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerModuleSizeUpdate(SFM_API_REQUEST_HANDLE request_handle,
                                                                 MCM_MEDIACONN_HANDLE media_connection_handle,
                                                                 SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                                 uint32_t *p_total_items,
                                                                 MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerModuleSizeUpdate");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    /* Large timeout value specified while sending SFM_API_STATUS_TIMEOUT notification.
       This is to avoid signalling any timeout while we are expecting proper sections. */
    p_sections[0].ms_delay       = 60000u;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id       = p_filter_params->value[0];

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    if (0u == app_id)
                    {
                        if (false == f_mhc_test_scenario_root_container_sent)
                        {
                            f_mhc_test_scenario_root_container_sent = true;
                            p_sections[0].p_section_data            = f_p_mhc_test_scenario_root_container->section_data;
                            p_sections[0].section_length            = f_p_mhc_test_scenario_root_container->section_size;
                            p_sections[0].status                    = SFM_API_STATUS_OK;
                            p_sections[0].ms_delay                  = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
                        }
                    }
                    else
                    {
                        switch (module_id)
                        {
                            case 0u:
                                if (false == f_mhc_test_scenario_ac_update_sent)
                                {
                                    f_mhc_test_scenario_ac_update_sent = true;
                                    p_sections[0].p_section_data            = f_p_mhc_test_scenario_ac_data->section_data;
                                    p_sections[0].section_length            = f_p_mhc_test_scenario_ac_data->section_size;
                                    p_sections[0].status                    = SFM_API_STATUS_OK;
                                    p_sections[0].ms_delay                  = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
                                }
                                break;

                            case 12u:
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;
                                    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
                                    f_mhc_test_scenario_section_number++;
                                }
                                break;

                            default:
                                break;
                        }
                        break;
                    }

                default:
                    break;
            }
            break;

        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    if (0 != app_id)
                    {
                        switch (module_id)
                        {
                            case 0u:
                                p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;

                                /* Send updated AC after about 10 sections of previous version modules are signalled. */
                                if ((false == f_mhc_test_scenario_ac_version_update_sent) &&
                                    (f_mhc_test_scenario_section_number > 10u))
                                {
                                    f_mhc_test_scenario_ac_version_update_sent = true;
                                    p_sections[0].p_section_data = f_p_mhc_test_scenario_updated_ac_data->section_data;
                                    p_sections[0].section_length = f_p_mhc_test_scenario_updated_ac_data->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;
                                    f_p_mhc_test_scenario_updated_ac_data->section_size = 0u;
                                }
                                break;

                            default:
                                break;
                        }
                    }
                    break;
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Send modules with version not matching with AC data. Again send modules with proper
 * module version matching found in AC.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerMonitorByAc(SFM_API_REQUEST_HANDLE request_handle,
                                                            MCM_MEDIACONN_HANDLE media_connection_handle,
                                                            SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                            uint32_t *p_total_items,
                                                            MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    MHC_MOCK_SECTION_DATA   *p_mock_section = NULL;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;
    uint8_t                 *p_section_data;
    uint8_t                 version_monitored;
    uint8_t                 module_version;
    uint8_t                 version_to_set;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerMonitorByAc");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
    p_sections[0].p_section_data = NULL;
    p_sections[0].section_length = 0u;
    p_sections[0].status         = SFM_API_STATUS_TIMEOUT;
    *p_total_items               = 1u;

    filter_control    = p_filter_params->control & SFM_API_MPEG_CONTROL_VERSION_MASK;
    table_id          = p_filter_params->value[0];
    version_monitored = ((p_filter_params->value[3] >> 1u) & 0X1Fu);

    /* Get table id extension 1 & 2 from filter request */
    module_id = (p_filter_params->value[1] << 8) | (p_filter_params->value[2]);
    app_id = (p_filter_params->value[6]);

    switch (filter_control)
    {
        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NONE:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_scenario_ac_update_sent)
                            {
                                f_mhc_test_scenario_ac_update_sent = true;

                                p_sections[0].p_section_data = f_p_mhc_test_scenario_ac_data->section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_ac_data->section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                            }
                            break;

                        case 11u:
                            if (true == f_mhc_test_scenario_ac_update_sent)
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    p_mock_section = &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number];
                                    p_sections[0].p_section_data = p_mock_section->section_data;
                                    p_sections[0].section_length = p_mock_section->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;

                                    f_mhc_test_scenario_section_number++;
                                }
                            }
                            break;
                    }
                    break;

                default:
                    break;
            }
            break;

        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            if (false == f_mhc_test_scenario_ac_version_update_sent)
                            {
                                if (MHC_TEST_SCENARIO_DEFAULT_AC_VERSION == version_monitored)
                                {
                                    p_mock_section = f_p_mhc_test_scenario_updated_ac_data;
                                }
                                else
                                {
                                    p_mock_section = f_p_mhc_test_scenario_ac_data;
                                }

                                if (NULL != p_mock_section)
                                {
                                    p_sections[0].p_section_data = p_mock_section->section_data;
                                    p_sections[0].section_length = p_mock_section->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;

                                    f_mhc_test_scenario_ac_version_update_sent = true;

                                    f_mhc_test_scenario_section_number = 0u;
                                }
                            }
                            break;

                        case 11u:
                            if (true == f_mhc_test_scenario_ac_version_update_sent)
                            {
                                if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                {
                                    p_mock_section               = &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number];
                                    p_sections[0].p_section_data = p_mock_section->section_data;
                                    p_sections[0].section_length = p_mock_section->section_size;
                                    p_sections[0].status         = SFM_API_STATUS_OK;

                                    p_section_data = p_mock_section->section_data;

                                    /* Invalidate version field */
                                    MHC_RESET_FLAG(p_section_data[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET], 0x3Eu);

                                    module_version = MHC_TEST_SCENARIO_GET_VERSION_NUMBER(p_mock_section->section_data);

                                    /*
                                     * Check which version to be set for sections
                                     * based on currently monitored version.
                                     */
                                    if ((module_version == version_monitored) &&
                                        (MHC_TEST_SCENARIO_DEFAULT_MODULE_VERSION == version_monitored))
                                    {
                                        version_to_set = MHC_TEST_SCENARIO_UPDATED_MODULE_VERSION;
                                    }
                                    else
                                    {
                                        version_to_set = MHC_TEST_SCENARIO_DEFAULT_MODULE_VERSION;
                                    }

                                    MHC_SET_FLAG((p_section_data[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET]),
                                                 (version_to_set << 1u));

                                    f_mhc_test_scenario_section_number++;
                                }
                            }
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

/**
 * @brief Send module sections more than standard number of sections (256).
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerMoreSections(SFM_API_REQUEST_HANDLE request_handle,
                                                             MCM_MEDIACONN_HANDLE media_connection_handle,
                                                             SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                             uint32_t *p_total_items,
                                                             MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerMoreSections");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_LARGE_SEC_DEFAULT_TIMEOUT;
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
            if (0u == app_id)
            {
                if (false == f_mhc_test_scenario_root_container_sent)
                {
                    f_mhc_test_scenario_root_container_sent = true;
                    p_sections[0].p_section_data            = f_p_mhc_test_scenario_root_container->section_data;
                    p_sections[0].section_length            = f_p_mhc_test_scenario_root_container->section_size;
                    p_sections[0].status                    = SFM_API_STATUS_OK;
                }
            }
            else
            {
                switch (module_id)
                {
                    case 0u:
                        if ((true == f_mhc_test_scenario_root_container_sent) &&
                            (false == f_mhc_test_scenario_ac_update_sent))
                        {
                            f_mhc_test_scenario_ac_update_sent = true;
                            p_sections[0].p_section_data       = f_p_mhc_test_scenario_ac_data->section_data;
                            p_sections[0].section_length       = f_p_mhc_test_scenario_ac_data->section_size;
                            p_sections[0].status               = SFM_API_STATUS_OK;
                        }
                        break;

                    case 11u:
                        if (true == f_mhc_test_scenario_ac_update_sent)
                        {
                            if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                            {
                                p_sections[0].p_section_data = f_p_mhc_test_scenario_min_section_data[f_mhc_test_scenario_section_number].section_data;
                                p_sections[0].section_length = f_p_mhc_test_scenario_min_section_data[f_mhc_test_scenario_section_number].section_size;
                                p_sections[0].status         = SFM_API_STATUS_OK;
                                f_mhc_test_scenario_section_number++;
                            }
                        }
                        break;
                }
            }
            break;

        default:
            break;
    }
    MHC_LOG_FN_EXITV();
}

/**
 * @brief SFM user request handler to send module updates before AC is sent.
 * This function will send 1 module section from version 5 & 6 before AC update
 * is sent. MHC should wait until AC update is acquired before processing latest
 * version (6) sections.
 *
 * @param[in]      request_handle            Handle of request
 * @param[in]      media_connection_handle   Media connection handle.
 * @param[in]      p_filter_params           Input filter parameters for filtering sections.
 * @param[out]     p_total_items             Total sections returned for the SFM request.
 * @param[out]     p_sections                sections returned for the request.
 */
static void MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc(SFM_API_REQUEST_HANDLE request_handle,
                                                                     MCM_MEDIACONN_HANDLE media_connection_handle,
                                                                     SFM_API_MPEG_UserDefinedSectionFilter *p_filter_params,
                                                                     uint32_t *p_total_items,
                                                                     MHC_MOCK_SFM_SECTION *p_sections)
{
    SFM_API_MPEG_CONTROL    filter_control;
    uint16_t                module_id;
    uint16_t                app_id;
    uint8_t                 table_id;

    MHC_LOG_FN_ENTRY("MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc");

    MHC_TEST_UNREFERENCED_PARAMETER(request_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(media_connection_handle);
    MHC_TEST_UNREFERENCED_PARAMETER(p_filter_params);

    p_sections[0].ms_delay       = MHC_TEST_SCENARIO_DEFAULT_SECTION_TIMEOUT;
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
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 11u:
                            if (false == f_mhc_test_scenario_ver_5_sent)
                            {
                                f_mhc_test_scenario_ver_5_sent = true;

                                p_sections[0].p_section_data   = f_p_mhc_test_scenario_module_section_data[0].section_data;
                                p_sections[0].section_length   = f_p_mhc_test_scenario_module_section_data[0].section_size;
                                p_sections[0].status           = SFM_API_STATUS_OK;

                                /*
                                 * Currently the sections generated are with version 6.
                                 * Decrement the version field to send version 5 module section.
                                 */
                                p_sections[0].p_section_data[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] -= 0x2u;
                            }
                            else
                            {
                                /* Send 1 section from version 6 before AC is sent */
                                if (false == f_mhc_test_scenario_ver_6_sent)
                                {
                                    f_mhc_test_scenario_ver_6_sent = true;
                                    p_sections[0].p_section_data   = f_p_mhc_test_scenario_module_section_data[0].section_data;
                                    p_sections[0].section_length   = f_p_mhc_test_scenario_module_section_data[0].section_size;
                                    p_sections[0].status           = SFM_API_STATUS_OK;
                                    p_sections[0].ms_delay         = 500u;

                                    /* Update the version back to 6 */
                                    p_sections[0].p_section_data[MHC_TEST_SCENARIO_VERSION_NUMBER_OFFSET] += 0x2u;
                                }
                                else
                                {
                                    /* Send sections only when AC is sent */
                                    if (true == f_mhc_test_scenario_ac_update_sent)
                                    {
                                        if (f_mhc_test_scenario_section_number < f_mhc_test_scenario_max_sections)
                                        {
                                            p_sections[0].p_section_data = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_data;
                                            p_sections[0].section_length = f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_section_number].section_size;
                                            p_sections[0].status         = SFM_API_STATUS_OK;

                                            f_mhc_test_scenario_section_number++;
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

        case SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG:
            switch (table_id)
            {
                case MHC_TABLE_ID:
                    switch (module_id)
                    {
                        case 0u:
                            /* Send AC only after sending 1 module section from version 5 & 6. */
                            if ((false == f_mhc_test_scenario_ac_update_sent) &&
                                (true == f_mhc_test_scenario_ver_5_sent) &&
                                (true == f_mhc_test_scenario_ver_6_sent))
                            {
                                f_mhc_test_scenario_ac_update_sent = true;
                                p_sections[0].p_section_data       = f_p_mhc_test_scenario_ac_data->section_data;
                                p_sections[0].section_length       = f_p_mhc_test_scenario_ac_data->section_size;
                                p_sections[0].status               = SFM_API_STATUS_OK;
                                p_sections[0].ms_delay             = 100u;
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
 * @brief Helper function to create updated AC & module section data.
 *
 * @param[in]   AC_Ver_Change_flag      Flag to indicate AC version to be changed.
 * @param[in]   Mod_Id_Change_flag      Flag to indicate module version to be changed.
 * @param[in]   application_id          Module application id.
 * @param[in]   module_id               Module id.
 * @param[in]   section_byte            Module section byte data.
 * @param[in]   version_number          Module version number.
 * @param[in]   last_section_number     Last section number.
 * @param[in]   section_block_size      Section size.
 * @param[in]   last_section_size       Last section size.
 * @param[out]  p_max_sections          Maximum sections created.
 */
static void TEST_mhc_test_scenario_CreateUpdatedSections(bool     AC_Ver_Change_flag,
                                                         bool     Mod_ID_Change_flag,
                                                         uint16_t application_id,
                                                         uint16_t module_id,
                                                         uint8_t section_byte,
                                                         uint8_t version_number,
                                                         uint32_t last_section_number,
                                                         uint16_t section_block_size,
                                                         uint16_t last_section_size,
                                                         uint32_t *p_max_sections)
{
    f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

    MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                 Mod_ID_Change_flag,
                                                 0u, /* Last section number */
                                                 NULL,
                                                 &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                 &f_p_mhc_test_scenario_updated_ac_data->section_size);

    MHC_MOCK_MODULE_CreateSectionData(application_id,
                                      module_id,
                                      section_byte,
                                      NULL,
                                      version_number,
                                      last_section_number,
                                      section_block_size,
                                      last_section_size,
                                      true,
                                      true,
                                      true,
                                      &f_p_mhc_test_scenario_module_section_data[0],
                                      p_max_sections);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 20, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_AC_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    MHC_API_HANDLE session_handle;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_AC_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 21, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_AC_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_AC_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 22, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 23, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Open_Module_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 24, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Suspend_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 25, Testcase 1
 * -----------------------------------------------------------------------
 */

/* SESSION SUSPEND -> DELAY -> SET MC -> DELAY -> RESUME */

void Test_MHC_Resume_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Resume_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        return_status = MHC_API_SESSION_AssignConnection(session_handle, 1);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 1
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> ENABLE AC MONITERING ->
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 */
void Test_MHC_Monitor_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    bool          AC_Ver_Change_flag;
    bool          Mod_ID_Change_flag;
    uint32_t      max_sections;
    USHORT        timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Monitor_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections   = max_sections;
        f_mhc_test_scenario_ac_update_sent = false;
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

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

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 2
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> ENABLE MONITERING for "ONCE" ->
 *                  DELAY -> CHECK for MONITERING enabled
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 */

void Test_MHC_MonitorOnce_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_MonitorOnce_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections = max_sections;
        f_mhc_test_scenario_ac_update_sent = false;
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ONCE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS);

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

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 3
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> ENABLE MONITERING ->
 *                  DELAY -> CHECK for MONITERING enabled
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 *      DELAY -> DISABLE MONITERING ->
 *                  DELAY -> CHECK for MONITERING disabled
 */

void Test_MHC_MonitorEnableDisable_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    DIAG_DECLARE_FUNCTION("Test_MHC_MonitorEnableDisable_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections = max_sections;
        f_mhc_test_scenario_ac_update_sent = false;
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ENABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_DISABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 4
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> ENABLE MONITERING ->
 *                  DELAY -> CHECK for MONITERING enabled
 *      DELAY -> SUSPEND SESSION ->
 *                  DELAY -> CHECK for SESSION_SUSPEND_REQUEST
 *      DELAY -> RESUME SESSION ->
 *                  DELAY -> CHECK for SESSION_RESUME_REQUEST
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 */

void Test_MHC_MonitorEnableWithMcChange_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    MHC_API_HANDLE session_handle;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_MonitorEnableWithMcChange_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Set to invalid so that no sections are sent through SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections = 0u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        /* Create sections & enable section transmission */
        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ENABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        /* Get the session handle */
        MHC_Get_Session_Handle(&session_handle);

        /* Suspend the media conenction */
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        /* resume the media connection */
        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections   = max_sections;
        f_mhc_test_scenario_ac_update_sent = false;
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 5
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> enable MONITERING for "ONCE" ->
 *                  Check for MONITERING_ONCE enabled
 *      Disable MONITERING ->
 *                  Check for MONITERING_DISABLE_STATUS
 */

void Test_MHC_MonitorOnce_OnceDisable(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_MonitorOnce_OnceDisable");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ONCE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_DISABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 6
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE -> enable MONITERING for "ONCE" ->
 *                  Check for MONITERING_ONCE enabled
 *      Delete module ->
 *                  Check for module delete status
 *      Enable monitoring for the deleted module ->
 *                  Check for error code "INVALID MODULE HANDLE"
 */

void Test_Monitor_OnceAgianWithInvalidModule(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_Monitor_OnceAgianWithInvalidModule");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ENABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        return_status = MHC_API_MODULE_DeleteModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ONCE,
                                                       NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 7
 * -----------------------------------------------------------------------
 */

/*
 * OPEN MODULE AC -> ENABLE MONITERING ->
 *                  DELAY -> CHECK for MONITERING enabled
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 *      Open version updated module
 *                  DELAY -> CHECK for MODULE_OPENED
 */
void Test_Monitor_OnceOpenData(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_Monitor_OnceOpenData");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_ac_update_sent = false;

        /* Create sections & enable section transmission */
        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u,
                                                     &max_sections); /* Last section size */
        f_mhc_test_scenario_max_sections = max_sections;
        timeout                          = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ENABLE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        MHC_Get_Session_Handle(&session_handle);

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

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 26, Testcase 8
 * -----------------------------------------------------------------------
 */
/*
 * Open module AC -> Open module "MODULE_ONE" >
 *      Enable MONITERING ONCE for "MODULE_ONE"
 *                  DELAY -> CHECK for MONITERING enabled
 *
 *      DELAY -> SUSPEND SESSION ->
 *                  DELAY -> CHECK for SESSION_SUSPEND_REQUEST
 *
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> [check for any event;]
 *                  it is expected that MHC to not receive this update.
 *      DELAY -> RESUME SESSION ->
 *                  DELAY -> CHECK for SESSION_RESUME_REQUEST
 *
 *      DELAY -> SEND VERSION UPDATED AC ->
 *                  DELAY -> CHECK for SESSION_AC_VERSION_CHANGED
 *
 *      DELAY -> SEND VERSION UPDATED MODULE ->
 *                  DELAY -> CHECK for MODULE_VERSION_CHANGED
 *
 *      Open version updated module
 *                  DELAY -> CHECK for MODULE_OPENED
 */

void Test_MHC_MonitorOnceWithMcChange_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_received;
    MHC_API_HANDLE session_handle;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_MonitorOnceWithMcChange_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections for AC with version update */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_ac_update_sent = false;

        /* Create sections & enable section transmission */
        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        f_mhc_test_scenario_max_sections = max_sections;
        timeout                          = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModuleEx(module_handle,
                                                       MHC_API_MODULE_MONITOR_ONCE,
                                                       NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS);

        /* Get the session handle */
        MHC_Get_Session_Handle(&session_handle);

        /* suspend the media conenction */
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        /* resume the session */
        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections = max_sections;
        f_mhc_test_scenario_ac_update_sent = false;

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

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 27, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_Cancel_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_EVENT event_status;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Cancel_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_status = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                              "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_status, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 28, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Session_SC_Info_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    UBYTE sc_count;
    MHC_API_SC_INFO sc_info;
    UBYTE sc_buffer[100];
    USHORT actual_sc_length;
    USHORT object_length;
    UBYTE new_sc_buffer[100];
    USHORT new_object_length;
    USHORT module_count;
    USHORT total_sc_count;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_SC_Info_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_SC_GetCount(session_handle, MHC_API_SC_TYPE_BINARY_REPOSITORY, &sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(1, sc_count);

        return_status = MHC_API_SC_GetInfo(session_handle, MHC_API_SC_TYPE_BINARY_REPOSITORY, 1, &sc_info, &total_sc_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(1, total_sc_count);

        return_status = MHC_API_SC_GetDataById(session_handle, sc_info.id, sc_info.length, &sc_buffer[0], &actual_sc_length);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(71, actual_sc_length);

        return_status = MHC_API_SC_GetDataByType(session_handle, sc_info.type, 20, sc_buffer, &actual_sc_length);
        MHC_ASSERT_EQUAL(MHC_API_STATUS_BUFFER_INSUFFICIENT, return_status);

        return_status = MHC_API_SC_GetDataByType(session_handle, sc_info.type, sc_info.length, sc_buffer, &actual_sc_length);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(71, actual_sc_length);

        return_status = MHC_API_ACBR_GetObjectLength(session_handle, 0, MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM, &object_length);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(11, object_length);

        return_status = MHC_API_ACBR_GetObjectData(session_handle, 0, MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM, 6, new_sc_buffer, &new_object_length);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(11, new_object_length);

        return_status = MHC_API_ACNM_GetModuleCount(session_handle, &module_count);
        MHC_CUNIT_CHECK_ASSERT(return_status);
        MHC_ASSERT_EQUAL(3, module_count);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 1
 * -----------------------------------------------------------------------
 */

/*
 * Open module AC -> Open module "MODULE_ONE" >
 *      Suspend session->
 *                  DELAY -> CHECK for SESSION_SUSPEND_REQUEST
 *      Open module "MODULE_ONE" again
 *                  DELAY -> [check for any event;]
 *      Assign MC -> RESUME SESSION ->
 *                  DELAY -> CHECK for SESSION_RESUME_REQUEST
 *      Delete module -> Destroy session & client
 */

void Test_MHC_Module_Suspend_OpenModule_Resume_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_OpenModule_Resume_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        /* open existing module */
        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_AssignConnection(session_handle, 1);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Suspend_OpenMultipleModule_Resume_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE module_handle_second;
    MHC_API_HANDLE module_handle_third;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;
    USHORT              timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_OpenMultipleModule_Resume_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        MHC_Get_Session_Handle(&session_handle);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        f_mhc_test_scenario_mod_12_init_count = 0u;

        /* Create section data for module id 12 from index 5 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          12u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          4u,
                                          512u,
                                          100u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &f_mhc_test_scenario_mod_12_max_count);

        f_mhc_test_scenario_mod_12_max_count += f_mhc_test_scenario_mod_12_init_count;

        f_mhc_test_scenario_mod_13_init_count = f_mhc_test_scenario_mod_12_max_count;

        /* Create section data for module id 13 from index 10 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          13u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          4u,
                                          512u,
                                          100u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_mod_13_init_count],
                                          &f_mhc_test_scenario_mod_13_max_count);

        f_mhc_test_scenario_mod_13_max_count += f_mhc_test_scenario_mod_13_init_count;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandler);

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections   = (f_mhc_test_scenario_mod_12_max_count + f_mhc_test_scenario_mod_13_max_count);
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        /* 3 New request to acquire modules */
        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle_second,
                                                      (uint8_t *)"MODULE_TWO",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle_third,
                                                      (uint8_t *)"MODULE_THREE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* Wait for open requests to release semaphore twice for 2 module open requests */
        return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandler);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Suspend_Close_Delete_Resume_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_Close_Delete_Resume_Scenario");

    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status)

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Suspend_Monitor_Resume_Scenario()
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;
    bool     AC_Ver_Change_flag;
    bool     Mod_ID_Change_flag;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_Monitor_Resume_Scenario");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        /* Set valid values for sending sections from SFM user request handler */
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_ac_update_sent = false;

        /* Create sections & enable section transmission */
        TEST_mhc_test_scenario_CreateUpdatedSections(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     1u, /* Application ID */
                                                     11u, /* Module ID */
                                                     0xA5u, /* Section byte */
                                                     6u, /* Version number */
                                                     4u, /* Last section number */
                                                     2048u, /* Section block size */
                                                     100u, /* Last section size */
                                                     &max_sections);

        f_mhc_test_scenario_max_sections = max_sections;
        timeout                          = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(3000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        /* Restart sending AC & modules */
        f_mhc_test_scenario_ac_update_sent = false;
        f_mhc_test_scenario_section_number = 0u;

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(3000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 5
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Suspend_Enable_Disable_Resume_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_Enable_Disable_Resume_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        return_status = MHC_API_MODULE_MonitorModule(module_handle, true, NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     true,
                                                     NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_MODULE_ALREADY_MONITORED);

        return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                     false,
                                                     NULL);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 29, Testcase 6
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Suspend_Delete_Open_Resume_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Suspend_Delete_Open_Resume_Scenario");
    do {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 47, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_ModuleID_Change_Scenario(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle = 0;
    uint32_t max_sections;
    USHORT timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_ModuleID_Change_Scenario");

    do {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_moduleID_Change_Scenario"));
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                              &f_p_mhc_test_scenario_module_section_data);
            if (NULL == f_p_mhc_test_scenario_module_section_data)
            {
                CU_FAIL("Failed to get module buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_scenario_ac_data);
            if (NULL == f_p_mhc_test_scenario_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                              &f_p_mhc_test_scenario_updated_ac_data);
            if (NULL == f_p_mhc_test_scenario_updated_ac_data)
            {
                CU_FAIL("Failed to get AC update buffer");
                break;
            }

            /* Create AC */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u, /* Last section number */
                                                         NULL,
                                                         &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_ac_data->section_size);

            /* Create updated AC */
            AC_Ver_Change_flag = true;
            Mod_ID_Change_flag = true;

            f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u, /* Last section number */
                                                         NULL,
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_size);

            MHC_MOCK_MODULE_CreateSectionData(1u,
                                              11u,
                                              0xA5u,
                                              NULL,
                                              5u,
                                              2u,
                                              1024u,
                                              500u,
                                              true,
                                              true,
                                              true,
                                              &f_p_mhc_test_scenario_module_section_data[0],
                                              &max_sections);

            f_mhc_test_scenario_section_number = 0u;
            f_mhc_test_scenario_max_sections = max_sections;
            f_mhc_test_scenario_ac_update_sent = false;
            f_mhc_test_scenario_ac_version_update_sent = false;
            timeout                                    = (max_sections * 1000u);

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleIdChange);

            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;

            session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data = 0;

            return_status = MHC_API_SESSION_CreateSession(client_handle, &session_handle, &session_info);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            if (MHC_API_STATUS_OK == return_status) {
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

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

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                               "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);

            }
            else
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_moduleID_Change_Scenario MHC_API_SESSION_CreateSession failed"));
            }

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                           f_p_mhc_test_scenario_updated_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_scenario_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                           f_p_mhc_test_scenario_module_section_data);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleIdChange);
        }
        else
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_moduleID_Change_Scenario MHC_API_CLIENT_CreateClient failed"));
            return_status = MHC_API_STATUS_NOT_OK;
        }
        MHC_TEST_LOG_TRACE(("End of fun:-Test_MHC_moduleID_Change_Scenario retval= %X",return_status));
    } while (false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 47, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_ModuleID_Change_Scenario_With_Monitoring(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle = 0;
    uint32_t       max_sections_mod_id_11;
    uint32_t       max_sections_mod_id_12;
    USHORT         timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_ModuleID_Change_Scenario_With_Monitoring");

    do
    {
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u, /* Last section number */
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        /* Create updated AC with module id change from 11 to 12 for MODULE_ONE */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = true;

        f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u, /* Last section number */
                                                     NULL,
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_size);

        /* Store module sections for module id 11 from index 0 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections_mod_id_11);

        /* Store updated module sections for module id 12 from index 5 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          12u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[max_sections_mod_id_11],
                                          &max_sections_mod_id_12);

        f_mhc_test_scenario_section_number         = 0u;
        f_mhc_test_scenario_max_sections           = max_sections_mod_id_11;
        f_mhc_test_scenario_ac_update_sent         = false;
        f_mhc_test_scenario_ac_version_update_sent = false;
        timeout                                    = (f_mhc_test_scenario_max_sections * 1000u);

        /* Last index for module id 12 */
        max_sections_mod_id_12                     += max_sections_mod_id_11;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleIdChange);

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_moduleID_Change_Scenario MHC_API_CLIENT_CreateClient success"));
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

            return_status = MHC_API_SESSION_CreateSession(client_handle, &session_handle, &session_info);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_moduleID_Change_Scenario MHC_API_SESSION_CreateSession Sucess"));
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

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

                return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                             true,
                                                             NULL);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                        "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                /* Update section number to send sections for module id 12 */
                f_mhc_test_scenario_section_number = max_sections_mod_id_11;
                f_mhc_test_scenario_max_sections   = max_sections_mod_id_12;

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                        "MHC_API_EVENT_MODULE_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

                return_status = MHC_Delete_Module(module_handle);
                MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

                return_status = MHC_Client_Session_Cleanup();
                MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
            }
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleIdChange);
    } while (false);

    MHC_LOG_FN_EXITV();
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 49, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Suspend_over_resume(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle = 0, module_handle1 = 0, module_handle2 = 0;
    USHORT         timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Suspend_over_resume");

    do
    {
        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag, Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        f_mhc_test_scenario_mod_11_init_count = 0u;

        /* Create section data for module id 11 from index 0 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          2u,
                                          1024U,
                                          500u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &f_mhc_test_scenario_mod_11_max_count);

        f_mhc_test_scenario_mod_12_init_count = f_mhc_test_scenario_mod_11_max_count;

        /* Create section data for module id 12 from index 5 */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          12u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          true,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_mod_11_max_count],
                                          &f_mhc_test_scenario_mod_12_max_count);

        f_mhc_test_scenario_mod_12_max_count += f_mhc_test_scenario_mod_12_init_count;

        f_mhc_test_scenario_mod_13_init_count = f_mhc_test_scenario_mod_12_max_count;

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          13u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          false,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_mod_12_max_count],
                                          &f_mhc_test_scenario_mod_13_max_count);

        f_mhc_test_scenario_mod_13_max_count += f_mhc_test_scenario_mod_13_init_count;

        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_ac_update_sent = false;
        f_mhc_test_scenario_max_sections   = (f_mhc_test_scenario_mod_11_max_count +
                                              f_mhc_test_scenario_mod_12_max_count +
                                              f_mhc_test_scenario_mod_13_max_count);
        timeout                            = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandler);

        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_TEST_LOG_TRACE(("In fun Test_MHC_Suspend_over_resume MHC_API_CLIENT_CreateClient success"));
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

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_TEST_LOG_TRACE(("In fun Test_MHC_Suspend_over_resume MHC_API_SESSION_CreateSession Sucess"));
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle,
                                                              (uint8_t *)"MODULE_ONE",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle1,
                                                              (uint8_t *)"MODULE_TWO",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM, "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle2,
                                                              (uint8_t *)"MODULE_THREE",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Wait for 3 semaphore unlocks due to module open callback */
                return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_TEST_COMMON_INTERFACE_LockModuleEventSem(timeout);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Suspend session */
                return_status = MHC_API_SESSION_SuspendSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                               "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

                MHC_MOCK_MC_SendUpdate(1u, 1u, 2u);
                MHC_MOCK_MC_SendUpdate(2u, 1u, 1u);

                return_status = MHC_API_SESSION_AssignConnection(session_handle, 2u);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Give some time to MHC to process  request */
                OSTimeDly(10);

                return_status = MHC_API_SESSION_ResumeSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                               "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);;

                /* Suspend session */
                return_status = MHC_API_SESSION_SuspendSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                               "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);;

                return_status = MHC_Delete_Module(module_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_Delete_Module(module_handle1);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_Delete_Module(module_handle2);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
        }

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandler);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 52, Testcase 1
 * -----------------------------------------------------------------------
 */

void Test_MHC_Set_MC_And_Appl_ID_SessionProperty(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT event_received;
    MHC_API_SESSION_PROPERTY_INFO property_info;

    MHC_LOG_FN_ENTRY("Test_MHC_Set_MC_And_Appl_ID_SessionProperty");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(false);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Suspend session */
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        property_info.media_connection = 2;
        return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                    MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION,
                                                    &property_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);

}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 52, Testcase 2
 * -----------------------------------------------------------------------
 */

void Test_MHC_Set_Reset_OpenFilter_Flag_SessionProperty(void)
{
    MHC_API_HANDLE                session_handle;
    MHC_API_SESSION_PROPERTY_INFO property_info;
    MHC_API_STATUS                return_status;
    MHC_API_EVENT                 event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Set_Reset_OpenFilter_Flag_SessionProperty");
    do
    {
        return_status = MHC_Client_Session_With_ACflag(false);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Suspend session */
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);;

        property_info.open_filter_flag = true;
        return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                    MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG,
                                                    &property_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* Suspend session */
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);;

        property_info.open_filter_flag = false;
        return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                    MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG,
                                                    &property_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 52, Testcase 3
 * -----------------------------------------------------------------------
 */

void Test_MHC_SessionProperty_FailureCases(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_PROPERTY_INFO property_info;

    MHC_LOG_FN_ENTRY("Test_MHC_SessionProperty_FailureCases");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(false);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        /* Invalid Session handle */
        property_info.media_connection = 2;
        return_status = MHC_API_SESSION_SetProperty(0u,
                                                    MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION,
                                                    &property_info);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);

        /* Inproper Session handle */
        property_info.media_connection = 2;
        return_status = MHC_API_SESSION_SetProperty(10,/* Invalid Session Handle */
                                                    MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION,
                                                    &property_info);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);

        /* Session handle Valid but not suspended before setting Session Property */
        property_info.media_connection = 2;
        return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                    MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION,
                                                    &property_info);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_STATE);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);

}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 53, Testcase 1
 * -----------------------------------------------------------------------
 */

void Test_MHC_Software_filtering_Normal(void)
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
    MHC_API_HANDLE              module_handle1 = 0;
    MHC_API_HANDLE              module_handle2 = 0;

    DIAG_DECLARE_FUNCTION("Test_MHC_Software_filtering_Normal");

    do
    {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_Software_filtering_Normal"));

        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            session_info.app_id = MHC_APPLICATION_ID;
            session_info.app_pid = MHC_APPLICATION_PID;
            session_info.max_open_files = MHC_MAX_OPEN_FILES;
            session_info.media_connection = media_conn;
            session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.flags |= MHC_API_SESSION_FLAG_OPEN_FILTER;
            session_info.extra_data = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data = 0;

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                              &f_p_mhc_test_scenario_root_container);

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                              &f_p_mhc_test_scenario_module_section_data);
            if (NULL == f_p_mhc_test_scenario_module_section_data)
            {
                CU_FAIL("Failed to get module buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_scenario_ac_data);
            if (NULL == f_p_mhc_test_scenario_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            f_p_mhc_test_scenario_root_container->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                             0x1u,
                                             0x12u,
                                             &f_p_mhc_test_scenario_root_container->section_data[0],
                                             &f_p_mhc_test_scenario_root_container->section_size);

            /* Now pump the MHC sections */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_ac_data->section_size);

            MHC_MOCK_MODULE_CreateOpenFilterSections(1u,
                                                     0xA5u,
                                                     5u,
                                                     2u,
                                                     1024u,
                                                     500u,
                                                     &f_p_mhc_test_scenario_module_section_data[0],
                                                     MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY);

            f_mhc_test_scenario_ac_update_sent = false;
            f_mhc_test_scenario_section_number = 0u;
            f_mhc_test_scenario_max_sections   = MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerRandomModules);

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle1,
                                                              (uint8_t *)"MODULE_ONE",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle2,
                                                              (uint8_t *)"MODULE_TWO",
                                                              MHC_API_MODULE_STORAGE_TYPE_BFS,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* In case of file open failed, check for feature not supported failure. */
                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(10000u,
                                                                        "MHC_API_EVENT_MODULE_OPENED");
                if (MHC_API_EVENT_MODULE_OPENED != event_received)
                {
                    MHC_LOG_ERROR(("BFS storage type not supported"));
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
                }
                else
                {
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);
                }

                /* In case of file open failed, check for feature not supported failure. */
                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(10000u,
                                                                        "MHC_API_EVENT_MODULE_OPENED");
                if (MHC_API_EVENT_MODULE_OPENED != event_received)
                {
                    MHC_LOG_ERROR(("BFS storage type not supported"));
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
                }
                else
                {
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);
                }

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_scenario_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                           f_p_mhc_test_scenario_module_section_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                           f_p_mhc_test_scenario_root_container);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerRandomModules);
        }
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 53, Testcase 2
 * -----------------------------------------------------------------------
 */

void Test_MHC_Software_filtering_SetProperty(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle1 = 0;
    MHC_API_HANDLE module_handle2 = 0;
    MHC_API_SESSION_PROPERTY_INFO property_info;

    MHC_LOG_FN_ENTRY("Test_MHC_Software_filtering_SetProperty");

    do
    {
        MHC_TEST_LOG_TRACE(("In function Test_MHC_Software_filtering_Senario"));
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;
        return_status        = MHC_API_CLIENT_CreateClient(&client_info,
                                                           &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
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

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                              &f_p_mhc_test_scenario_module_section_data);
            if (NULL == f_p_mhc_test_scenario_module_section_data)
            {
                CU_FAIL("Failed to get module buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_scenario_ac_data);
            if (NULL == f_p_mhc_test_scenario_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_ac_data->section_size);

            MHC_MOCK_MODULE_CreateOpenFilterSections(1u,
                                                     0xA5u,
                                                     5u,
                                                     2u,
                                                     1024u,
                                                     500u,
                                                     &f_p_mhc_test_scenario_module_section_data[0],
                                                     MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY);

            f_mhc_test_scenario_ac_update_sent = false;
            f_mhc_test_scenario_section_number = 0u;
            f_mhc_test_scenario_max_sections   = MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY;

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerRandomModules);

            return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                          &session_handle,
                                                          &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle1,
                                                              (uint8_t *)"MODULE_ONE",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle2,
                                                              (uint8_t *)"MODULE_TWO",
                                                              MHC_API_MODULE_STORAGE_TYPE_BFS,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Suspend session */
                return_status = MHC_API_SESSION_SuspendSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                               "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);;

                property_info.open_filter_flag = true;
                return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                            MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG,
                                                            &property_info);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Reset section numbers for resending the section data */
                f_mhc_test_scenario_section_number = 0u;
                f_mhc_test_scenario_max_sections   = MHC_TEST_SCENARIO_MAX_SECTION_DATA_ARRAY;

                return_status = MHC_API_SESSION_ResumeSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                               "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(10000u,
                                                                        "MHC_API_EVENT_MODULE_OPENED");
                if (MHC_API_EVENT_MODULE_OPENED != event_received)
                {
                    MHC_LOG_ERROR(("BFS storage type not supported"));
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
                }
                else
                {
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);
                }

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(10000u,
                                                                        "MHC_API_EVENT_MODULE_OPENED");
                if (MHC_API_EVENT_MODULE_OPENED != event_received)
                {
                    MHC_LOG_ERROR(("BFS storage type not supported"));
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_ACQUISITION_FAILED);
                }
                else
                {
                    MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);
                }

                /* Suspend session */
                return_status = MHC_API_SESSION_SuspendSession(session_handle);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                               "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);;

                property_info.open_filter_flag = false;
                return_status = MHC_API_SESSION_SetProperty(session_handle,
                                                            MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG,
                                                            &property_info);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_scenario_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                           f_p_mhc_test_scenario_module_section_data);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerRandomModules);
        }
    } while (false);

}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 54, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Update_Monitoring_AC_Acq_First(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle_1;
    MHC_API_HANDLE module_handle_2;
    uint32_t       max_sections;
    USHORT         timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Update_Monitoring_AC_Acq_First");

    do
    {
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                              &f_p_mhc_test_scenario_module_section_data);
            if (NULL == f_p_mhc_test_scenario_module_section_data)
            {
                CU_FAIL("Failed to get module buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_scenario_ac_data);
            if (NULL == f_p_mhc_test_scenario_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                              &f_p_mhc_test_scenario_updated_ac_data);
            if (NULL == f_p_mhc_test_scenario_updated_ac_data)
            {
                CU_FAIL("Failed to get AC update buffer");
                break;
            }

            /* Create section data required */
            f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_ac_data->section_size);

            f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            /* Create updated AC */
            AC_Ver_Change_flag = true;
            Mod_ID_Change_flag = false;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_size);

            MHC_MOCK_MODULE_CreateSectionData(1u,
                                              11u,
                                              0xA5u,
                                              NULL,
                                              5u,
                                              2u,
                                              1024u,
                                              500u,
                                              true,
                                              false,
                                              true,
                                              &f_p_mhc_test_scenario_module_section_data[0],
                                              &max_sections);

            f_mhc_test_scenario_ac_update_sent         = false;
            f_mhc_test_scenario_ac_version_update_sent = false;
            f_mhc_test_scenario_section_number         = 0u;
            f_mhc_test_scenario_max_sections           = max_sections;
            timeout                                    = (f_mhc_test_scenario_max_sections * 1000u);

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerAcUpdate);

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
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

                /* Open module by name */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle_1,
                                                              (uint8_t *)"MODULE_ONE",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                /* Open module by name (No sections will be sent for this module) */
                return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                              &module_handle_2,
                                                              (uint8_t *)"MODULE_TWO",
                                                              MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                              "");
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                        "MHC_API_EVENT_MODULE_OPENED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

                return_status = MHC_API_MODULE_MonitorModule(module_handle_1,
                                                             true,
                                                             NULL);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(1000u,
                                                                        "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(MHC_TEST_SCENARIO_SUITE_54_1_AC_TIMEOUT,
                                                                               "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                /* Reset section number for sending module updates */
                f_mhc_test_scenario_section_number = 0u;

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(MHC_TEST_SCENARIO_SUITE_54_1_MODULE_TIMEOUT,
                                                                        "MHC_API_EVENT_MODULE_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

                /* Disable module */
                return_status = MHC_API_MODULE_MonitorModule(module_handle_1,
                                                             false,
                                                             NULL);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                        "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                           f_p_mhc_test_scenario_updated_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_scenario_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                           f_p_mhc_test_scenario_module_section_data);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerAcUpdate);
        }
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 54, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Update_Monitoring_Module_Acq_First(void)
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
    MHC_API_HANDLE              module_handle = 0;
    uint32_t                    max_sections;
    USHORT                      timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Update_Monitoring_Module_Acq_First");

    do
    {
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info,
                                                    &client_handle);
        if (MHC_API_STATUS_OK == return_status)
        {
            MHC_Set_Client_Handle(client_handle);

            MHC_Get_MediaConn(&media_conn);

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                              &f_p_mhc_test_scenario_module_section_data);
            if (NULL == f_p_mhc_test_scenario_module_section_data)
            {
                CU_FAIL("Failed to get module buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                              &f_p_mhc_test_scenario_ac_data);
            if (NULL == f_p_mhc_test_scenario_ac_data)
            {
                CU_FAIL("Failed to get AC buffer");
                break;
            }

            MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                              &f_p_mhc_test_scenario_updated_ac_data);
            if (NULL == f_p_mhc_test_scenario_updated_ac_data)
            {
                CU_FAIL("Failed to get AC update buffer");
                break;
            }

            /* Create initial AC */
            AC_Ver_Change_flag = false;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_ac_data->section_size);

            /* Create updated AC */
            AC_Ver_Change_flag = true;
            Mod_ID_Change_flag = false;

            f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;

            MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                         Mod_ID_Change_flag,
                                                         0u,
                                                         NULL,
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                         &f_p_mhc_test_scenario_updated_ac_data->section_size);

            /* Create module data */
            MHC_MOCK_MODULE_CreateSectionData(1u,
                                              11u,
                                              0xA5u,
                                              NULL,
                                              5u,
                                              2u,
                                              1024u,
                                              500u,
                                              true,
                                              false,
                                              true,
                                              &f_p_mhc_test_scenario_module_section_data[0],
                                              &max_sections);

            f_mhc_test_scenario_ac_update_sent         = false;
            f_mhc_test_scenario_ac_version_update_sent = false;
            f_mhc_test_scenario_section_number         = 0u;
            f_mhc_test_scenario_max_sections           = max_sections;
            f_mhc_test_scenario_resend_module_update   = true;
            timeout                                    = (f_mhc_test_scenario_max_sections * 1000u);

            MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerAcUpdate);

            session_info.app_id                = MHC_APPLICATION_ID;
            session_info.app_pid               = MHC_APPLICATION_PID;
            session_info.max_open_files        = MHC_MAX_OPEN_FILES;
            session_info.media_connection      = media_conn;
            session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
            session_info.extra_data            = &data;
            session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
            session_info.extra_data->data      = 0;

            return_status = MHC_API_SESSION_CreateSession(client_handle, &session_handle, &session_info);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_Set_Session_Handle(session_handle);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                               "MHC_API_EVENT_SESSION_AC_ACQUIRED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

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

                /* Reset section number for sending module updates */
                f_mhc_test_scenario_section_number = 0u;

                return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                             true,
                                                             NULL);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                        "MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(10000u,
                                                                               "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                        "MHC_API_EVENT_MODULE_VERSION_CHANGED");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED);

                /* Disable module */
                return_status = MHC_API_MODULE_MonitorModule(module_handle,
                                                             false,
                                                             NULL);
                MHC_CUNIT_CHECK_ASSERT(return_status);

                event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(2000u,
                                                                        "MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS");
                MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS);

                return_status = MHC_Client_Session_Cleanup();
                MHC_CUNIT_CHECK_ASSERT(return_status);
            }
            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                           f_p_mhc_test_scenario_updated_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                           f_p_mhc_test_scenario_ac_data);

            MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                           f_p_mhc_test_scenario_module_section_data);

            MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerAcUpdate);
        }
    } while (false);

}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 55, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Version_Mismatch_with_AC(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE module_handle = 0;
    uint32_t       max_sections;
    USHORT         timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Version_Mismatch_with_AC");

    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        f_mhc_test_scenario_section_number       = 0u;
        f_mhc_test_scenario_resend_module_update = true;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        /* Create sections with version not matching AC & then with
           valid version to complete module acquisition */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          false,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections);

        f_mhc_test_scenario_max_sections = max_sections;
        max_sections = 0u;

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          5u,
                                          2u,
                                          1024u,
                                          500u,
                                          false,
                                          false,
                                          false,
                                          &f_p_mhc_test_scenario_module_section_data[f_mhc_test_scenario_max_sections],
                                          &max_sections);

        f_mhc_test_scenario_max_sections += max_sections;
        timeout                          = (f_mhc_test_scenario_max_sections * 1000u);

        f_mhc_test_scenario_ac_update_sent = true;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleVerMismatch);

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

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleVerMismatch);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 55, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Update_Monitoring_By_AC(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_SESSION_EXTRA_DATA data;
    MHC_API_EVENT event_received;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;
    MHC_API_HANDLE module_handle = 0;
    MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO payload;
    uint32_t max_sections;
    USHORT   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Update_Monitoring_By_AC");

    do
    {
        strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);
        MHC_Get_MediaConn(&media_conn);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC update buffer");
            break;
        }

        /* Create sections for sending through SFM user request handler */
        /* Now pump the MHC sections */
        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        /* Now pump the MHC sections */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_size);

        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          2u,
                                          1024u,
                                          500u,
                                          true,
                                          false,
                                          true,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections);

        f_mhc_test_scenario_ac_update_sent         = false;
        f_mhc_test_scenario_ac_version_update_sent = false;
        f_mhc_test_scenario_section_number         = 0u;
        f_mhc_test_scenario_max_sections           = max_sections;
        f_mhc_test_scenario_resend_module_update   = true;
        timeout                                    = (f_mhc_test_scenario_max_sections * 1000u);

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMonitorByAc);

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

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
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
            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                           "MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                           "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(timeout,
                                                                           "MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC);

            /* Disable module */
            return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                MHC_API_INVALID_HANDLE,
                                                                (uint8_t *)"MODULE_ONE",
                                                                MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY,
                                                                true,
                                                                NULL);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                           "MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS);

            MHC_Get_Monitor_Module_Notify_Payload(&payload);
            MHC_ASSERT_EQUAL(payload.status, MHC_API_STATUS_OK);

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

            return_status = MHC_Delete_Module(module_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            /************************Request the module for monitoring *********************/

            return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                MHC_API_INVALID_HANDLE,
                                                                (uint8_t *)"MODULE_ONE",
                                                                MHC_API_MODULE_MONITOR_MODE_NOTIFY,
                                                                true,
                                                                NULL);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                           "MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS);

            /* Reset AC update sent flag for sending AC update */
            f_mhc_test_scenario_ac_update_sent = false;

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                           "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                           "MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC);

            /* Disable module */
            return_status = MHC_API_MODULE_MonitorModuleVersion(session_handle,
                                                                MHC_API_INVALID_HANDLE,
                                                                (uint8_t *)"MODULE_ONE",
                                                                MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY,
                                                                true,
                                                                NULL);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                           "MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS);

            MHC_Get_Monitor_Module_Notify_Payload(&payload);
            MHC_ASSERT_EQUAL(payload.status, MHC_API_STATUS_OK);

            module_handle = MHC_API_INVALID_HANDLE;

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

            return_status = MHC_Delete_Module(module_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);
        }
        else
        {
            MHC_TEST_LOG_TRACE(("MHC_API_MODULE_MONITOR_MODE_NOTIFY feature not supported"));
        }

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMonitorByAc);
    } while (false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 55, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Module_Validate_Module_Length(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MODULE_DATA open_payload;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT  event_received;
    MHC_API_HANDLE module_handle = 0;
    MHC_API_MEDIA_CONNECTION media_conn = 20u;
    MHC_API_SESSION_EXTRA_DATA data;
    uint32_t       max_sections;
    USHORT         timeout;
    uint8_t        loopvar;
    bool           AC_Ver_Change_flag;
    bool           Mod_ID_Change_flag;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Validate_Module_Length");

    do
    {
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(media_conn, 1u, 2u);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_scenario_root_container);
        if (NULL == f_p_mhc_test_scenario_root_container)
        {
            CU_FAIL("Failed to get root container buffer");
            break;
        }

        /* Update module size different from actual module size */
        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        /* Create sections for sending through SFM user request handler */
        /* Now pump the MHC sections */
        AC_Ver_Change_flag = false;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        /* Create sections with version not matching AC & then with
           valid version to complete module acquisition */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          12u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          0u,
                                          0x12u,
                                          0x12u,
                                          false,
                                          false,
                                          false,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections);

        /* Copy same section for multiple times to simulate broadcast scenario */
        for (loopvar = 1u; loopvar < 15u; loopvar++)
        {
            memcpy(&f_p_mhc_test_scenario_module_section_data[loopvar].section_data,
                   &f_p_mhc_test_scenario_module_section_data[0],
                   f_p_mhc_test_scenario_module_section_data[0].section_size);
            f_p_mhc_test_scenario_module_section_data[loopvar].section_size = f_p_mhc_test_scenario_module_section_data[0].section_size;
        }

        f_mhc_test_scenario_max_sections = 15u;
        timeout = ((f_mhc_test_scenario_max_sections + 1) * 1000u);

        /* Create sections for sending through SFM user request handler */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_size);

        f_mhc_test_scenario_ac_update_sent          = false;
        f_mhc_test_scenario_resend_module_update    = true;
        f_mhc_test_scenario_ac_version_update_sent  = false;
        f_mhc_test_scenario_section_number          = 0u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleSizeUpdate);

        MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                         0x1u,
                                         0x12u,
                                         &f_p_mhc_test_scenario_root_container->section_data[0],
                                         &f_p_mhc_test_scenario_root_container->section_size);


        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(3000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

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

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_ACQUIRED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_ACQUIRED);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_TWO",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(0u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        /* Get module length from new AC */
        MHC_Get_Module_Open_Payload(&open_payload);
        MHC_ASSERT_EQUAL(open_payload.data_length.lsb, 0x12u);

        return_status = MHC_API_SESSION_DestroySession(session_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                               "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS);

        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);

        /* Close media connection */
        MHC_MOCK_MC_SendUpdate(media_conn, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        /* Wait for stop acknowledgement */
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_scenario_root_container);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleSizeUpdate);
    } while (false);
}
/*------------------------------------------------------------------------
 *  TESTCASE: Suite 57, Testcase 1 open module having > 255 sections
 * -----------------------------------------------------------------------
 */
void Test_MHC_Open_Large_Module_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_CLIENT_INFO client_info;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_EVENT event_received;
    MHC_API_SESSION_EXTRA_DATA extra_data;

    MHC_LOG_FN_ENTRY("Test_MHC_Open_Large_Module_Scenario");
    do
    {
        MHC_Get_MediaConn(&media_conn);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_scenario_root_container);
        if (NULL == f_p_mhc_test_scenario_root_container)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetMinSectionBuffer(&f_p_mhc_test_scenario_min_section_data);
        if (NULL == f_p_mhc_test_scenario_min_section_data)
        {
            CU_FAIL("Failed to get minimum section buffer");
            break;
        }

        MHC_MOCK_CreateAppContainerWithHugeModules(f_p_mhc_test_scenario_ac_data);
        MHC_MOCK_MODULE_CreateMaxSectionData(1u,
                                             11u,
                                             0xA5u,
                                             NULL,
                                             5u,
                                             259u,
                                             0x12u,
                                             (0x12u/2u),
                                             false,
                                             false,
                                             false,
                                             &f_p_mhc_test_scenario_min_section_data[0]);

        MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                         0x1u,
                                         0x12u,
                                         &f_p_mhc_test_scenario_root_container->section_data[0],
                                         &f_p_mhc_test_scenario_root_container->section_size);

        f_mhc_test_scenario_ac_update_sent      = false;
        f_mhc_test_scenario_root_container_sent = false;
        f_mhc_test_scenario_section_number      = 0u;
        f_mhc_test_scenario_max_sections        = 260u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);

        /* ---------------create client  -----------------------*/
        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(3000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* --------------create session  -----------------------*/
        session_info.app_id                = MHC_APPLICATION_ID;
        session_info.app_pid               = MHC_APPLICATION_PID;
        session_info.max_open_files        = MHC_MAX_OPEN_FILES;
        session_info.media_connection      = media_conn;
        session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        session_info.extra_data            = &extra_data;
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

        /* -------------Open the large sized module by name --------*/
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(30000u,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(media_conn, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        /* Wait for stop acknowledgement */
        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseMinBuffer(f_p_mhc_test_scenario_min_section_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_scenario_root_container);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);
    } while (false);
}

/*
 * ULive01269943 - STAR project block size cache issue
 *   1. create a client
 *   2. create a session (with AC)
 *   3. Pump RC, AC.
 *   4. Suspend the session
 *   5. Request MHC to open a module ( of >255 sections)
 *   6. Resume the session
 *   7. pump section data & confirm for "MODULE_OPENED" event
 */

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 57, Testcase 2 open module having > 255 sections
 * -----------------------------------------------------------------------
 */
void Test_MHC_Open_Large_Module_While_Session_Suspended(void)
{


    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;

    MHC_API_CLIENT_INFO client_info;
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    MHC_API_SESSION_INFO session_info;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_EVENT event_received;
    MHC_API_SESSION_EXTRA_DATA extra_data;

    MHC_LOG_FN_ENTRY("Test_MHC_Open_Large_Module_While_Session_Suspended");

    /* NOTE: For this test case, the assumption is
     * App block size = 0x12
     * number of section = 260
     */

    do
    {
        MHC_Get_MediaConn(&media_conn);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_scenario_root_container);
        if (NULL == f_p_mhc_test_scenario_root_container)
        {
            CU_FAIL("Failed to get root buffer");
            break;
        }

        MHC_MOCK_SECTION_GetMinSectionBuffer(&f_p_mhc_test_scenario_min_section_data);
        if (NULL == f_p_mhc_test_scenario_min_section_data)
        {
            CU_FAIL("Failed to get minimum section buffer");
            break;
        }

        /* Create required sections */
        MHC_MOCK_CreateAppContainerWithHugeModules(f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_MODULE_CreateMaxSectionData(1u,
                                             11u,
                                             0xA5u,
                                             NULL,
                                             5u,
                                             259u,
                                             0x12u,
                                             (0x12u/2u),
                                             false,
                                             false,
                                             false,
                                             &f_p_mhc_test_scenario_min_section_data[0]);

        MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                         0x1u,
                                         0x12u,
                                         &f_p_mhc_test_scenario_root_container->section_data[0],
                                         &f_p_mhc_test_scenario_root_container->section_size);

        f_mhc_test_scenario_ac_update_sent      = false;
        f_mhc_test_scenario_root_container_sent = false;
        f_mhc_test_scenario_section_number      = 0u;
        f_mhc_test_scenario_max_sections        = 260u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);

        /* ---------------create client  -----------------------*/
        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2u;
        client_info.listener     = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(3000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* --------------create session  -----------------------*/
        session_info.app_id                = MHC_APPLICATION_ID;
        session_info.app_pid               = MHC_APPLICATION_PID;
        session_info.max_open_files        = MHC_MAX_OPEN_FILES;
        session_info.media_connection      = media_conn;
        session_info.flags                 = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        session_info.extra_data            = &extra_data;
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

        /* -------------suspend the session -----------------------*/
        return_status = MHC_API_SESSION_SuspendSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS);

        /* -------------Open the large sized module by name --------*/
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* -------------resume the session -----------------------*/
        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        /* Wait infinitely for modules to be received */
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(30000u,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(media_conn, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseMinBuffer(f_p_mhc_test_scenario_min_section_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_scenario_root_container);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);
    } while (false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 59 - Session with invalid App ID & PID
 * Test case - 1 AC based Session created & resumed after PMT/ROOT
 *
 * Expectation: session will be resumed since App ID & PID got loaded from ROOT
 * -----------------------------------------------------------------------------
 */
void Test_MHC_Session_Resume_After_PMT(void)
{
    MHC_API_STATUS              return_status;
    MHC_API_CLIENT_INFO         client_info;
    MHC_API_HANDLE              client_handle;
    MHC_API_HANDLE              session_handle;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_MEDIA_CONNECTION    media_conn;
    MHC_API_EVENT               event_received;
    MHC_API_SESSION_EXTRA_DATA  extra_data;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_Resume_After_PMT");
    do {
        /* ---------------create client  -----------------------*/
        memset(client_info.app_name, 0, sizeof(client_info.app_name));
        strcpy((char *)client_info.app_name, "TestRoot");
        client_info.user_context = 2;
        client_info.listener = Test_MHC_Scenario_Listener;

        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Set_Client_Handle(client_handle);
        MHC_Get_MediaConn(&media_conn);

        /* --------------create session  -----------------------*/

        /* set App Id & PID as invalid */
        session_info.app_id                = MHC_API_INVALID_APPLICATION_ID;
        session_info.app_pid               = MHC_API_INVALID_PID;
        session_info.flags                 = (MHC_API_SESSION_FLAG_ACQUIRE_AC | MHC_API_SESSION_FLAG_APP_ID_INVALID | MHC_API_SESSION_FLAG_APP_PID_INVALID);
        session_info.max_open_files        = MHC_MAX_OPEN_FILES;
        session_info.media_connection      = media_conn;
        session_info.extra_data            = &extra_data;
        session_info.extra_data->data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data->data      = 0;

        return_status = MHC_API_SESSION_CreateSession(client_handle,
                                                      &session_handle,
                                                      &session_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPENDED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);

        MHC_Set_Session_Handle(session_handle);

        /* Configure flags to send only root container */
        f_mhc_test_scenario_ac_update_sent = true;
        f_mhc_test_scenario_root_container_sent = false;
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections = 0u;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                          &f_p_mhc_test_scenario_root_container);
        if (NULL == f_p_mhc_test_scenario_root_container)
        {
            CU_FAIL("Failed to get root buffer");
            break;
        }

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);

        /* Send PMT & create root container */
        MHC_TEST_Send_PMT_and_CreateRoot(media_conn,
                                         0x1u,
                                         0x12u,
                                         &f_p_mhc_test_scenario_root_container->section_data[0],
                                         &f_p_mhc_test_scenario_root_container->section_size);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(5000u,
                                                                      "MHC_API_EVENT_CLIENT_APPLICATION_FOUND");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_APPLICATION_FOUND);

        /* -------------resume the client session --------*/
        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(1000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_MC_SendUpdate(media_conn, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_ROOT,
                                       f_p_mhc_test_scenario_root_container);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerMoreSections);
    } while (false);

    /* Send MC update as stop for old MC */
    MHC_MOCK_MC_SendUpdate(10, 1, 5);

    return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
    MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 60 - racing between AC & module version updates
 * Test case - 1 Module updated version comes before AC got updated. Note here
 *               it is client module of BFS storage type.
 *
 * Expectation: module section of updated version should be skipped and
 * mhc should wait for AC update and then the module should be acquired.
 * -----------------------------------------------------------------------------
 */

void Test_MHC_Module_Update_Before_AC(void)
{
    MHC_API_STATUS  return_status;
    MHC_API_HANDLE  module_handle;
    MHC_API_HANDLE  session_handle;
    MHC_API_EVENT   event_received;
    bool            AC_Ver_Change_flag;
    bool            Mod_ID_Change_flag;
    uint32_t        max_sections;
    USHORT          timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Update_Before_AC");
    /*
     * the below scenario faced in STAR CQ1490332
     */
    do
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Module section data */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          3u,
                                          148u,
                                          8u,
                                          false,
                                          false,
                                          false,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections);

        /* AC */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        MHC_Get_Session_Handle(&session_handle);

        f_mhc_test_scenario_ac_update_sent = false;
        f_mhc_test_scenario_ver_5_sent     = false;
        f_mhc_test_scenario_ver_6_sent     = false;
        f_mhc_test_scenario_section_number = 0u;
        f_mhc_test_scenario_max_sections   = max_sections;
        timeout                            = (max_sections * 1000u);

        /* Start sending sections from customized user request handler */
        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Wait until both ver_5 & ver_6 flags are true */
        while ((false == f_mhc_test_scenario_ver_5_sent) ||
                (false == f_mhc_test_scenario_ver_6_sent))
        {
            OSTimeDly(1u);
        }

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc);
    } while (false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 60 - racing between AC & module version updates
 * Test case - 2 Module updated version comes before AC got updated. Here
 *               module suspended and resumed before AC comes.
 *
 * Expectation: module section of updated version should be skipped and
 * mhc should wait for AC update and then the module should be acquired.
 * -----------------------------------------------------------------------------
 */

void Test_MHC_Module_Update_Before_AC_with_suspend_resume(void)
{
    MHC_API_STATUS           return_status;
    MHC_API_HANDLE           module_handle;
    MHC_API_HANDLE           session_handle;
    MHC_API_EVENT            event_received;
    bool                     AC_Ver_Change_flag;
    bool                     Mod_ID_Change_flag;
    MHC_API_MEDIA_CONNECTION media_connection;
    uint32_t                 max_sections;
    USHORT                   timeout;

    MHC_LOG_FN_ENTRY("Test_MHC_Module_Update_Before_AC_with_suspend_resume");

    /*
     * the below scenario faced in Bharti CQ1731703
     */
    do
    {
        /* here AC pumped with modules of ver:6 */
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);
        MHC_Get_MediaConn(&media_connection);

        f_mhc_test_scenario_ac_update_sent = false;
        f_mhc_test_scenario_ver_5_sent     = false;
        f_mhc_test_scenario_ver_6_sent     = false;
        f_mhc_test_scenario_section_number = 0u;

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                          &f_p_mhc_test_scenario_module_section_data);
        if (NULL == f_p_mhc_test_scenario_module_section_data)
        {
            CU_FAIL("Failed to get module buffer");
            break;
        }

        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                          &f_p_mhc_test_scenario_ac_data);
        if (NULL == f_p_mhc_test_scenario_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        /* Module section data */
        MHC_MOCK_MODULE_CreateSectionData(1u,
                                          11u,
                                          0xA5u,
                                          NULL,
                                          6u,
                                          1u,
                                          24u,
                                          24u,
                                          false,
                                          false,
                                          false,
                                          &f_p_mhc_test_scenario_module_section_data[0],
                                          &max_sections);

        f_mhc_test_scenario_max_sections = max_sections;
        timeout                          = (max_sections * 1000u);

        /* AC */
        AC_Ver_Change_flag = true;
        Mod_ID_Change_flag = false;

        f_p_mhc_test_scenario_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(AC_Ver_Change_flag,
                                                     Mod_ID_Change_flag,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_ac_data->section_size);

        /* Start sending sections from customized user request handler */
        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc);

        /* Open module by name */
        return_status = MHC_API_ACNM_OpenModuleByName(session_handle,
                                                      &module_handle,
                                                      (uint8_t *)"MODULE_ONE",
                                                      MHC_API_MODULE_STORAGE_TYPE_RAM,
                                                      "");
        MHC_CUNIT_CHECK_ASSERT(return_status);

        /* Wait for sometime until version 6 is also sent through
         * user request handler */
        while (false == f_mhc_test_scenario_ver_6_sent)
        {
            OSTimeDly(1);
        }

        /*
         * Note that here module version is ahead of the version mentioned
         * in AC. so, mhc should skip this section and do flush out the buffer
         * and wait with flag "WAITING_FOR_AC"
         */
        /* trigger such that module got suspended  */
        MHC_MOCK_MC_SendUpdate(media_connection, 1, 5); /* XCONN_STATE_STOPPED - 5 */

        return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(2000u,
                                                                       "MHC_API_EVENT_SESSION_SUSPENDED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);

        /* Reset global variables to resend AC update & module sections */
        f_mhc_test_scenario_ac_update_sent = false;
        f_mhc_test_scenario_section_number = 0u;

        /* trigger such that module got resumed */
        MHC_MOCK_MC_SendUpdate(media_connection, 1, 1); /* XCONN_STATE_CREATED - 1 */
        OSTimeDly(10);

        return_status = MHC_API_SESSION_ResumeSession(session_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(3000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(timeout,
                                                                "MHC_API_EVENT_MODULE_OPENED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_OPENED);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC,
                                       f_p_mhc_test_scenario_ac_data);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_MODULE_SECTION,
                                       f_p_mhc_test_scenario_module_section_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerModuleUpdateBeforeAc);
    } while (false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 61 - Multiple SFM session scenarios
 * Test case - 1 Zap 100 mediaconnections one by one [causes adding 100 SFM sessions]
 *
 * i.e. For a session, change more number of mediaconnections one by one
 * so that on every time, for new mediaconnection, MHC has to delete old SFM handle
 * and create SFM handle.
 *
 * Expectation: MHC internal SFM session handle vs mediaconnection list
 * need to be maintained properly ( while session create/suspend/delete)
 * -----------------------------------------------------------------------------
 */
void Test_MHC_Running_Multiple_Sessions(void)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    MHC_API_MEDIA_CONNECTION media_conn;
    MHC_API_HANDLE session_handle;
    MHC_API_EVENT   event_received;
    uint32_t index;
    uint32_t mc_current; /* current mediaconnection */
    uint32_t mc_new; /* new mediaconnetion */
    uint32_t mhc_max_media_conn = 100; /* note: this test runs for mediaconnection 1~99 */
    bool     b_slot_free = false; /* is free SFM slot available? */

    MHC_LOG_FN_ENTRY("Test_MHC_Running_Multiple_Sessions");

    do
    {
        MHC_Client_Session_With_ACflag(true);
        MHC_MOCK_MC_SendUpdate(1, 1, 1); /* XCONN_STATE_CREATED - 1 */

        MHC_Get_Session_Handle(&session_handle);
        MHC_Get_MediaConn(&media_conn);

        /* loop 100 times for mc not_ok & next mc OK */
        for (index = 0; index < mhc_max_media_conn; ++index)
        {
            mc_current = (media_conn + index);
            mc_new     = (mc_current + 1u);

            MHC_MOCK_MC_SendUpdate(mc_current, 1, 5); /* XCONN_STATE_STOPPED - 5 */

            return_status = MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                           "MHC_API_EVENT_SESSION_SUSPENDED");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_SUSPENDED);

            b_slot_free = MHC_SFM_TEST_CheckForSFMSessionSlot();
            MHC_ASSERT_EQUAL(b_slot_free, true);

            MHC_MOCK_MC_SendUpdate(mc_new, 1, 1); /* XCONN_STATE_CREATED - 1*/

            return_status = MHC_API_SESSION_AssignConnection(session_handle, mc_new);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            return_status = MHC_API_SESSION_ResumeSession(session_handle);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(3000u,
                                                                           "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS);
        }

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}

/*------------------------------------------------------------------------------
 * TESTCASE: Suite 63 - checking AC availability ( for any corruption)
 * Test case - 1
 *
 * i.e. whenever AC version updated, MHC will cross check all valid
 * modules for version change. Upon that validation here only that
 * particular module may get update but AC module should not be corrupted.
 *
 * -----------------------------------------------------------------------------
 */
void Test_MHC_Session_AC_Verion_Update_Scenario(void)
{
    MHC_API_STATUS      return_status;
    MHC_API_HANDLE      module_handle;
    MHC_API_HANDLE      session_handle;
    MHC_API_EVENT       event_received;
    USHORT              module_count;

    MHC_LOG_FN_ENTRY("Test_MHC_Session_AC_Verion_Update_Scenario");

    do
    {
        MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                          &f_p_mhc_test_scenario_updated_ac_data);
        if (NULL == f_p_mhc_test_scenario_updated_ac_data)
        {
            CU_FAIL("Failed to get AC buffer");
            break;
        }

        f_p_mhc_test_scenario_updated_ac_data->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
        MHC_MOCK_SECTION_CreateNMAppContainerSection(true,
                                                     true,
                                                     0u,
                                                     NULL,
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_data[0],
                                                     &f_p_mhc_test_scenario_updated_ac_data->section_size);

        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_Get_Session_Handle(&session_handle);

        return_status = MHC_API_MODULE_CloseModule(module_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForEvent(5000u,
                                                                "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS);

        f_mhc_test_scenario_ac_update_sent = false;

        /* No module sections shall be sent */
        f_mhc_test_scenario_max_sections   = 0u;
        f_mhc_test_scenario_section_number = 0u;

        MHC_MOCK_SFM_RegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForSessionEvent(5000u,
                                                                       "MHC_API_EVENT_SESSION_AC_VERSION_CHANGED");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_SESSION_AC_VERSION_CHANGED);

        /* here what we expected is that AC should not be corrupted and this API should not fail */
        return_status = MHC_API_ACNM_GetModuleCount(session_handle, &module_count);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
        MHC_ASSERT_EQUAL(module_count, 3u);

        return_status = MHC_Delete_Module(module_handle);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);

        MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE_AC_UPDATE,
                                       f_p_mhc_test_scenario_updated_ac_data);

        MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_test_scenario_UserRequestHandlerVersionUpdate);
    } while (false);

    MHC_LOG_FN_EXITV();
}
void Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Module_Handle(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO module_progress_info = { 0 };
    MHC_LOG_FN_ENTRY("Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Module_Handle");
    do 
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_GetDownloadProgressInfo(MHC_API_INVALID_HANDLE,&module_progress_info);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);

}

void Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Progress_Info(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_LOG_FN_ENTRY("Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Progress_Info");
    do 
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_GetDownloadProgressInfo(module_handle,NULL);
        MHC_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);

}

void Test_MHC_MODULE_GetDownloadProgressInfo_Scenario(void)
{
    MHC_API_STATUS return_status;
    MHC_API_HANDLE module_handle;
    MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO module_progress_info = { 0 };
    MHC_LOG_FN_ENTRY("Test_MHC_MODULE_GetDownloadProgressInfo_Scenario");
    do 
    {
        return_status = MHC_Client_Session_With_ACflag(true);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Open_ModuleByName(&module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_MODULE_GetDownloadProgressInfo(module_handle,&module_progress_info);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Delete_Module(module_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_Client_Session_Cleanup();
        MHC_CUNIT_CHECK_ASSERT(return_status);
    } while (false);
}



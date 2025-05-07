
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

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

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"

/* MHC mock includes */
#include "mhc_mock_pmt.h"
#include "mhc_mock_section.h"
#include "mhc_mock_container.h"
#include "mhc_mock_internal.h"

#define MHC_MOCK_USLEEP_VALUE    (10000) /* In micro seconds */

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

/* Array of modules IDs for sending open filter sections
 * randomly  with given IDs
 */
static uint32_t module_ids[5] = {15, 14, 13, 12, 11};

#undef MHC_MOCK_LOG_ENABLE

#ifdef MHC_MOCK_LOG_ENABLE
#define MML(__X__) printf("MHC-MOCK: %s() at %05d Msg: ", __FUNCTION__, __LINE__); printf __X__

//#define MML_INFO(__X__) MML (__X__)
#define MML_INFO(__X__)
#else
#define MML(__X__)
#define MML_INFO(__X__)
#endif

/* Macros for maximum section array size */
#define MHC_MOCK_SECTION_MAX_SECTION_COUNT               (40)         /* Maximum array size of section data. */
#define MHC_MOCK_SECTION_MAX_SECTION_MIN_DATA_ARRAY      (260)        /* Maximum number of array entries for storing
                                                                          minimum size sections */

/*****************************************************************************
*                               Global variables                              *
*****************************************************************************/
extern  DIAG_LOG_uiSegmentId_t          g_mhc_cuint_logging_id;

bool g_enable_fast_update_flag = true; /* keep default MHC unit test support latest headend */

static MHC_MOCK_SECTION_DATA       f_mhc_mock_section_module_data[MHC_MOCK_SECTION_MAX_SECTION_COUNT];
static MHC_MOCK_SECTION_DATA       f_mhc_mock_section_root_container;
static MHC_MOCK_SECTION_DATA       f_mhc_mock_section_app_container;
static MHC_MOCK_SECTION_DATA       f_mhc_mock_section_updated_app_container;
static MHC_MOCK_MIN_SECTION_DATA   f_mhc_mock_section_min_data[MHC_MOCK_SECTION_MAX_SECTION_MIN_DATA_ARRAY];

static MHC_MOCK_SECTION_DATA_INFO        f_mhc_mock_section_module_data_info =
{
        &f_mhc_mock_section_module_data[0],
        false
};

static MHC_MOCK_SECTION_DATA_INFO        f_mhc_mock_section_root_container_info =
{
        &f_mhc_mock_section_root_container,
        false
};

static MHC_MOCK_SECTION_DATA_INFO    f_mhc_mock_section_app_container_info=
{
        &f_mhc_mock_section_app_container,
        false
};

static MHC_MOCK_SECTION_DATA_INFO    f_mhc_mock_section_updated_app_container_info =
{
        &f_mhc_mock_section_updated_app_container,
        false
};

static MHC_MOCK_MIN_SECTION_DATA_INFO    f_mhc_mock_section_min_section_info =
{
        &f_mhc_mock_section_min_data[0],
        false
};

/*****************************************************************************
*                               Function Definitions                         *
*****************************************************************************/

/***********************************************************************************
 *  Internal functions                                                             *
 **********************************************************************************/

/**
 * @brief Create named modules sub-container.
 *
 * @param[in]   AC_Ver_Change_flag          Flag to indicate AC version change.
 * @param[in]   Mod_ID_Change_flag          Flag to indicate module ID version changes.
 * @param[in]   p_app_block_size            Application block size.
 * @param[in]   enable_fast_update_flag     Enable fast update flag.
 * @param[out]  p_app_container             Buffer to hold application container.
 * @param[in]   p_app_container_length      Length of NM SC container.
 */
static void MHC_MOCK_MODULE_GetNMAppContainer(bool         AC_Ver_Change_flag,
                                              bool         Mod_ID_Change_flag,
                                              uint16_t    *p_app_block_size,
                                              uint8_t      enable_fast_update_flag,
                                              uint8_t     *p_app_container,
                                              uint16_t    *p_app_container_length)
{
    MHC_MOCK_NM_INFO        nm_info[3];
    uint8_t                 temp_fast_update_flag = 0;

    /* NOTE : this is default value since mostly it is <256 sections.
     * Otherwise it should be taken care accordingly
     */

    p_app_block_size = p_app_block_size;

    /* whether the particular test case need this or not? */
    temp_fast_update_flag =  ( enable_fast_update_flag ? 1 : 0 );

    if(false == AC_Ver_Change_flag)
    {
        nm_info[0].compression = 0;
        nm_info[0].mime_type = (uint8_t *)"MIME_TYPE_0";
        nm_info[0].module_exponent = 0;
        nm_info[0].module_mantissa = 0;
        nm_info[0].module_id = 11;
        nm_info[0].module_size = 0x4000;
        nm_info[0].name = (uint8_t *)"MODULE_ONE";
        nm_info[0].section_exponent = 0;
        nm_info[0].section_mantissa = 0;
        nm_info[0].version = 5;
        nm_info[0].fast_update_flag = temp_fast_update_flag;

        nm_info[1].compression = 0;
        nm_info[1].mime_type = (uint8_t *)"MIME_TYPE_1";
        nm_info[1].module_exponent = 0;
        nm_info[1].module_mantissa = 0;
        nm_info[1].module_id = 12;
        nm_info[1].module_size = 0x200;
        nm_info[1].name = (uint8_t *)"MODULE_TWO";
        nm_info[1].section_exponent = 0;
        nm_info[1].section_mantissa = 0;
        nm_info[1].version = 5;
        nm_info[1].fast_update_flag = temp_fast_update_flag;
    }
    else
    {
        if(true== Mod_ID_Change_flag)
        {
            nm_info[0].compression = 0;
            nm_info[0].mime_type = (uint8_t *)"MIME_TYPE_0";
            nm_info[0].module_exponent = 0;
            nm_info[0].module_mantissa = 0;
            nm_info[0].module_id = 12;
            nm_info[0].module_size = 0;
            nm_info[0].name = (uint8_t *)"MODULE_ONE";
            nm_info[0].section_exponent = 0;
            nm_info[0].section_mantissa = 0;
            nm_info[0].version = 6;
            nm_info[0].fast_update_flag = temp_fast_update_flag;

            nm_info[1].compression = 0;
            nm_info[1].mime_type = (uint8_t *)"MIME_TYPE_1";
            nm_info[1].module_exponent = 0;
            nm_info[1].module_mantissa = 0;
            nm_info[1].module_id = 15;
            nm_info[1].module_size = 0;
            nm_info[1].name = (uint8_t *)"MODULE_TWO";
            nm_info[1].section_exponent = 0;
            nm_info[1].section_mantissa = 0;
            nm_info[1].version = 6;
            nm_info[1].fast_update_flag = temp_fast_update_flag;
        }
        else
        {
            nm_info[0].compression = 0;
            nm_info[0].mime_type = (uint8_t *)"MIME_TYPE_0";
            nm_info[0].module_exponent = 0;
            nm_info[0].module_mantissa = 0;
            nm_info[0].module_id = 11;
            nm_info[0].module_size = 0x8000;
            nm_info[0].name = (uint8_t *)"MODULE_ONE";
            nm_info[0].section_exponent = 0;
            nm_info[0].section_mantissa = 0;
            nm_info[0].version = 6;
            nm_info[0].fast_update_flag = temp_fast_update_flag;

            nm_info[1].compression = 0;
            nm_info[1].mime_type = (uint8_t *)"MIME_TYPE_1";
            nm_info[1].module_exponent = 0;
            nm_info[1].module_mantissa = 0;
            nm_info[1].module_id = 12;
            nm_info[1].module_size = 0x12;
            nm_info[1].name = (uint8_t *)"MODULE_TWO";
            nm_info[1].section_exponent = 0;
            nm_info[1].section_mantissa = 0;
            nm_info[1].version = 0x46;          /* AC has 8bit field for Module Version, but actually
                                                    MHC has to read only last 5 bit to get actual version
                                                    present in the section of the module(as per MPEG std.) */
            nm_info[1].fast_update_flag = temp_fast_update_flag;
        }
    }

    nm_info[2].compression = 1;
    nm_info[2].mime_type = (uint8_t *)"MIME_TYPE_2";
    nm_info[2].module_exponent = 2;
    nm_info[2].module_mantissa = 2;
    nm_info[2].module_id = 13;
    nm_info[2].module_size = 0;
    nm_info[2].name = (uint8_t *)"MODULE_THREE";
    nm_info[2].section_exponent = 0;
    nm_info[2].section_mantissa = 0;
    nm_info[2].version = 5;
    nm_info[2].fast_update_flag = temp_fast_update_flag;

    nm_info[0].next = &nm_info[1];
    nm_info[1].next = &nm_info[2];
    nm_info[2].next = NULL;

    MHC_MOCK_MHC_CreateNMAppContainer(&nm_info[0],
                                      p_app_container,
                                      p_app_container_length);
}

/***********************************************************************************
 *  External functions                                                             *
 **********************************************************************************/
/** @link MHC_MOCK_MHC_CreateSection() MHC_MOCK_MHC_CreateSection() @endlink */
void MHC_MOCK_MHC_CreateSection(const MHC_MOCK_SECTION_INFO const *p_mhc_info,
                                uint8_t                           *p_mhc_section,
                                uint16_t                          *p_mhc_section_length)
{
    uint8_t *p_mhc = p_mhc_section;
    uint16_t temp_section_length = 0;
    uint32_t temp_section_number = 0;

    (*p_mhc_section_length) = 0;

    /* Set the table ID */
    *p_mhc = 0x9E;
    p_mhc++;

    /* SSI, Reserved & section length */
    temp_section_length = (p_mhc_info->section_length + 13) & 0xFFF;
    *p_mhc = (0x0F << 4) | (temp_section_length >> 8);
    p_mhc++;
    *p_mhc = temp_section_length & 0xFF;
    p_mhc++;

    /* Module id */
    *p_mhc = p_mhc_info->module_id >> 8;
    p_mhc++;
    *p_mhc = p_mhc_info->module_id & 0xFF;
    p_mhc++;
    (*p_mhc_section_length) += 2;

    /* version number & CNI */
    *p_mhc = (0x03 << 6) | ((p_mhc_info->version_number & 0x1F) << 1) | 0x01;
    p_mhc++;
    (*p_mhc_section_length)++;

    /* section number */
    temp_section_number = p_mhc_info->section_number & 0xFFFFFF;
    *p_mhc = temp_section_number & 0xFF;
    p_mhc++;
    (*p_mhc_section_length)++;

    /* last section number */
    if ( 0xFF < p_mhc_info->last_section_number)
    {
        *p_mhc = 0xFF;
    }
    else
    {
        *p_mhc = p_mhc_info->last_section_number;
    }

    p_mhc++;
    (*p_mhc_section_length)++;

    /* application ID */
    *p_mhc = p_mhc_info->application_id;
    p_mhc++;
    (*p_mhc_section_length)++;

    /* reserved */
    *p_mhc = 0xFF;
    p_mhc++;
    (*p_mhc_section_length)++;

    /* section extension */
    *p_mhc = ((p_mhc_info->section_number >> 16) & 0xFF);
    p_mhc++;
    *p_mhc = ((p_mhc_info->section_number >> 8) & 0xFF);
    p_mhc++;
    (*p_mhc_section_length) += 2;

    if (temp_section_length != 0u)
    {
        if (p_mhc_info->section_data_ptr == NULL)
        {
            memset(p_mhc, p_mhc_info->section_data, (temp_section_length - 13));
        }
        else
        {
            memcpy(p_mhc, p_mhc_info->section_data_ptr, (temp_section_length - 13));
        }

        (*p_mhc_section_length) += (temp_section_length - 13u);
        p_mhc += (temp_section_length - 13u);
    }

    /* Update CRC field, not worried about CRC as this is ignore by evolution.
     * Check done only in driver.
     */
    *p_mhc = 0xDE;
    p_mhc++;
    *p_mhc = 0xAD;
    p_mhc++;
    *p_mhc = 0xBE;
    p_mhc++;
    *p_mhc = 0xEF;
    p_mhc++;
    (*p_mhc_section_length) += 4;
}

/** @link MHC_MOCK_SECTION_CreateNMAppContainerSection() MHC_MOCK_SECTION_CreateNMAppContainerSection() @endlink */
void MHC_MOCK_SECTION_CreateNMAppContainerSection(bool      AC_Ver_Change_flag,
                                                  bool      Mod_ID_Change_flag,
                                                  uint32_t  last_sec_num,
                                                  uint16_t  *p_app_block_size,
                                                  uint8_t   *p_section,
                                                  uint16_t  *p_section_length)
{
    uint8_t                 app_container[1024];
    MHC_MOCK_SECTION_INFO   section_info;
    uint16_t                app_container_length = 0;
    uint8_t                 enable_fast_update_flag = g_enable_fast_update_flag ? 1 : 0;

    MHC_MOCK_MODULE_GetNMAppContainer(AC_Ver_Change_flag,
                                      Mod_ID_Change_flag,
                                      p_app_block_size,
                                      enable_fast_update_flag,
                                      &app_container[0],
                                      &app_container_length);

    memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

    /* Push the AC data */
    section_info.application_id      = 1;
    section_info.section_number      = 0;
    section_info.last_section_number = last_sec_num;
    section_info.module_id           = 0;
    section_info.section_length      = app_container_length;
    if(false == AC_Ver_Change_flag)
    {
        section_info.version_number = 6;
    }
    else
    {
        section_info.version_number = 8;
    }

    section_info.section_data_ptr = &app_container[0];
    if (*p_section_length < (section_info.section_length + 20))
    {
        MML(("Buffer length is less than given section length"));
    }
    else
    {
        if ((0 != last_sec_num) && (NULL != p_app_block_size))
        {
            *p_app_block_size = section_info.section_length;
        }

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   p_section,
                                   p_section_length);
    }
}

/** @link MHC_MOCK_CreateAppContainerWithHugeModules() MHC_MOCK_CreateAppContainerWithHugeModules() @endlink */
void MHC_MOCK_CreateAppContainerWithHugeModules(MHC_MOCK_SECTION_DATA *p_ac_data)
{
    MHC_MOCK_NM_INFO        nm_info[3];
    uint8_t                 app_container[1024];
    MHC_MOCK_SECTION_INFO   section_info;
    uint16_t                app_container_length = 0;

    memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

    /* load data for named module SC */
    nm_info[0].module_id        = 11;
    nm_info[0].name             = (uint8_t *)"MODULE_ONE";
    nm_info[0].version          = 5;
    /* totally 260sections; 259 in normal size; last section is half of normal size */
    nm_info[0].module_size      = (0x12 * 259)+ (0x12/2);    /* block size set to 0x12 for this test case */
    nm_info[0].section_exponent = 0;
    nm_info[0].section_mantissa = 0;
    nm_info[0].compression      = 0;
    nm_info[0].mime_type        = (uint8_t *)"MIME_TYPE_0";
    nm_info[0].module_exponent  = 0;
    nm_info[0].module_mantissa  = 0;
    nm_info[0].fast_update_flag = 0; /* since it is >256 section */


    nm_info[1].module_id        = 12;
    nm_info[1].name             = (uint8_t *)"MODULE_TWO";
    nm_info[1].version          = 5;
    /* totally 256sections; 255 in normal size; last section is half of normal size */
    nm_info[1].module_size      = (0x12 * 255)+ (0x12/2);    /* block size set to 0x12 for this test case */
    nm_info[1].section_exponent = 0;
    nm_info[1].section_mantissa = 0;
    nm_info[1].compression      = 0;
    nm_info[1].mime_type        = (uint8_t *)"MIME_TYPE_0";
    nm_info[1].module_exponent  = 0;
    nm_info[1].module_mantissa  = 0;
    nm_info[1].fast_update_flag = (g_enable_fast_update_flag?1:0); /* since it is <256 section */

    nm_info[2].module_id        = 13;
    nm_info[2].name             = (uint8_t *)"MODULE_FOUR";
    nm_info[2].version          = 5;
    nm_info[2].module_size      = ( 0x12 * 1)+(0x12/2);
    nm_info[2].section_exponent = 0;
    nm_info[2].section_mantissa = 0;
    nm_info[2].compression      = 0;
    nm_info[2].mime_type        = (uint8_t *)"MIME_TYPE_0";
    nm_info[2].module_exponent  = 0;
    nm_info[2].module_mantissa  = 0;
    nm_info[2].fast_update_flag = (g_enable_fast_update_flag?1:0); /* since it is <256 section */

    nm_info[0].next = &nm_info[1];
    nm_info[1].next = &nm_info[2];
    nm_info[2].next = NULL;

    MHC_MOCK_MHC_CreateNMAppContainer(&nm_info[0],
                                      &app_container[0],
                                      &app_container_length);

    /* Push the AC data */
    section_info.application_id      = 1;
    section_info.module_id           = 0;
    section_info.version_number      = 6;
    section_info.section_number      = 0;
    section_info.last_section_number = 0;
    section_info.section_length      = app_container_length;
    section_info.section_data_ptr    = &app_container[0];

    MHC_MOCK_MHC_CreateSection(&section_info, &p_ac_data->section_data[0], &p_ac_data->section_size);
}

/** @link MHC_MOCK_MODULE_CreateSectionData() MHC_MOCK_MODULE_CreateSectionData() @endlink */
void MHC_MOCK_MODULE_CreateSectionData(uint16_t                    application_id,
                                       uint16_t                    module_id,
                                       uint8_t                     section_byte,
                                       uint8_t                    *p_section_data_ptr,
                                       uint8_t                     version_number,
                                       uint32_t                    last_section_number,
                                       uint16_t                    section_block_size,
                                       uint16_t                    last_section_size,
                                       bool                        alternate_sections,
                                       bool                        duplicate_sections,
                                       bool                        last_section_first,
                                       MHC_MOCK_SECTION_DATA      *p_mhc_section,
                                       uint32_t                   *p_max_sections)
{
    MHC_MOCK_SECTION_INFO   section_info;
    uint32_t                i;
    uint32_t                max_sections = last_section_number + 1;
    uint32_t                section_index = 0u;

    MHC_LOG_FN_ENTRY("MHC_MOCK_MODULE_CreateSectionData");

    memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));

    *p_max_sections = 0u;

    section_info.application_id      = application_id;
    section_info.last_section_number = last_section_number;
    section_info.module_id           = module_id;
    section_info.section_data        = section_byte;
    section_info.version_number      = version_number;
    section_info.section_data_ptr    = p_section_data_ptr;

    if (last_section_first)
    {
        section_info.section_number = section_info.last_section_number;
        section_info.section_length = last_section_size;

        MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                  section_info.section_number,
                  section_info.last_section_number,
                  section_info.section_length));

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &p_mhc_section[section_index].section_data[0],
                                   &p_mhc_section[section_index].section_size);

        section_index++;
    }

    if (alternate_sections)
    {
        /* Pump the mhc section data */
        for (i = 0; i < max_sections; i++)
        {
            if (i % 2) continue;
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO((": SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }

        /* Pump the mhc section data */
        for (i = 0; i < max_sections; i++)
        {
            if(!duplicate_sections)
            {
                if (!(i % 2)) continue;
            }
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }
    }
    else
    {
        for (i = 0; i < (uint32_t)(max_sections / 2); i++)
        {
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }
        if (duplicate_sections)
        {
            i = 0;
        }
        else
        {
            i = (uint32_t)(max_sections / 2);
        }

        for (; i < max_sections; i++)
        {
            section_info.section_number = i;
            section_info.section_data = i % 0xFF;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }
    }

    *p_max_sections = section_index;

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_MODULE_CreateMaxSectionData() MHC_MOCK_MODULE_CreateMaxSectionData() @endlink */
void MHC_MOCK_MODULE_CreateMaxSectionData(uint16_t                    application_id,
                                          uint16_t                    module_id,
                                          uint8_t                     section_byte,
                                          uint8_t                    *p_section_data_ptr,
                                          uint8_t                     version_number,
                                          uint32_t                    last_section_number,
                                          uint16_t                    section_block_size,
                                          uint16_t                    last_section_size,
                                          bool                        alternate_sections,
                                          bool                        duplicate_sections,
                                          bool                        last_section_first,
                                          MHC_MOCK_MIN_SECTION_DATA   *p_mhc_section)
{
    MHC_MOCK_SECTION_INFO   section_info;
    uint32_t                i;
    uint32_t                max_sections = last_section_number + 1;
    uint32_t                section_index = 0u;

    MHC_LOG_FN_ENTRY("MHC_MOCK_MODULE_CreateMaxSectionData");

    memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));
    section_info.application_id      = application_id;
    section_info.last_section_number = last_section_number;
    section_info.module_id           = module_id;
    section_info.section_data        = section_byte;
    section_info.version_number      = version_number;
    section_info.section_data_ptr    = p_section_data_ptr;

    if (last_section_first)
    {
        section_info.section_number = section_info.last_section_number;
        section_info.section_length = last_section_size;

        MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                  section_info.section_number,
                  section_info.last_section_number,
                  section_info.section_length));

        MHC_MOCK_MHC_CreateSection(&section_info,
                                   &p_mhc_section[section_index].section_data[0],
                                   &p_mhc_section[section_index].section_size);

        section_index++;
    }

    if (alternate_sections)
    {
        /* Pump the mhc section data */
        for (i = 0; i < max_sections; i++)
        {
            if (i % 2) continue;
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO((": SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }

        /* Pump the mhc section data */
        for (i = 0; i < max_sections; i++)
        {
            if(!duplicate_sections)
            {
                if (!(i % 2)) continue;
            }
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }
    }
    else
    {
        for (i = 0; i < (uint32_t)(max_sections / 2); i++)
        {
            section_info.section_number = i;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }

        if (duplicate_sections)
        {
            i = 0;
        }
        else
        {
            i = (uint32_t)(max_sections / 2);
        }

        for (; i < max_sections; i++)
        {
            section_info.section_number = i;
            section_info.section_data = i % 0xFF;
            if (i == section_info.last_section_number)
            {
                section_info.section_length = last_section_size;
            }
            else
            {
                section_info.section_length = section_block_size;
            }

            MML_INFO(("SecNum: %d LSecNum: %d SecLen: %d",
                      section_info.section_number,
                      section_info.last_section_number,
                      section_info.section_length));

            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_section[section_index].section_data[0],
                                       &p_mhc_section[section_index].section_size);

            section_index++;
        }
    }

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_MODULE_CreateOpenFilterSections() MHC_MOCK_MODULE_CreateOpenFilterSections() @endlink */
void MHC_MOCK_MODULE_CreateOpenFilterSections(uint16_t              application_id,
                                              uint8_t               section_byte,
                                              uint8_t               version_number,
                                              uint32_t              last_section_number,
                                              uint16_t              section_block_size,
                                              uint16_t              last_section_size,
                                              MHC_MOCK_SECTION_DATA *p_mhc_sections,
                                              uint16_t              num_sections)
{
    MHC_MOCK_SECTION_INFO   section_info;
    uint32_t                max_sections = (last_section_number + 1);
    uint32_t                section_index = 0u;
    uint32_t                loopvar;
    uint32_t                module_count = (sizeof(module_ids)/sizeof(module_ids[0]));
    uint32_t                section_number = 0u;

    MHC_LOG_FN_ENTRY("MHC_MOCK_MODULE_CreateOpenFilterSections");

    memset(&section_info, 0, sizeof(MHC_MOCK_SECTION_INFO));
    section_info.application_id      = application_id;
    section_info.last_section_number = last_section_number;
    section_info.section_data        = section_byte;
    section_info.version_number      = version_number;
    section_info.section_data_ptr    = NULL;

    while (section_index < num_sections)
    {
        section_info.section_number = (section_number % max_sections);
        if (section_info.section_number == section_info.last_section_number)
        {
            section_info.section_length = last_section_size;
        }
        else
        {
            section_info.section_length = section_block_size;
        }

        for (loopvar = 0u; loopvar < module_count; loopvar++)
        {
            section_info.module_id = module_ids[loopvar];

            p_mhc_sections->section_size = MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE;
            MHC_MOCK_MHC_CreateSection(&section_info,
                                       &p_mhc_sections[section_index].section_data[0],
                                       &p_mhc_sections[section_index].section_size);

            section_index++;
        }

        /* Increment section number */
        section_number++;
    }

    MHC_LOG_FN_EXITV();
}

/* note that every test suite should customize this value, if default value not accepted. */
void MHC_MOCK_MODULE_Activate_fast_update_flag (bool enable_fast_update_flag)
{
    g_enable_fast_update_flag = enable_fast_update_flag;
}

/** @link MHC_MOCK_SECTION_GetSectionBuffer() MHC_MOCK_SECTION_GetSectionBuffer() @endlink */
void MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE     section_type,
                                       MHC_MOCK_SECTION_DATA    **p_section_data)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_SECTION_GetSectionBuffer");

    *p_section_data = NULL;

    switch (section_type)
    {
        case MHC_MOCK_SECTION_TYPE_ROOT:
            if (false == f_mhc_mock_section_root_container_info.locked)
            {
                f_mhc_mock_section_root_container_info.locked = true;
                *p_section_data = f_mhc_mock_section_root_container_info.p_section_data;
            }
            else
            {
                MHC_LOG_ERROR(("Root section buffer not available"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_AC:
            if (false == f_mhc_mock_section_app_container_info.locked)
            {
                f_mhc_mock_section_app_container_info.locked = true;
                *p_section_data = f_mhc_mock_section_app_container_info.p_section_data;
            }
            else
            {
                MHC_LOG_ERROR(("AC section buffer not available"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_AC_UPDATE:
            if (false == f_mhc_mock_section_updated_app_container_info.locked)
            {
                f_mhc_mock_section_updated_app_container_info.locked = true;
                *p_section_data = f_mhc_mock_section_updated_app_container_info.p_section_data;
            }
            else
            {
                MHC_LOG_ERROR(("AC Update section buffer not available"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_MODULE_SECTION:
            if (false == f_mhc_mock_section_module_data_info.locked)
            {
                f_mhc_mock_section_module_data_info.locked = true;
                *p_section_data = f_mhc_mock_section_module_data_info.p_section_data;
            }
            else
            {
                MHC_LOG_ERROR(("Module section buffer not available"));
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_SECTION_GetMinSectionBuffer() MHC_MOCK_SECTION_GetMinSectionBuffer() @endlink */
void MHC_MOCK_SECTION_GetMinSectionBuffer(MHC_MOCK_MIN_SECTION_DATA    **p_section_data)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_SECTION_GetMinSectionBuffer");

    if (false == f_mhc_mock_section_min_section_info.locked)
    {
        f_mhc_mock_section_min_section_info.locked = true;
        *p_section_data = f_mhc_mock_section_min_section_info.p_section_data;
    }
    else
    {
        MHC_LOG_ERROR(("Minimum section buffer not available"));
    }

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_SECTION_ReleaseBuffer() MHC_MOCK_SECTION_ReleaseBuffer() @endlink */
void MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE     section_type,
                                    MHC_MOCK_SECTION_DATA    *p_section_data)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_SECTION_ReleaseBuffer");

    switch (section_type)
    {
        case MHC_MOCK_SECTION_TYPE_ROOT:
            if (true == f_mhc_mock_section_root_container_info.locked)
            {
                if (p_section_data == f_mhc_mock_section_root_container_info.p_section_data)
                {
                    f_mhc_mock_section_root_container_info.locked = false;
                }
            }
            else
            {
                MHC_LOG_ERROR(("Root section buffer not locked"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_AC:
            if (true == f_mhc_mock_section_app_container_info.locked)
            {
                if (p_section_data == f_mhc_mock_section_app_container_info.p_section_data)
                {
                    f_mhc_mock_section_app_container_info.locked = false;
                }
            }
            else
            {
                MHC_LOG_ERROR(("AC section buffer not locked"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_AC_UPDATE:
            if (true == f_mhc_mock_section_updated_app_container_info.locked)
            {
                if (p_section_data == f_mhc_mock_section_updated_app_container_info.p_section_data)
                {
                    f_mhc_mock_section_updated_app_container_info.locked = false;
                }
            }
            else
            {
                MHC_LOG_ERROR(("AC Update section buffer not locked"));
            }
            break;

        case MHC_MOCK_SECTION_TYPE_MODULE_SECTION:
            if (true == f_mhc_mock_section_module_data_info.locked)
            {
                if (p_section_data == f_mhc_mock_section_module_data_info.p_section_data)
                {
                    f_mhc_mock_section_module_data_info.locked = false;
                }
            }
            else
            {
                MHC_LOG_ERROR(("Module section buffer not locked"));
            }
            break;

        default:
            break;
    }

    MHC_LOG_FN_EXITV();
}

/** @link MHC_MOCK_SECTION_ReleaseMinBuffer() MHC_MOCK_SECTION_ReleaseMinBuffer() @endlink */
void MHC_MOCK_SECTION_ReleaseMinBuffer(MHC_MOCK_MIN_SECTION_DATA    *p_section_data)
{
    MHC_LOG_FN_ENTRY("MHC_MOCK_SECTION_ReleaseMinBuffer");

    if (true == f_mhc_mock_section_min_section_info.locked)
    {
        if (p_section_data == f_mhc_mock_section_min_section_info.p_section_data)
        {
            f_mhc_mock_section_min_section_info.locked = false;
        }
    }
    else
    {
        MHC_LOG_ERROR(("Minimum section buffer not locked"));
    }

    MHC_LOG_FN_EXITV();
}


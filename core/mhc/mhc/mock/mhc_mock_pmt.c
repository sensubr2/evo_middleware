
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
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

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"

/* MHC unit test includes */
#include "mhc_mock_pmt.h"

static void MHC_MOCK_PMT_AddStreamDummyData (
                    uint8_t **          pmt,
                    uint16_t *          section_length,
                    uint8_t             stream_type,
                    uint16_t            es_pid,
                    uint16_t            es_info_length,
                    uint8_t             es_info_data);

static void MHC_MOCK_PMT_AddMhcData (
                    uint8_t **                  pmt,
                    uint16_t *                  section_length,
                    MHC_PRIVATE_SECTION_INFO *  private_section_info );

/* This function set the stream type and descriptors based on the testcase id,
more test case can be added in future, ONLY THIS FUNCTION SHOULD BE EDITED */
static void MHC_MOCK_PMT_AddStreamType(
                    MHC_MOCK_PMT_INFO * pmt_info,
                    uint8_t **          pmt,
                    uint16_t *          section_length )
{
    MHC_PRIVATE_SECTION_INFO section_syntax;

    switch (pmt_info->testcase_id)
    {
        case MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC:
            /* Simple use case of having PMT with one video stream,
            2 audio stream and no private stream (NO MHC DATA) */
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x01,
                0x511,
                0x10,
                0xFE);
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x03,
                0x811,
                0x10,
                0xA1);
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x04,
                0x822,
                0x20,
                0xA2);
            break;

        case MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1:
        case MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1_AUDIO_1MHC_PID2:
            /* Use case to have, V + A1 + MHC1 (in one loop) */
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x01,
                0x511,
                0x10,
                0xFE);
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x03,
                0x811,
                0x10,
                0xA1);
            memset((uint8_t *)&section_syntax, 0, sizeof(section_syntax));
            section_syntax.data_broadcast_id = 0x10B;
            if (MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1 == pmt_info->testcase_id)
            {
                section_syntax.pid = 0xAC;
            }
            else
            {
                section_syntax.pid = 0xAE;
            }
            section_syntax.section_syntax[0] = 0x02;
            section_syntax.usage[0] = 0x01;
            section_syntax.contains_root[0] = 0x01;
            section_syntax.xtv_flags[0] = 0x00;
            section_syntax.timeout_mantissa[0] = 0x2;
            section_syntax.timeout_exponent[0] = 0x5;
            section_syntax.data_byte_length[0] = 0x05;
            section_syntax.data_byte_data[0] = 0xDD;
            MHC_MOCK_PMT_AddMhcData(
                pmt,
                section_length,
                &section_syntax );
           MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x04,
                0x822,
                0x20,
                0xA2);
            break;

        case MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC:
            /* Use case to have, V + A1 + MHC1 + MHC2 */
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x01,
                0x511,
                0x10,
                0xFE);
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x03,
                0x811,
                0x10,
                0xA1);
            memset((uint8_t *)&section_syntax, 0, sizeof(section_syntax));
            section_syntax.data_broadcast_id = 0x10B;
            section_syntax.pid = 0xAC;
            section_syntax.section_syntax[0] = 0x02;
            section_syntax.usage[0] = 0x01;
            section_syntax.contains_root[0] = 0x01;
            section_syntax.xtv_flags[0] = 0x00;
            section_syntax.timeout_mantissa[0] = 0x2;
            section_syntax.timeout_exponent[0] = 0x5;
            section_syntax.data_byte_length[0] = 0x05;
            section_syntax.data_byte_data[0] = 0xDD;
            MHC_MOCK_PMT_AddMhcData(
                pmt,
                section_length,
                &section_syntax );
            section_syntax.data_broadcast_id = 0x10B;
            section_syntax.pid = 0xAB;
            section_syntax.section_syntax[0] = 0x02;
            section_syntax.usage[0] = 0x01;
            section_syntax.contains_root[0] = 0x01;
            section_syntax.xtv_flags[0] = 0x00;
            section_syntax.timeout_mantissa[0] = 0x2;
            section_syntax.timeout_exponent[0] = 0x5;
            section_syntax.data_byte_length[0] = 0x05;
            section_syntax.data_byte_data[0] = 0xDD;
            MHC_MOCK_PMT_AddMhcData(
                pmt,
                section_length,
                &section_syntax );
            MHC_MOCK_PMT_AddStreamDummyData (
                pmt,
                section_length,
                0x04,
                0x822,
                0x20,
                0xA2);
            break;

        default:
            printf("WARNING: Invalid test case ID, NO STREAM TYPE ADDED [%d]\n", pmt_info->testcase_id);
            /* do nothing */
            break;
    }
}

static void MHC_MOCK_PMT_AddStreamDummyData (
                    uint8_t **          pmt,
                    uint16_t *          section_length,
                    uint8_t             stream_type,
                    uint16_t            es_pid,
                    uint16_t            es_info_length,
                    uint8_t             es_info_data)
{
    uint16_t i;

    **pmt = stream_type;
    (*pmt)++;
    (*section_length)++;

    /* video es pid */
    es_pid = es_pid & 0x1FFF;
    **pmt = (0x07 << 5) | (es_pid >> 8);
    (*pmt)++;
    **pmt = es_pid & 0xFF;
    (*pmt)++;
    (*section_length) += 2;

    /* ES info length */
    es_info_length = es_info_length & 0xFFF;
    **pmt = (0x0F << 4) | (es_info_length >> 8);
    (*pmt)++;
    **pmt = es_info_length & 0xFF;
    (*pmt)++;
    (*section_length) += 2;

    /* Dummy data for es info descriptor */
    for (i = 0; i < es_info_length; i++)
    {
        **pmt = es_info_data;
        (*pmt)++;
        (*section_length)++;
    }
}

/* It is assumed inner loop will always be pointer to array of size MAX_SECTION_SYNTAX_IN_ONE_DBID */
static void MHC_MOCK_PMT_AddMhcData (
                    uint8_t **                  pmt,
                    uint16_t *                  section_length,
                    MHC_PRIVATE_SECTION_INFO *  private_section_info )
{
    uint16_t        i, j;
    uint16_t        pid;
    uint16_t        desc_length = 0;
    uint16_t        data_loop_length = 0;

    /* Private stream type */
    **pmt = 0x05;
    (*pmt)++;
    (*section_length)++;

    /* root pid */
    pid = private_section_info->pid & 0x1FFF;
    **pmt = (0x07 << 5) | (pid >> 8);
    (*pmt)++;
    **pmt = pid & 0xFF;
    (*pmt)++;
    (*section_length) += 2;

    /* ES info length */
    desc_length = desc_length & 0xFFF;
    **pmt = (0x0F << 4) | (desc_length >> 8);
    (*pmt)++;
    **pmt = desc_length & 0xFF;
    (*pmt)++;
    (*section_length) += 2;

    /* Add data broadcast ID (DBID) */
    **pmt = 0x66;
    (*pmt)++;
    (*section_length)++;

    /* Descriptor Length set to zero */
    **pmt = 0x00;
    (*pmt)++;
    (*section_length)++;

    /* DB ID */
    **pmt = (private_section_info->data_broadcast_id >> 8);
    (*pmt)++;
    **pmt = private_section_info->data_broadcast_id & 0xFF;
    (*pmt)++;
    (*section_length) += 2;

    for (i = 0; i < MAX_SECTION_SYNTAX_IN_ONE_DBID; i++)
    {
        if (private_section_info->section_syntax[i] == 0)
        {
            continue;
        }

        /* Add root details */
        /* CNP Section type */
        **pmt = private_section_info->section_syntax[i];
        (*pmt)++;
        (*section_length)++;
        desc_length++;

        /* loop length */
        data_loop_length = 4 + private_section_info->data_byte_length[i];
        **pmt = data_loop_length & 0xFF;
        (*pmt)++;
        (*section_length)++;
        desc_length++;

        /* Usage */
        **pmt = (private_section_info->usage[i] >> 8);
        (*pmt)++;
        **pmt = private_section_info->usage[i] & 0xFF;
        (*pmt)++;
        (*section_length) += 2;
        desc_length += 2;

        /* Flags, forcefully enable contains_root */
        **pmt =     (0x07 << 5) |
                    ((private_section_info->contains_root[i] & 0x01) << 4) |
                    (private_section_info->xtv_flags[i] & 0x0F);
        (*pmt)++;
        (*section_length)++;
        desc_length++;

        /* Timeout values */
        **pmt =     ((private_section_info->timeout_mantissa[i] & 0x07) << 5) |
                    (private_section_info->timeout_exponent[i] & 0x1F);
        (*pmt)++;
        (*section_length)++;
        desc_length++;

        for (j = 0; j < private_section_info->data_byte_length[i]; j++)
        {
            **pmt = private_section_info->data_byte_data[i];
            (*pmt)++;
        }
        (*section_length) += private_section_info->data_byte_length[i];
        desc_length += private_section_info->data_byte_length[i];
    }

    /* Update the desc length */
    (*pmt) -= (desc_length + 3);
    **pmt = (desc_length + 2) & 0xFF;

    /* Update the es info length */
    (*pmt) -= 3;
    desc_length += 4;
    **pmt = (desc_length >> 8);
    (*pmt)++;
    **pmt = (desc_length & 0xFF);
    (*pmt)++;
    (*pmt) += desc_length;
}

/* Caller should assign memory to pmt_section, it should be enough to strore
entire pmt data. */
void MHC_MOCK_PMT_CreateSection (
                    MHC_MOCK_PMT_INFO * pmt_info,
                    uint8_t *           pmt_section,
                    uint16_t *          pmt_section_length )
{
    uint8_t *       pmt = pmt_section;
    uint8_t *       section_length_pointer = NULL;
    uint16_t        section_length = 0;
    uint16_t        i = 0;

    /* Set the table ID */
    *pmt = 0x02;
    pmt++;

    /* Preserve pointer to store section length latter */
    section_length_pointer = pmt;
    pmt += 2;

    /* Store program number */
    *pmt = pmt_info->program_number >> 8;
    pmt++;
    *pmt = pmt_info->program_number & 0xFF;
    pmt++;
    section_length += 2;

    /* Version number with other fields */
    *pmt = (0x03 << 6) | (pmt_info->version_number << 1) | 0x01;
    pmt++;
    section_length++;

    /* Section number & last section number */
    *pmt = pmt_info->section_number;
    pmt++;
    *pmt = pmt_info->last_section_number;
    pmt++;
    section_length += 2;

    /* PCR PID */
    *pmt = (0x07 << 5) | (pmt_info->pcr_pid >> 8);
    pmt++;
    *pmt = pmt_info->pcr_pid & 0xFF;
    pmt++;
    section_length += 2;

    /* Program info loop */
    *pmt = (0x0F << 4) | (pmt_info->program_info_length >> 8);
    pmt++;
    *pmt = pmt_info->program_info_length & 0xFF;
    pmt++;
    section_length += 2;

    /* add some data for program info loop, this is never used for MHC */
    for (i = 0; i < pmt_info->program_info_length; i++)
    {
        *pmt = pmt_info->program_info_data;
        pmt++;
        section_length++;
    }

    /* Based on test case ID add data to the pmt */
    MHC_MOCK_PMT_AddStreamType(pmt_info, &pmt, &section_length);

    /* Update CRC field, not worried about CRC as this is ignore by evolution.
    Check done only in driver. */
    *pmt = 0xDE;
    pmt++;
    *pmt = 0xAD;
    pmt++;
    *pmt = 0xBE;
    pmt++;
    *pmt = 0xEF;
    pmt++;
    section_length += 4;

    /* Finally update the section length */
    *section_length_pointer = (0x0B << 4) | (section_length >> 8);
    section_length_pointer++;
    *section_length_pointer = section_length & 0xFF;

    *pmt_section_length = (section_length + 3);

}


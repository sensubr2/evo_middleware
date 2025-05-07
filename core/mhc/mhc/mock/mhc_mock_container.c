
/* ANSI include */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* system include */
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

/* MHC include */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"

/* MHC unit test include */
#include "mhc_mock_container.h"

/* Caller should assign memory to store root container, it should be enough to strore
entire root container. */
void MHC_MOCK_MHC_CreateRootContainer (
                    MHC_MOCK_ROOT_CONTAINER_INFO *  root_container_info,
                    uint8_t *                       root_container,
                    uint16_t *                      root_container_length )
{
    uint8_t *                       rc = root_container;
    MHC_MOCK_ROOT_CONTAINER_INFO *  rc_loop;
    uint8_t                         app_count = 0;
    uint16_t                        app_list_length = 0;
    uint16_t                        br_length = 0;
    uint16_t                        app_nm_offset = 0;
    uint8_t                         application_length;

    (*root_container_length) = 0;

    /* Count the number of applications, lengths of app list and binary repository */
    rc_loop = root_container_info;
    while (rc_loop)
    {
        br_length += (strlen((const char *)rc_loop->name) + 1);
        app_count++;
        rc_loop = rc_loop->next;
    }

    /* Total bytes within application list sub container (6) */
    app_list_length = (app_count * 6) + 1;

    /* Start container building, first is container_syntex */
    *rc = 0x00;
    rc++;
    (*root_container_length)++;

    /* number of sub containers */
    *rc = 0x02;
    rc++;
    (*root_container_length)++;

    /* Add App list sc */
    *rc = 0x01;
    rc++;
    (*root_container_length)++;

    *rc = 0x00;
    rc++;
    *rc = 0x01;
    rc++;
    (*root_container_length) += 2;

    *rc = (16 >> 8); /* 2 sc + cont syntx + num of sc */
    rc++;
    *rc = (16 & 0xFF);
    rc++;
    (*root_container_length) += 2;

    *rc = (app_list_length >> 8);
    rc++;
    *rc = (app_list_length & 0xFF);
    rc++;
    (*root_container_length) += 2;

    /* Add binary repository sc */
    *rc = 0x0B;
    rc++;
    (*root_container_length)++;

    *rc = 0x00;
    rc++;
    *rc = 0x01;
    rc++;
    (*root_container_length) += 2;

    *rc = ( (16 + app_list_length) >> 8);
    rc++;
    *rc = ( (16 + app_list_length) & 0xFF);
    rc++;
    (*root_container_length) += 2;

    *rc = (br_length >> 8);
    rc++;
    *rc = (br_length & 0xFF);
    rc++;
    (*root_container_length) += 2;


    /* Container body */

    /* App list sc */
    *rc = app_count;
    rc++;
    (*root_container_length)++;

    app_nm_offset = 0;
    rc_loop = root_container_info;
    while (rc_loop)
    {
        *rc = ((app_nm_offset >> 8u) & 0xFFu);
        rc++;
        *rc = (app_nm_offset & 0xFFu);
        rc++;
        (*root_container_length) += 2;

        *rc = rc_loop->id;
        rc++;
        (*root_container_length)++;

        *rc =   (0x07 << 5) |
                ((rc_loop->component_tag == 0 ? 0 : 1) << 4) |
                (rc_loop->block_size >> 8);
        rc++;
        (*root_container_length)++;

        *rc = (rc_loop->block_size & 0xFF);
        rc++;
        (*root_container_length)++;

        if (rc_loop->component_tag != 0)
        {
            *rc = rc_loop->component_tag & 0xFF;
        }
        else
        {
            *rc = 0xFF;
        }
        rc++;
        (*root_container_length)++;

        app_nm_offset += (strlen((const char *)rc_loop->name) + 1);
        rc_loop = rc_loop->next;
    }

    /* Store br sc */
    rc_loop = root_container_info;
    while (rc_loop)
    {
        /* Include NULL termination for string in application length */
        application_length = (strlen((const char *)rc_loop->name) + 1);
        strncpy((char *)rc, (const char *)rc_loop->name, application_length);

        rc += application_length;
        *root_container_length += application_length;

        rc_loop = rc_loop->next;
    }
}

/* Caller should assign memory to store root container, it should be enough to strore
entire root container. */
void MHC_MOCK_MHC_CreateNMAppContainer (
                    MHC_MOCK_NM_INFO *  nm_info,
                    uint8_t *           app_container,
                    uint16_t *          app_container_length )
{
    uint8_t *           nmac = app_container;
    uint16_t            i = 0;
    MHC_MOCK_NM_INFO *  nmac_loop;
    uint8_t             mod_count = 0;
    uint16_t            br_length = 0;
    uint32_t            mod_nm_offset[50] = {0U};
    uint32_t            mod_mt_offset[50] = {0U};
    uint32_t            total_nmsc_length = 0;

    (*app_container_length) = 0;

    /* Count the number of applications, lengths of app list and binary repository */
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        mod_nm_offset[mod_count] = br_length;
        br_length += (strlen((const char *)nmac_loop->name) + 1);

        mod_mt_offset[mod_count] = br_length;
        br_length += (strlen((const char *)nmac_loop->mime_type) + 1);

        mod_count++;
        total_nmsc_length += 15;
        nmac_loop = nmac_loop->next;
    }
    /* Start container building, first is container_syntex */
    *nmac = 0x00;
    nmac++;
    (*app_container_length)++;

    /* number of sub containers */
    *nmac = 0x03;
    nmac++;
    (*app_container_length)++;

    /* Add NM list sc */
    *nmac = 0x04;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x01;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) >> 8);
    nmac++;
    *nmac = ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (total_nmsc_length >> 8) & 0xFF;
    nmac++;
    *nmac = (total_nmsc_length & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    /* Add binary repository sc */
    *nmac = 0x0B;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x02;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) + total_nmsc_length) >> 8);
    nmac++;
    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) + total_nmsc_length) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (br_length >> 8);
    nmac++;
    *nmac = (br_length & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    /* ULive00877273 */
    /* Add uncompressed sc */
    *nmac = 0x0E;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x03;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) + total_nmsc_length + br_length) >> 8);
    nmac++;
    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * 3/*no., of sc*/)) + total_nmsc_length + br_length) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (9 >> 8);
    nmac++;
    *nmac = (9 & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    /* Container body */

    /* Start container building, first is receiver_bitmask_length & reserved */
    *nmac = 0x00 | 0x3F;
    nmac++;
    (*app_container_length)++;

    /* num_records */
    *nmac = ((mod_count >> 8) & 0xFF);
    nmac++;
    *nmac = (mod_count & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    mod_count = 0;
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        *nmac = ((mod_nm_offset[mod_count] >> 8) & 0xFF);
        nmac++;
        *nmac = (mod_nm_offset[mod_count] & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = ((mod_mt_offset[mod_count] >> 8) & 0xFF);
        nmac++;
        *nmac = (mod_mt_offset[mod_count] & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = ((nmac_loop->module_id >> 8) & 0xFF);
        nmac++;
        *nmac = (nmac_loop->module_id & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = nmac_loop->version;
        nmac++;
        (*app_container_length)++;

        *nmac = ((nmac_loop->module_size >> 28) & 0x0F);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 20) & 0xFF);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 12) & 0xFF);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 4) & 0xFF);
        nmac++;

        /*
         * LSB bit0 - module compressed flag
         * LSB bit1 - fast acquisition_flag
         * LSB bit2~3 - reserved wit value zero
         */
        *nmac = ((nmac_loop->module_size & 0x0F) << 4) | ((nmac_loop->fast_update_flag & 0x01) << 1) | (nmac_loop->compression & 0x01);
        nmac++;
        (*app_container_length) += 5;

        *nmac = ((nmac_loop->module_mantissa & 0x0F) << 4) | (nmac_loop->module_exponent & 0x0F);
        nmac++;
        (*app_container_length)++;

        *nmac = ((nmac_loop->section_mantissa & 0x0F) << 4) | (nmac_loop->section_exponent & 0x0F);
        nmac++;
        (*app_container_length)++;

        mod_count++;
        nmac_loop = nmac_loop->next;
    }

    /* Store br sc */
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        for (i = 0; i < strlen((const char *)nmac_loop->name); i++)
        {
            *nmac = nmac_loop->name[i];
            nmac++;
            (*app_container_length)++;
        }
        *nmac = 0x00;
        nmac++;
        (*app_container_length)++;

        for (i = 0; i < strlen((const char *)nmac_loop->mime_type); i++)
        {
            *nmac = nmac_loop->mime_type[i];
            nmac++;
            (*app_container_length)++;
        }
        *nmac = 0x00;
        nmac++;
        (*app_container_length)++;

        nmac_loop = nmac_loop->next;
    }

/* ULive00877273 */
/* Store uncompressed sc */
/*
compressed_modules_sc() {
    num_records                         -> 1            (16 bits)
    for (i=0; i<num_records; i++) {
        module_id                       -> 13           (16 bits)
        module_compression              -> 1            (4 bits)
        uncompressed_size               -> 0xC4F108AE8  (36 bits)
    }
}
*/
    *nmac = (0x1 >> 8) & 0xFF;
    nmac++;
    *nmac = 0x1 & 0xFF;
    nmac++;
    *nmac = (13 >> 8) & 0xFF;
    nmac++;
    *nmac = (13 & 0xFF) & 0xFF;
    nmac++;
    *nmac = (((0x1 << 4) & 0xF0) | (0xC & 0x0F));
    nmac++;
    *nmac = 0x4F;
    nmac++;
    *nmac = 0x10;
    nmac++;
    *nmac = 0x8A;
    nmac++;
    *nmac = 0xE8;
    nmac++;
    (*app_container_length) += 9;
}


/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file nvutil.c
*  \brief Utils fuction to deal with Application NVRAM
*
*  \author Kunal Kishor
*
*******************************************************************************/

/* System includes */
#include <string.h>
#include <stdlib.h>
#include <assert.h>

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "api_ffs.h"
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apinvram.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "storage_debug.h"
#include "nvram.h"
#include "storage_config.h"
#include "storage_ffs.h"
#include "nvutil.h"
#include "nvcfg.h"
#include "nvmap.h"
/* Extern all Client APIs in clientdef.h */
#include "client_cfg.h"
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#define FRONT_END_TYPE_VALIDITY_MASK (0xF0000000)
#define INVALID_FRONT_END (0xF)

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This macro checks and returns whether Nvram version has changed */
#define IS_DATA_VERSION_CHANGED(update_version,format_version)   (((update_version != EPGE_NVRAM_UPDATE_VERSION) || \
                                                                   (format_version != EPGE_NVRAM_VERSION))?TRUE : FALSE)
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

#ifdef FEATURE_FFS
static void GetFileNameFromFileType(_in_ FILE_TYPE file_type,_out_ UBYTE *file_name);
#endif

#ifdef ENABLE_LP64_SUPPORT
void NvUtil_BufferToPipSettings(_in_ BYTE *data, _out_ NVRAM_PIP_SETTINGS *nv_pip_settings);
#endif /* ENABLE_LP64_SUPPORT */

/*  Compute a 7 bit checksum */
UBYTE CheckSum(_in_ const void *data, _in_ USHORT len)
{
    UBYTE sum = 0xCA;
    BYTE  *data_local;

    data_local =(BYTE *)data;

    /* Don't include the checksum in the checksum */
    len--;
    data_local++;

    for( ; len > 0; len--)
    {
        sum +=(UBYTE)*(data_local++);
    }

    /* keep only last 7 bits as checksum */
    sum &= 0x7f;

    return(sum);
}


#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function checks and sets the mask for the mapper to run */
STATUS NvUtil_IsMapperNeedsToRun(_in_ BOOLEAN is_header_corrupted,_in_ BOOLEAN is_data_size_invalid,_out_ NV_TLV_MAPPER_MASK *mapper_to_run )
{
    STATUS status         = OK;
    NVRAM_HEADER_INFO hdr = {0};

    status = NVRAM_GetTlvVersionInfo(&hdr);

    if (OK == status)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_IsMapperNeedsToRun() ","format_version[%d] update_version[%d] setup_done[%d] ",
                   hdr.format_version, hdr.update_version, hdr.setup_done));

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_IsMapperNeedsToRun() ","client format version[%d]  client update version [%d] ",
                   EPGE_NVRAM_VERSION, EPGE_NVRAM_UPDATE_VERSION));

        if (IS_DATA_VERSION_CHANGED(hdr.update_version,hdr.format_version) || is_header_corrupted || is_data_size_invalid)
        {
            *mapper_to_run |= RUN_TLV_DATA_MAPPER;
        }

        if (hdr.tlv_version < EPGE_TLV_VERSION)
        {
            *mapper_to_run |= RUN_TLV_HEADER_MAPPER;
        }
    }
    else
    {
        status = ERROR;
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,"NvUtil_IsMapperNeedsToRun() ","NVRAM_GetTlvVersionInfo failed"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_IsMapperNeedsToRun() : mapper_to_run= %s ",
              (*mapper_to_run != RUN_NO_MAPPER) ? (((*mapper_to_run & RUN_TLV_DATA_MAPPER) & RUN_TLV_HEADER_MAPPER) ? "RUN BOTH TLV DATA AND HEADER MAPPER"
              : ((*mapper_to_run & RUN_TLV_DATA_MAPPER) ? "RUN TLV DATA MAPPER" : "RUN TLV HEADER MAPPER")) : "Don't Run Any Mapper"));


    return status;
}

void NvUtil_UpdateNVRAMVersion(void)
{
    STATUS status                                = ERROR;
    NVRAM_HEADER_INFO nv_hdr                     = {0};
    STORAGE_COMPONENT_INFO *software_diagnostics = NULL;

    status = NVRAM_GetNvHeaderInfo(&nv_hdr);
    if (OK == status)
    {
        nv_hdr.update_version = EPGE_NVRAM_UPDATE_VERSION;
        nv_hdr.format_version = EPGE_NVRAM_VERSION;
        nv_hdr.tlv_version    = EPGE_TLV_VERSION;
        software_diagnostics  = STORAGECONFIG_GetSoftwareVersionInfo();

            if (0 != strncmp((const char *)nv_hdr.sw_version, (const char *)software_diagnostics->component_version_id,
                sizeof(nv_hdr.sw_version)))
            {
                strncpy((char *)nv_hdr.prev_sw_version, (const char *)nv_hdr.sw_version,
                    sizeof(nv_hdr.prev_sw_version));
                strncpy((char *)nv_hdr.sw_version, (const char *)software_diagnostics->component_version_id,
                    sizeof(nv_hdr.sw_version));
            }


        status = NVRAM_PutNvHeaderInfo(&nv_hdr);
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_UpdateNVRAMVersion()"," header  read failed"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_UpdateNVRAMVersion() ","status[%d]  ", status));
}

STATUS NvUtil_AllocateAndReadNVRAM(UBYTE **data, _in_ USHORT offset, _in_ USHORT size)
{
    STATUS status = ERROR;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    *data = (UBYTE *)APIMalloc((size_t)size);
    if (*data != NULL)
    {
        memset((void *)*data, 0x00, (size_t)size);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        NvUtil_GetItemNameFromNonTLVItemId(NV_ALL_USER_SETTINGS, nv_item_name);
        status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, size, (void *)*data,
            nv_item_name);
#else
        status = APIReadNVRAM(EPG_AREA_NVRAM, offset, size, (void *)*data);
#endif

        if (OK != status)
        {
            API_MEM_FREE(data);
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"NvUtil_AllocateAndReadNVRAM() ","APIMalloc fails",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_AllocateAndReadNVRAM() ","status[%d] size[%d]", status,size));
    return status;
}

STATUS NvUtil_RecoverNvRamVersionCorruption (void)
{
    NVRAM_HEADER_INFO nv_hdr = {0};
    STATUS status = OK;
    STORAGE_COMPONENT_INFO *software_diagnostics = NULL;
#ifdef NV_RESET_ITEMS
    NVRAM_RESET_SETTINGS reset_settings_array[] = NV_RESET_ITEMS;
#else
    NVRAM_RESET_SETTINGS *reset_settings_array = NULL;
#endif

    nv_hdr.update_version = EPGE_NVRAM_UPDATE_VERSION;
    nv_hdr.format_version = EPGE_NVRAM_VERSION;
    nv_hdr.tlv_version = EPGE_TLV_VERSION;
    /* Setup done is made TRUE because version corruption can happen even when roll forward
    where FTI screen should not be shown */
    nv_hdr.setup_done = TRUE;
    if (reset_settings_array != NULL)
        nv_hdr.reset_version = NELEMENTS(reset_settings_array);

    software_diagnostics = STORAGECONFIG_GetSoftwareVersionInfo();

        if (0 != strncmp((const char *)nv_hdr.sw_version, (const char *)software_diagnostics->component_version_id,
            sizeof(nv_hdr.sw_version)))
        {
            strncpy((char *)nv_hdr.prev_sw_version, (const char *)nv_hdr.sw_version,
                sizeof(nv_hdr.prev_sw_version));
            strncpy((char *)nv_hdr.sw_version, (const char *)software_diagnostics->component_version_id,
                sizeof(nv_hdr.sw_version));
        }

    status  = NVRAM_PutNvHeaderInfo(&nv_hdr);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_RecoverNvRamVersionCorruption ","status = [0x%x]", status));
    return status;
}
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

/* This function updates the checksum for the nvram header */
void NvUtil_UpdateHeader( _in_ UBYTE * nvram_buff, _in_out_ USHORT * nvram_offset, _in_ TABLE_HEADER_T *nv_hdr)
{
    UBYTE hdr_buff[MAX_HEADER_SIZE] = {0};

    if(NULL != nvram_buff)
    {
        NvUtil_HeaderToBuffer(hdr_buff, nv_hdr);

        /*Put the valid checksum */
        SET_INUSE(hdr_buff, 1);
        SET_CHECKSUM(hdr_buff, CheckSum(hdr_buff, nv_hdr->hsize));

        memcpy( nvram_buff + *nvram_offset, hdr_buff, nv_hdr->hsize );

        *nvram_offset += nv_hdr->hsize;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_UpdateHeader","item id [%d]  f_nv_mapper_info.new_offset=[%d]",
                   nv_hdr->tag, *nvram_offset));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,"NvUtil_UpdateHeader","nvram_buff is NULL"));
    }

}


STATUS NvUtil_GetPinControlNvIndex(PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT no_of_rec = 0;
    USHORT counter = 0;
    STORAGE_NVRAM_PIN_CONTROL nv_pin_control = {0};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NV_ITEM_DESC nv_desc = {0};
#else
    NVRAM_ITEM_DESCR nv_desc = {0};
#endif

    if (nv_index != NULL)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetPinControlNvIndex"," pin_type[%d]",pin_item_type));
        CLIENT_GetPinControlTypeOrder(&nv_pin_control.no_of_items, (void**)&nv_pin_control.item_type);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvUtil_GetPinControlNvIndex <client_info> Num[%d]", nv_pin_control.no_of_items));

            for (counter = 0; counter < nv_pin_control.no_of_items; ++counter)
            {
                if (nv_pin_control.item_type[counter] == pin_item_type)
                {
                    break;
                }
            }

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetPinControlNvIndex"," NvIndex[%d]", counter));
            if (counter < nv_pin_control.no_of_items)
            {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
                status = NVRAM_GetDescriptorByItemID(E_NV_PIN_CONTROL, &nv_desc);
                no_of_rec = nv_desc.no_of_rec;
#else
                status = NVRAM_GetDescriptorByItemID(NV_PIN_CONTROL, &nv_desc);
                no_of_rec = nv_desc.num_elements;
#endif
                if (counter < no_of_rec)
                {
                    *nv_index = counter;
                    status = OK;
                }
            }

    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetPinControlNvIndex"," returned status[%d]", status));
    return status;
}

void NvUtil_WriteChecksumInBuffer(_in_out_ void *data, _in_ USHORT len)
{
    UBYTE check_sum = 0;
    UBYTE ch = 0;

    /*calculate the check-sum*/
    check_sum = CheckSum(data, len);

    SET_INUSE(&ch, 1);
    SET_CHECKSUM(&ch, check_sum);

    /*copy the check-sum and inuse byte */
    memcpy(data, &ch, sizeof(UBYTE));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"WriteChecksumInBuffer() ","integrity check-sum inuse=[%d] check_sum=[%d]",
        ch, check_sum));
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts packed buffer to NVRAM_VERSION structure */
void NvUtil_BufferToVersion(BYTE *data, NVRAM_VERSION *version)
{
    USHORT offset = 0;

    NVRAM_COPY(&(version->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->format_version),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->update_version),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->setup_done),          data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_VERSION structure to packed buffer */
void NvUtil_VersionToBuffer(BYTE *data,const NVRAM_VERSION *version)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(version->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(version->format_version),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(version->update_version),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(version->setup_done),          offset, NVRAM_BYTE);
}
#endif

void NvUtil_HeaderToBuffer(UBYTE *data, TABLE_HEADER_T *nv_header)
{
    USHORT offset = 0;
    USHORT nv_idx = 0;
    USHORT var_count = 0;

    NVRAM_COPY(data+offset, &(nv_header->checksum),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_header->hsize),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_header->tag),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_header->dsize),         offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(nv_header->no_of_rec),     offset, NVRAM_SHORT);
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    NVRAM_COPY(data+offset, &(nv_header->tlv_sign),      offset, TLV_SIGN_LENGTH * NVRAM_BYTE);
#endif


    var_count = (nv_header->hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;
    for (nv_idx = 0; nv_idx < var_count; nv_idx++)
    {
        NVRAM_COPY(data+offset, &(nv_header->var_ele_offset[nv_idx]), offset, NVRAM_SHORT);
    }
}


STATUS NvUtil_BufferToHeader(_in_ UBYTE *data,_in_ TABLE_HEADER_T *nv_header)
{
    STATUS status       = ERROR;
    USHORT nv_offset    = 0;
    USHORT nv_idx       = 0;
    USHORT var_count    = 0;
    USHORT max_var_size = MAX_VARAIBLE_LENGTH;

    NVRAM_COPY(&(nv_header->checksum), data+nv_offset,  nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_header->hsize), data+nv_offset,     nv_offset, NVRAM_BYTE);
    if (IS_CHECKSUM_VALID(data, nv_header->hsize))
    {
        NVRAM_COPY(&(nv_header->tag), data+nv_offset,       nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(nv_header->dsize), data+nv_offset,     nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(nv_header->no_of_rec), data+nv_offset, nv_offset, NVRAM_SHORT);
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        NVRAM_COPY(&(nv_header->tlv_sign),  data+nv_offset, nv_offset, TLV_SIGN_LENGTH * NVRAM_BYTE);
#endif



        var_count = (nv_header->hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;

        /*This is required , if wrong memory is accessed , var count could be be
        junk .In this scenario invalid offset will accesed & result in crash */
        if (var_count <= max_var_size)
        {
            for (nv_idx = 0; nv_idx < var_count; nv_idx++)
            {
                NVRAM_COPY(&(nv_header->var_ele_offset[nv_idx]), data+nv_offset,
                    nv_offset, NVRAM_SHORT);
            }
            status = OK;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_BufferToHeade","r item id [%d]", nv_header->tag));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvUtil_BufferToHeader"," Header is corrupted"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_BufferToHeader"," status: [%d]",status));
    return status;
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* This function puts the header data from memory to Legacy header format */
STATUS NvUtil_BufferToLegacyHeader(_in_ UBYTE *data,_in_ TABLE_HEADER_T *nv_header)
{
    STATUS status       = ERROR;
    USHORT nv_offset    = 0;
    USHORT nv_idx       = 0;
    USHORT var_count    = 0;
    USHORT max_var_size = MAX_VARAIBLE_LENGTH;

    NVRAM_COPY(&(nv_header->checksum), data+nv_offset,  nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_header->hsize), data+nv_offset,     nv_offset, NVRAM_BYTE);
    if (IS_CHECKSUM_VALID(data, nv_header->hsize))
    {
        NVRAM_COPY(&(nv_header->tag), data+nv_offset,       nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(nv_header->dsize), data+nv_offset,     nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(nv_header->no_of_rec), data+nv_offset, nv_offset, NVRAM_SHORT);

        var_count = (nv_header->hsize - DEFAULT_LEGACY_HEADER_SZ) / NVRAM_SHORT;

        /*This is required , if wrong memory is accessed , var count could be be
        junk .In this scenario invalid offset will accesed & result in crash */
        if (var_count <= max_var_size)
        {
            for (nv_idx = 0; nv_idx < var_count; nv_idx++)
            {
                NVRAM_COPY(&(nv_header->var_ele_offset[nv_idx]), data+nv_offset,
                    nv_offset, NVRAM_SHORT);
            }
            status = OK;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_BufferToLegacyHeader"," item id [%d]", nv_header->tag));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvUtil_BufferToLegacyHeader"," Header is corrupted"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_BufferToLegacyHeader"," status: [%d]",status));
    return status;
}
#endif

/* This function converts packed buffer to NVRAM_GENERAL_SETTINGS structure */
void NvUtil_BufferToGeneralSettings(BYTE *data, NVRAM_GENERAL_SETTINGS *general_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(general_settings->_inuse_and_checksum),         data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->reserved_byte),   data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->local_time_offset),           data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->banner_timeout),              data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->booked_program_alert_time),   data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY((general_settings->box_language.lang),            data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY(&(general_settings->auto_tune_option),            data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->no_subtitles_on_same_audio),  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->urgent_mail_on),              data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->region_id),                   data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->broadcaster_network_id),      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->PPV_password_on),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->current_currency_format_num), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->display_type),                data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->bouquet_id),                  data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->satcr_mode),                  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->num_of_lnb_config),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->active_ir_unit),              data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->remote_tv_enabled),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->ffs_list_start_index),        data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->emm_based_bouquet_offset),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->top_of_search_history),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->audio_routing),               data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->tv_type),                     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->pin_status),                  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->svc_list_mode),               data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->startup_entry_point_index),   data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY((general_settings->spare_bytes),                  data+offset, offset, NVRAM_NUM_SPARE_BYTES);
}

/* This function converts NVRAM_GENERAL_SETTINGS structure to packed buffer  */
void NvUtil_GeneralSettingsToBuffer (BYTE *data,const NVRAM_GENERAL_SETTINGS *general_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(general_settings->_inuse_and_checksum),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->reserved_byte),   offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->local_time_offset),           offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->banner_timeout),              offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->booked_program_alert_time),   offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, (general_settings->box_language.lang),            offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, &(general_settings->auto_tune_option),            offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->no_subtitles_on_same_audio),  offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->urgent_mail_on),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->region_id),                   offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->broadcaster_network_id),      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->PPV_password_on),             offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->current_currency_format_num), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->display_type),                offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->bouquet_id),                  offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->satcr_mode),                  offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->num_of_lnb_config),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->active_ir_unit),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->remote_tv_enabled),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->ffs_list_start_index),        offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->emm_based_bouquet_offset),    offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->top_of_search_history),       offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->audio_routing),               offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->tv_type),                     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->pin_status),                  offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset,&(general_settings->svc_list_mode),               offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->startup_entry_point_index),   offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, (general_settings->spare_bytes),                  offset, NVRAM_NUM_SPARE_BYTES);
}

void NvUtil_BufferToODUReprogramInfo(BYTE *data, const NV_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    USHORT offset = 0;
    NVRAM_COPY(&(odu_reprogram_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(odu_reprogram_info->dcss_data_version), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(odu_reprogram_info->odu_vendor_type), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(odu_reprogram_info->dcss_last_successful_stage_version), data+offset, offset, NVRAM_BYTE);
}

void NvUtil_ODUReprogramInfoToBuffer(BYTE *data, const NV_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    USHORT offset = 0;
    NVRAM_COPY(data+offset, &(odu_reprogram_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(odu_reprogram_info->dcss_data_version), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(odu_reprogram_info->odu_vendor_type), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(odu_reprogram_info->dcss_last_successful_stage_version), offset, NVRAM_BYTE);
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts packed buffer to NVRAM_FAVORITE_LIST structure */
void NvUtil_BufferToFavorite( BYTE *data, NVRAM_FAVORITE_CHANNEL *favorite_list ,USHORT rec_size)
{
    USHORT count = 0;
    USHORT offset = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(&(favorite_list[count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(favorite_list[count].user_id),             data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(favorite_list[count].pseudo_ch),           data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_FAVORITE_LIST structure to packed buffer  */
void NvUtil_FavoriteToBuffer( BYTE *data, const NVRAM_FAVORITE_CHANNEL *favorite_list, USHORT rec_size)
{
    USHORT count = 0;
    USHORT offset = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(data+offset, &(favorite_list[count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(favorite_list[count].user_id),             offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(favorite_list[count].pseudo_ch),           offset, NVRAM_SHORT);
    }
}

#else

/* This function converts packed buffer to NVRAM_FAVORITE_CHANNEL structure */
void NvUtil_BufferToFavoriteList(BYTE *data, NVRAM_FAVORITE_CHANNEL *favorite_list)
{
    USHORT fav_idx = 0;
    USHORT offset = 0;

    offset++; /*skip the checksum byte*/
    for (fav_idx = 0; fav_idx < EPGE_NV_MAX_FAV_SERVICES; fav_idx++)
    {
        NVRAM_COPY (&(favorite_list[fav_idx].pseudo_ch), data + offset, offset, NVRAM_SHORT);
        NVRAM_COPY (&(favorite_list[fav_idx].user_id), data + offset, offset, NVRAM_BYTE);
    }
}

/* This function converts NVRAM_FAVORITE_CHANNEL structure to packed buffer  */
void NvUtil_FavoriteToBufferList(BYTE *data, const NVRAM_FAVORITE_CHANNEL *favorite_list)
{
    USHORT fav_idx = 0;
    USHORT offset = 0;

    offset++; /*skip the checksum byte*/
    for(fav_idx = 0; fav_idx < EPGE_NV_MAX_FAV_SERVICES; fav_idx++)
    {
        NVRAM_COPY (data+offset, &(favorite_list[fav_idx].pseudo_ch), offset, NVRAM_SHORT);
        NVRAM_COPY (data+offset, &(favorite_list[fav_idx].user_id), offset, NVRAM_BYTE);
    }
}

#endif

void NvUtil_BufferToNVRAMHeaderInfo(BYTE *data, NVRAM_HEADER_INFO *nv_hdr )
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_hdr->_inuse_and_checksum),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hdr->format_version),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hdr->update_version),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hdr->reset_version),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hdr->tlv_version),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hdr->setup_done),              data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((nv_hdr->sw_version),               data+offset, offset, EPGE_MAX_SW_VERSION_SIZE);
    NVRAM_COPY((nv_hdr->prev_sw_version),          data+offset, offset, EPGE_MAX_SW_VERSION_SIZE);

}

/* This function converts NVRAM_BOX_INFO structure to packed buffer   */
void NvUtil_NVRAMHeaderInfoToBuffer(BYTE *data, NVRAM_HEADER_INFO *nv_hdr)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_hdr->_inuse_and_checksum),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hdr->format_version),          offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hdr->update_version),          offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hdr->reset_version),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hdr->tlv_version),             offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hdr->setup_done),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (nv_hdr->sw_version),               offset, EPGE_MAX_SW_VERSION_SIZE);
    NVRAM_COPY(data+offset, (nv_hdr->prev_sw_version),          offset, EPGE_MAX_SW_VERSION_SIZE);

}

void NvUtil_BufferToUser(BYTE *data, NVRAM_USER *user)
{
    USHORT offset = 0;

    NVRAM_COPY(&(user->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(user->user_name),           data+offset, offset, EPGE_NV_MAX_USER_NAME);
    if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
    {
        NVRAM_COPY(&(user->cloud_profile_id), data+offset, offset, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
    }
    if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
    {
        NVRAM_COPY(&(user->avatar_file_name), data+offset, offset, EPGE_NV_MAX_AVATAR_FILE_NAME);
    }
    if (EPGE_NV_MAX_AVATAR_ID > 0)
    {
        NVRAM_COPY(&(user->avatar_id), data+offset, offset, EPGE_NV_MAX_AVATAR_ID);
    }
}

/* This function converts NVRAM_USER structure to packed buffer  */
void NvUtil_UserToBuffer( BYTE *data, const NVRAM_USER *user)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(user->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(user->user_name),           offset, EPGE_NV_MAX_USER_NAME);
    if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
    {
        NVRAM_COPY(data+offset, &(user->cloud_profile_id), offset, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
    }
    if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
    {
        NVRAM_COPY(data+offset, &(user->avatar_file_name), offset, EPGE_NV_MAX_AVATAR_FILE_NAME);
    }
    if (EPGE_NV_MAX_AVATAR_ID > 0)
    {
        NVRAM_COPY(data+offset, &(user->avatar_id), offset, EPGE_NV_MAX_AVATAR_ID);
    }
}

/* This function converts packed buffer to NVRAM_USER structure */
void NvUtil_BufferToActiveUser( BYTE *data, NVRAM_ACTIVE_USER *active_user)
{
    USHORT offset = 0;

    NVRAM_COPY(&(active_user->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(active_user->user_id),             data+offset, offset, NVRAM_SHORT);
}

/* This function converts NVRAM_USER structure to packed buffer  */
void NvUtil_ActiveUserToBuffer( BYTE *data, NVRAM_ACTIVE_USER *active_user)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(active_user->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(active_user->user_id),             offset, NVRAM_SHORT);
}


/* This function converts packed buffer to NVRAM_DOLBY_DIGITAL_SETTINGS structure */
void NvUtil_BufferToDolbyDigitalSettings (BYTE *data, NVRAM_DOLBY_DIGITAL_SETTINGS *ddSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(ddSettings->_inuse_and_checksum),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(ddSettings->dolbyDigitalEnableStatus),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(ddSettings->dolbyDigitalOperationalMode),  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(ddSettings->audioOutputPreference),        data+offset, offset, NVRAM_BYTE);
}

void NvUtil_DolbyDigitalSettingsToBuffer (BYTE *data, NVRAM_DOLBY_DIGITAL_SETTINGS *ddSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(ddSettings->_inuse_and_checksum),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(ddSettings->dolbyDigitalEnableStatus),    offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(ddSettings->dolbyDigitalOperationalMode), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(ddSettings->audioOutputPreference),       offset, NVRAM_BYTE);
}

void NvUtil_BufferToLastTunedChannel(BYTE *data, NVRAM_LAST_TUNED_CHANNEL *lastTunedChannel)
{
    USHORT offset = 0;

    NVRAM_COPY(&(lastTunedChannel->_inuse_and_checksum),               data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(lastTunedChannel->last_tuned_ch),                     data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(lastTunedChannel->last_tuned_broadcaster_network_ch), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_LastTunedChannelToBuffer(BYTE *data, NVRAM_LAST_TUNED_CHANNEL *lastTunedChannel)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(lastTunedChannel->_inuse_and_checksum),               offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(lastTunedChannel->last_tuned_ch),                     offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(lastTunedChannel->last_tuned_broadcaster_network_ch), offset, NVRAM_SHORT);
}

/* This function converts packed xtv_settings to NVRAM_XTV_GENERAL_SETTINGS structure */
void NvUtil_BufferToXtvSettings(BYTE *data, NVRAM_XTV_GENERAL_SETTINGS *xtv_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(xtv_settings->_inuse_and_checksum),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(xtv_settings->disk_event_deletion_mode),  data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(xtv_settings->review_buffer_duration),    data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(xtv_settings->start_guard_time),          data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(xtv_settings->end_guard_time),            data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(xtv_settings->rb_start_time),             data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(xtv_settings->record_latency_duration),   data+offset, offset, NVRAM_LONG);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(xtv_settings->transfer_threshold),        data+offset, offset, NVRAM_BYTE);
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
}

/* This function converts NVRAM_XTV_GENERAL_SETTINGS structure to packed xtv_settings  */
void NvUtil_XtvSettingsToBuffer(BYTE *data, const NVRAM_XTV_GENERAL_SETTINGS *xtv_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(xtv_settings->_inuse_and_checksum),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(xtv_settings->disk_event_deletion_mode), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(xtv_settings->review_buffer_duration),   offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(xtv_settings->start_guard_time),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(xtv_settings->end_guard_time),           offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(xtv_settings->rb_start_time),            offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(xtv_settings->record_latency_duration),  offset, NVRAM_LONG);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, &(xtv_settings->transfer_threshold),       offset, NVRAM_BYTE);
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
}

/* This function converts packed buffer to NVRAM_BLOCKED_CHANNEL structure */
void NvUtil_BufferToBlocked(BYTE *data, NVRAM_BLOCKED_CHANNEL *blocked, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size ; count++)
    {
        NVRAM_COPY(&(blocked[count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(blocked[count].pseudo_channel),      data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_BLOCKED_CHANNEL structure to packed buffer    */
void NvUtil_BlockedToBuffer(BYTE *data, const NVRAM_BLOCKED_CHANNEL *blocked, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(data+offset, &(blocked[count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(blocked[count].pseudo_channel),      offset, NVRAM_SHORT);
    }
}

/* This function converts packed buffer to NVRAM_SERVICE_CATEGORY structure */
void NvUtil_BufferToBlockedServiceCategory(BYTE *data, NVRAM_SERVICE_CATEGORY *blocked, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size ; count++)
    {
        NVRAM_COPY(&(blocked[count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(blocked[count].genre_list), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_GENRE_INFO_LENGTH));
        NVRAM_COPY(&(blocked[count].genre_list_size),      data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(blocked[count].exclude),      data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(blocked[count].match_all),      data+offset, offset, NVRAM_BYTE);
    }
}

/* This function converts NVRAM_SERVICE_CATEGORY structure to packed buffer    */
void NvUtil_BlockedServiceCategoryToBuffer(BYTE *data, const NVRAM_SERVICE_CATEGORY *blocked, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(data+offset, &(blocked[count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(blocked[count].genre_list), offset, (NVRAM_BYTE*EPGE_NV_MAX_GENRE_INFO_LENGTH));
        NVRAM_COPY(data+offset, &(blocked[count].genre_list_size),      offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(blocked[count].exclude),      offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(blocked[count].match_all),      offset, NVRAM_BYTE);
    }
}

/* This function converts packed buffer to NVRAM_BOOKED_PROGRAM_HISTORY structure  */
void NvUtil_BufferToBookedProgramHistory(BYTE *data, NVRAM_BOOKED_PROGRAM_HISTORY* booked)
{
    USHORT offset = 0;

    NVRAM_COPY(&(booked->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY( (booked->event_name),          data+offset, offset, EPGE_NV_MAX_EVENT_NAME_SIZE);
#endif

    NVRAM_COPY(&(booked->price_value),         data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->currency_format_num), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->content_type),        data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->program_id),          data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->catalog_id),          data+offset, offset, NVRAM_SHORT);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY( (booked->event_name),          data+offset, offset, EPGE_NV_MAX_EVENT_NAME_SIZE);
#endif

    NVRAM_COPY( (booked->ex_purchase_data),    data+offset, offset, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
}

/* This function converts NVRAM_BOOKED_PROGRAM_HISTORY structure to packed buffer  */
void NvUtil_BookedProgramHistoryToBuffer(BYTE * data, const NVRAM_BOOKED_PROGRAM_HISTORY * booked)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(booked->_inuse_and_checksum), offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset,  (booked->event_name),          offset, EPGE_NV_MAX_EVENT_NAME_SIZE);
#endif

    NVRAM_COPY(data+offset, &(booked->price_value),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(booked->currency_format_num), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->content_type),        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->program_id),          offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(booked->catalog_id),          offset, NVRAM_SHORT);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset,  (booked->event_name),          offset, EPGE_NV_MAX_EVENT_NAME_SIZE);
#endif

    NVRAM_COPY(data+offset,  (booked->ex_purchase_data),    offset, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
}

/* This function converts packed buffer to NVRAM_BOOKED_PROGRAM structure  */
void NvUtil_BufferToBookedProgram(BYTE *data, NVRAM_BOOKED_PROGRAM *booked)
{
    USHORT offset = 0;

    NVRAM_COPY(&(booked->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->booking_status),      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->event_ref),           data+offset, offset, NVRAM_DVB_EVENT_REF_SZ);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(booked->extra_data),          data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
#endif
    NVRAM_COPY(&(booked->pseudo_ch),           data+offset, offset, NVRAM_SHORT);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY( (booked->event_name),          data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
#endif
    NVRAM_COPY(&(booked->content),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->rating),              data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->booking_flags),       data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->start_date),          data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->start_time),          data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->duration),            data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->ppv_slot),            data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->currency_format_num), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->price_value),         data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->prog_handle),         data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->commited),            data+offset, offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY( (booked->event_name),          data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
    NVRAM_COPY(&(booked->extra_data),          data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
#endif
}

/* This function converts NVRAM_BOOKED_PROGRAM structure to packed buffer  */
void NvUtil_BookedProgramToBuffer( BYTE *data, const NVRAM_BOOKED_PROGRAM *booked)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(booked->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->booking_status),      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(booked->event_ref),           offset, NVRAM_DVB_EVENT_REF_SZ);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, &(booked->extra_data),          offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
#endif
    NVRAM_COPY(data+offset, &(booked->pseudo_ch),           offset, NVRAM_SHORT);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, (booked->event_name),           offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
#endif
    NVRAM_COPY(data+offset, &(booked->content),             offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->rating),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->booking_flags),       offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(booked->start_date),          offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(booked->start_time),          offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(booked->duration),            offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(booked->ppv_slot),            offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->currency_format_num), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(booked->price_value),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(booked->prog_handle),         offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(booked->commited),            offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, (booked->event_name),           offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
    NVRAM_COPY(data+offset, &(booked->extra_data),          offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
#endif
}

void NvUtil_BufferToCurrencyFormat(BYTE *data, NVRAM_CURRENCY_FORMAT *currency_format)
{
    USHORT offset=0;

    NVRAM_COPY( &(currency_format->_inuse_and_checksum),data+offset, offset, NVRAM_BYTE );
    NVRAM_COPY( &(currency_format->decimal_places),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY( &(currency_format->thousands_char),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY( &(currency_format->decimal_char  ),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY( &(currency_format->pre_symbol    ),     data+offset, offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
    NVRAM_COPY( &(currency_format->post_symbol   ),     data+offset, offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));

}

void NvUtil_CurrencyFormatToBuffer(BYTE *data, const NVRAM_CURRENCY_FORMAT *currency_format)
{
    USHORT offset=0;

    NVRAM_COPY( data+offset,&(currency_format->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY( data+offset,&(currency_format->decimal_places),      offset, NVRAM_BYTE);
    NVRAM_COPY( data+offset,&(currency_format->thousands_char),      offset, NVRAM_BYTE);
    NVRAM_COPY( data+offset,&(currency_format->decimal_char),        offset, NVRAM_BYTE);
    NVRAM_COPY( data+offset,&(currency_format->pre_symbol),          offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
    NVRAM_COPY( data+offset,&(currency_format->post_symbol),         offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NvUtil_BufferToLNBConfig(BYTE *data, NVRAM_LNB_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->flag),                     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->diseqc_port_mapped),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->lnb_22khz_tone),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->lo1),                      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->lo2),                      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->sw_point),                 data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->nw_id),                    data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->extended_info),            data+offset, offset, (NVRAM_BYTE*EPGE_NV_LNB_CONFIG_SIZE));
}

void NvUtil_LNBConfigToBuffer(BYTE *data, NVRAM_LNB_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(serv_info->_inuse_and_checksum),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->flag),                     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->diseqc_port_mapped),       offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->lnb_22khz_tone),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->lo1),                      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->lo2),                      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->sw_point),                 offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->nw_id),                    offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->extended_info),            offset, (NVRAM_BYTE*EPGE_NV_LNB_CONFIG_SIZE));
}

#else

void NvUtil_BufferToLNBConfig(BYTE *data, NVRAM_LNB_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum),   data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->lnb.lo1),               data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->lnb.lo2),               data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->lnb.sw_point),          data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->lnb.invert),            data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(serv_info->lnb.polarisation_mode), data+offset, offset, NVRAM_LONG);
}

void NvUtil_LNBConfigToBuffer(BYTE *data, NVRAM_LNB_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(serv_info->_inuse_and_checksum),   offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->lnb.lo1),               offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->lnb.lo2),               offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->lnb.sw_point),          offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->lnb.invert),            offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(serv_info->lnb.polarisation_mode), offset, NVRAM_LONG);
}

#endif

void NvUtil_LNBConnectionConfigToBuffer(BYTE* data, NVRAM_LNB_CONNECTION_CONFIG *nv_connection_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_connection_config->_inuse_and_checksum,offset,NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_connection_config->lnb_connection_type,offset,NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_connection_config->are_tuners_looped,offset,NVRAM_BYTE);
}

void NvUtil_BufferToLNBConnectionConfig(BYTE* data,NVRAM_LNB_CONNECTION_CONFIG *nv_connection_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_connection_config->_inuse_and_checksum,data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_connection_config->lnb_connection_type,data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_connection_config->are_tuners_looped,data+offset, offset, NVRAM_BYTE);
}

void NvUtil_BufferToNetworkInfo(BYTE *data, NVRAM_NETWORK_INFO *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->index),               data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->network_id),          data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->diseqc_mode),         data+offset, offset, NVRAM_LONG);
}

void NvUtil_NetworkInfoToBuffer(BYTE *data, NVRAM_NETWORK_INFO *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(serv_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->index),               offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->network_id),          offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(serv_info->diseqc_mode),         offset, NVRAM_LONG);
}

/* This function converts packed buffer to NVRAM_EPG_BUFFER structure */
void NvUtil_BufferToEpgBuffer(BYTE *data, NVRAM_EPG_BUFFER *epg_buffer)
{
    USHORT offset = 0;

    NVRAM_COPY(&(epg_buffer->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(epg_buffer->epg_buff),            data+offset, offset,  NVRAM_BYTE);
}

/* This function converts NVRAM_EPG_BUFFER structure to packed buffer  */
void NvUtil_EpgBufferToBuffer( BYTE *data, const NVRAM_EPG_BUFFER *epg_buffer)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(epg_buffer->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(epg_buffer->epg_buff),            offset, NVRAM_BYTE);
}


/* This function converts packed buffer to NVRAM_SCART_SETTINGS structure */
void NvUtil_BufferToScartSettings (BYTE *data, NVRAM_SCART_SETTINGS *scartSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(scartSettings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(scartSettings->vcr_pin8_level),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(scartSettings->tv_pin8_level),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(scartSettings->vcr_video_format),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(scartSettings->tv_video_format),     data+offset, offset, NVRAM_BYTE);
}

void NvUtil_ScartSettingsToBuffer (BYTE *data, NVRAM_SCART_SETTINGS *scartSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(scartSettings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(scartSettings->vcr_pin8_level),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(scartSettings->tv_pin8_level),       offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(scartSettings->vcr_video_format),    offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(scartSettings->tv_video_format),     offset, NVRAM_BYTE);
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts packed buffer to NVRAM_PLAYBACK_CONTROL_SETTINGS structure */
void NvUtil_BufferToPlaybackControlSettings (BYTE *data, NVRAM_PLAYBACK_CONTROL_SETTINGS *playbackControlSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(playbackControlSettings->_inuse_and_checksum),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(playbackControlSettings->jump_offset_duration),      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(playbackControlSettings->trickplay_banner_timeout), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_PlaybackControlSettingsToBuffer (BYTE *data, NVRAM_PLAYBACK_CONTROL_SETTINGS *playbackControlSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(playbackControlSettings->_inuse_and_checksum),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(playbackControlSettings->jump_offset_duration),      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(playbackControlSettings->trickplay_banner_timeout), offset, NVRAM_SHORT);
}
#endif

/* This function converts packed buffer to NVRAM_HD_SETTINGS structure */
void NvUtil_BufferToHDSettings (BYTE *data, NVRAM_HD_SETTINGS *nvram_hd_settings)
{

    USHORT offset = 0;

    NVRAM_COPY(&(nvram_hd_settings->_inuse_and_checksum),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_hd_settings->screen_horizontal_offset), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(nvram_hd_settings->screen_vertical_offset),   data+offset, offset, NVRAM_SHORT);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(nvram_hd_settings->pref_res),                 data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES);
#endif

    NVRAM_COPY(&(nvram_hd_settings->display_format),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_hd_settings->aspect_ratio),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_hd_settings->port_type),                data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_hd_settings->active_video_mode),        data+offset, offset, NVRAM_BYTE);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(nvram_hd_settings->pref_res),                 data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES);
#endif
}

/* This function converts NVRAM_HD_SETTINGS structure to packed buffer    */
void NvUtil_HDSettingsToBuffer (BYTE *data, NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(nvram_hd_settings->_inuse_and_checksum),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->screen_horizontal_offset), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->screen_vertical_offset),   offset, NVRAM_SHORT);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->pref_res),                 offset, NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES);
#endif

    NVRAM_COPY(data+offset,  &(nvram_hd_settings->display_format),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->aspect_ratio),             offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->port_type),                offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->active_video_mode),        offset, NVRAM_BYTE);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset,  &(nvram_hd_settings->pref_res),                 offset, NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES);
#endif
}


/* This function converts packed buffer to NVRAM_EDID_SETTINGS structure */
void NvUtil_BufferToEDIDConfig (BYTE *data, NVRAM_EDID_CONFIG *edidSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(edidSettings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(edidSettings->mode),      data+offset, offset, NVRAM_BYTE);
}

void NvUtil_EDIDConfigToBuffer (BYTE *data, NVRAM_EDID_CONFIG *edidSettings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(edidSettings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(edidSettings->mode),      offset, NVRAM_BYTE);
}



void NvUtil_BufferToSATCRConfig(BYTE *data, NVRAM_SATCR_CONFIG *satcr_config)
{
    USHORT offset = 0;
    USHORT nvram_index = 0;

    NVRAM_COPY(&(satcr_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    for (nvram_index=0; nvram_index < MAX_USERBAND; nvram_index++)
    {
        NVRAM_COPY(&(satcr_config->tuner_id[nvram_index]),  data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(satcr_config->user_band[nvram_index]), data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(satcr_config->frequency[nvram_index]), data+offset, offset, NVRAM_LONG);
    }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(satcr_config->client_network_index), data+offset, offset, NVRAM_SHORT);
#endif
}


void NvUtil_SATCRConfigToBuffer(BYTE *data, NVRAM_SATCR_CONFIG *satcr_config)
{
    USHORT offset = 0;
    USHORT nvram_index = 0;

    NVRAM_COPY(data+offset, &(satcr_config->_inuse_and_checksum), offset, NVRAM_BYTE);

    for (nvram_index=0;nvram_index < MAX_USERBAND;nvram_index++)
    {
        NVRAM_COPY(data+offset, &(satcr_config->tuner_id[nvram_index]), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(satcr_config->user_band[nvram_index]), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(satcr_config->frequency[nvram_index]), offset, NVRAM_LONG);
    }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, &(satcr_config->client_network_index), offset, NVRAM_SHORT);
#endif
}

/* This function converts packed buffer to NVRAM_AUDIO_CONTROL structure */
void NvUtil_BufferToAudioControl(BYTE * data, NVRAM_AUDIO_CONTROL * nvram_audio_control)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_audio_control->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_audio_control->audio_delay),         data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_AUDIO_CONTROL structure to packed buffer    */
void NvUtil_AudioControlToBuffer ( BYTE * data, NVRAM_AUDIO_CONTROL * nvram_audio_control)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nvram_audio_control->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_audio_control->audio_delay),         offset, NVRAM_BYTE);
}

/* This function converts packed buffer to NVRAM_IPCONFIG_CONTROL structure */
void NvUtil_BufferToIPConfigControl (BYTE *data, NVRAM_IPCONFIG_CONTROL *nvram_ip_config)
{

    USHORT offset = 0;
    NVRAM_COPY(&(nvram_ip_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_ip_config->source),              data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_ip_config->version),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY( (nvram_ip_config->ip_address),          data+offset, offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY( (nvram_ip_config->subnet),              data+offset, offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY( (nvram_ip_config->gateway),             data+offset, offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY( (nvram_ip_config->pri_dns),             data+offset, offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY( (nvram_ip_config->sec_dns),             data+offset, offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(&(nvram_ip_config->device_type),         data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_IPCONFIG_CONTROL structure to packed buffer  */
void NvUtil_IPConfigControlToBuffer (BYTE *data, NVRAM_IPCONFIG_CONTROL *nvram_ip_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(nvram_ip_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_ip_config->source),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_ip_config->version),             offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,   (nvram_ip_config->ip_address),          offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(data+offset,   (nvram_ip_config->subnet),              offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(data+offset,   (nvram_ip_config->gateway),             offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(data+offset,   (nvram_ip_config->pri_dns),             offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(data+offset,   (nvram_ip_config->sec_dns),             offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY(data+offset,  &(nvram_ip_config->device_type),         offset, NVRAM_BYTE);
}

#ifdef FEATURE_AUTO_STANDBY

/* This function converts packed buffer to NVRAM_AUDIO_CONTROL structure */
void NvUtil_BufferToAutoStandbySettings(BYTE * data, NVRAM_AUTO_STANDBY_SETTINGS* nvram_auto_standby_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_auto_standby_settings->_inuse_and_checksum),             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_auto_standby_settings->auto_standby_mode),               data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_auto_standby_settings->operating_period_start_time),     data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(nvram_auto_standby_settings->operating_period_end_time),       data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(nvram_auto_standby_settings->auto_standby_inactivity_period),  data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(nvram_auto_standby_settings->auto_standby_warning_period),     data+offset, offset, NVRAM_BYTE);
}

void NvUtil_AutoStandbySettingsToBuffer(BYTE * data, NVRAM_AUTO_STANDBY_SETTINGS* nvram_auto_standby_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->_inuse_and_checksum),            offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->auto_standby_mode),              offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->operating_period_start_time),    offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->operating_period_end_time),      offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->auto_standby_inactivity_period), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset,  &(nvram_auto_standby_settings->auto_standby_warning_period),    offset, NVRAM_BYTE);
}

#endif /*FEATURE_AUTO_STANDBY*/

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts NVRAM_REMOTE_BOOK_CONFIG structure to packed buffer  */
void NvUtil_RemoteBookConfigToBuffer (BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *nvram_remote_config, USHORT rec_size)
{
    UBYTE counter = 0;
    USHORT offset = 0;

    for (counter = 0; counter < rec_size; counter++)
    {
        NVRAM_COPY(data+offset, &(nvram_remote_config[counter]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(nvram_remote_config[counter].cmd_id),              offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(nvram_remote_config[counter].expiry_date),         offset, NVRAM_SHORT);
    }
}

/* This function converts packed buffer to NVRAM_REMOTE_BOOK_CONFIG structure */
void NvUtil_BufferToRemoteBookConfig( BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *nvram_remote_config, USHORT rec_size)
{
    UBYTE counter = 0;
    USHORT offset = 0;

    for (counter = 0; counter < rec_size; counter++)
    {
        NVRAM_COPY(&(nvram_remote_config[counter]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(nvram_remote_config[counter].cmd_id),              data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(nvram_remote_config[counter].expiry_date),         data+offset, offset, NVRAM_SHORT);
    }
}
#else

/* This function converts NVRAM_REMOTE_BOOK_CONFIG structure to packed buffer  */
void NvUtil_RemoteBookConfigToBuffer(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *remote_config)
{
    UBYTE nv_idx = 0;
    USHORT offset = 0;

    offset++;    /*skip the checksum byte*/
    for (nv_idx = 0; nv_idx < EPGE_NV_MAX_REMOTE_BOOKING; nv_idx++)
    {
        NVRAM_COPY(data+offset, &(remote_config[nv_idx].cmd_id), offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(remote_config[nv_idx].expiry_date), offset, NVRAM_SHORT);
    }
}

/* This function converts packed buffer to NVRAM_REMOTE_BOOK_CONFIG structure */
void NvUtil_BufferToRemoteBookConfig(BYTE *data, NVRAM_REMOTE_BOOK_CONFIG *remote_config)
{
    UBYTE nv_idx = 0;
    USHORT offset = 0;

    offset++;    /*skip the checksum byte*/
    for (nv_idx = 0; nv_idx < EPGE_NV_MAX_REMOTE_BOOKING; nv_idx++)
    {
        NVRAM_COPY(&(remote_config[nv_idx].cmd_id), data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(remote_config[nv_idx].expiry_date), data+offset, offset, NVRAM_SHORT);
    }
}

#endif

/* This function converts packed buffer to NVRAM_PPCCONFIG_PARAMS structure */
void NvUtil_BufferToPPCConfigParams (BYTE *data, NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{

    USHORT offset = 0;

    NVRAM_COPY(&(nvram_ppc_config_params->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_target_set),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_resident_duration), data+offset, offset, PPC_DURATION);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_future_duration),   data+offset, offset, PPC_DURATION);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_download_duration), data+offset, offset, PPC_DURATION);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_resident_duration), data+offset, offset, PPC_DURATION);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_future_duration),   data+offset, offset, PPC_DURATION);
    NVRAM_COPY(&(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_download_duration), data+offset, offset, PPC_DURATION);

}


/* This function converts NVRAM_PPCCONFIG_PARAMS structure to packed buffer  */
void NvUtil_PPCConfigParamsToBuffer (BYTE *data, NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(nvram_ppc_config_params->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_ppc_config_params->ppc_target_set),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  & (nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_resident_duration), offset, PPC_DURATION);
    NVRAM_COPY(data+offset,   &(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_future_duration),   offset, PPC_DURATION);
    NVRAM_COPY(data+offset,   &(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET1].min_download_duration), offset, PPC_DURATION);
    NVRAM_COPY(data+offset,   &(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_resident_duration), offset, PPC_DURATION);
    NVRAM_COPY(data+offset,   &(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_future_duration),   offset, PPC_DURATION);
    NVRAM_COPY(data+offset,   &(nvram_ppc_config_params->ppc_params[NVRAM_PPC_TARGET_SET2].min_download_duration), offset, PPC_DURATION);
}

void NvUtil_GirgitEMMToBuffer(BYTE *data, NVRAM_GIRGIT_EMM * du_cfg)
{
    USHORT offset = 0;
    NVRAM_COPY(data+offset, &(du_cfg->_inuse_and_checksum),                   offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->applied_update_version),                offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->pending_update_version),                offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm_version),                           offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->fail_count),                        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->category),                         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->emm.girgit_action),                     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->emm.update_mode),                       offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->emm.cfg_version),                       offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.project_type),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.project_id),        offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.project_ver),       offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.theme_id),              offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.resolution_modified),  offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.start_date),            offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.project_info.end_date),              offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->emm.girgit_locator.locate_mode),        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->emm.girgit_locator.tuning_params),      offset, (NVRAM_DU_CFG_REF_SZ));
}

void NvUtil_BufferToGirgitEMM(BYTE *data, NVRAM_GIRGIT_EMM *du_cfg)
{
    USHORT offset = 0;
    NVRAM_COPY(&(du_cfg->_inuse_and_checksum),                  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->applied_update_version),               data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->pending_update_version),               data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm_version),                          data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->fail_count),                           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->category),                             data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->emm.girgit_action),                    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->emm.update_mode),                      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->emm.cfg_version),                      data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.project_info.project_type),        data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->emm.project_info.project_id),       data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.project_info.project_ver),      data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.project_info.theme_id),             data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.project_info.resolution_modified), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(du_cfg->emm.project_info.start_date),           data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.project_info.end_date),             data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->emm.girgit_locator.locate_mode),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->emm.girgit_locator.tuning_params),     data+offset, offset, (NVRAM_DU_CFG_REF_SZ));
}

void NvUtil_DUCfgToBuffer(BYTE *data, NVRAM_DU_CFG *du_cfg)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(du_cfg->_inuse_and_checksum),  offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->curr_cfg_ver),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->new_cfg_ver),          offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.cfg_ver),          offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.girgit_action),    offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.update_mode),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.girgit_proj_id),   offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.girgit_proj_ver),  offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.start_date),       offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.end_date),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_cfg->cfg.tuning_mode),      offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, &(du_cfg->cfg.tuning_params),    offset, (NVRAM_DU_CFG_REF_SZ));
#endif

    NVRAM_COPY(data+offset, (du_cfg->reserved_for_girgit),   offset, (NVRAM_BYTE*10));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, &(du_cfg->cfg.tuning_params),    offset, (NVRAM_DU_CFG_REF_SZ));
#endif
}

void NvUtil_BufferToDUCfg(BYTE *data, NVRAM_DU_CFG *du_cfg)
{
    USHORT offset = 0;

    NVRAM_COPY(&(du_cfg->_inuse_and_checksum),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->curr_cfg_ver),             data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->new_cfg_ver),              data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.cfg_ver),              data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.girgit_action),        data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->cfg.update_mode),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_cfg->cfg.girgit_proj_id),       data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.girgit_proj_ver),      data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.start_date),           data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.end_date),             data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_cfg->cfg.tuning_mode),          data+offset, offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(du_cfg->cfg.tuning_params),        data+offset, offset, (NVRAM_DU_CFG_REF_SZ));
#endif

    NVRAM_COPY((du_cfg->reserved_for_girgit),       data+offset, offset, (NVRAM_BYTE*10));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(du_cfg->cfg.tuning_params),        data+offset, offset, (NVRAM_DU_CFG_REF_SZ));
#endif
}

void NvUtil_DUDiagnosticsToBuffer(BYTE *data, NVRAM_DU_DIAGNOSTICS *du_diag)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(du_diag->_inuse_and_checksum),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_diag->curr_cfg_ver),            offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_diag->curr_girgit_action),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_diag->curr_update_mode),        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_diag->curr_start_date),         offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_diag->curr_end_date),           offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(du_diag->curr_tuning_mode),        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(du_diag->curr_tuning_params),      offset, (NVRAM_DU_CFG_REF_SZ));
}

void NvUtil_BufferToDUDiagnostics(BYTE *data, NVRAM_DU_DIAGNOSTICS *du_diag)
{
    USHORT offset = 0;

    NVRAM_COPY(&(du_diag->_inuse_and_checksum),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_diag->curr_cfg_ver),            data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_diag->curr_girgit_action),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_diag->curr_update_mode),        data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_diag->curr_start_date),         data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_diag->curr_end_date),           data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(du_diag->curr_tuning_mode),        data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(du_diag->curr_tuning_params),      data+offset, offset, (NVRAM_DU_CFG_REF_SZ));
}

#ifdef FEATURE_CALLER_ID_SUPPORT

void NvUtil_CallerIDSettingsToBuffer(BYTE *data, NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nvram_caller_id_settings->_inuse_and_checksum),offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_caller_id_settings->display_duration),   offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (nvram_caller_id_settings->reserved),            offset, (NVRAM_BYTE*EPGE_NV_CALLER_ID_BUFFER_SIZE));
}

void NvUtil_BufferToCallerIDSettings(BYTE *data, NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_caller_id_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_caller_id_settings->display_duration),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((nvram_caller_id_settings->reserved),             data+offset, offset, (NVRAM_BYTE*EPGE_NV_CALLER_ID_BUFFER_SIZE));
}

#endif /* FEATURE_CALLER_ID_SUPPORT */

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NvUtil_BufferToBissConfig (BYTE *data, NVRAM_BISS_CONFIG *nvram_biss_config ,USHORT rec_size)
{
    USHORT offset = 0;
    USHORT nvram_index  = 0;

    for (nvram_index = 0; nvram_index < rec_size; nvram_index++)
    {
        NVRAM_COPY(&(nvram_biss_config[nvram_index]._inuse_and_checksum),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(nvram_biss_config[nvram_index].service_id),            data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(nvram_biss_config[nvram_index].transport_stream_id),   data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(nvram_biss_config[nvram_index].original_network_id),   data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(nvram_biss_config[nvram_index].biss_key_type),         data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY( (nvram_biss_config[nvram_index].biss_word),             data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH);
    }

}

void NvUtil_BissConfigToBuffer (BYTE *data, NVRAM_BISS_CONFIG *nvram_biss_config, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT nvram_index  = 0;

    for (nvram_index = 0; nvram_index < rec_size; nvram_index++)
    {
        NVRAM_COPY(data+offset, &(nvram_biss_config[nvram_index]._inuse_and_checksum),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(nvram_biss_config[nvram_index].service_id),            offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(nvram_biss_config[nvram_index].transport_stream_id),   offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(nvram_biss_config[nvram_index].original_network_id),   offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(nvram_biss_config[nvram_index].biss_key_type),         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, (nvram_biss_config[nvram_index].biss_word),              offset, EPGE_NV_MAX_BISS_WORD_LENGTH);
    }
}

void NvUtil_BufferToFrontEndConfiguration( BYTE *data, NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_frontend_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE ) ;
    NVRAM_COPY(&(nv_frontend_config->frontend_type),      data+offset, offset, NVRAM_BYTE ) ;
    NVRAM_COPY(&(nv_frontend_config->num_active_tuners),      data+offset, offset, NVRAM_BYTE ) ;
    NVRAM_COPY(&(nv_frontend_config->num_recordings ),      data+offset, offset, NVRAM_BYTE ) ;
}

void NvUtil_FrontEndConfigurationToBuffer( BYTE *data, const NVRAM_FRONTEND_CONFIGURATION *nv_frontend_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_frontend_config->_inuse_and_checksum), offset, NVRAM_BYTE ) ;
    NVRAM_COPY(data+offset, &(nv_frontend_config->frontend_type), offset, NVRAM_BYTE ) ;
    NVRAM_COPY(data+offset, &(nv_frontend_config->num_active_tuners), offset, NVRAM_BYTE ) ;
    NVRAM_COPY(data+offset, &(nv_frontend_config->num_recordings), offset, NVRAM_BYTE ) ;
}

void NvUtil_BufferToNetworkConnectionPath( BYTE *data, NVRAM_NETWORK_CONNECTION_PATH *nv_path_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_path_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE ) ;
	NVRAM_COPY(&(nv_path_config->connection_type), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_PORT));
}

void NvUtil_NetworkConnectionPathToBuffer( BYTE *data, const NVRAM_NETWORK_CONNECTION_PATH *nv_path_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_path_config->_inuse_and_checksum), offset, NVRAM_BYTE ) ;
    NVRAM_COPY(data+offset, &(nv_path_config->connection_type), offset, (NVRAM_BYTE*EPGE_NV_MAX_PORT));
}

#else

void NvUtil_BufferToBissConfig(BYTE *data, NVRAM_BISS_CONFIG *biss_config)
{
    USHORT nv_offset = 0;
    USHORT nv_index  = 0;

    nv_offset++;    /*skip the checksum byte*/
    for (nv_index = 0; nv_index < EPGE_NV_MAX_BISS_WORDS; nv_index++)
    {
        NVRAM_COPY(&(biss_config[nv_index].service_id), data+nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(biss_config[nv_index].transport_stream_id), data+nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(biss_config[nv_index].original_network_id), data+nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY((biss_config[nv_index].biss_word), data+nv_offset, nv_offset, NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH);
        biss_config[nv_index].biss_key_type = (nv_index < BISS_MAX_BROADCASTER_ENTRIES)?
             BISS_KEY_TYPE_BROADCASTED : BISS_KEY_TYPE_USER_EDITED;
    }
}

void NvUtil_BissConfigToBuffer(BYTE *data, NVRAM_BISS_CONFIG *biss_config)
{
    USHORT nv_offset = 0;
    USHORT nv_index = 0;

    nv_offset++;    /*skip the checksum byte*/
    for (nv_index = 0; nv_index < EPGE_NV_MAX_BISS_WORDS; nv_index++)
    {
        NVRAM_COPY (data+nv_offset, &(biss_config[nv_index].service_id), nv_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nv_offset, &(biss_config[nv_index].transport_stream_id), nv_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nv_offset, &(biss_config[nv_index].original_network_id), nv_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nv_offset, (biss_config[nv_index].biss_word), nv_offset, NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH);
    }
}

#endif

void NvUtil_HomeTSRefToBuffer(BYTE *data, NVRAM_HOME_TS_REF *ts_ref)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(ts_ref->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(ts_ref->nw_id),               offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(ts_ref->ts_id),               offset, NVRAM_SHORT);
}

void NvUtil_BufferToHomeTSRef(BYTE *data, NVRAM_HOME_TS_REF *ts_ref)
{
    USHORT offset = 0;

    NVRAM_COPY(&(ts_ref->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(ts_ref->nw_id),               data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(ts_ref->ts_id),               data+offset, offset, NVRAM_SHORT);
}

void NvUtil_BufferToFrontEndType(BYTE *data, NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_front_end_type->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_front_end_type->front_end_type),      data+offset, offset, NVRAM_LONG);
}

/* This function converts NVRAM_FRONT_END_TYPE structure to packed buffer */
void NvUtil_FrontEndTypeToBuffer(BYTE *data, const NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_front_end_type->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_front_end_type->front_end_type),      offset, NVRAM_LONG);
}

/* This function converts packed buffer to NVRAM_INSTALLATION_MODE structure */
void NvUtil_BufferToInstalledMode( BYTE *data, NVRAM_INSTALLATION_MODE *installed_mode)
{
    USHORT offset = 0;

    NVRAM_COPY(&(installed_mode->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(installed_mode->installation_mode),   data+offset, offset, NVRAM_SHORT);
}

/* This function converts NVRAM_INSTALLATION_MODE structure to packed buffer  */
void NvUtil_InstalledModeToBuffer( BYTE *data, NVRAM_INSTALLATION_MODE *installed_mode)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(installed_mode->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(installed_mode->installation_mode),   offset, NVRAM_SHORT);
}

void NvUtil_CardPPVDataToBuffer(BYTE *data, NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->purchase_date),       offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->expiration_date),     offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->viewed_flag),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->reported_flag),       offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_card_slot_ppvdata->card_slot_ref),       offset, NVRAM_BYTE);
}

void NvUtil_BufferToCardPPVData(BYTE *data, NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_card_slot_ppvdata->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_card_slot_ppvdata->purchase_date),       data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_card_slot_ppvdata->expiration_date),     data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_card_slot_ppvdata->viewed_flag),         data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_card_slot_ppvdata->reported_flag),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_card_slot_ppvdata->card_slot_ref),       data+offset, offset, NVRAM_BYTE);
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
void NvUtil_UnifiedContentIdentifierToBuffer(_out_ BYTE *data, _in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_content_id->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, nv_content_id->content_identifier, offset, (NVRAM_BYTE*EPGE_NV_MAX_LOCATOR_URI_LENGTH));
}

void NvUtil_BufferToUnifiedContentIdentifier(_in_ BYTE *data, _out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_content_id->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((nv_content_id->content_identifier),   data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_LOCATOR_URI_LENGTH));
}
#endif

void NvUtil_BufferToUserMonitoring( BYTE *data, NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    USHORT offset = 0;

    NVRAM_COPY(&(user_monitoring->_inuse_and_checksum),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(user_monitoring->user_monitoring_state),  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(user_monitoring->time_duration),          data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(user_monitoring->last_tuned_scrambled_ch),data+offset, offset, NVRAM_SHORT);
}

void NvUtil_UserMonitoringToBuffer( BYTE *data, NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,   &(user_monitoring->_inuse_and_checksum),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,   &(user_monitoring->user_monitoring_state),   offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,   &(user_monitoring->time_duration),           offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset,   &(user_monitoring->last_tuned_scrambled_ch), offset, NVRAM_SHORT);
}

void NvUtil_BufferToPinControl(BYTE *data, NVRAM_PIN_CONTROL *parental_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(parental_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(parental_config->num_tries_left),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(parental_config->num_time_left),       data+offset, offset, NVRAM_BYTE);

}

void NvUtil_PinControlToBuffer(BYTE *data, NVRAM_PIN_CONTROL *parental_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(parental_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(parental_config->num_tries_left),      offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(parental_config->num_time_left),       offset, NVRAM_BYTE);
}

void NvUtil_BufferToSecondaryPinControl(BYTE *data, NVRAM_SECONDARY_PIN_CONTROL *pin_ctrl)
{
    USHORT offset = 0;

    NVRAM_COPY(&(pin_ctrl->_inuse_and_checksum), (data+offset), offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(&(pin_ctrl->pin_control_state),(data+offset), offset, NVRAM_BYTE);
    NVRAM_COPY((pin_ctrl->password),(data+offset), offset,(NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH));
    NVRAM_COPY(&(pin_ctrl->reset_emm_version),(data+offset), offset,NVRAM_LONG);
#else
    NVRAM_COPY(&(pin_ctrl->reset_emm_version),(data+offset), offset,NVRAM_LONG);
    NVRAM_COPY((pin_ctrl->password),(data+offset), offset,(NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH));
    NVRAM_COPY(&(pin_ctrl->pin_control_state),(data+offset), offset, NVRAM_BYTE);
#endif
}

void NvUtil_SecondaryPinControlToBuffer(BYTE *data, NVRAM_SECONDARY_PIN_CONTROL *pin_ctrl)
{
    USHORT offset = 0;

    NVRAM_COPY((data+offset),&(pin_ctrl->_inuse_and_checksum), offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY((data+offset),&(pin_ctrl->pin_control_state), offset, NVRAM_BYTE);
    NVRAM_COPY((data+offset),(pin_ctrl->password), offset, (NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH));
    NVRAM_COPY((data+offset),&(pin_ctrl->reset_emm_version), offset, NVRAM_LONG);
#else
    NVRAM_COPY((data+offset),&(pin_ctrl->reset_emm_version), offset, NVRAM_LONG);
    NVRAM_COPY((data+offset),(pin_ctrl->password), offset, (NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH));
    NVRAM_COPY((data+offset),&(pin_ctrl->pin_control_state), offset, NVRAM_BYTE);
#endif
}

/* This function converts NVRAM_THEME_INFO structure to packed buffer */
void NvUtil_BufferToThemeInfo(BYTE *data, NVRAM_THEME_INFO *nv_theme_info)
{
    USHORT  offset    = 0;

    NVRAM_COPY(&(nv_theme_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_theme_info->theme_id),            data+offset, offset, NVRAM_LONG);
    NVRAM_COPY((nv_theme_info->reserved_for_girgit),  data+offset, offset, (NVRAM_BYTE*3));

}

/* This function converts NVRAM_THEME_INFO structure to packed buffer */
void NvUtil_ThemeInfoToBuffer( BYTE *data, const NVRAM_THEME_INFO *nv_theme_info)
{
    USHORT  offset    = 0;

    NVRAM_COPY(data+offset, &(nv_theme_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_theme_info->theme_id),            offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, (nv_theme_info->reserved_for_girgit),  offset, (NVRAM_BYTE*3));

}


#ifdef FEATURE_IP_SUPPORT
void NvUtil_OCTserverInfoToBuffer (BYTE *data, NVRAM_OCT_SERVER_INFO *serverInfo)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(serverInfo->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, serverInfo->server_address,         offset, NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH);
    NVRAM_COPY(data+offset, serverInfo->port_number,            offset, NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH);
}

void NvUtil_BufferToOCTserverInfo(BYTE *data, NVRAM_OCT_SERVER_INFO *serverInfo)
{
    USHORT offset = 0;

    NVRAM_COPY(&(serverInfo->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(serverInfo->server_address,         data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH);
    NVRAM_COPY(serverInfo->port_number,            data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH);
}
#endif /* FEATURE_IP_SUPPORT */

void NvUtil_UserProfileSettingToBuffer(BYTE *data, NVRAM_USER_PROFILE *user_profile)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(user_profile->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(user_profile->user_config),         offset, (NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES));
}

void NvUtil_BufferToUserProfileSetting(BYTE *data, NVRAM_USER_PROFILE *user_profile)
{
    USHORT offset = 0;

    NVRAM_COPY(&(user_profile->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(user_profile->user_config),         data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES));
}

void NvUtil_RegionInfoToBuffer(BYTE *data, NVRAM_REGION_INFO *region_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(region_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(region_info->region_id),           offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (region_info->country_code.country), offset, NVRAM_BYTE*3);
}

void NvUtil_BufferToRegionInfo(BYTE *data, NVRAM_REGION_INFO *region_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(region_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(region_info->region_id),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((region_info->country_code.country), data+offset, offset, NVRAM_BYTE*3);
}

void NvUtil_BufferToScreenSaverSettings(BYTE *data, NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_scr_saver_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_scr_saver_settings->is_enabled),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_scr_saver_settings->time_out),            data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_scr_saver_settings->screensaver_type),    data+offset, offset, NVRAM_BYTE);
}

void NvUtil_ScreenSaverSettingsToBuffer(BYTE *data, NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_scr_saver_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_scr_saver_settings->is_enabled),          offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_scr_saver_settings->time_out),            offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_scr_saver_settings->screensaver_type),    offset, NVRAM_BYTE);
}

void NvUtil_BufferToEntryPoint( BYTE *data, NVRAM_ENTRY_POINT *entry)
{
    USHORT    offset = 0;

    NVRAM_COPY(&(entry->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY((entry->satellite_name), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));
#endif
    NVRAM_COPY(&(entry->tuning_data.tag),     data+offset, offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_BufferToEntryPoint() entry->tuning_data.tag=[%d]",
        entry->tuning_data.tag));

    switch (entry->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(entry->tuning_data.network.satellite.frequency),        data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.symbol_rate),      data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.orbital_position), data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.modulation),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.FEC_inner),        data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.west_east_flag),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.polarisation),     data+offset, offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(entry->tuning_data.network.cable.frequency),   data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.cable.symbol_rate), data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.cable.modulation),  data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.cable.FEC_inner),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.cable.FEC_outer),   data+offset, offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.frequency),            data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.bandwidth),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.hierarchy_info),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.code_rate_lo),         data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.code_rate_hi),         data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.constellation),        data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.guard_interval),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.transmission_mode),    data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.other_frequency_flag), data+offset, offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.frequency),            data+offset, offset, NVRAM_LONG);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.plp_id),               data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.bandwidth),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.siso_miso),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.guard_interval),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.transmission_mode),    data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.other_frequency_flag), data+offset, offset, NVRAM_BYTE);
        break;

    default:
        break;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY((entry->satellite_name), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));
#endif

}

/* This function converts NVRAM_ENTRY_POINT structure to packed buffer */
void NvUtil_EntryPointToBuffer( BYTE *data, const NVRAM_ENTRY_POINT *entry)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(entry->_inuse_and_checksum), offset, NVRAM_BYTE);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, (entry->satellite_name), offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));
#endif
    NVRAM_COPY(data+offset, &(entry->tuning_data.tag), offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_EntryPointToBuffer() ","entry->tuning_data.tag=[%d]",
        entry->tuning_data.tag));

    switch (entry->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.frequency),        offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.symbol_rate),      offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.orbital_position), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.modulation),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.FEC_inner),        offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.west_east_flag),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.satellite.polarisation),     offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.cable.frequency),   offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.cable.symbol_rate), offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.cable.modulation),  offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.cable.FEC_inner),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.cable.FEC_outer),   offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.frequency),            offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.bandwidth),            offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.hierarchy_info),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.code_rate_lo),         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.code_rate_hi),         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.constellation),        offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.guard_interval),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.transmission_mode),    offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(entry->tuning_data.network.terrestrial.other_frequency_flag), offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.frequency),           offset, NVRAM_LONG);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.plp_id),             offset, NVRAM_SHORT);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.bandwidth),           offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.siso_miso),           offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.guard_interval),      offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.transmission_mode),   offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(entry->tuning_data.network.t2_terrestrial.other_frequency_flag),offset, NVRAM_BYTE);
        break;

    default:
        break;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY(data+offset, (entry->satellite_name), offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));
#endif
}


void NvUtil_BufferToNetworkConfig(BYTE *data, NVRAM_NETWORK_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum),      data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->tuning_data.tag),          data+offset, offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BufferToNetworkConfig() "," serv_info->tuning_data.tag=[%d]",
        serv_info->tuning_data.tag));

    switch (serv_info->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.frequency),        data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.symbol_rate),      data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.orbital_position), data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.modulation),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.FEC_inner),        data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.west_east_flag),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.polarisation),     data+offset, offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.frequency),   data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.symbol_rate), data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.modulation),  data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.FEC_inner),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.FEC_outer),   data+offset, offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.frequency),            data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.bandwidth),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.hierarchy_info),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.code_rate_lo),         data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.code_rate_hi),         data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.constellation),        data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.guard_interval),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.transmission_mode),    data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.other_frequency_flag), data+offset, offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.frequency),            data+offset, offset, NVRAM_LONG);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.plp_id),               data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.bandwidth),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.siso_miso),            data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.guard_interval),       data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.transmission_mode),    data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.other_frequency_flag), data+offset, offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
    NVRAM_COPY(&(serv_info->network_id), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_NetworkConfigToBuffer(BYTE *data, NVRAM_NETWORK_CONFIG *serv_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(serv_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(serv_info->tuning_data.tag),     offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NetworkConfigToBuffer() "," serv_info->tuning_data.tag=[%d]", serv_info->tuning_data.tag));

    switch (serv_info->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.frequency),        offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.symbol_rate),      offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.orbital_position), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.modulation),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.FEC_inner),        offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.west_east_flag),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.satellite.polarisation),     offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.cable.frequency),   offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.cable.symbol_rate), offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.cable.modulation),  offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.cable.FEC_inner),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.cable.FEC_outer),   offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.frequency),            offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.bandwidth),            offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.hierarchy_info),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.code_rate_lo),         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.code_rate_hi),         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.constellation),        offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.guard_interval),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.transmission_mode),    offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info->tuning_data.network.terrestrial.other_frequency_flag), offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.frequency),            offset, NVRAM_LONG);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.plp_id),              offset, NVRAM_SHORT);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.bandwidth),            offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.siso_miso),            offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.guard_interval),       offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.transmission_mode),    offset, NVRAM_BYTE);
        NVRAM_COPY (data+offset, &(serv_info->tuning_data.network.t2_terrestrial.other_frequency_flag), offset, NVRAM_BYTE);
        break;
    default:
        break;
    }
    NVRAM_COPY(data+offset,  &(serv_info->network_id), offset, NVRAM_SHORT);
}


#ifdef FEATURE_PASSIVE_STANDBY
void NvUtil_BufferToPassiveStandbySettings(_in_ BYTE * data, _out_ NVRAM_PSB_SETTINGS * psb_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(psb_settings->_inuse_and_checksum),         data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(psb_settings->psb_enabled),                 data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(psb_settings->active_to_passive_stdby_dur), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(psb_settings->reserved_for_future_1),       data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(psb_settings->reserved_for_future_2),       data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(psb_settings->reserved_for_future_3),       data+offset, offset, NVRAM_LONG);
}

/* This function converts NVRAM_PSB_SETTINGS structure to packed buffer */
void NvUtil_PassiveStandbySettingsToBuffer(_out_ BYTE * data, _in_ NVRAM_PSB_SETTINGS * psb_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(psb_settings->_inuse_and_checksum),          offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(psb_settings->psb_enabled),                  offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(psb_settings->active_to_passive_stdby_dur),  offset, NVRAM_LONG);
    NVRAM_COPY(data+offset,  &(psb_settings->reserved_for_future_1),        offset, NVRAM_LONG);
    NVRAM_COPY(data+offset,  &(psb_settings->reserved_for_future_2),        offset, NVRAM_LONG);
    NVRAM_COPY(data+offset,  &(psb_settings->reserved_for_future_3),        offset, NVRAM_LONG);
}

#endif

void NvUtil_BufferToPassphrase(BYTE *data, NVRAM_PASSPHRASE *passphrase)
{
    USHORT offset = 0;

    NVRAM_COPY(&(passphrase->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((passphrase->passphrase),           data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES));
}

void NvUtil_PassphraseToBuffer(BYTE *data, NVRAM_PASSPHRASE *passphrase)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(passphrase->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (passphrase->passphrase),           offset, (NVRAM_BYTE*EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES));
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

/* This function converts packed buffer to NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST structure */
void NvUtil_BufferToAutoFavSuppressService( BYTE *data,
                                           NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT rec_size)
{
    USHORT svc_count = 0;
    USHORT offset = 0;

    for (svc_count = 0; svc_count < rec_size; svc_count++)
    {
        NVRAM_COPY(&(suppressed_svc[svc_count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(suppressed_svc[svc_count].service_id),          data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(suppressed_svc[svc_count].transport_stream_id), data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(suppressed_svc[svc_count].original_network_id), data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST structure to packed buffer  */
void NvUtil_AutoFavSuppressServiceToBuffer( BYTE *data,
                                           const NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc, USHORT rec_size)
{
    USHORT svc_count = 0;
    USHORT offset = 0;

    for (svc_count = 0; svc_count < rec_size; svc_count++)
    {
        NVRAM_COPY(data+offset, &(suppressed_svc[svc_count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(suppressed_svc[svc_count].service_id),          offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(suppressed_svc[svc_count].transport_stream_id), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(suppressed_svc[svc_count].original_network_id), offset, NVRAM_SHORT);
    }
}

#else

/* This function converts packed buffer to NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST structure */
void NvUtil_BufferToAutoFavSuppressService( BYTE *data,
                                           NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list, USHORT rec_size)
{
    USHORT svc_count = 0;
    USHORT offset = 0;

    NVRAM_COPY(&(suppressed_svc_list->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    for (svc_count = 0; svc_count < rec_size; svc_count++)
    {
        NVRAM_COPY(&(suppressed_svc_list->svc_list[svc_count].service_id),    data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(suppressed_svc_list->svc_list[svc_count].transport_stream_id),    data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(suppressed_svc_list->svc_list[svc_count].original_network_id),    data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST structure to packed buffer  */
void NvUtil_AutoFavSuppressServiceToBuffer(BYTE *data,
                                           const NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list, USHORT rec_size)
{
    USHORT svc_count = 0;
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(suppressed_svc_list->_inuse_and_checksum), offset, NVRAM_BYTE);
    for(svc_count = 0; svc_count < rec_size; svc_count++)
    {
        NVRAM_COPY(data+offset, &(suppressed_svc_list->svc_list[svc_count].service_id),    offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(suppressed_svc_list->svc_list[svc_count].transport_stream_id),    offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(suppressed_svc_list->svc_list[svc_count].original_network_id),    offset, NVRAM_SHORT);
    }
}
#endif

/* This function converts packed buffer to NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST structure */
void NvUtil_BufferToAutoFavGenreSuppressionList( BYTE *data,
                                                NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    USHORT genre_count = 0;
    USHORT offset = 0;
    USHORT max_supp_genres = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;

    NVRAM_COPY(&(suppressed_genre_list->_inuse_and_checksum),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(suppressed_genre_list->suppressed_genre_count), data+offset, offset, NVRAM_BYTE);
    for (genre_count = 0; genre_count < max_supp_genres; genre_count++)
    {
        NVRAM_COPY(&(suppressed_genre_list->genre_list[genre_count]), data+offset, offset, NVRAM_BYTE);
    }
}

/* This function converts NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST structure to packed buffer  */
void NvUtil_AutoFavGenreSuppressionListToBuffer( BYTE *data,
                                                const NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    USHORT genre_count = 0;
    USHORT offset = 0;
    USHORT max_supp_genres = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;

    NVRAM_COPY(data+offset, &(suppressed_genre_list->_inuse_and_checksum),    offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(suppressed_genre_list->suppressed_genre_count), offset, NVRAM_BYTE);
    for (genre_count = 0; genre_count < max_supp_genres; genre_count++)
    {
        NVRAM_COPY(data+offset, &(suppressed_genre_list->genre_list[genre_count]), offset, NVRAM_BYTE);
    }
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts packed buffer to NVRAM_STORAGE_DEVICE_LIST structure */
void NvUtil_BufferToStorageDeviceinfo(BYTE *data, NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT rec_size)
{
    USHORT offset = 0;
    UBYTE device_idx = 0;

    for (device_idx = 0; device_idx < rec_size; device_idx++)
    {
        NVRAM_COPY(&(nv_storage_device[device_idx]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(nv_storage_device[device_idx].vendor_id),           data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(nv_storage_device[device_idx].product_id),          data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(nv_storage_device[device_idx].time),                data+offset, offset, NVRAM_LONG);
    }
}

/* This function converts NVRAM_STORAGE_DEVICE_LIST structure to packed buffer */
void NvUtil_StorageDeviceInfoToBuffer( BYTE *data, const NVRAM_STORAGE_DEVICE *nv_storage_device ,USHORT rec_size)
{
    UBYTE device_idx = 0;
    USHORT  offset = 0;

    for (device_idx = 0; device_idx < rec_size; device_idx++)
    {
        NVRAM_COPY(data+offset, &(nv_storage_device[device_idx]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(nv_storage_device[device_idx].vendor_id),           offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(nv_storage_device[device_idx].product_id),          offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(nv_storage_device[device_idx].time),                offset, NVRAM_LONG);
    }
}

#else

/* This function converts packed buffer to NVRAM_STORAGE_DEVICE_LIST structure */
void NvUtil_BufferToStorageDeviceinfo(BYTE *data, NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    USHORT offset = 0;
    UBYTE device_index = 0;

    NVRAM_COPY(&(nv_storage_device_list->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);

    for (device_index = 0; device_index < EPGE_NV_MAX_STORAGE_DEVICE;device_index++)
    {
        NVRAM_COPY(&(nv_storage_device_list->device[device_index].vendor_id), data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(nv_storage_device_list->device[device_index].product_id), data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(nv_storage_device_list->device[device_index].time), data+offset, offset, NVRAM_LONG);
    }
}

/* This function converts NVRAM_STORAGE_DEVICE_LIST structure to packed buffer */
void NvUtil_StorageDeviceInfoToBuffer(BYTE *data, const NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    UBYTE device_index = 0;
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(nv_storage_device_list->_inuse_and_checksum), offset, NVRAM_BYTE);

    for(device_index = 0; device_index < EPGE_NV_MAX_STORAGE_DEVICE; device_index++)
    {
        NVRAM_COPY (data+offset, &(nv_storage_device_list->device[device_index].vendor_id), offset, NVRAM_LONG);
        NVRAM_COPY (data+offset, &(nv_storage_device_list->device[device_index].product_id), offset, NVRAM_LONG);
        NVRAM_COPY (data+offset, &(nv_storage_device_list->device[device_index].time), offset, NVRAM_LONG);
    }
}

#endif

/* This function converts packed buffer to NVRAM_STORAGE_DEVICE_CONTROL structure */
void NvUtil_BufferToStorageDeviceControl(BYTE *data, NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_storage_device_control->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_storage_device_control->validation_mode),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_storage_device_control->reserved),            data+offset, offset, (NVRAM_BYTE * 2));
}

/* This function converts NVRAM_STORAGE_DEVICE_CONTROL structure to packed buffer */
void NvUtil_StorageDeviceControlToBuffer( BYTE *data, const NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_storage_device_control->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_storage_device_control->validation_mode),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_storage_device_control->reserved),            offset, (NVRAM_BYTE * 2));
}


void NvUtil_BufferToMediaControl(BYTE *data, NVRAM_MEDIA_CONTROL *media_control)
{
    USHORT offset = 0;

    NVRAM_COPY(&(media_control->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(media_control->slideshow_delay),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(media_control->reserved_1),          data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(media_control->reserved_2),          data+offset, offset, NVRAM_LONG);
}

void NvUtil_MediaControlToBuffer (BYTE *data, const NVRAM_MEDIA_CONTROL *media_control)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(media_control->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(media_control->slideshow_delay),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(media_control->reserved_1),          offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(media_control->reserved_2),          offset, NVRAM_LONG);
}

void NvUtil_BufferToEPGServiceListInfo(BYTE *data, NVRAM_EPG_SERVICE_LIST_INFO *list_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(list_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(list_info->sort_criteria),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(list_info->surf_mode),           data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(list_info->reserved),            data+offset, offset, NVRAM_BYTE*3);
}

void NvUtil_EPGServiceListInfoToBuffer(BYTE *data, NVRAM_EPG_SERVICE_LIST_INFO *list_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(list_info->_inuse_and_checksum),  offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(list_info->sort_criteria),        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(list_info->surf_mode),            offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(list_info->reserved),             offset, NVRAM_BYTE*3);
}

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)

/*  Initialise the ReturnPath Configuration on every box restart */
STATUS NvUtil_InitReturnPathConfiguration(void)
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG nvram_data = {0};

    status = NVRAM_GetReturnPathConfiguration(&nvram_data);
    if (status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," APIOfsSelectNwDevAndPort called with Nvram configuration nvram_data"
            ".device_type = %d nvram_data.port_index=%d", nvram_data.device_type, nvram_data.port_index));
        /* Configure the return path configuration */
        status = APIOfsSelectNwDevAndPort(nvram_data.device_type, nvram_data.port_index);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NvUtil_InitReturnPathConfiguration status = %d", status));
    return status;
}

/* This function converts packed buffer to NVRAM_RETURNPATH_CONFIG structure */
void NvUtil_BufferToReturnPathConfiguration(BYTE * data, NVRAM_RETURNPATH_CONFIG * nvram_rpath_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_rpath_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_rpath_config->device_type),         data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_rpath_config->port_index),          data+offset, offset, NVRAM_SHORT);
}

/* This function converts NVRAM_RETURNPATH_CONFIG structure to packed buffer  */
void NvUtil_ReturnPathConfigurationToBuffer (BYTE *data, NVRAM_RETURNPATH_CONFIG *nvram_rpath_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset,  &(nvram_rpath_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_rpath_config->device_type),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset,  &(nvram_rpath_config->port_index),          offset, NVRAM_SHORT);
}
#endif

void NvUtil_BufferToOtherNetworkServiceInfo(_in_ BYTE *data,
                                            _out_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ USHORT no_of_rec)
{
    USHORT offset = 0;
    USHORT service_num = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BufferToOtherNetworkServiceInfo() ","no_of_services=[%d]", no_of_rec));

    for (service_num = 0; service_num < no_of_rec; service_num++)
    {
        /* Copy one service information from buffer to 'serv_info' */
        NVRAM_COPY(&(serv_info[service_num]._inuse_and_checksum),  data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info[service_num].network_info_index),   data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info[service_num].desc.desc_frequency),  data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info[service_num].desc.desc_symbol_rate),data+offset, offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info[service_num].desc.desc_flags),      data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info[service_num].serv_ref.service_id),  data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(serv_info[service_num].serv_ref.transport_stream_id),data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(serv_info[service_num].serv_ref.original_network_id),data+offset, offset, NVRAM_SHORT);
        NVRAM_COPY(&(serv_info[service_num].serv_type),            data+offset, offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_COPY((serv_info[service_num].serv_name),             data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
#endif
        NVRAM_COPY(&(serv_info[service_num].free_ca_mode),         data+offset, offset, NVRAM_BYTE);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_COPY((serv_info[service_num].serv_name),             data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
#endif
    }
}

void NvUtil_OtherNetworkServiceInfoToBuffer( _out_ BYTE *data ,
                                            _in_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ USHORT no_of_rec)
{
    USHORT offset = 0;
    USHORT service_num  = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"OtherNetworkServiceInfoToBuffer() ","no_of_services=[%d]", no_of_rec));

    for (service_num=0; service_num < no_of_rec; service_num++)
    {
        /* Copy one service information from 'serv_info' into buffer  */
        NVRAM_COPY(data+offset, &(serv_info[service_num]._inuse_and_checksum),   offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info[service_num].network_info_index),    offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info[service_num].desc.desc_frequency),   offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info[service_num].desc.desc_symbol_rate), offset, NVRAM_LONG);
        NVRAM_COPY(data+offset, &(serv_info[service_num].desc.desc_flags),       offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(serv_info[service_num].serv_ref.service_id),   offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(serv_info[service_num].serv_ref.transport_stream_id), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(serv_info[service_num].serv_ref.original_network_id), offset, NVRAM_SHORT);
        NVRAM_COPY(data+offset, &(serv_info[service_num].serv_type),             offset, NVRAM_BYTE);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_COPY(data+offset,  (serv_info[service_num].serv_name),             offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
#endif

        NVRAM_COPY(data+offset, &(serv_info[service_num].free_ca_mode),          offset, NVRAM_BYTE);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_COPY(data+offset,  (serv_info[service_num].serv_name),             offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
#endif
    }
}

void NvUtil_BufferToStartupService(_in_ BYTE *data, _out_ NVRAM_STARTUP_SERVICE *starup_service)
{
    USHORT offset = 0;

    NVRAM_COPY(&(starup_service->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(starup_service->pseudo_channel_num), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_StartupServiceToBuffer(_in_ NVRAM_STARTUP_SERVICE *starup_service, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(starup_service->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(starup_service->pseudo_channel_num) ,offset, NVRAM_SHORT);
}

void NvUtil_BufferToStartupServiceEx(_in_ BYTE *data, _out_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    USHORT offset = 0;

    NVRAM_COPY(&(startup_service_ex->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(startup_service_ex->is_updated_via_emm), data+offset, offset, NVRAM_BYTE);
}

void NvUtil_StartupServiceExToBuffer(_in_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(startup_service_ex->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(startup_service_ex->is_updated_via_emm) ,offset, NVRAM_BYTE);
}

#ifdef FEATURE_GLOBAL_SEARCH
/* This function converts packed buffer to NVRAM_SEARCH_HISTORY structure */
void NvUtil_BufferToGlobalSearchHistory( _in_ BYTE *data, _out_ NVRAM_SEARCH_HISTORY *search_history)
{
    USHORT offset = 0;

    NVRAM_COPY (&(search_history->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->audio_language.lang), data+offset, offset, NVRAM_BYTE * 3);
    NVRAM_COPY (&(search_history->subtitle_language.lang), data+offset, offset, NVRAM_BYTE * 3);
    NVRAM_COPY (&(search_history->serv_ref.service_id), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY (&(search_history->serv_ref.transport_stream_id), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY (&(search_history->serv_ref.original_network_id), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY (&(search_history->criteria), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->source), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->search_field), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->start_time), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->end_time), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->catalogue_id), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->classification_id), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->poster_media_classification_id), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->thumbnail_classification_id), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->start_year_of_release), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->end_year_of_release), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->sort_order), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->sort_type), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->offer_id), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->main_genre), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->sub_genre), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->min_parental_rating), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->max_parental_rating), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->max_star_rating), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->min_star_rating), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->content), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->is_collapse_enabled), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->is_subscription_entitlement_enabled), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->item_type_mask), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(search_history->audio_or_subtitle_language.lang), data+offset, offset, NVRAM_BYTE * 3);
    NVRAM_COPY (&(search_history->result_element_type), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(search_history->group_type), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY ((search_history->spare_bytes), data+offset, offset, (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY));
    NVRAM_COPY (&(search_history->searched_string), data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
    NVRAM_COPY (&(search_history->country_of_production), data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
    NVRAM_COPY (&(search_history->broadcaster_name), data+offset, offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
}

/* This function converts NVRAM_SEARCH_HISTORY structure to packed buffer  */
void NvUtil_GlobalSearchHistoryToBuffer( _out_ BYTE *data, _in_ const NVRAM_SEARCH_HISTORY *search_history)
{
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(search_history->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->audio_language.lang), offset, NVRAM_BYTE * 3);
    NVRAM_COPY (data+offset, &(search_history->subtitle_language.lang), offset, NVRAM_BYTE * 3);
    NVRAM_COPY (data+offset, &(search_history->serv_ref.service_id), offset, NVRAM_SHORT);
    NVRAM_COPY (data+offset, &(search_history->serv_ref.transport_stream_id), offset, NVRAM_SHORT);
    NVRAM_COPY (data+offset, &(search_history->serv_ref.original_network_id), offset, NVRAM_SHORT);
    NVRAM_COPY (data+offset, &(search_history->criteria), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->source), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->search_field), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->start_time), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->end_time), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->catalogue_id), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->classification_id), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->poster_media_classification_id), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->thumbnail_classification_id), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->start_year_of_release), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->end_year_of_release), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->sort_order), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->sort_type), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->offer_id), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->main_genre), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->sub_genre), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->min_parental_rating), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->max_parental_rating), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->max_star_rating), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->min_star_rating), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->content), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->is_collapse_enabled), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->is_subscription_entitlement_enabled), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->item_type_mask), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(search_history->audio_or_subtitle_language.lang), offset, NVRAM_BYTE * 3);
    NVRAM_COPY (data+offset, &(search_history->result_element_type), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(search_history->group_type), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, (search_history->spare_bytes), offset, (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY));
    NVRAM_COPY (data+offset, &(search_history->searched_string), offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
    NVRAM_COPY (data+offset, &(search_history->country_of_production), offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
    NVRAM_COPY (data+offset, &(search_history->broadcaster_name), offset, NVRAM_BYTE * EPGE_NV_MAX_SEARCH_STRING_LEN);
}
#endif /* FEATURE_GLOBAL_SEARCH */

void NvUtil_BufferToSubscriptionExpirationInfo(_in_ BYTE *data, _out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(info->_inuse_and_checksum), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->feature_active), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->min_recharge_amount), (data + offset), offset, NVRAM_SHORT);
    NVRAM_COPY(&(info->threshold_format), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->warning_threshold), (data + offset), offset, NVRAM_SHORT);
    NVRAM_COPY(&(info->critical_threshold), (data + offset), offset, NVRAM_SHORT);
    NVRAM_COPY(&(info->time_of_day), (data + offset), offset, NVRAM_SHORT);
    NVRAM_COPY(&(info->periodicity), (data + offset), offset, NVRAM_SHORT);
}

void NvUtil_SubscriptionExpirationInfoToBuffer(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *info, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY((data + offset), &(info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->feature_active), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->min_recharge_amount), offset, NVRAM_SHORT);
    NVRAM_COPY((data + offset), &(info->threshold_format), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->warning_threshold), offset, NVRAM_SHORT);
    NVRAM_COPY((data + offset), &(info->critical_threshold), offset, NVRAM_SHORT);
    NVRAM_COPY((data + offset), &(info->time_of_day), offset, NVRAM_SHORT);
    NVRAM_COPY((data + offset), &(info->periodicity), offset, NVRAM_SHORT);
}

void NvUtil_BufferToPrepaidServiceExpirationInfo(_in_ BYTE *data, _out_ NVRAM_PREPAID_SERVICE_EXPIRATION *info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(info->_inuse_and_checksum), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->start_date), (data + offset), offset, NVRAM_LONG);
    NVRAM_COPY(&(info->threshold_days), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->timeout), (data + offset), offset, NVRAM_BYTE);
    NVRAM_COPY(&(info->periodicity), (data + offset), offset, NVRAM_BYTE);
}

void NvUtil_PrepaidServiceExpirationInfoToBuffer(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *info, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY((data + offset), &(info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->start_date), offset, NVRAM_LONG);
    NVRAM_COPY((data + offset), &(info->threshold_days), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->timeout), offset, NVRAM_BYTE);
    NVRAM_COPY((data + offset), &(info->periodicity), offset, NVRAM_BYTE);
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* This function converts packed buffer to NVRAM_BOX_INFO structure */
void NvUtil_BufferToBoxinfo(BYTE *data, NVRAM_BOX_INFO *box_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(box_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((box_info->sw_version), data+offset, offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
    NVRAM_COPY((box_info->previous_sw_version), data+offset, offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
    NVRAM_COPY(&(box_info->previous_format_version), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(box_info->previous_update_version), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(box_info->diagnostic), data+offset, offset, NVRAM_LONG);
}

/* This function converts NVRAM_BOX_INFO structure to packed buffer   */
void NvUtil_BoxInfoToBuffer(BYTE *data, NVRAM_BOX_INFO *box_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(box_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (box_info->sw_version), offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
    NVRAM_COPY(data+offset, (box_info->previous_sw_version), offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
    NVRAM_COPY(data+offset, &(box_info->previous_format_version), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(box_info->previous_update_version), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(box_info->diagnostic), offset, NVRAM_LONG);
}
#endif

/* This function converts packed buffer to NVRAM_PPV_CONFIGURATION structure */
void NvUtil_BufferToPPVConfiguration(_in_ BYTE *data,_out_ NVRAM_PPV_CONFIGURATION *nv_csb_reset_date)
{
    USHORT  nvram_offset = 0;

    NVRAM_COPY (&(nv_csb_reset_date->_inuse_and_checksum), data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (&(nv_csb_reset_date->next_csb_reset_date), data+nvram_offset, nvram_offset, NVRAM_SHORT);
}

/* This function converts NVRAM_PPV_CONFIGUARTION structure to packed buffer */
void NvUtil_PPVConfigurationToBuffer(_out_ BYTE *data,_in_ const NVRAM_PPV_CONFIGURATION *nv_csb_reset_date)
{
    USHORT  nvram_offset = 0;

    NVRAM_COPY (data+nvram_offset, &(nv_csb_reset_date->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(nv_csb_reset_date->next_csb_reset_date), nvram_offset, NVRAM_SHORT);
}

#ifdef FEATURE_AUTO_FAVOURITES

void NvUtil_InitializeAutoFavConfig(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    UBYTE  srv_type_index = 0;
    UBYTE  week_imp_index = 0;
    NVRAM_AUTO_FAV_CONFIG nvram_auto_fav_config = {0};

    STORAGECONFIG_GetNvramAutoFavConfig (&nvram_auto_fav_config);

    nvram_auto_fav_config.cfg_version = 0;

    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.cfg_version), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.data_overwrite_duration), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.autofav_list_size), *offset, NVRAM_SHORT);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.min_threshold_time), *offset, NVRAM_LONG);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.idle_time), *offset, NVRAM_LONG);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.weightage_mask), *offset, NVRAM_SHORT);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.weightage_of_duration), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.weightage_of_hit), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.weightage_of_start_time), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.num_week_imp), *offset, NVRAM_BYTE);
    NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.num_svc_types), *offset, NVRAM_BYTE);

    for(week_imp_index = 0 ; week_imp_index < nvram_auto_fav_config.num_week_imp; week_imp_index++)
    {
        NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.week_importance[week_imp_index]), *offset, NVRAM_BYTE);
    }

    for(srv_type_index = 0 ; srv_type_index < nvram_auto_fav_config.num_svc_types; srv_type_index++)
    {
        NVRAM_COPY ((buffer+*offset), &(nvram_auto_fav_config.svc_types[srv_type_index]), *offset, (NVRAM_BYTE));
    }
}

void NvUtil_BufferToAutoFavConfig( _in_ BYTE *data, _out_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    USHORT offset = 0;

    NVRAM_COPY (&(auto_fav_config->_inuse_and_checksum),    data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->cfg_version),            data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->data_overwrite_duration),data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->autofav_list_size),      data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY (&(auto_fav_config->min_threshold_time),     data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(auto_fav_config->idle_time),              data+offset, offset, NVRAM_LONG);
    NVRAM_COPY (&(auto_fav_config->weightage_mask),         data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY (&(auto_fav_config->weightage_of_duration),  data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->weightage_of_hit),       data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->weightage_of_start_time),data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->num_week_imp),           data+offset, offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY (&(auto_fav_config->num_svc_types),          data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(auto_fav_config->week_importance),        data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS));
#else
    NVRAM_COPY (&(auto_fav_config->week_importance),        data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS));
    NVRAM_COPY (&(auto_fav_config->num_svc_types),          data+offset, offset, NVRAM_BYTE);
#endif
    NVRAM_COPY (&(auto_fav_config->svc_types),              data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES));
}

void NvUtil_AutoFavConfigToBuffer( _out_ BYTE *data, _in_ const NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(auto_fav_config->_inuse_and_checksum),    offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->cfg_version),            offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->data_overwrite_duration),offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->autofav_list_size),      offset, NVRAM_SHORT);
    NVRAM_COPY (data+offset, &(auto_fav_config->min_threshold_time),     offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(auto_fav_config->idle_time),              offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(auto_fav_config->weightage_mask),         offset, NVRAM_SHORT);
    NVRAM_COPY (data+offset, &(auto_fav_config->weightage_of_duration),  offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->weightage_of_hit),       offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->weightage_of_start_time),offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->num_week_imp),           offset, NVRAM_BYTE);
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY (data+offset, &(auto_fav_config->num_svc_types),          offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(auto_fav_config->week_importance),        offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS));
#else
    NVRAM_COPY (data+offset, &(auto_fav_config->week_importance),        offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS));
    NVRAM_COPY (data+offset, &(auto_fav_config->num_svc_types),          offset, NVRAM_BYTE);
#endif
    NVRAM_COPY (data+offset, &(auto_fav_config->svc_types),              offset, (NVRAM_BYTE*EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES));
}
#endif

/*Initialize wifi information to default values*/
void NvUtil_InitializeWifiInformation(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_WIFI_INFO wifi_info = {0, };

    /*Defealt value of connection type used to check
    default wifi persistent memory status */
    wifi_info.connection_type = NV_WIFI_CONNECTION_TYPE_NONE;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_COPY((buffer+*offset), &wifi_info._inuse_and_checksum, *offset, NVRAM_BYTE);
#endif
    NVRAM_COPY((buffer+*offset), &wifi_info.connection_type, *offset, NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_info.encryption_type, *offset, NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_info.status_flag, *offset, NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_info.encryption_key, *offset, NV_WIFI_ENCRYPTION_KEY_MAX_LEN * NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_info.access_point_name, *offset, NV_WIFI_AP_NAME_MAX_LEN * NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_info.mac_address, *offset, NV_WIFI_AP_MAC_ADDR_MAX_LEN * NVRAM_BYTE);
}

/* This function converts packed buffer to NVRAM_WIFI_INFO structure */
void NvUtil_BufferToWifiInformation( _in_ BYTE *data, _out_ NVRAM_WIFI_INFO *wifi_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(wifi_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(wifi_info->connection_type),     data+offset, offset, NVRAM_BYTE );
    NVRAM_COPY(&(wifi_info->encryption_type),     data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(wifi_info->status_flag),         data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(wifi_info->encryption_key),      data+offset, offset, NVRAM_BYTE * NV_WIFI_ENCRYPTION_KEY_MAX_LEN);
    NVRAM_COPY(&(wifi_info->access_point_name),   data+offset, offset, NVRAM_BYTE * NV_WIFI_AP_NAME_MAX_LEN);
    NVRAM_COPY(&(wifi_info->mac_address),         data+offset, offset, NVRAM_BYTE * NV_WIFI_AP_MAC_ADDR_MAX_LEN);
}

/* This function converts NVRAM_WIFI_INFO structure to packed buffer  */
void NvUtil_WifiInformationToBuffer( _out_ BYTE *data, _in_ const NVRAM_WIFI_INFO *wifi_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(wifi_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(wifi_info->connection_type),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(wifi_info->encryption_type),     offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(wifi_info->status_flag),         offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(wifi_info->encryption_key),      offset, NVRAM_BYTE * NV_WIFI_ENCRYPTION_KEY_MAX_LEN);
    NVRAM_COPY(data+offset, &(wifi_info->access_point_name),   offset, NVRAM_BYTE * NV_WIFI_AP_NAME_MAX_LEN);
    NVRAM_COPY(data+offset, &(wifi_info->mac_address),         offset, NVRAM_BYTE * NV_WIFI_AP_MAC_ADDR_MAX_LEN);
}


/* This function converts packed buffer to NVRAM_WIFI_ACCESS_POINT_PARAMS structure */
void NvUtil_BufferToWifiAcessPointParams( _in_ BYTE *data, _out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    ULONG offset = 0;

    NVRAM_COPY (&(wifi_ap_params->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(wifi_ap_params->ap_channel), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(wifi_ap_params->ap_interface), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(wifi_ap_params->ssid), data+offset, offset,
        (NVRAM_BYTE*EPGE_NV_MAX_WIFI_AP_SSID_SIZE));
    NVRAM_COPY (&(wifi_ap_params->pwd), data+offset, offset,
        (NVRAM_BYTE*EPGE_NV_MAX_WIFI_AP_PWD_SIZE));
}

/* This function converts NVRAM_WIFI_ACCESS_POINT_PARAMS structure to packed buffer  */
void NvUtil_WifiAcessPointParamsToBuffer( _out_ BYTE *data, _in_ const NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    ULONG offset = 0;

    NVRAM_COPY (data+offset, &(wifi_ap_params->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(wifi_ap_params->ap_channel), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(wifi_ap_params->ap_interface), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(wifi_ap_params->ssid), offset,
         (NVRAM_BYTE*EPGE_NV_MAX_WIFI_AP_SSID_SIZE));
    NVRAM_COPY (data+offset, &(wifi_ap_params->pwd), offset,
         (NVRAM_BYTE*EPGE_NV_MAX_WIFI_AP_PWD_SIZE));
}

void NvUtil_BufferToUpnpDeviceSettings( _in_ BYTE *data, _out_ NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    USHORT offset = 0;

    NVRAM_COPY (&(upnp_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(upnp_settings->enabled_services), data+offset, offset, NVRAM_LONG);

    NVRAM_COPY (&(upnp_settings->friendly_name), data+offset, offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}

void NvUtil_UpnpDeviceSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(upnp_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(upnp_settings->enabled_services), offset, NVRAM_LONG);
    NVRAM_COPY (data+offset, &(upnp_settings->friendly_name), offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}

void NvUtil_BufferToBTAdapterDeviceSettings( _in_ BYTE *data, _out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings)
{
    USHORT offset = 0;

    NVRAM_COPY (&(bt_adapter_device_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(bt_adapter_device_settings->auto_connect), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(bt_adapter_device_settings->address), data+offset, offset,
    (NVRAM_BYTE*EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH));
    NVRAM_COPY (&(bt_adapter_device_settings->friendly_name), data+offset, offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}

void NvUtil_BTAdapterDeviceSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings)
{
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(bt_adapter_device_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(bt_adapter_device_settings->auto_connect), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(bt_adapter_device_settings->address), offset,
    (NVRAM_BYTE*EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH));
    NVRAM_COPY (data+offset, &(bt_adapter_device_settings->friendly_name), offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}


/*Initialize wish list item to default values*/
void NvUtil_InitializeWishList(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_WISH_LIST_ITEM nv_wish_list = {0};
    USHORT wl_uri_len = EPGE_NV_MAX_LOCATOR_URI_LENGTH;

    NVRAM_COPY((buffer+*offset), nv_wish_list.content_identifier, *offset,
        (NVRAM_BYTE * wl_uri_len));
}

/* This function converts packed buffer to NVRAM_WISH_LIST structure */
void NvUtil_BufferToWishListItem( _in_ BYTE *data, _out_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT rec_size)
{
    USHORT wl_count = 0;
    USHORT offset = 0;
    USHORT wl_uri_len = EPGE_NV_MAX_LOCATOR_URI_LENGTH;

    for (wl_count = 0; wl_count < rec_size; wl_count++)
    {
        NVRAM_COPY(&(wish_list_item[wl_count]._inuse_and_checksum), data+offset,
            offset, NVRAM_BYTE);
        NVRAM_COPY(&(wish_list_item[wl_count].content_identifier), data+offset, offset,
            NVRAM_BYTE * wl_uri_len);
    }
}

/* This function converts NVRAM_WISH_LIST structure to packed buffer  */
void NvUtil_WishListItemToBuffer( _out_ BYTE *data, _in_ const NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT rec_size)
{
    USHORT wl_count = 0;
    USHORT offset = 0;
    USHORT wl_uri_len = EPGE_NV_MAX_LOCATOR_URI_LENGTH;

    for (wl_count = 0; wl_count < rec_size; wl_count++)
    {
        NVRAM_COPY(data+offset, &(wish_list_item[wl_count]._inuse_and_checksum),
            offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(wish_list_item[wl_count].content_identifier), offset,
            NVRAM_BYTE * wl_uri_len);
    }
}

/* This function converts packed buffer to NVRAM_EPG_PREF_LANG_SETTINGS structure */
void NvUtil_BufferToEpgPrefLangSettings( _in_ BYTE *data, _out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    USHORT l_count = 0;
    USHORT offset = 0;

    NVRAM_COPY(&(epg_pref_lang_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);

    for (l_count = 0; l_count < EPGE_NV_MAX_EPG_PREF_LANG; l_count++)
    {
    	NVRAM_COPY(epg_pref_lang_settings->epg_pref_language[l_count].lang, data+offset, offset, (NVRAM_BYTE * 3));
    }
}

/* This function converts NVRAM_EPG_PREF_LANG_SETTINGS structure to packed buffer  */
void NvUtil_EpgPrefLangSettingsToBuffer( _out_ BYTE *data, _in_ const NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    USHORT l_count = 0;
    USHORT offset = 0;


    NVRAM_COPY(data+offset, &(epg_pref_lang_settings->_inuse_and_checksum), offset, NVRAM_BYTE);

    for (l_count = 0; l_count < EPGE_NV_MAX_EPG_PREF_LANG; l_count++)
    {
    	NVRAM_COPY(data+offset, epg_pref_lang_settings->epg_pref_language[l_count].lang, offset, (NVRAM_BYTE * 3));
    }
}

/* This function converts packed buffer to NVRAM_PROFILE_SERVICE_LIST structure */
void NvUtil_BufferToProfileServiceList(_in_ BYTE *data, _out_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list)
{
    USHORT serv_index   = 0;
    USHORT offset = 0;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    NVRAM_COPY(&(profile_service_list->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(profile_service_list->user_id), data+offset, offset, NVRAM_BYTE);
    for(serv_index = 0; serv_index < max_num_profile_services ;serv_index++)
    {
        NVRAM_COPY(&(profile_service_list->pseudo_ch[serv_index]), data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_PROFILE_SERVICE_LIST structure to packed buffer  */
void NvUtil_ProfileServiceListToBuffer(_out_ BYTE *data, _in_ const NVRAM_PROFILE_SERVICE_LIST *profile_service_list)
{
    USHORT serv_index   = 0;
    USHORT offset = 0;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    NVRAM_COPY(data+offset, &(profile_service_list->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(profile_service_list->user_id), offset, NVRAM_BYTE);
    for(serv_index = 0; serv_index < max_num_profile_services; serv_index++)
    {
        NVRAM_COPY(data+offset, &(profile_service_list->pseudo_ch[serv_index]), offset, NVRAM_SHORT);
    }
}

void NvUtil_BufferToNVRAMCorruptionInfo(_in_ BYTE *data, _out_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(corruption_info->_inuse_and_checksum), data+nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(corruption_info->date), data+nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(corruption_info->counter), data+nv_offset, nv_offset, NVRAM_SHORT);
}

void NvUtil_NVRAMCorruptionInfoToBuffer(_in_ NVRAM_CORRUPTION_INFO *corruption_info, _out_ BYTE *data)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(data+nv_offset, &(corruption_info->_inuse_and_checksum), nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(corruption_info->date), nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(corruption_info->counter), nv_offset, NVRAM_SHORT);
}

/* This function converts packed buffer to NVRAM_GENERAL_SETTINGS_EX structure */
void NvUtil_BufferToGeneralSettingsEx(BYTE *data, NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(general_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->subtitle_preference), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->subtitle_type_preference), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->pdl_playback_setting), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->frontpanel_config), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->user_settings_update_emm_id), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->master_lock_status), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->cloud_sync_flag), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->epg_transparency_level), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(general_settings->home_screen_timeout), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(general_settings->gen_purpose_flags), data+offset, offset, NVRAM_SHORT);
}

/* This function converts NVRAM_GENERAL_SETTINGS_EX structure to packed buffer  */
void NvUtil_GeneralSettingsExToBuffer(BYTE *data, const NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(general_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->subtitle_preference), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->subtitle_type_preference), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->pdl_playback_setting), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->frontpanel_config), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->user_settings_update_emm_id), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->master_lock_status), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->cloud_sync_flag), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->epg_transparency_level), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(general_settings->home_screen_timeout), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(general_settings->gen_purpose_flags), offset, NVRAM_SHORT);
}

void NvUtil_BufferToCUGGroupInfo(BYTE *data, NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    USHORT offset = 0;
    if (0 < EPGE_NV_MAX_CUG_INFO_LENGTH)
    {
        NVRAM_COPY(&(nv_cug_epg_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(nv_cug_epg_info->cug_epg_info), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_CUG_INFO_LENGTH));
    }
}

void NvUtil_CUGGroupInfoToBuffer(BYTE *data, NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    USHORT offset = 0;

    if (0 < EPGE_NV_MAX_CUG_INFO_LENGTH)
    {
        NVRAM_COPY(data+offset, &(nv_cug_epg_info->_inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(nv_cug_epg_info->cug_epg_info), offset, (NVRAM_BYTE*EPGE_NV_MAX_CUG_INFO_LENGTH));
    }
}

/* This function converts NVRAM_SERVER_URL_INFO structure to packed buffer  */
void NvUtil_ServerURLInfoToBuffer( _out_ BYTE *data, _in_ NVRAM_SERVER_URL_INFO *url_info)
{
    USHORT nvram_offset = 0;

    if (0 < EPGE_MAX_SERVER_URL_LEN)
    {
        NVRAM_COPY (data+nvram_offset, &(url_info->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);

        NVRAM_COPY (data+nvram_offset, &(url_info->address_type), nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nvram_offset, &(url_info->ip_version),   nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nvram_offset, &(url_info->port_number),  nvram_offset, NVRAM_BYTE * 2);
        NVRAM_COPY (data+nvram_offset, &(url_info->url), nvram_offset, NVRAM_BYTE * EPGE_MAX_SERVER_URL_LEN);
    }
}

/* This function converts packed buffer to NVRAM_SEARCH_HISTORY structure */
void NvUtil_BufferToServerURLInfo( _in_ BYTE *data, _out_ NVRAM_SERVER_URL_INFO *url_info)
{
    USHORT nvram_offset = 0;

    if (0 < EPGE_MAX_SERVER_URL_LEN)
    {
        NVRAM_COPY (&(url_info->_inuse_and_checksum), data+nvram_offset, nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (&(url_info->address_type), data+nvram_offset, nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (&(url_info->ip_version),   data+nvram_offset, nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (&(url_info->port_number),  data+nvram_offset, nvram_offset, NVRAM_BYTE * 2);
        NVRAM_COPY (&(url_info->url), data+nvram_offset, nvram_offset, NVRAM_BYTE * EPGE_MAX_SERVER_URL_LEN);
    }
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/* This function converts NVRAM_QRCODE_URL_INFO structure to packed buffer  */
void NvUtil_QrcodeURLInfoToBuffer( _out_ BYTE *data, _in_ NVRAM_QRCODE_URL_INFO *url_info)
{
    USHORT nvram_offset = 0;

    if (0 < EPGE_MAX_QRCODE_URL_LEN)
    {
        NVRAM_COPY (data+nvram_offset, &(url_info->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nvram_offset, &(url_info->url), nvram_offset, NVRAM_BYTE * EPGE_MAX_QRCODE_URL_LEN);
    }
}

/* This function converts packed buffer to NVRAM_QRCODE_URL_INFO structure */
void NvUtil_BufferToQrcodeURLInfo( _in_ BYTE *data, _out_ NVRAM_QRCODE_URL_INFO *url_info)
{
    USHORT nvram_offset = 0;

    if (0 < EPGE_MAX_QRCODE_URL_LEN)
    {
        NVRAM_COPY (&(url_info->_inuse_and_checksum), data+nvram_offset, nvram_offset, NVRAM_BYTE);
        NVRAM_COPY (&(url_info->url), data+nvram_offset, nvram_offset, NVRAM_BYTE * EPGE_MAX_QRCODE_URL_LEN);
    }
}
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NvUtil_BufferToCustomOSDSettings(_in_ BYTE *data, _out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(osd_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(osd_settings->lang.lang, data+offset, offset, (NVRAM_BYTE * 3));
}

void NvUtil_CustomOSDSettingsToBuffer(_in_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(osd_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, osd_settings->lang.lang, offset, (NVRAM_BYTE*3));
}

void NvUtil_BufferToAppMenuBlockConfig(_in_ BYTE *data, _out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_conig)
{
    USHORT offset = 0;

    NVRAM_COPY(&(block_conig->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(block_conig->block_state), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(block_conig->block_menu_item_count), data+offset, offset, NVRAM_BYTE);

    if (block_conig->block_menu_item_count > 0)
    {
        NVRAM_COPY(block_conig->block_menu_item_id, data+offset, offset, (NVRAM_LONG*block_conig->block_menu_item_count));
    }
}

void NvUtil_AppMenuBlockConfigToBuffer(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_conig, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(block_conig->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(block_conig->block_state), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(block_conig->block_menu_item_count), offset, NVRAM_BYTE);

    /* Array safe check condition */
    if (block_conig->block_menu_item_count > EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT)
    {
        block_conig->block_menu_item_count = EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT;
    }
    if (block_conig->block_menu_item_count > 0)
    {
        NVRAM_COPY(data+offset, block_conig->block_menu_item_id, offset, (NVRAM_LONG*block_conig->block_menu_item_count));
    }
}

#ifdef FEATURE_HDSUPPORT
void NvUtil_VideoOutputPortsToBuffer(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports, _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(video_ports->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(video_ports->port_mask), offset, NVRAM_SHORT);
}

void NvUtil_BufferToVideoOutputPorts(_in_ BYTE *data, _out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    USHORT offset = 0;

    NVRAM_COPY(&(video_ports->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(video_ports->port_mask), data+offset, offset, NVRAM_SHORT);
}
void NvUtil_PbitDCVideoModeToBuffer(_out_ BYTE *data, _in_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
	USHORT offset = 0;
	NVRAM_COPY(data+offset, &(video_mode->_inuse_and_checksum), offset, NVRAM_BYTE);
	NVRAM_COPY(data+offset, &(video_mode->restore_video_mode), offset, NVRAM_BYTE);
}

void NvUtil_BufferToPbitDCVideoMode(_in_ BYTE *data, _out_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
	USHORT offset = 0;
	NVRAM_COPY(&(video_mode->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
	NVRAM_COPY(&(video_mode->restore_video_mode), data+offset, offset, NVRAM_BYTE);
}
#endif /* FEATURE_HDSUPPORT*/
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

/* This function converts packed buffer to NVRAM_SYSTEM_SETTINGS structure */
void NvUtil_BufferToSystemSettings(_in_ BYTE *data,
    _out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_system_settings->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->line_standard), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->video_standard), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((nvram_system_settings->audio_language_1.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY((nvram_system_settings->audio_language_2.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY((nvram_system_settings->audio_language_3.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY((nvram_system_settings->subtitle_language_1.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY((nvram_system_settings->subtitle_language_2.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY((nvram_system_settings->subtitle_language_3.lang), data+offset, offset, (NVRAM_BYTE*3));
    NVRAM_COPY(&(nvram_system_settings->video_stop_mode), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->channel_number), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->channel_mode), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->volume_level), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_system_settings->audio_preference), data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_SYSTEM_SETTINGS structure to packed buffer  */
void NvUtil_SystemSettingsToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nvram_system_settings->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->line_standard), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->video_standard), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (nvram_system_settings->audio_language_1.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, (nvram_system_settings->audio_language_2.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, (nvram_system_settings->audio_language_3.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, (nvram_system_settings->subtitle_language_1.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, (nvram_system_settings->subtitle_language_2.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, (nvram_system_settings->subtitle_language_3.lang), offset, (NVRAM_BYTE*3));
    NVRAM_COPY(data+offset, &(nvram_system_settings->video_stop_mode), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->channel_number), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->channel_mode), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->volume_level), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_system_settings->audio_preference), offset, NVRAM_BYTE);
}

#ifdef FEATURE_EPG_ADS
/* This function converts packed buffer to NVRAM_EPG_ADS_CONFIG structure */
void NvUtil_BufferToEpgAdsConfig(_in_ BYTE *data, _out_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(epg_ads_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(epg_ads_config->acquisition_req),         data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_EPG_ADS_CONFIG structure to packed buffer    */
void NvUtil_EpgAdsConfigToBuffer (_out_ BYTE *data, _in_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(epg_ads_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(epg_ads_config->acquisition_req),         offset, NVRAM_BYTE);
}

/* This function converts packed buffer to NVRAM_BOOTUP_AD_CONFIG structure */
void NvUtil_BufferToBootupAdConfig(_in_ BYTE *data, _out_  NVRAM_BOOTUP_AD_CONFIG *bootup_ad_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(bootup_ad_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(bootup_ad_config->ad_duration),         data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_BOOTUP_AD_CONFIG structure to packed buffer    */
void NvUtil_BootupAdConfigToBuffer (_out_ BYTE *data, _in_ NVRAM_BOOTUP_AD_CONFIG *bootup_ad_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(bootup_ad_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(bootup_ad_config->ad_duration),         offset, NVRAM_BYTE);
}
#endif

void NvUtil_BufferToFontDownloadCfg(_in_ BYTE *data, _out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    USHORT offset = 0;

    NVRAM_COPY(&(font_download_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(font_download_config->to_downalod), data+offset, offset, NVRAM_BYTE);
}

void NvUtil_FontDownlaodCfgToBuffer(_in_ BYTE *data, _out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(font_download_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(font_download_config->to_downalod), offset, NVRAM_BYTE);
}

/*This function converts packed buffer to NVRAM_CUSTOM_SERVICE structure*/
void NvUtil_BufferToCustomService(_in_ BYTE *data, _in_ UBYTE rec_size, _out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    USHORT offset = 0;
    UBYTE indx = 0;

    for (indx = 0; indx < rec_size; indx++)
    {
        NVRAM_COPY(&nv_custom_serv[indx]._inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&nv_custom_serv[indx].purpose, data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&nv_custom_serv[indx].id_type, data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&nv_custom_serv[indx].service_identifier, data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_CUSTOM_SERVICE structure to packed buffer*/
void NvUtil_CustomServiceToBuffer(_out_ BYTE *data, _in_ UBYTE rec_size, _in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    USHORT offset = 0;
    UBYTE indx = 0;

    for (indx = 0; indx < rec_size; indx++)
    {
        NVRAM_COPY(data+offset, &nv_custom_serv[indx]._inuse_and_checksum, offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &nv_custom_serv[indx].purpose,         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &nv_custom_serv[indx].id_type,         offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &nv_custom_serv[indx].service_identifier,  offset, NVRAM_SHORT);
    }
}

/*This function converts packed buffer to NVRAM_BOX_PURCHASE_MODE structure*/
void NvUtil_BufferToBoxPurchaseMode(_in_ BYTE *data, _out_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_box_mode->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_box_mode->box_purchase_mode,   data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_BOX_PURCHASE_MODE structure to packed buffer*/
void NvUtil_BoxPurchaseModeToBuffer(_out_ BYTE *data, _in_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_box_mode->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_box_mode->box_purchase_mode,   offset, NVRAM_BYTE);
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
void NvUtil_BufferToAccountBalanceInfoEx(_in_ BYTE *data,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    USHORT offset = 0;
    /*fixed length Cannot be changed*/
    NVRAM_COPY(&(nvram_balance_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY((nvram_balance_info->byte0bit7), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT7_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit6), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT6_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit5), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT5_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit4), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT4_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit3), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT3_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit2), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT2_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit1), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT1_SIZE);
    NVRAM_COPY((nvram_balance_info->byte0bit0), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT0_SIZE);

    NVRAM_COPY((nvram_balance_info->byte1bit5), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT5_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit4), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT4_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit3), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT3_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit2), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT2_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit1), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT1_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit0), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT0_SIZE);
    /*variable length*/
    NVRAM_COPY((nvram_balance_info->byte1bit7), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT7_SIZE);
    NVRAM_COPY((nvram_balance_info->byte1bit6), data+offset, offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT6_SIZE);

}

void NvUtil_AccountBalanceInfoToBufferEx(_out_ BYTE *data,
    _in_ const NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    USHORT offset = 0;
/* Fixed length*/
    NVRAM_COPY(data+offset, &(nvram_balance_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit7), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT7_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit6), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT6_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit5), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT5_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit4), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT4_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit3), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT3_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit2), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT2_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit1), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT1_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte0bit0), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT0_SIZE);

    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit5), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT5_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit4), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT4_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit3), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT3_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit2), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT2_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit1), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT1_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit0), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT0_SIZE);
/* Variable Length*/
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit7), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT7_SIZE);
    NVRAM_COPY(data+offset, (nvram_balance_info->byte1bit6), offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT6_SIZE);
}
#endif/*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
/* This function converts packed buffer to NVRAM_ACCOUNT_BALANCE_INFO structure */
void NvUtil_BufferToAccountBalanceInfo(_in_ BYTE *data,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nvram_balance_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nvram_balance_info->balance_generation_date), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->previous_recharge_date), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->next_recharge_date), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->original_balance), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->daily_burn_rate), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->previous_recharge_amount), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(nvram_balance_info->monthly_rent), data+offset, offset, NVRAM_LONG);
}

/* This function converts NVRAM_ACCOUNT_BALANCE_INFO structure to packed buffer  */
void NvUtil_AccountBalanceInfoToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nvram_balance_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nvram_balance_info->balance_generation_date), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->previous_recharge_date), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->next_recharge_date), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->original_balance), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->daily_burn_rate), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->previous_recharge_amount), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(nvram_balance_info->monthly_rent), offset, NVRAM_LONG);
}
#endif /* FEATURE_ACCOUNT_BALANCE */

void NvUtil_LowBalanceInfoToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(low_balance_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(low_balance_info->bmail_read_status), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(low_balance_info->threshold_type), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(low_balance_info->subscription_exp_date), offset, NVRAM_LONG);
}

void NvUtil_BufferToLowBalanceInfo(_in_ BYTE *data,
    _out_ NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(low_balance_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(low_balance_info->bmail_read_status), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(low_balance_info->threshold_type), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(low_balance_info->subscription_exp_date), data+offset, offset, NVRAM_LONG);
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
/* This function converts packed buffer to NVRAM_REMINDER_ATTRIBUTES structure */
void NvUtil_BufferToReminderAttributes(_in_ BYTE *data,
    _out_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    USHORT offset = 0;

    NVRAM_COPY(&(reminder_attributes->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(reminder_attributes->consider_conflict_interval), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(reminder_attributes->conflict_interval), data+offset, offset, NVRAM_LONG);
}

/* This function converts NVRAM_REMINDER_ATTRIBUTES structure to packed buffer  */
void NvUtil_ReminderAttributesToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(reminder_attributes->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(reminder_attributes->consider_conflict_interval), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(reminder_attributes->conflict_interval), offset, NVRAM_LONG);
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_TIME_BASED_BLOCK
void NvUtil_TimeBasedBlockConfigToBuffer(_in_ BYTE *data, _out_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(time_based_block_config->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(time_based_block_config->enabled), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(time_based_block_config->block_mode), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(time_based_block_config->recurrence_mode), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(time_based_block_config->repeat_days), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(time_based_block_config->start_time), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(time_based_block_config->end_time), offset, NVRAM_LONG);
}

void NvUtil_BufferToTimeBasedBlockConfig(_in_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,
    _out_ BYTE *data)
{
    USHORT offset = 0;

    NVRAM_COPY(&(time_based_block_config->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(time_based_block_config->enabled), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(time_based_block_config->block_mode), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(time_based_block_config->recurrence_mode), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(time_based_block_config->repeat_days), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(time_based_block_config->start_time), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(time_based_block_config->end_time), data+offset, offset, NVRAM_LONG);
}
#endif

#ifdef FEATURE_SKIPPED_SERVICE
/* This function converts packed buffer to NVRAM_SKIPPED_CHANNEL structure */
void  NvUtil_BufferToSkipped(_in_ const BYTE *data, _out_ NVRAM_SKIPPED_CHANNEL *skipped_channel_list,
    _in_ USHORT rec_size)
{
    USHORT count = 0;
    USHORT offset = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(&(skipped_channel_list[count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(skipped_channel_list[count].user_id), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(skipped_channel_list[count].pseudo_ch), data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_SKIPPED_CHANNEL structure to packed buffer  */
void NvUtil_SkippedToBuffer(_out_ BYTE *data, _in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel_list,
    _in_ USHORT rec_size)
{
    USHORT count = 0;
    USHORT offset = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(data+offset, &(skipped_channel_list[count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(skipped_channel_list[count].user_id), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(skipped_channel_list[count].pseudo_ch), offset, NVRAM_SHORT);
    }
}
#endif /* FEATURE_SKIPPED_SERVICE */


#ifdef ERROR_PERSIST_MEDIUM_NVRAM

void NvUtil_BufferToCriticalError( _in_ BYTE *data, _out_ NVRAM_CRITICAL_ERROR *critical_error)
{
    USHORT offset = 0;

    NVRAM_COPY (&(critical_error->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
	NVRAM_COPY (&(critical_error->state), data+offset, offset, NVRAM_BYTE);
	NVRAM_COPY (&(critical_error->error_message), data+offset, offset, (NVRAM_BYTE*EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE));
}

void NvUtil_CriticalErrorToBuffer( _out_ BYTE *data, _in_ const NVRAM_CRITICAL_ERROR *critical_error)
{
    USHORT offset = 0;

    NVRAM_COPY (data+offset, &(critical_error->_inuse_and_checksum), offset, NVRAM_BYTE);
	NVRAM_COPY (data+offset, &(critical_error->state), offset, NVRAM_BYTE);
	NVRAM_COPY (data+offset, &(critical_error->error_message), offset, (NVRAM_BYTE*EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE));
}

#endif /*ERROR_PERSIST_MEDIUM_NVRAM */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
void NvUtil_MediaServerSettingsToBuffer(BYTE *data, NVRAM_MEDIASERVER_SETTINGS*mediaserver_settings_data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(mediaserver_settings_data->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(mediaserver_settings_data->device_type), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(mediaserver_settings_data->device_udn),         offset, (NVRAM_BYTE * EPGE_NV_MAX_UDN_SIZE));
    NVRAM_COPY(data+offset, &(mediaserver_settings_data->friendly_name),         offset, (NVRAM_BYTE * EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
    NVRAM_COPY(data+offset, &(mediaserver_settings_data->device_uuid),         offset, (NVRAM_BYTE * EPGE_NV_MAX_UUID_SIZE));
}

void NvUtil_BufferToMediaServerSettings(BYTE *data, NVRAM_MEDIASERVER_SETTINGS *mediaserver_settings_data)
{
    USHORT offset = 0;

    NVRAM_COPY(&(mediaserver_settings_data->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(mediaserver_settings_data->device_type), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(mediaserver_settings_data->device_udn),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_UDN_SIZE));
    NVRAM_COPY(&(mediaserver_settings_data->friendly_name),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
    NVRAM_COPY(&(mediaserver_settings_data->device_uuid),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_UUID_SIZE));
}
#endif
/* Item id will be different in Non Tlv format and Tlv format because Some item got
   deleted in TLV format */
E_NVRAM_ITEM_ID NvUtil_GetTLVItemIdFromNonTLVItemId(_in_ NVRAM_ITEM_ID nv_item_id)
{
    E_NVRAM_ITEM_ID item_id = E_NV_LAST_ITEM_ID;

    switch (nv_item_id)
    {
    case NV_VERSION:                item_id = E_NV_HEADER_INFO;             break;
    case NV_GENERAL_SETTINGS:       item_id = E_NV_GENERAL_SETTINGS;        break;
    case NV_ACTIVE_USER:            item_id = E_NV_ACTIVE_USER;             break;
    case NV_XTV_GENERAL_SETTINGS:   item_id = E_NV_XTV_GENERAL_SETTINGS;    break;
    case NV_DOLBY_DIGITAL_SETTINGS: item_id = E_NV_DOLBY_DIGITAL_SETTINGS;  break;
    case NV_LAST_TUNED_CHANNEL:     item_id = E_NV_LAST_TUNED_CHANNEL;      break;
    case NV_ENTRY_POINT:            item_id = E_NV_ENTRY_POINT;             break;
    case NV_BLOCKED_CHANNEL:        item_id = E_NV_BLOCKED_CHANNEL;         break;
    case NV_FAVORITE_CHANNEL:       item_id = E_NV_FAVORITE_CHANNEL;        break;
    case NV_USER:                   item_id = E_NV_USER;                    break;
    case NV_BOOKED_PROGRAM:         item_id = E_NV_BOOKED_PROGRAM;          break;
    case NV_CURRENCY_FORMAT:        item_id = E_NV_CURRENCY_FORMAT;         break;
    case NV_EPG_BUFFER:             item_id = E_NV_EPG_BUFFER;              break;
    case NV_LNB_CONFIG:             item_id = E_NV_LNB_CONFIG;              break;
    case NV_NETWORK_CONFIG:         item_id = E_NV_NETWORK_CONFIG;          break;
    case NV_NETWORK_INFO:           item_id = E_NV_NETWORK_INFO;            break;
    case NV_OTHER_NETWORK_SERVICE_INFO: item_id = E_NV_OTHER_NETWORK_SERVICE_INFO; break;
    case NV_SCART_SETTINGS:         item_id = E_NV_SCART_SETTINGS;          break;
    case NV_HD_SETTINGS:            item_id = E_NV_HD_SETTINGS;             break;
    case NV_SATCR_CONFIG:           item_id = E_NV_SATCR_CONFIG;            break;
    case NV_AUDIO_CONTROL:          item_id = E_NV_AUDIO_CONTROL;           break;
    case NV_IPCONFIG_CONTROL:       item_id = E_NV_IPCONFIG_CONTROL;        break;
    case NV_AUTO_STANDBY_SETTINGS:  item_id = E_NV_AUTO_STANDBY_SETTINGS;   break;
    case NV_REMOTE_BOOKING:         item_id = E_NV_REMOTE_BOOKING;          break;
    case NV_PPCCONFIG_PARAMS:       item_id = E_NV_PPCCONFIG_PARAMS;        break;
    case NV_BOOKED_PROGRAM_HISTORY: item_id = E_NV_BOOKED_PROGRAM_HISTORY;  break;
    case NV_BISS_CONFIG:            item_id = E_NV_BISS_CONFIG;             break;
    case NV_DU_CFG:                 item_id = E_NV_DU_CFG;                  break;
    case NV_CALLER_ID:              item_id = E_NV_CALLER_ID;               break;
    case NV_DU_DIAGNOSTICS:         item_id = E_NV_DU_DIAGNOSTICS;          break;
    case NV_CARD_SLOT_PPVDATA:      item_id = E_NV_CARD_SLOT_PPVDATA;       break;
    case NV_USER_MONITORING:        item_id = E_NV_USER_MONITORING;         break;
    case NV_HOME_TS_REF:            item_id = E_NV_HOME_TS_REF;             break;
    case NV_PIN_CONTROL:            item_id = E_NV_PIN_CONTROL;             break;
    case NV_SECONDARY_PIN_CONTROL:  item_id = E_NV_SECONDARY_PIN_CONTROL;   break;
    case NV_OCT_SERVER_INFO:        item_id = E_NV_OCT_SERVER_INFO;         break;
    case NV_STORAGE_DEVICE_INFO:    item_id = E_NV_STORAGE_DEVICE_INFO;     break;
    case NV_THEME_INFO:             item_id = E_NV_THEME_INFO;              break;
    case NV_SCREENSAVER_SETTINGS:   item_id = E_NV_SCREENSAVER_SETTINGS;    break;
    case NV_STORAGE_DEVICE_CONTROL: item_id = E_NV_STORAGE_DEVICE_CONTROL;  break;
    case NV_FRONT_END_TYPE:         item_id = E_NV_FRONT_END_TYPE;          break;
    case NV_PSB_SETTINGS:           item_id = E_NV_PSB_SETTINGS;            break;
    case NV_NIT_PASSPHRASE:         item_id = E_NV_NIT_PASSPHRASE;          break;
    case NV_BAT_PASSPHRASE:         item_id = E_NV_BAT_PASSPHRASE;          break;
    case NV_AUTOFAV_SUPPRESSED_SVCS:item_id = E_NV_AUTOFAV_SUPPRESSED_SVCS; break;
    case NV_AUTOFAV_SUPPRESSED_GENRES: item_id = E_NV_AUTOFAV_SUPPRESSED_GENRES; break;
    case NV_RETURNPATH_CONFIG:      item_id = E_NV_RETURNPATH_CONFIG;       break;
    case NV_REGION_INFO:            item_id = E_NV_REGION_INFO;             break;
    case NV_USER_PROFILE:           item_id = E_NV_USER_PROFILE;            break;
    case NV_STARTUP_SERVICE:        item_id = E_NV_STARTUP_SERVICE;         break;
    case NV_STARTUP_SERVICE_EX:     item_id = E_NV_STARTUP_SERVICE_EX;      break;
    case NV_MEDIA_CONTROL:          item_id = E_NV_MEDIA_CONTROL;           break;
    case NV_EPG_SRV_LIST_INFO:      item_id = E_NV_EPG_SRV_LIST_INFO;       break;
    case NV_GLOBAL_SEARCH_HISTORY:  item_id = E_NV_GLOBAL_SEARCH_HISTORY;   break;
    case NV_SUBSCRIPTION_EXPIRATION_INFO: item_id = E_NV_SUBSCRIPTION_EXPIRATION_INFO; break;
    case NV_GIRGIT_EMM_CFG:         item_id = E_NV_GIRGIT_EMM_CFG;          break;
    case NV_PROFILE_SERVICE_LIST:   item_id = E_NV_PROFILE_SERVICE_LIST;    break;
    case NV_AUTOFAV_CONFIG:         item_id = E_NV_AUTOFAV_CONFIG;          break;
    case NV_UPNP_DEVICE_SETTINGS:   item_id = E_NV_UPNP_DEVICE_SETTINGS;    break;
    case NV_BT_ADAPTER_DEVICE_SETTINGS:   item_id = E_NV_BT_ADAPTER_DEVICE_SETTINGS;    break;
    case NV_RECOMMENDATION_SETTINGS: item_id = E_NV_RECOMMENDATION_SETTINGS;    break;
    case NV_EULA_SETTINGS:            item_id = E_NV_EULA_SETTINGS;             break;
    case NV_MOCA_SETTINGS:            item_id = E_NV_MOCA_SETTINGS;             break;
    case NV_NUANCE_SETTINGS:        item_id = E_NV_NUANCE_SETTINGS;         break;
    case NV_WIFI_INFORMATION:       item_id = E_NV_WIFI_INFORMATION;        break;
    case NV_WIFI_AP_SETTINGS:  item_id = E_NV_WIFI_AP_SETTINGS;   break;
    case NV_DATA_CORRUPTION:        item_id = E_NV_DATA_CORRUPTION;         break;
    case NV_PREPAID_SERVICE_EXPIRATION_INFO: item_id = E_NV_PREPAID_SERVICE_EXPIRATION_INFO; break;
    case NV_WISH_LIST:              item_id = E_NV_WISH_LIST;               break;
    case NV_GENERAL_SETTINGS_EX:    item_id = E_NV_GENERAL_SETTINGS_EX;     break;
    case NV_CUG_EPG_INFO:           item_id = E_NV_CUG_EPG_INFO;            break;
    case NV_SERVER_URL_INFO:        item_id = E_NV_SERVER_URL_INFO;         break;
    case NV_FRONTEND_CONFIG:        item_id = E_NV_FRONTEND_CONFIGURATION;  break;
    case NV_CUSTOM_OSD_SETTINGS:    item_id = E_NV_CUSTOM_OSD_SETTINGS;     break;
    case NV_APP_MENU_BLOCK_CONFIG:  item_id = E_NV_APP_MENU_BLOCK_CONFIG;   break;
    case NV_ACTIVE_VIDEO_OUTPUT_PORT: item_id = E_NV_ACTIVE_VIDEO_OUTPUT_PORT; break;
    case NV_PLAYBACK_CONTROL:       item_id = E_NV_PLAYBACK_CONTROL;        break;
    case NV_SYSTEM_SETTINGS:        item_id = E_NV_SYSTEM_SETTINGS;         break;
    case NV_LNB_CONNECTION_CONFIG:  item_id = E_NV_LNB_CONNECTION_CONFIG;   break;
    case NV_EPG_ADS_CONFIG:         item_id = E_NV_EPG_ADS_CONFIG;          break;
    case NV_ACCOUNT_BALANCE_INFO:   item_id = E_NV_ACCOUNT_BALANCE_INFO; break;
    case NV_UNIFIED_CONTENT_IDENTIFIER: item_id = E_NV_UNIFIED_CONTENT_IDENTIFIER; break;
    case NV_CUSTOM_SERVICE:         item_id = E_NV_CUSTOM_SERVICE;          break;
    case NV_BOX_PURCHASE_MODE:      item_id = E_NV_BOX_PURCHASE_MODE;       break;
    case NV_SD_OSD_SAFE_AREA:       item_id = E_NV_SD_OSD_SAFE_AREA;        break;
    case NV_REMINDER_ATTRIBUTES:    item_id = E_NV_REMINDER_ATTRIBUTES; break;
    case NV_TIME_BASED_BLOCK_CONFIG:item_id = E_NV_TIME_BASED_BLOCK_CONFIG; break;
    case NV_PPV_CONFIGURATION:      item_id = E_NV_PPV_CONFIGURATION;       break;
    case NV_SKIPPED_CHANNEL:        item_id = E_NV_SKIPPED_CHANNEL;         break;
    case NV_DYNAMIC_FONT_DOWNLOAD_CONFIG: item_id = E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG;  break;
    case NV_NETWORK_CONNECTION_PATH:item_id = E_NV_NETWORK_CONNECTION_PATH; break;
    case NV_CRITICAL_ERROR:         item_id = E_NV_CRITICAL_ERROR;          break;
    case NV_MEDIASERVER_SETTINGS:   item_id = E_NV_MEDIASERVER_SETTINGS;    break;
    case NV_WISH_LIST_EX:           item_id = E_NV_WISH_LIST_EX;            break;
    case NV_EPG_PREF_LANG_SETTINGS: item_id = E_NV_EPG_PREF_LANG_SETTINGS;  break;
    case NV_STARTUP_SERVICE_REF:    item_id = E_NV_STARTUP_SERVICE_REF;     break;
    case NV_STARTUP_SERVICE_ENABLE_STATUS: item_id = E_NV_STARTUP_SERVICE_ENABLE_STATUS; break;
    case NV_PBIT_DC_VIDEO_MODE:     item_id = E_NV_PBIT_DC_VIDEO_MODE;      break;
    case NV_PRIMETIME_SETTINGS:     item_id = E_NV_PRIMETIME_SETTINGS;      break;
    case NV_ACCOUNT_BALANCE_INFO_EX:item_id = E_NV_ACCOUNT_BALANCE_INFO_EX; break;
    case NV_BOOTUP_AD_CONFIG:       item_id = E_NV_BOOTUP_AD_CONFIG;        break;
    case NV_PIP_SETTINGS:           item_id = E_NV_PIP_SETTINGS;            break;
    case NV_INSTALLATION_MODE:      item_id = E_NV_INSTALLATION_MODE;       break;
    case NV_SPARE:
    case NV_LNB_CONFIGEX:
    case NV_BOX_INFO:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetTLVItemIdFromNonTLVItemId() ","No TLV Item ID available"));
        break;
    case NV_LOW_BALANCE_INFO:         	item_id = E_NV_LOW_BALANCE_INFO;            break;
    case NV_ADULT_FILTERING_SETTINGS:   item_id = E_NV_ADULT_FILTERING_SETTINGS;    break;
    case NV_HOUSEHOLD_INFO:             item_id = E_NV_HOUSEHOLD_INFO;              break;
    case NV_BLOCKED_SERVICE_CATEGORY:   item_id = E_NV_BLOCKED_SERVICE_CATEGORY;    break;
    case NV_IPC_SW_IMAGE_INFO:          item_id = E_NV_IPC_SW_IMAGE_INFO;           break;
    case NV_SATCR_EXTENDED_SETTINGS:    item_id = E_NV_SATCR_EXTENDED_SETTINGS;     break;
    case NV_LOCAL_PVR_INFO:             item_id = E_NV_LOCAL_PVR_INFO;              break;
    case NV_ODU_REPROGRAMMING_INFO:     item_id = E_NV_ODU_REPROGRAM_INFO;          break; //Reserving for ODU Reprogramming
    case NV_DAI_INFO:                   item_id = E_NV_DAI_INFO;                    break;
    case NV_OAUTH_INFO:                 item_id = E_NV_OAUTH_INFO;                  break;
    case NV_QRCODE_URL_INFO:            item_id = E_NV_QRCODE_URL_INFO;             break;
    case NV_RTN_INFO:                   item_id = E_NV_RTN_INFO;                    break;
    case NV_DCSS_LNB_INFO:              item_id = E_NV_DCSS_LNB_INFO;               break;
    case NV_ON_SCREEN_LANGUAGE:         item_id = E_NV_ON_SCREEN_LANGUAGE;          break;
    case NV_PERIODIC_REBOOT_INFO:       item_id = E_NV_PERIODIC_REBOOT_INFO;        break;
    case NV_NOSIGNAL_DESC_DATA:         item_id = E_NV_NOSIGNAL_DESC_DATA;          break;
    case NV_CHANNEL_SEG_INFO:           item_id = E_NV_CHANNEL_SEG_INFO;            break;
    case NV_ALL_ITEM:                   item_id = E_NV_ALL_ITEM;                    break;
    case NV_ALL_USER_SETTINGS:          item_id = E_NV_ALL_USER_SETTINGS;           break;/*This should always the last*/
    default:
        break;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetTLVItemIdFromNonTLVItemId() "," TLV item_id=[%d] NON-TLVitem_id=[%d]",
        item_id, nv_item_id));
    return item_id;
}

/* Item id will be different in Non Tlv format and Tlv format because Some item got
    deleted in TLV format */
NVRAM_ITEM_ID NvUtil_GetNonTLVItemIdFromTLVItemId(_in_ E_NVRAM_ITEM_ID nv_item_id)
{
    NVRAM_ITEM_ID item_id = NV_LAST_ITEM_ID;

    switch (nv_item_id)
    {
    case E_NV_HEADER_INFO:              item_id = NV_VERSION;                   break;
    case E_NV_GENERAL_SETTINGS:         item_id = NV_GENERAL_SETTINGS;          break;
    case E_NV_ACTIVE_USER:              item_id = NV_ACTIVE_USER;               break;
    case E_NV_XTV_GENERAL_SETTINGS:     item_id = NV_XTV_GENERAL_SETTINGS;      break;
    case E_NV_DOLBY_DIGITAL_SETTINGS:   item_id = NV_DOLBY_DIGITAL_SETTINGS;    break;
    case E_NV_LAST_TUNED_CHANNEL:       item_id = NV_LAST_TUNED_CHANNEL;        break;
    case E_NV_ENTRY_POINT:              item_id = NV_ENTRY_POINT;               break;
    case E_NV_BLOCKED_CHANNEL:          item_id = NV_BLOCKED_CHANNEL;           break;
    case E_NV_FAVORITE_CHANNEL:         item_id = NV_FAVORITE_CHANNEL;          break;
    case E_NV_USER:                     item_id = NV_USER;                      break;
    case E_NV_BOOKED_PROGRAM:           item_id = NV_BOOKED_PROGRAM;            break;
    case E_NV_CURRENCY_FORMAT:          item_id = NV_CURRENCY_FORMAT;           break;
    case E_NV_LNB_CONFIG:               item_id = NV_LNB_CONFIG;                break;
    case E_NV_NETWORK_CONFIG:           item_id = NV_NETWORK_CONFIG;            break;
    case E_NV_NETWORK_INFO:             item_id = NV_NETWORK_INFO;              break;
    case E_NV_OTHER_NETWORK_SERVICE_INFO: item_id = NV_OTHER_NETWORK_SERVICE_INFO; break;
    case E_NV_SCART_SETTINGS:           item_id = NV_SCART_SETTINGS;            break;
    case E_NV_HD_SETTINGS:              item_id = NV_HD_SETTINGS;               break;
    case E_NV_SATCR_CONFIG:             item_id = NV_SATCR_CONFIG;              break;
    case E_NV_AUDIO_CONTROL:            item_id = NV_AUDIO_CONTROL;             break;
    case E_NV_IPCONFIG_CONTROL:         item_id = NV_IPCONFIG_CONTROL;          break;
    case E_NV_AUTO_STANDBY_SETTINGS:    item_id = NV_AUTO_STANDBY_SETTINGS;     break;
    case E_NV_REMOTE_BOOKING:           item_id = NV_REMOTE_BOOKING;            break;
    case E_NV_PPCCONFIG_PARAMS:         item_id = NV_PPCCONFIG_PARAMS;          break;
    case E_NV_BOOKED_PROGRAM_HISTORY:   item_id = NV_BOOKED_PROGRAM_HISTORY;    break;
    case E_NV_BISS_CONFIG:              item_id = NV_BISS_CONFIG;               break;
    case E_NV_DU_CFG:                   item_id = NV_DU_CFG;                    break;
    case E_NV_CALLER_ID:                item_id = NV_CALLER_ID;                 break;
    case E_NV_DU_DIAGNOSTICS:           item_id = NV_DU_DIAGNOSTICS;            break;
    case E_NV_CARD_SLOT_PPVDATA :       item_id = NV_CARD_SLOT_PPVDATA;         break;
    case E_NV_USER_MONITORING:          item_id = NV_USER_MONITORING;           break;
    case E_NV_HOME_TS_REF:              item_id = NV_HOME_TS_REF;               break;
    case E_NV_PIN_CONTROL:              item_id = NV_PIN_CONTROL;               break;
    case E_NV_SECONDARY_PIN_CONTROL:    item_id = NV_SECONDARY_PIN_CONTROL;     break;
    case E_NV_OCT_SERVER_INFO:          item_id = NV_OCT_SERVER_INFO;           break;
    case E_NV_STORAGE_DEVICE_INFO:      item_id = NV_STORAGE_DEVICE_INFO;       break;
    case E_NV_THEME_INFO:               item_id = NV_THEME_INFO;                break;
    case E_NV_SCREENSAVER_SETTINGS:     item_id = NV_SCREENSAVER_SETTINGS;      break;
    case E_NV_STORAGE_DEVICE_CONTROL:   item_id = NV_STORAGE_DEVICE_CONTROL;    break;
    case E_NV_FRONT_END_TYPE:           item_id = NV_FRONT_END_TYPE;            break;
    case E_NV_PSB_SETTINGS:             item_id = NV_PSB_SETTINGS;              break;
    case E_NV_NIT_PASSPHRASE:           item_id = NV_NIT_PASSPHRASE;            break;
    case E_NV_BAT_PASSPHRASE:           item_id = NV_BAT_PASSPHRASE;            break;
    case E_NV_AUTOFAV_SUPPRESSED_SVCS:  item_id = NV_AUTOFAV_SUPPRESSED_SVCS;   break;
    case E_NV_AUTOFAV_SUPPRESSED_GENRES:item_id = NV_AUTOFAV_SUPPRESSED_GENRES; break;
    case E_NV_RETURNPATH_CONFIG:        item_id = NV_RETURNPATH_CONFIG;         break;
    case E_NV_REGION_INFO:              item_id = NV_REGION_INFO;               break;
    case E_NV_USER_PROFILE:             item_id = NV_USER_PROFILE;              break;
    case E_NV_STARTUP_SERVICE:          item_id = NV_STARTUP_SERVICE;           break;
    case E_NV_STARTUP_SERVICE_EX:       item_id = NV_STARTUP_SERVICE_EX;        break;
    case E_NV_MEDIA_CONTROL:            item_id = NV_MEDIA_CONTROL;             break;
    case E_NV_EPG_SRV_LIST_INFO:        item_id = NV_EPG_SRV_LIST_INFO;         break;
    case E_NV_GLOBAL_SEARCH_HISTORY:    item_id = NV_GLOBAL_SEARCH_HISTORY;     break;
    case E_NV_SUBSCRIPTION_EXPIRATION_INFO: item_id = NV_SUBSCRIPTION_EXPIRATION_INFO; break;
    case E_NV_PROFILE_SERVICE_LIST:     item_id = NV_PROFILE_SERVICE_LIST;      break;
    case E_NV_AUTOFAV_CONFIG:           item_id = NV_AUTOFAV_CONFIG;            break;
    case E_NV_UPNP_DEVICE_SETTINGS:     item_id = NV_UPNP_DEVICE_SETTINGS;      break;
    case E_NV_BT_ADAPTER_DEVICE_SETTINGS:   item_id = NV_BT_ADAPTER_DEVICE_SETTINGS;    break;
    case E_NV_RECOMMENDATION_SETTINGS:   item_id = NV_RECOMMENDATION_SETTINGS;    break;
    case E_NV_EULA_SETTINGS:            item_id = NV_EULA_SETTINGS;             break;
    case E_NV_MOCA_SETTINGS:            item_id = NV_MOCA_SETTINGS;             break;
    case E_NV_NUANCE_SETTINGS:          item_id = NV_NUANCE_SETTINGS;           break;
    case E_NV_WIFI_INFORMATION:         item_id = NV_WIFI_INFORMATION;          break;
    case E_NV_WIFI_AP_SETTINGS:    item_id = NV_WIFI_AP_SETTINGS;     break;
    case E_NV_DATA_CORRUPTION:          item_id = NV_DATA_CORRUPTION;           break;
    case E_NV_PREPAID_SERVICE_EXPIRATION_INFO: item_id = NV_PREPAID_SERVICE_EXPIRATION_INFO; break;
    case E_NV_WISH_LIST:                item_id = NV_WISH_LIST;                 break;
    case E_NV_GENERAL_SETTINGS_EX:      item_id = NV_GENERAL_SETTINGS_EX;       break;
    case E_NV_CUG_EPG_INFO:             item_id = NV_CUG_EPG_INFO;              break;
    case E_NV_SERVER_URL_INFO:          item_id = NV_SERVER_URL_INFO;           break;
    case E_NV_FRONTEND_CONFIGURATION :  item_id = NV_FRONTEND_CONFIG;           break;
    case E_NV_CUSTOM_OSD_SETTINGS:      item_id = NV_CUSTOM_OSD_SETTINGS;       break;
    case E_NV_APP_MENU_BLOCK_CONFIG:    item_id = NV_APP_MENU_BLOCK_CONFIG;     break;
    case E_NV_ACTIVE_VIDEO_OUTPUT_PORT: item_id = NV_ACTIVE_VIDEO_OUTPUT_PORT;  break;
    case E_NV_PLAYBACK_CONTROL :        item_id = NV_PLAYBACK_CONTROL;          break;
    case E_NV_SYSTEM_SETTINGS:          item_id = NV_SYSTEM_SETTINGS;           break;
    case E_NV_LNB_CONNECTION_CONFIG:    item_id = NV_LNB_CONNECTION_CONFIG;     break;
    case E_NV_EPG_ADS_CONFIG:           item_id = NV_EPG_ADS_CONFIG;            break;
    case E_NV_TIME_BASED_BLOCK_CONFIG:  item_id = NV_TIME_BASED_BLOCK_CONFIG;   break;
    case E_NV_ACCOUNT_BALANCE_INFO:     item_id = NV_ACCOUNT_BALANCE_INFO;      break;
    case E_NV_UNIFIED_CONTENT_IDENTIFIER: item_id = NV_UNIFIED_CONTENT_IDENTIFIER; break;
    case E_NV_CUSTOM_SERVICE:           item_id = NV_CUSTOM_SERVICE;            break;
    case E_NV_BOX_PURCHASE_MODE:        item_id = NV_BOX_PURCHASE_MODE;         break;
    case E_NV_SD_OSD_SAFE_AREA:         item_id = NV_SD_OSD_SAFE_AREA;          break;
    case E_NV_REMINDER_ATTRIBUTES:      item_id = NV_REMINDER_ATTRIBUTES;       break;
    case E_NV_PPV_CONFIGURATION:        item_id = NV_PPV_CONFIGURATION;         break;
    case E_NV_SKIPPED_CHANNEL:          item_id = NV_SKIPPED_CHANNEL;           break;
    case E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG: item_id = NV_DYNAMIC_FONT_DOWNLOAD_CONFIG;   break;
    case E_NV_NETWORK_CONNECTION_PATH:  item_id = NV_NETWORK_CONNECTION_PATH;   break;
    case E_NV_CRITICAL_ERROR:           item_id = NV_CRITICAL_ERROR;            break;
    case E_NV_MEDIASERVER_SETTINGS:     item_id = NV_MEDIASERVER_SETTINGS;      break;
    case E_NV_WISH_LIST_EX:             item_id = NV_WISH_LIST_EX;              break;
    case E_NV_EPG_PREF_LANG_SETTINGS:             item_id = NV_EPG_PREF_LANG_SETTINGS;              break;
    case E_NV_STARTUP_SERVICE_REF:        item_id = NV_STARTUP_SERVICE_REF; break;
    case E_NV_STARTUP_SERVICE_ENABLE_STATUS:        item_id = NV_STARTUP_SERVICE_ENABLE_STATUS; break;
    case E_NV_PBIT_DC_VIDEO_MODE:       item_id = NV_PBIT_DC_VIDEO_MODE;        break;
    case E_NV_PRIMETIME_SETTINGS:       item_id = NV_PRIMETIME_SETTINGS;        break;
    case E_NV_ACCOUNT_BALANCE_INFO_EX:  item_id = NV_ACCOUNT_BALANCE_INFO_EX;   break;
    case E_NV_EDID_CONFIG:              item_id = NV_EDID_CONFIG;               break;
    case E_NV_BOOTUP_AD_CONFIG:         item_id = NV_BOOTUP_AD_CONFIG;          break;
    case E_NV_PIP_SETTINGS:             item_id = NV_PIP_SETTINGS;              break;
    case E_NV_SATCR_EXTENDED_SETTINGS:  item_id = NV_SATCR_EXTENDED_SETTINGS;   break;
    case E_NV_INSTALLATION_MODE:        item_id = NV_INSTALLATION_MODE;         break;
    case E_NV_LOW_BALANCE_INFO:         item_id = NV_LOW_BALANCE_INFO;          break;
    case E_NV_ADULT_FILTERING_SETTINGS: item_id = NV_ADULT_FILTERING_SETTINGS;  break;
    case E_NV_HOUSEHOLD_INFO:           item_id = NV_HOUSEHOLD_INFO;            break;
    case E_NV_BLOCKED_SERVICE_CATEGORY: item_id = NV_BLOCKED_SERVICE_CATEGORY;  break;
    case E_NV_IPC_SW_IMAGE_INFO:        item_id = NV_IPC_SW_IMAGE_INFO;         break;
    case E_NV_LOCAL_PVR_INFO:           item_id = NV_LOCAL_PVR_INFO;            break;
    case E_NV_ODU_REPROGRAM_INFO:       item_id = NV_ODU_REPROGRAMMING_INFO;    break; // Reserving for ODU reprogramming
    case E_NV_DAI_INFO:                 item_id = NV_DAI_INFO;                  break;
    case E_NV_OAUTH_INFO:               item_id = NV_OAUTH_INFO;                break;
    case E_NV_QRCODE_URL_INFO:          item_id = NV_QRCODE_URL_INFO;            break;
    case E_NV_RTN_INFO:                 item_id = NV_RTN_INFO;                  break;
    case E_NV_DCSS_LNB_INFO:            item_id = NV_DCSS_LNB_INFO;             break;
    case E_NV_ON_SCREEN_LANGUAGE:       item_id = NV_ON_SCREEN_LANGUAGE;        break;
    case E_NV_PERIODIC_REBOOT_INFO:     item_id = NV_PERIODIC_REBOOT_INFO;      break;
    case E_NV_NOSIGNAL_DESC_DATA:       item_id = NV_NOSIGNAL_DESC_DATA;        break;
    case E_NV_CHANNEL_SEG_INFO:         item_id = NV_CHANNEL_SEG_INFO;          break;
    case E_NV_ALL_USER_SETTINGS:        item_id = NV_ALL_USER_SETTINGS;         break;/*This should always the last*/
    default: NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetNonTLVNvRamItemId:"," Wrong ITEM Id:%d", nv_item_id)); break;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetNonTLVNvRamItemId() ","TLV item_id=[%d] NON TLV item_id=[%d]",
        nv_item_id, item_id));
    return item_id;
}
void NvUtil_InitODUReprogramInfo(_in_ NV_ODU_REPROGRAM_INFO *nv_odu_reprogram_info,
                                    _in_ ULONG field_reset_mask)
{
    XSTATUS status = ERROR;
    STORAGE_ODU_REPROGRAM_INFO odu_reprogram_info = {0};

    status = STORAGECONFIG_GetODUReprogramInfo(&odu_reprogram_info);

    if (field_reset_mask & E_NV_ODURP_DCSS_DATA_VERSION_FIELD_MASK)
    {
        nv_odu_reprogram_info->dcss_data_version = odu_reprogram_info.dcss_data_version;
    }
    if (field_reset_mask & E_NV_ODURP_ODU_VENDOR_TYPE_FIELD_MASK)
    {
        nv_odu_reprogram_info->odu_vendor_type = odu_reprogram_info.odu_vendor_type;
    }
    if (field_reset_mask & E_NV_ODURP_DCSS_LAST_SUCCESSFUL_STAGE_VERSION_FIELD_MASK)
    {
        nv_odu_reprogram_info->dcss_last_successful_stage_version = odu_reprogram_info.dcss_last_successful_stage_version;
    }
}

#ifdef ENABLE_NVM_DEBUG_PROFILE
/* Please make sure that item name not exceeds NVRAM_EPG_FIELD_NAME_MAX_CHAR */
void NvUtil_GetItemNameFromNonTLVItemId(_in_ NVRAM_ITEM_ID nv_item_id , _out_ UBYTE *nv_string)
 {

    switch (nv_item_id)
    {
    case NV_VERSION:                     strcpy((char*)nv_string, (const char *)"NV_VERSION");
        break;
    case NV_GENERAL_SETTINGS:            strcpy((char*)nv_string, (const char *)"NV_GENERAL_SETTINGS");
        break;
    case NV_ACTIVE_USER:                 strcpy((char*)nv_string, (const char *)"NV_ACTIVE_USER");
        break;
    case NV_XTV_GENERAL_SETTINGS:        strcpy((char*)nv_string, (const char *)"NV_XTV_GENERAL_SETTINGS");
        break;
    case NV_DOLBY_DIGITAL_SETTINGS:      strcpy((char*)nv_string, (const char *)"NV_DOLBY_DIGITAL_SETTINGS");
        break;
    case NV_LAST_TUNED_CHANNEL:          strcpy((char*)nv_string, (const char *)"NV_LAST_TUNED_CHANNEL");
        break;
    case NV_ENTRY_POINT:                 strcpy((char*)nv_string, (const char *)"NV_ENTRY_POINT");
        break;
    case NV_BLOCKED_CHANNEL:             strcpy((char*)nv_string, (const char *)"NV_BLOCKED_CHANNEL");
        break;
    case NV_FAVORITE_CHANNEL:            strcpy((char*)nv_string, (const char *)"NV_FAVORITE_CHANNEL");
        break;
    case NV_USER:                        strcpy((char*)nv_string, (const char *)"NV_USER");
        break;
    case NV_BOOKED_PROGRAM:              strcpy((char*)nv_string, (const char *)"NV_BOOKED_PROGRAM");
        break;
    case NV_CURRENCY_FORMAT:             strcpy((char*)nv_string, (const char *)"NV_CURRENCY_FORMAT");
        break;
    case NV_EPG_BUFFER:                  strcpy((char*)nv_string, (const char *)"NV_EPG_BUFFER");
        break;
    case NV_LNB_CONFIG:                  strcpy((char*)nv_string, (const char *)"NV_LNB_CONFIG");
        break;
    case NV_NETWORK_CONFIG:              strcpy((char*)nv_string, (const char *)"NV_NETWORK_CONFIG");
        break;
    case NV_NETWORK_INFO:                strcpy((char*)nv_string, (const char *)"NV_NETWORK_INFO");
        break;
    case NV_OTHER_NETWORK_SERVICE_INFO:  strcpy((char*)nv_string, (const char *)"NV_OTHER_NETWORK_SERVICE_INFO");
        break;
    case NV_SCART_SETTINGS:              strcpy((char*)nv_string, (const char *)"NV_SCART_SETTINGS");
        break;
    case NV_HD_SETTINGS:                 strcpy((char*)nv_string, (const char *)"NV_HD_SETTINGS");
        break;
    case NV_SATCR_CONFIG:                strcpy((char*)nv_string, (const char *)"NV_SATCR_CONFIG");
        break;
    case NV_AUDIO_CONTROL:               strcpy((char*)nv_string, (const char *)"NV_AUDIO_CONTROL");
        break;
    case NV_IPCONFIG_CONTROL:            strcpy((char*)nv_string, (const char *)"NV_IPCONFIG_CONTROL");
        break;
    case NV_AUTO_STANDBY_SETTINGS:       strcpy((char*)nv_string, (const char *)"NV_AUTO_STANDBY_SETTINGS");
        break;
    case NV_REMOTE_BOOKING:              strcpy((char*)nv_string, (const char *)"NV_REMOTE_BOOKING");
        break;
    case NV_PPCCONFIG_PARAMS:            strcpy((char*)nv_string, (const char *)"NV_PPCCONFIG_PARAMS");
        break;
    case NV_BOOKED_PROGRAM_HISTORY:      strcpy((char*)nv_string, (const char *)"NV_BOOKED_PROGRAM_HISTORY");
        break;
    case NV_BISS_CONFIG:                 strcpy((char*)nv_string, (const char *)"NV_BISS_CONFIG");
        break;
    case NV_DU_CFG:                      strcpy((char*)nv_string, (const char *)"NV_DU_CFG");
        break;
    case NV_CALLER_ID:                   strcpy((char*)nv_string, (const char *)"NV_CALLER_ID");
        break;
    case NV_DU_DIAGNOSTICS:              strcpy((char*)nv_string, (const char *)"NV_DU_DIAGNOSTICS");
        break;
    case NV_CARD_SLOT_PPVDATA:           strcpy((char*)nv_string, (const char *)"NV_CARD_SLOT_PPVDATA");
        break;
    case NV_USER_MONITORING:             strcpy((char*)nv_string, (const char *)"NV_USER_MONITORING");
        break;
    case NV_HOME_TS_REF:                 strcpy((char*)nv_string, (const char *)"NV_HOME_TS_REF");
        break;
    case NV_PIN_CONTROL:                 strcpy((char*)nv_string, (const char *)"NV_PIN_CONTROL");
        break;
    case NV_SECONDARY_PIN_CONTROL:       strcpy((char*)nv_string, (const char *)"NV_SECONDARY_PIN_CONTROL");
        break;
    case NV_OCT_SERVER_INFO:             strcpy((char*)nv_string, (const char *)"NV_OCT_SERVER_INFO");
        break;
    case NV_STORAGE_DEVICE_INFO:         strcpy((char*)nv_string, (const char *)"NV_STORAGE_DEVICE_INFO");
        break;
    case NV_THEME_INFO:                  strcpy((char*)nv_string, (const char *)"NV_THEME_INFO");
        break;
    case NV_SCREENSAVER_SETTINGS:        strcpy((char*)nv_string, (const char *)"NV_SCREENSAVER_SETTINGS");
        break;
    case NV_STORAGE_DEVICE_CONTROL:      strcpy((char*)nv_string, (const char *)"NV_STORAGE_DEVICE_CONTROL");
        break;
    case NV_FRONT_END_TYPE:              strcpy((char*)nv_string, (const char *)"NV_FRONT_END_TYPE");
        break;
    case NV_PSB_SETTINGS:                strcpy((char*)nv_string, (const char *)"NV_PSB_SETTINGS");
        break;
    case NV_NIT_PASSPHRASE:              strcpy((char*)nv_string, (const char *)"NV_NIT_PASSPHRASE");
        break;
    case NV_BAT_PASSPHRASE:              strcpy((char*)nv_string, (const char *)"NV_BAT_PASSPHRASE");
        break;
    case NV_AUTOFAV_SUPPRESSED_SVCS:     strcpy((char*)nv_string, (const char *)"NV_AUTOFAV_SUPPRESSED_SVCS");
        break;
    case NV_AUTOFAV_SUPPRESSED_GENRES:   strcpy((char*)nv_string, (const char *)"NV_AUTOFAV_SUPPRESSED_GENRES");
        break;
    case NV_RETURNPATH_CONFIG:           strcpy((char*)nv_string, (const char *)"NV_RETURNPATH_CONFIG");
        break;
    case NV_REGION_INFO:                 strcpy((char*)nv_string, (const char *)"NV_REGION_INFO");
        break;
    case NV_USER_PROFILE:                strcpy((char*)nv_string, (const char *)"NV_USER_PROFILE");
        break;
    case NV_STARTUP_SERVICE:             strcpy((char*)nv_string, (const char *)"NV_STARTUP_SERVICE");
        break;
    case NV_STARTUP_SERVICE_EX:          strcpy((char*)nv_string, (const char *)"NV_STARTUP_SERVICE_EX");
        break;
    case NV_MEDIA_CONTROL:               strcpy((char*)nv_string, (const char *)"NV_MEDIA_CONTROL");
        break;
    case NV_EPG_SRV_LIST_INFO:           strcpy((char*)nv_string, (const char *)"NV_EPG_SRV_LIST_INFO");
        break;
    case NV_GLOBAL_SEARCH_HISTORY:       strcpy((char*)nv_string, (const char *)"NV_GLOBAL_SEARCH_HISTORY");
        break;
    case NV_SUBSCRIPTION_EXPIRATION_INFO: strcpy((char*)nv_string, (const char *)"NV_SUBSCRIPTION_EXPIRATION_INFO");
        break;
    case NV_GIRGIT_EMM_CFG:              strcpy((char*)nv_string, (const char *)"NV_GIRGIT_EMM_CFG");
        break;
    case NV_PROFILE_SERVICE_LIST:        strcpy((char*)nv_string, (const char *)"NV_PROFILE_SERVICE_LIST");
        break;
    case NV_AUTOFAV_CONFIG:              strcpy((char*)nv_string, (const char *)"NV_AUTOFAV_CONFIG");
        break;
    case NV_UPNP_DEVICE_SETTINGS:        strcpy((char*)nv_string, (const char *)"NV_UPNP_DEVICE_SETTINGS");
        break;
    case NV_BT_ADAPTER_DEVICE_SETTINGS:        strcpy((char*)nv_string, (const char *)"NV_BT_ADAPTER_DEVICE_SETTINGS");
        break;
    case NV_WIFI_INFORMATION:            strcpy((char*)nv_string, (const char *)"NV_WIFI_INFORMATION");
        break;
    case NV_WIFI_AP_SETTINGS:
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s((char*)nv_string,NVRAM_EPG_FIELD_NAME_MAX_CHAR,(const char *)"NV_WIFI_AP_SETTINGS");
#else
        strcpy((char*)nv_string, (const char *)"NV_WIFI_AP_SETTINGS");
#endif
        break;
    case NV_DATA_CORRUPTION:             strcpy((char*)nv_string, (const char *)"NV_DATA_CORRUPTION");
        break;
    case NV_PREPAID_SERVICE_EXPIRATION_INFO:
        strcpy((char*)nv_string, (const char *)"NV_PREPAID_SERVICE_EXPIRATION_INFO");
        break;
    case NV_WISH_LIST:                   strcpy((char*)nv_string, (const char *)"NV_WISH_LIST");
        break;
    case NV_GENERAL_SETTINGS_EX:         strcpy((char*)nv_string, (const char *)"NV_GENERAL_SETTINGS_EX");
        break;
    case NV_CUG_EPG_INFO:                strcpy((char*)nv_string, (const char *)"NV_CUG_EPG_INFO");
        break;
    case NV_SERVER_URL_INFO:             strcpy((char*)nv_string, (const char *)"NV_SERVER_URL_INFO");
        break;
    case NV_FRONTEND_CONFIG:             strcpy((char*)nv_string, (const char *)"NV_FRONTEND_CONFIG");
        break;
    case NV_ALL_USER_SETTINGS:           strcpy((char*)nv_string, (const char *)"NV_ALL_USER_SETTINGS");
        break;
    case NV_SPARE:                       strcpy((char*)nv_string, (const char *)"NV_SPARE");
        break;
    case NV_LNB_CONFIGEX:                strcpy((char*)nv_string, (const char *)"NV_LNB_CONFIGEX");
        break;
    case NV_BOX_INFO:                    strcpy((char*)nv_string, (const char *)"NV_BOX_INFO");
        break;
    case NV_CUSTOM_OSD_SETTINGS:         strcpy((char*)nv_string, (const char *)"NV_CUSTOM_OSD_SETTINGS");
        break;
    case NV_APP_MENU_BLOCK_CONFIG:       strcpy((char*)nv_string, (const char *)"NV_APP_MENU_BLOCK_CONFIG");
        break;
    case NV_ACTIVE_VIDEO_OUTPUT_PORT:    strcpy((char*)nv_string, (const char *)"NV_ACTIVE_VIDEO_OUTPUT_PORT");
        break;
    case NV_PLAYBACK_CONTROL:            strcpy((char*)nv_string, (const char *)"NV_PLAYBACK_CONTROL");
        break;
    case NV_SYSTEM_SETTINGS:             strcpy((char*)nv_string, (const char *)"NV_SYSTEM_SETTINGS");
        break;
    case NV_LNB_CONNECTION_CONFIG:       strcpy((char*)nv_string, (const char *)"NV_LNB_CONNECTION_CONFIG");
        break;
    case NV_EPG_ADS_CONFIG:              strcpy((char*)nv_string, (const char *)"NV_EPG_ADS_CONFIG");
        break;
    case NV_TIME_BASED_BLOCK_CONFIG:     strcpy((char*)nv_string, (const char *)"NV_TIME_BASED_BLOCK_CONFIG");
        break;
    case NV_ACCOUNT_BALANCE_INFO:        strcpy((char*)nv_string, (const char *)"NV_ACCOUNT_BALANCE_INFO");
        break;
    case NV_UNIFIED_CONTENT_IDENTIFIER:  strcpy((char*)nv_string, (const char *)"NV_UNIFIED_CONTENT_IDENTIFIER");
        break;
    case NV_CUSTOM_SERVICE:              strcpy((char*)nv_string, (const char *)"NV_CUSTOM_SERVICE");
        break;
    case NV_BOX_PURCHASE_MODE:           strcpy((char*)nv_string, (const char *)"NV_BOX_PURCHASE_MODE");
        break;
    case NV_SD_OSD_SAFE_AREA:            strcpy((char*)nv_string, (const char *)"NV_SD_OSD_SAFE_AREA");
        break;
    case NV_REMINDER_ATTRIBUTES:         strcpy((char*)nv_string, (const char *)"NV_REMINDER_ATTRIBUTES");
        break;
    case NV_PPV_CONFIGURATION:           strcpy((char*)nv_string, (const char *)"NV_PPV_CONFIGURATION");
        break;
    case NV_SKIPPED_CHANNEL:             strcpy((char*)nv_string, (const char *)"NV_SKIPPED_CHANNEL");
        break;
    case NV_NETWORK_CONNECTION_PATH:     strcpy((char*)nv_string, (const char *)"NV_NETWORK_CONNECTION_PATH");
        break;
    case NV_CRITICAL_ERROR:              strcpy((char*)nv_string, (const char *)"NV_CRITICAL_ERROR");
        break;
    case NV_MEDIASERVER_SETTINGS:        strcpy((char*)nv_string, (const char *)"NV_MEDIASERVER_SETTINGS");
        break;
    case NV_WISH_LIST_EX:                strcpy((char*)nv_string, (const char *)"NV_WISH_LIST_EX");
        break;
    case NV_EPG_PREF_LANG_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_EPG_PREF_LANG_SETTINGS");
        break;
    case NV_STARTUP_SERVICE_REF: strcpy((char*)nv_string, (const char *)"NV_STARTUP_SERVICE_REF");
        break;
    case NV_STARTUP_SERVICE_ENABLE_STATUS: strcpy((char*)nv_string, (const char *)"NV_STARTUP_SERVICE_ENABLE_STATUS");
        break;
    case NV_PBIT_DC_VIDEO_MODE:  strcpy((char *)nv_string, (const char *)"NV_PBIT_DC_VIDEO_MODE");
        break;
    case NV_PRIMETIME_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_PRIMETIME_SETTINGS");
        break;
    case NV_ACCOUNT_BALANCE_INFO_EX: strcpy((char*)nv_string, (const char *)"NV_ACCOUNT_BALANCE_INFO_EX");
        break;
    case NV_EDID_CONFIG:	 strcpy((char*)nv_string, (const char *)"NV_EDID_CONFIG");
        break;
    case NV_BOOTUP_AD_CONFIG: strcpy((char*)nv_string, (const char *)"NV_BOOTUP_AD_CONFIG");
        break;
    case NV_PIP_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_PIP_SETTINGS");
        break;
    case NV_PARENTAL_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_PARENTAL_SETTINGS");
        break;
    case NV_SATCR_EXTENDED_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_SATCR_EXTENDED_SETTINGS");
        break;
    case NV_INSTALLATION_MODE: strcpy((char*)nv_string, (const char *)"NV_INSTALLATION_MODE");
        break;
    case NV_BT_ADAPTER_DEVICE_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_BT_ADAPTER_DEVICE_SETTINGS");
        break;
    case NV_RECOMMENDATION_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_RECOMMENDATION_SETTINGS");
        break;
    case NV_EULA_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_EULA_SETTINGS");
        break;
    case NV_MOCA_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_MOCA_SETTINGS");
        break;
    case NV_NUANCE_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_NUANCE_SETTINGS");
        break;
    case NV_LOW_BALANCE_INFO: strcpy((char*)nv_string, (const char *)"NV_LOW_BALANCE_INFO");
        break;
    case NV_ADULT_FILTERING_SETTINGS: strcpy((char*)nv_string, (const char *)"NV_ADULT_FILTERING_SETTINGS");
        break;
    case NV_DAI_INFO: strcpy((char*)nv_string, (const char *)"NV_DAI_INFO");
        break;
    case NV_QRCODE_URL_INFO: strcpy((char*)nv_string, (const char *)"NV_QRCODE_URL_INFO");
        break;
    case NV_LOCAL_PVR_INFO:
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s((char*)nv_string,NVRAM_EPG_FIELD_NAME_MAX_CHAR,(const char *)"NV_LOCAL_PVR_INFO");
#else
        strcpy((char*)nv_string, (const char *)"NV_LOCAL_PVR_INFO");
#endif
        break;
    case NV_OAUTH_INFO:
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s((char*)nv_string, NVRAM_EPG_FIELD_NAME_MAX_CHAR, (const char *)"NV_OAUTH_INFO");
#else
        strcpy((char*)nv_string, (const char *)"NV_OAUTH_INFO");
#endif
        break;
    case NV_RTN_INFO:
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s((char*)nv_string, NVRAM_EPG_FIELD_NAME_MAX_CHAR, (const char *)"NV_RTN_INFO");
#else
        strcpy((char*)nv_string, (const char *)"NV_RTN_INFO");
#endif
        break;
    default:
        break;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_GetItemNameFromNonTLVItemId() ","TLV item_id=[%d] string %s=",
        nv_item_id, nv_string));
 }
#endif

#ifdef FEATURE_FFS
/* This fuction should be used to take back up the Nvram data depending on data type */

FFS_ERROR NvUtil_BackUpNvRAMData(FILE_TYPE file_type ,UBYTE *nv_data, _in_ USHORT nv_size )
{
    FFS_ERROR ffs_status                       = FFS_ERR_PARAMETER;
    UBYTE file_name[MAX_BACKUP_FILE_NAME_SIZE] = {0};
    ULONG file_id                              = 0;

    GetFileNameFromFileType(file_type, file_name);
    ffs_status = FFSINFGetFile(file_name, O_WRONLY, nv_size, TRUE, &file_id);

    if(FFS_ERR_OK == ffs_status)
    {

        ffs_status =  FFSINFWrite(file_id, 0, nv_data, nv_size);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BackUpNvRAMData()"," FFSINFWrite file_id [%d] status=[%d]",
                   file_id, ffs_status));

        ffs_status |= FFSINFClose(file_id);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BackUpNvRAMData"," status %d", ffs_status));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BackUpNvRAMData "," FFSINFClose status %d", ffs_status));
    return ffs_status;
}

void NvUtil_RestoreNVRAMBackUp(FILE_TYPE file_type)
{
    FFS_ERROR ffs_status                       = FFS_ERR_PARAMETER;
    STATUS status                              = ERROR;
    UBYTE *nv_file_data                        = NULL;
    UBYTE file_name[MAX_BACKUP_FILE_NAME_SIZE] = {0};
    ULONG file_id                              = 0;
    ULONG file_size                            = 0;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    GetFileNameFromFileType(file_type, file_name);

    ffs_status = FFSINFGetFile(file_name, O_RDONLY , 0, FALSE, &file_id);
    if (FFS_ERR_OK == ffs_status )
    {
        ffs_status = FFSINFGetSize(file_id, &file_size);
        if ((FFS_ERR_OK == ffs_status) && file_size)
        {
            nv_file_data=(UBYTE *) APIMalloc(file_size);
            if (nv_file_data != NULL)
            {
                ffs_status = FFSINFRead(file_id, 0, nv_file_data, &file_size);
                if (FFS_ERR_OK == ffs_status)
                {
                    status = APIRequestNVRAM(EPG_AREA_NVRAM, (USHORT)file_size);
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RestoreNVRAMBackUp"," APIRequestNVRAM status %d", status));

                    if (OK == status)
                    {
#ifdef ENABLE_NVM_DEBUG_PROFILE
                        NvUtil_GetItemNameFromNonTLVItemId(NV_ALL_USER_SETTINGS, nv_item_name);
                        status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM, 0, (USHORT)file_size,
                                         (void *)nv_file_data, nv_item_name);
#else
                        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)file_size,
                                         (void *)nv_file_data);
#endif
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RestoreNVRAMBackUp"," APIWriteNVRAM status %d", status));
                    }
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"RestoreNVRAMBackUp","ReadDataFromFFS: Failed"," size [%d]", file_size));
                }

                APIFree(nv_file_data);
                nv_file_data = NULL;

                ffs_status = FFSINFDelete(file_name);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RestoreNVRAMBackUp"," FFSINFClose status %d", ffs_status));

            }
            else
            {
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"RestoreNVRAMBackUp()","Malloc failed for size=[%d]", file_size,""));
            }
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RestoreNVRAMBackUp"," NO file present in FFS"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RestoreNVRAMBackUp"," ffs_status [%d] ", ffs_status));
}

#if defined(FEATURE_EPGE_NVRAM_TLV_FORMAT) && !defined(FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT)
/* This function creates the NVRAM backup for Rollback if the TLV version has changed */
STATUS NvUtil_CreateNVRAMBackUpForRollback(void)
{
    STATUS status                              = OK;
    FFS_ERROR ffs_status                       = FFS_ERR_OK;
    UBYTE *flash_file_area                     = NULL;
    USHORT old_nvram_size                      = 0;
    USHORT flash_file_size                     = 0;
    NVRAM_HEADER_INFO nv_hdr_info              ={0};
    BOOLEAN rollback_backup_in_ffs_needed             = FALSE;
    FILE_TYPE file_type                        = FILE_TYPE_TLV_ROLLBACK;

    status |= NVRAM_GetTlvVersionInfo(&nv_hdr_info);
    rollback_backup_in_ffs_needed = NvUtil_IsRollBackBackupInFFSRequired();

    if ((OK == status) && ((EPGE_TLV_VERSION > nv_hdr_info.tlv_version)||(TRUE == rollback_backup_in_ffs_needed)))
    {
        flash_file_size = NVRAM_GetCodeSize();
        status          = APIGetNVRAMSize(EPG_AREA_NVRAM, &old_nvram_size);

        if (OK == status)
        {
#ifdef DEBUG
            /* If the currrent nvram size is greater than the new size then intenional crash happens.
               This is done to ensure proper rollback. Please refer to CQ1755951 for more details. */
            assert(old_nvram_size <= flash_file_size);
#endif

            flash_file_area = (UBYTE *)APIMalloc((size_t)flash_file_size);

            if (flash_file_area != NULL)
            {
                memset((void *)flash_file_area, 0x00, (size_t)flash_file_size);

                status = APIReadNVRAM(EPG_AREA_NVRAM, 0, MIN(old_nvram_size,flash_file_size), (void *)flash_file_area);
            }
            else
            {
                status = ERROR;
            }

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvUtil_CreateNVRAMBackUpForRollback ","init flash_file_area[%d],old_nvram_size[%d]",
                       flash_file_area,old_nvram_size));

            if (OK == status)
            {
                ffs_status = NvUtil_CheckAndDeleteRollbackFile(flash_file_size, FILE_TYPE_NON_TLV);

                ffs_status |= NvUtil_CheckAndDeleteRollbackFile(flash_file_size, FILE_TYPE_TLV_ROLLBACK);
                /* take new back-up */
                NvUtil_BackUpNvRAMData(file_type, flash_file_area, flash_file_size);
            }

            /* release allocated memory */
            API_MEM_FREE(&flash_file_area);
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvUtil_CreateNVRAMBackUpForRollback","APIGetNVRAMSize failed"));
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvUtil_CreateNVRAMBackUpForRollback ","ffs_status [%d] , status[%d]",
               ffs_status,status));

    return status;
}
#endif

/* This function checks and deletes the RollBack file if it exists */
FFS_ERROR NvUtil_CheckAndDeleteRollbackFile(_in_ USHORT old_nvram_size, _in_ FILE_TYPE file_type)
{
    FFS_ERROR ffs_status                       = FFS_ERR_OK;
    UBYTE file_name[MAX_BACKUP_FILE_NAME_SIZE] = {0};
    ULONG file_id                              = 0;

    /* delete the TLV Rollback file if it exists */
    GetFileNameFromFileType(file_type, file_name);
    ffs_status = FFSINFGetFile(file_name, O_RDONLY, old_nvram_size, FALSE, &file_id);
    if (FFS_ERR_OK == ffs_status)
    {
        ffs_status = FFSINFDelete(file_name);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvUtil_CheckAndDeleteRollbackFile ","ffs_status [%d]",ffs_status));

    return ffs_status;
}

static void GetFileNameFromFileType(_in_ FILE_TYPE file_type, _out_ UBYTE *file_name)
{
    switch (file_type)
    {
    case FILE_TYPE_TLV:
        APIStrCpy(file_name, (const UBYTE*)NVRAM_FFS_TLV_FILE_NAME);
        break;

    case FILE_TYPE_NON_TLV:
        APIStrCpy(file_name, (const UBYTE*)NVRAM_FFS_NON_TLV_FILE_NAME);
        break;

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    case FILE_TYPE_TLV_ROLLBACK:
        APIStrCpy(file_name,(const UBYTE*)NVRAM_FFS_TLV_ROLLBACK_FILE_NAME);
        break;
#endif
    default :
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : NvUtil_IsRollBackBackupInFFSRequired
 *
 *  Parameters    : void
 *  Returns       : True : If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined True and
 *                   no RollBack file present in FFS else
 *                 :FALSE :If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined False or file is allready present
 ******************************************************************************/
BOOLEAN NvUtil_IsRollBackBackupInFFSRequired(void)
{
    BOOLEAN is_rollback_backup_in_ffs_enabled = FALSE;
    FFS_ERROR ffs_status                       = FFS_ERR_OK;
    UBYTE file_name[MAX_BACKUP_FILE_NAME_SIZE] = {0};
    ULONG file_id                              = 0;
    FILE_TYPE file_type = FILE_TYPE_TLV_ROLLBACK;
    BOOLEAN rollback_backup_required = FALSE;

    GetFileNameFromFileType(file_type, file_name);
    ffs_status = FFSINFGetFile(file_name, O_RDONLY , 0, FALSE, &file_id);
    is_rollback_backup_in_ffs_enabled = CLIENT_IsRollBackBackupInFFSRequired();

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_IsRollBackBackupInFFSRequired"," is_rollback_backup_in_ffs_enabled [%d] ",is_rollback_backup_in_ffs_enabled));
    if (FFS_ERR_OK == ffs_status)
    {
        /* Roll Back Backup file is present */
        if(FALSE == is_rollback_backup_in_ffs_enabled)
        {
            /*Delete the file if client configuration is set False . which means back up is not needed*/
            ffs_status = FFSINFDelete(file_name);
        }
        else
        {
            /* if client configuration is set TRUE . which means keep the file in FFS*/
            ffs_status = FFSINFClose(file_id);
        }
    }
    else
    {
        /* RollBack Backup file is not present */
        if(TRUE == is_rollback_backup_in_ffs_enabled)
        {
            /* if client configuration is set TRUE . which means need to generate the back up file*/
            rollback_backup_required = TRUE;
        }
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvUtil_IsRollBackBackupInFFSRequired"," rollback_backup_required  [%d] ",rollback_backup_required));
    return rollback_backup_required;
}



#endif

STATUS NvUtil_MapFrontEndType(_in_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;
    ULONG front_end_types = FRONT_END_TYPE_UNKNOWN;

    /* This should be executed only if the stored front end type (in NVRAM)
       value is in the single digit format (0/2), but if the value is
       already in the format of 0xFFFFFFF0/0xFFFFFFF2/0xFFFFFF02/0xFFFFFF20
       then it should not be. It is to support old way of persisting front
       end type */
    if ((nv_front_end_type->front_end_type & FRONT_END_TYPE_VALIDITY_MASK)
        != FRONT_END_TYPE_VALIDITY_MASK)
    {
        front_end_types <<= NV_SHIFT_ONE_NIBBLE;
        nv_front_end_type->front_end_type |= front_end_types;
        status = OK;
    }

    return status;
}

STATUS NvUtil_NvFETypesToFEArray(_in_ NVRAM_FRONT_END_TYPE nv_front_end_type,
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end)
{
    STATUS status = OK;
    UBYTE count = 0;
    ULONG front_end_type = INVALID_FRONT_END;

    if (!front_end_types || !num_of_front_end)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,"NvUtil_NvFETypesToFEArray","Input Parameter is NULL"));
        return ERROR;
    }

    /* Gets the first front end type by accessing LSB of
    nv_front_end_type.front_end_type */
    front_end_type = nv_front_end_type.front_end_type & INVALID_FRONT_END;
    for (count = 0; front_end_type != INVALID_FRONT_END &&
        count < MAX_SUPPORTED_FRONT_ENDS; count++)
    {
        front_end_types[count] = front_end_type;
        /* Right shift by one nibble as the next front end type is stored
           at the second nibble position*/
        nv_front_end_type.front_end_type = nv_front_end_type.front_end_type >> NV_SHIFT_ONE_NIBBLE;
        front_end_type = nv_front_end_type.front_end_type & INVALID_FRONT_END;
    }
    *num_of_front_end = (USHORT)count;

    return status;
}

void NvUtil_InitGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings_ex,
                                  _in_ ULONG field_reset_mask)
{
    if ((field_reset_mask & E_NV_GSEX_SUBT_PREFERENCE_FIELD_MASK) == E_NV_GSEX_SUBT_PREFERENCE_FIELD_MASK)
    {
        general_settings_ex->subtitle_preference = CLIENT_GetDefaultUserSubtitlePreference();
    }

    if ((field_reset_mask & E_NV_GSEX_SUBT_TYPE_PREFERENCE_FIELD_MASK) == E_NV_GSEX_SUBT_TYPE_PREFERENCE_FIELD_MASK)
    {
        general_settings_ex->subtitle_type_preference = CLIENT_GetSubtitleTypePreference();
    }
    if (field_reset_mask & E_NV_GSEX_PDL_PLAYBACK_SETTING_FIELD_MASK)
    {
        general_settings_ex->pdl_playback_setting = CLIENT_GetDefaultPDLPlaybackSetting();
    }
    if (field_reset_mask & E_NV_GSEX_FRONTPANEL_DISPLAY_FIELD_MASK)
    {
        general_settings_ex->frontpanel_config = CLIENT_GetFrontPanelDisplaySetting();
    }
    if (field_reset_mask & E_NV_GSEX_USER_SETTINGS_UPDATE_EMM_ID_FIELD_MASK)
    {
        general_settings_ex->user_settings_update_emm_id = 0;
    }
    if (field_reset_mask & E_NV_GSEX_MASTER_LOCK_FIELD_MASK)
    {
        general_settings_ex->master_lock_status= 0;
    }
    if (field_reset_mask & E_NV_GSEX_CLOUD_SYNC_FIELD_MASK)
    {
        general_settings_ex->cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
        if (TRUE == CLIENT_IsConnectedBlockedChannelImplEnabled())
        {
            general_settings_ex->cloud_sync_flag &=
                (USHORT) ~(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK | E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
        }
    }
    if (field_reset_mask & E_NV_GSEX_EPG_TRANSPARENCY_LEVEL_FIELD_MASK)
    {
        general_settings_ex->epg_transparency_level = CLIENT_GetDefaultEPGTransparencyLevel();
    }
    if (field_reset_mask & E_NV_GSEX_HOMESCREEN_TIMEOUT_FIELD_MASK)
    {
        general_settings_ex->home_screen_timeout = CLIENT_GetDefaultHomeScreenTimeout();
    }
    if (field_reset_mask & E_NV_GSEX_GEN_PURPOSE_FLAGS_FIELD_MASK)
    {
        general_settings_ex->gen_purpose_flags = 0;
    }
}

BOOLEAN NvUtil_IsValidServiceRef(_in_ SERVICE_REF* serv_ref)
{
    BOOLEAN is_valid = TRUE;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvUtil_IsValidServiceRef","Entry"));
    if (((serv_ref->service_id == 0) &&
         (serv_ref->transport_stream_id == 0)&&
         (serv_ref->original_network_id == 0) ) ||
        ((serv_ref->service_id == 0xffff) &&
         (serv_ref->transport_stream_id == 0xffff)&&
         (serv_ref->original_network_id == 0xffff)))
    {
        is_valid = FALSE;
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvUtil_IsValidServiceRef","Exit"));
    return is_valid;
}

STATUS NvUtil_GetDolbyDecoderSupport(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _out_  BOOLEAN *dd_decoder_present,_out_ DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support,
    _out_ OPMODE_SUPPORT *op_mode_switching)
{
    STATUS status = ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvUtil_GetDolbyDecoderSupport","Entry"));
    if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        status = APIGetDolbyDigitalInfo(DIGITAL_AUDIO_IEC958_OUTPUT,dd_decoder_present, audio_device_support, op_mode_switching);
    }
    else if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        status = APIGetDolbyDigitalInfo(DIGITAL_AUDIO_HDMI_OUTPUT,dd_decoder_present, audio_device_support, op_mode_switching);
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvUtil_GetDolbyDecoderSupport","Exit"));

    return status;
}

STATUS NvUtil_SetAudioOutputPreference(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ UBYTE audio_preference)
{
    STATUS status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvUtil_SetAudioOutputPreference","Entry"));
    /* DIGITAL_AUDIO_FORMAT_AUTO cannot be supported for CLIENT_Multi_Digital_Audio_Ports_Supported() */
    if(CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE) /*If client support multi audio digital ports set the audio prefreferance for each port*/
    {
        if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
        {
            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_IEC958_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_preference);
        }
        else if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
        {
#ifdef FEATURE_AUTO_EDID_SUPPORT
                    if(audio_preference==DIGITAL_AUDIO_FORMAT_AUTO)
                    {
                        status = APISetCoreConfigParam(ENABLE_AUTO_AUDIO_MODE,(TAG)(BOOLEAN)TRUE);
                        status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)CLIENT_GetEDIDDefaultAudioPreference());
                    }
                    else
                    {
                        status = APISetCoreConfigParam(ENABLE_AUTO_AUDIO_MODE,(TAG)FALSE);
                        /* CQ ULive01130557- dolbyDigitalEnableStatus of Dolby Settings in box,
                           to be set with core only for the dolby settings of IEC958.
                           This is because in NVRAM, the Dolby settings of IEC958 are stored */
                        status =  NVRAM_GetDolbyDigitalSettings(&dolby_digital_settings, STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
                        if(status == OK)
                        {
                            status = APISetDolbyDigitalEnableStatus((DOLBYDIGITAL_STATUS)dolby_digital_settings.dolbyDigitalEnableStatus);
                        }
                        status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_preference);
                    }
#else

            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_preference);
#endif
        }
    }
    else	/*SET ALL THE SUPPORTED PORT*/
    {
#ifdef FEATURE_AUTO_EDID_SUPPORT
        if(audio_preference==DIGITAL_AUDIO_FORMAT_AUTO)
        {
            status = APISetCoreConfigParam(ENABLE_AUTO_AUDIO_MODE,(TAG)(BOOLEAN)TRUE);
            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_IEC958_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)CLIENT_GetEDIDDefaultAudioPreference());
            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)CLIENT_GetEDIDDefaultAudioPreference());
        }
        else
#endif
        {
#ifdef FEATURE_AUTO_EDID_SUPPORT
            status = APISetCoreConfigParam(ENABLE_AUTO_AUDIO_MODE,(TAG)FALSE);
            /* CQ ULive01130557- dolbyDigitalEnableStatus of Dolby Settings in box,
               to be set with core only for the dolby settings of IEC958.
               This is because in NVRAM, the Dolby settings of IEC958 are stored */
            status =  NVRAM_GetDolbyDigitalSettings(&dolby_digital_settings, STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            if(status == OK)
            {
                status = APISetDolbyDigitalEnableStatus((DOLBYDIGITAL_STATUS)dolby_digital_settings.dolbyDigitalEnableStatus);
            }
#endif
            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_IEC958_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_preference);
            /* Below call status check is avoided to support the same nvram configuration for different ports*/
            status = APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_HDMI_OUTPUT,(DIGITAL_AUDIO_FORMAT_PREFERNCE)audio_preference);
        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvUtil_SetAudioOutputPreference","Exit"));
    return status;
}

STATUS NvUtil_SetAudioOutputDelay(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ USHORT delay)
{
    STATUS status = ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NvUtil_SetAudioOutputDelay","Entry"));
    /*If client support multi audio digital ports set the audio prefreferance for each port*/
    if(CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
    {
        if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
        {
            status = APISetDigitalAudioDelay(DIGITAL_AUDIO_IEC958_OUTPUT,delay);
        }
        else if(audio_device == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
        {
            status = APISetDigitalAudioDelay(DIGITAL_AUDIO_HDMI_OUTPUT,delay);
        }
    }
    else/*SET ALL THE SUPPORTED PORT*/
    {
        status = APISetDigitalAudioDelay(DIGITAL_AUDIO_IEC958_OUTPUT,delay);
        /* Below call status check is avoided to support the same nvram configuration for different ports*/
        APISetDigitalAudioDelay(DIGITAL_AUDIO_HDMI_OUTPUT,delay);
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NvUtil_SetAudioOutputDelay","Exit"));

    return status;
}

void NvUtil_BufferToSDOSDSafeArea(_in_ BYTE *data, _out_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    USHORT offset = 0;

    NVRAM_COPY(&(sd_osd_area->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(sd_osd_area->x_co_ordinate), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(sd_osd_area->y_co_ordinate), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(sd_osd_area->width), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(sd_osd_area->height), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_SDOSDSafeAreaToBuffer(_out_ BYTE *data, _in_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(sd_osd_area->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(sd_osd_area->x_co_ordinate),offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(sd_osd_area->y_co_ordinate),offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(sd_osd_area->width),offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(sd_osd_area->height),offset, NVRAM_SHORT);
}

/*Initialize wish list ext item to default values*/
void NvUtil_InitializeWishListEx(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_WISH_LIST_EX_ITEM nv_wish_list = {0};
    USHORT wl_data_len = EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH;

    NVRAM_COPY((buffer+*offset), nv_wish_list.wishlist_data, *offset,
        (NVRAM_BYTE * wl_data_len));
}

/* This function converts packed buffer to NVRAM_WISH_LIST_EX_ITEM structure */
void NvUtil_BufferToWishListExItem( _in_ BYTE *data,
    _out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT rec_size)
{
    USHORT wl_count = 0;
    USHORT offset = 0;
    USHORT wl_data_len = EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH;

    for (wl_count = 0; wl_count < rec_size; wl_count++)
    {
        NVRAM_COPY(&(wish_list_item[wl_count]._inuse_and_checksum), data+offset,
            offset, NVRAM_BYTE);
        NVRAM_COPY(&(wish_list_item[wl_count].wishlist_type), data+offset,
            offset, NVRAM_BYTE);
        NVRAM_COPY(&(wish_list_item[wl_count].wishlist_data), data+offset, offset,
            NVRAM_BYTE * wl_data_len);
    }
}

/* This function converts NVRAM_WISH_LIST_EX_ITEM structure to packed buffer  */
void NvUtil_WishListExItemToBuffer( _out_ BYTE *data,
    _in_ const NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT rec_size)
{
    USHORT wl_count = 0;
    USHORT offset = 0;
    USHORT wl_data_len = EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH;

    for (wl_count = 0; wl_count < rec_size; wl_count++)
    {
        NVRAM_COPY(data+offset, &(wish_list_item[wl_count]._inuse_and_checksum),
            offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(wish_list_item[wl_count].wishlist_type),
            offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(wish_list_item[wl_count].wishlist_data), offset,
            NVRAM_BYTE * wl_data_len);
    }
}

void NvUtil_BufferToStartupServiceRef( _in_ BYTE *data,
    _out_ NVRAM_STARTUP_SERVICE_REF *default_service)
{
    USHORT offset = 0;

    NVRAM_COPY(&(default_service->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(default_service->service_id), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(default_service->transport_stream_id), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(default_service->original_network_id), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_StartupServiceRefToBuffer( _out_ BYTE *data,
    _in_ const NVRAM_STARTUP_SERVICE_REF *default_service)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(default_service->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(default_service->service_id),offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(default_service->transport_stream_id),offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(default_service->original_network_id),offset, NVRAM_SHORT);
}

void NvUtil_BufferToStartupServRefEnableStatus(_in_ BYTE *data, _out_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    USHORT offset = 0;

    NVRAM_COPY(&(startup_serv_status->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(startup_serv_status->is_startup_serv_enabled), data+offset, offset, NVRAM_BYTE);
}

void NvUtil_StartupServRefEnableStatusToBuffer(_out_ BYTE *data, _in_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(startup_serv_status->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(startup_serv_status->is_startup_serv_enabled) ,offset, NVRAM_BYTE);
}

/*This function converts packed buffer to NVRAM_PRIMETIME_SETTINGS structure*/
void NvUtil_BufferToPrimeTimeSettings(_in_ BYTE *data, _out_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_primetime_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_primetime_settings->is_enabled,   data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_PRIMETIME_SETTINGS structure to packed buffer*/
void NvUtil_PrimeTimeSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_primetime_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_primetime_settings->is_enabled,   offset, NVRAM_BYTE);
}


/*This function converts packed buffer to NVRAM_PIP_SETTINGS structure*/
void NvUtil_BufferToPipSettings(_in_ BYTE *data, _out_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_pip_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_pip_settings->is_autolaunch_enabled,   data+offset, offset, NVRAM_BYTE);
}

void NvUtil_PipSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_pip_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_pip_settings->is_autolaunch_enabled,   offset, NVRAM_BYTE);
}

/*This function converts packed buffer to NVRAM_PARENTAL_SETTINGS structure*/
void NvUtil_BufferToParentalSettings(_in_ BYTE *data, _out_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_parental_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_parental_settings->parental_rating, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_ParentalSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_parental_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_parental_settings->parental_rating, offset, NVRAM_BYTE);
}

/*This function converts packed buffer to NVRAM_SATCR_EXTENDED_SETTINGS structure*/
void NvUtil_BufferToSatCRExtendedSettings(_in_ BYTE *data, _out_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_satcr_extended_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_satcr_extended_settings->satcr_ub_config_set, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_SatCRExtendedSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_satcr_extended_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_satcr_extended_settings->satcr_ub_config_set, offset, NVRAM_BYTE);
}

void NvUtil_BufferToRecommendationSettings(_in_ BYTE *data, _out_ NVRAM_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&recommendation_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&recommendation_settings->enabled_status, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_RecommendationSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &recommendation_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &recommendation_settings->enabled_status, offset, NVRAM_BYTE);
}

/* EULA - End User License Agreement */
void NvUtil_BufferToEULASettings(_in_ BYTE *data, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_eula_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_eula_settings->eula_status, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_EULASettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_eula_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_eula_settings->eula_status, offset, NVRAM_BYTE);
}

void NvUtil_BufferToMOCASettings(_in_ BYTE *data, _out_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&moca_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&moca_settings->bridging_status, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&moca_settings->activation_status, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_MOCASettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &moca_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &moca_settings->bridging_status, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &moca_settings->activation_status, offset, NVRAM_BYTE);
}

void NvUtil_NUANCESettingsToBuffer(BYTE *data, NVRAM_NUANCE_SETTINGS*nuance_settings_data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nuance_settings_data->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nuance_settings_data->nuance_app_id),         offset, (NVRAM_BYTE * EPGE_NV_MAX_NUANCE_APPID_SIZE));
    NVRAM_COPY(data+offset, &(nuance_settings_data->nuance_app_key),         offset, (NVRAM_BYTE * EPGE_NV_MAX_NUANCE_APPKEY_SIZE));
}

void NvUtil_BufferToNUANCESettings(BYTE *data, NVRAM_NUANCE_SETTINGS *nuance_settings_data)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nuance_settings_data->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nuance_settings_data->nuance_app_id),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_NUANCE_APPID_SIZE));
    NVRAM_COPY(&(nuance_settings_data->nuance_app_key),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_NUANCE_APPKEY_SIZE));
}

void NvUtil_BufferToAdultFilterSetting(_in_ BYTE *data, _out_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&nv_adult_filter_settings->_inuse_and_checksum, data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&nv_adult_filter_settings->is_adult_filter_enabled, data+offset, offset, NVRAM_BYTE);
}

void NvUtil_AdultFilterSettingsToBuffer(_out_ BYTE *data, _in_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &nv_adult_filter_settings->_inuse_and_checksum, offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &nv_adult_filter_settings->is_adult_filter_enabled, offset, NVRAM_BYTE);
}

void NvUtil_BufferToHouseHoldInfo(_in_ BYTE *data, _out_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nv_hh_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hh_info->domain_id_len), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hh_info->domain_id),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH));
    NVRAM_COPY(&(nv_hh_info->household_id), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH));
}

void NvUtil_HouseHoldInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nv_hh_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hh_info->domain_id_len), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nv_hh_info->domain_id), offset, (NVRAM_BYTE * EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH));
    NVRAM_COPY(data+offset, &(nv_hh_info->household_id), offset, (NVRAM_BYTE * EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH));
}

/* This function converts packed buffer to NVRAM_IPC_SW_IMAGE_INFO structure */
void NvUtil_BufferToIpcSwImageInfo(BYTE *data, NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size ; count++)
    {
        NVRAM_COPY(&(ipc_image_info[count]._inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].manufacture_id), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].model_id), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].hardware_id), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].download_mode), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].download_type), data+offset, offset, NVRAM_BYTE);
        NVRAM_COPY(&(ipc_image_info[count].version), data+offset, offset, NVRAM_SHORT);
    }
}

/* This function converts NVRAM_IPC_SW_IMAGE_INFO structure to packed buffer */
void NvUtil_IpcSwImageInfoToBuffer(BYTE *data, NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info, USHORT rec_size)
{
    USHORT offset = 0;
    USHORT count = 0;

    for (count = 0; count < rec_size; count++)
    {
        NVRAM_COPY(data+offset, &(ipc_image_info[count]._inuse_and_checksum), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].manufacture_id), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].model_id), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].hardware_id), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].download_mode), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].download_type), offset, NVRAM_BYTE);
        NVRAM_COPY(data+offset, &(ipc_image_info[count].version), offset, NVRAM_SHORT);
    }
}

/* This function converts packed buffer to NVRAM_LOCAL_PVR_INFO structure */
void NvUtil_BufferToLocalPVRInfo( _in_ BYTE *data, _out_ NVRAM_LOCAL_PVR_INFO *local_pvr_info)
{
    ULONG offset = 0;

    NVRAM_COPY (&(local_pvr_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY (&(local_pvr_info->is_local_PVR_enabled), data+offset, offset, NVRAM_BYTE);
}

/* This function converts NVRAM_LOCAL_PVR_INFO structure to packed buffer  */
void NvUtil_LocalPVRInfoToBuffer( _out_ BYTE *data, _in_ const NVRAM_LOCAL_PVR_INFO *local_pvr_info)
{
    ULONG offset = 0;

    NVRAM_COPY (data+offset, &(local_pvr_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY (data+offset, &(local_pvr_info->is_local_PVR_enabled), offset, NVRAM_BYTE);
}

void NvUtil_BufferToDAIInfo(_in_ BYTE *data, _out_ NVRAM_DAI_INFO *dai_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(dai_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(dai_info->PAM_length), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(dai_info->last_daily_cap_timeout_time), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(dai_info->PAM),data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_DAI_PAM_LENGTH));
}

void NvUtil_DAIInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_DAI_INFO *dai_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(dai_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(dai_info->PAM_length), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(dai_info->last_daily_cap_timeout_time), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(dai_info->PAM), offset, (NVRAM_BYTE * EPGE_NV_MAX_DAI_PAM_LENGTH));
}

void NvUtil_BufferToOAuthInfo(_in_ BYTE *data, _out_ NVRAM_OAUTH_INFO *oauth_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(oauth_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(oauth_info->access_token_validity), data+offset, offset, NVRAM_LONG);
    NVRAM_COPY(&(oauth_info->client_id), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE));
    if (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE > 1)
    {
        NVRAM_COPY(&(oauth_info->access_token), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE));
    }
}

void NvUtil_OAuthInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_OAUTH_INFO *oauth_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(oauth_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(oauth_info->access_token_validity), offset, NVRAM_LONG);
    NVRAM_COPY(data+offset, &(oauth_info->client_id), offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE));
    if (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE > 1)
    {
        NVRAM_COPY(data+offset, &(oauth_info->access_token), offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE));
    }
}

void NvUtil_BufferToRTNInfo(_in_ BYTE *data, _out_ NVRAM_RTN_INFO *rtn_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(rtn_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(rtn_info->rtn), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_RTN_SIZE));
}

void NvUtil_RTNInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_RTN_INFO *rtn_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(rtn_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(rtn_info->rtn), offset, (NVRAM_BYTE * EPGE_NV_MAX_RTN_SIZE));
}

void NvUtil_BufferToDCSSLNBInfo(_in_ BYTE *data, _out_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(dcss_lnb_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(dcss_lnb_info->migration_id), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(dcss_lnb_info->nit_pid), data+offset, offset, NVRAM_SHORT);
}

void NvUtil_DCSSLNBInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(dcss_lnb_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(dcss_lnb_info->migration_id), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(dcss_lnb_info->nit_pid), offset, NVRAM_SHORT);
}

void NvUtil_BufferToOnScreenLang(_in_ BYTE *data, _out_ NVRAM_ON_SCREEN_LANG *lang)
{
    USHORT offset = 0;

    NVRAM_COPY(&(lang->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(lang->on_screen_lang), data+offset, offset, NVRAM_BYTE);
}

void NvUtil_OnScreenLangToBuffer(_out_ BYTE *data, _in_ NVRAM_ON_SCREEN_LANG *lang)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(lang->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(lang->on_screen_lang), offset, NVRAM_BYTE);
}

void NvUtil_BufferToNoSignalDescData(_in_ BYTE *data, _out_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    USHORT offset = 0;

    NVRAM_COPY(&(nosignal_desc_data->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nosignal_desc_data->desc_data_length), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(nosignal_desc_data->desc_data), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH));
}

void NvUtil_NoSignalDescDataToBuffer(_out_ BYTE *data, _in_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(nosignal_desc_data->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nosignal_desc_data->desc_data_length), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(nosignal_desc_data->desc_data), offset, (NVRAM_BYTE * EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH));
}

void NvUtil_BufferToPeriodicRebootInfo(_in_ BYTE *data, _out_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(periodic_reboot_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(periodic_reboot_info->feature_status), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(periodic_reboot_info->reboot_reason), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(periodic_reboot_info->last_mute_status), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(periodic_reboot_info->last_audio_output_level), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(periodic_reboot_info->last_tuned_channel), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(periodic_reboot_info->last_reboot_time), data+offset, offset, NVRAM_LONG);
}

void NvUtil_PeriodicRebootInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(periodic_reboot_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->feature_status), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->reboot_reason), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->last_mute_status), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->last_audio_output_level), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->last_tuned_channel), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(periodic_reboot_info->last_reboot_time), offset, NVRAM_LONG);
}

void NvUtil_BufferToChannelSegmentationInfo(_in_ BYTE *data, _out_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(channel_seg_info->_inuse_and_checksum), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(channel_seg_info->profiles_count), data+offset, offset, NVRAM_BYTE);
    NVRAM_COPY(&(channel_seg_info->profile_version), data+offset, offset, NVRAM_SHORT);
    NVRAM_COPY(&(channel_seg_info->profile_ids_list), data+offset, offset, (NVRAM_BYTE * EPGE_NV_MAX_CS_APPLICABLE_PROFILES));
}

void NvUtil_ChannelSegmentationInfoToBuffer(_out_ BYTE *data, _in_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(channel_seg_info->_inuse_and_checksum), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(channel_seg_info->profiles_count), offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(channel_seg_info->profile_version), offset, NVRAM_SHORT);
    NVRAM_COPY(data+offset, &(channel_seg_info->profile_ids_list), offset, (NVRAM_BYTE * EPGE_NV_MAX_CS_APPLICABLE_PROFILES));
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
void NvUtil_BufferToHDMICECSettings(_in_ BYTE *data,
    _out_ NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(&(cec_settings->_inuse_and_checksum), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(cec_settings->cec_enable), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(cec_settings->cec_one_touch_play_enable), data+offset,
        offset, NVRAM_BYTE);
}

void NvUtil_HDMICECSettingsToBuffer(_out_ BYTE *data,
    _in_ const NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(cec_settings->_inuse_and_checksum),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(cec_settings->cec_enable),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(cec_settings->cec_one_touch_play_enable),
        offset, NVRAM_BYTE);
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

void NvUtil_BufferToPAITTransponderListVersionInfo(_in_ BYTE *data,
    _out_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    USHORT offset = 0;

    NVRAM_COPY(&(pait_transponder_list_version_info->_inuse_and_checksum), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(pait_transponder_list_version_info->pait_version), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(pait_transponder_list_version_info->app_major_version), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(pait_transponder_list_version_info->app_minor_version), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(pait_transponder_list_version_info->parse_status), data+offset,
        offset, NVRAM_BYTE);
    NVRAM_COPY(&(pait_transponder_list_version_info->last_updated_time), data+offset,
        offset, NVRAM_LONG);
}

void NvUtil_PAITTransponderListVersionInfoToBuffer(_out_ BYTE *data,
    _in_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    USHORT offset = 0;

    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->_inuse_and_checksum),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->pait_version),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->app_major_version),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->app_minor_version),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->parse_status),
        offset, NVRAM_BYTE);
    NVRAM_COPY(data+offset, &(pait_transponder_list_version_info->last_updated_time),
        offset, NVRAM_LONG);
}


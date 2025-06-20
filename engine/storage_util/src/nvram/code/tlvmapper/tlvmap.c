/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  TLV Mapper                                          *
*  File Name           :  TlvMapper.c                                         *
*  Author              :  Kunal Kishor                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Its module convert OLD NvRAM Format to TLV format   *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* System includes */
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "api_ffs.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_cmm.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "storage_debug.h"
#include "nvram.h"
#include "storage_config.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "nvmap.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "tlvmap.h"

/*This is the first version for the TLVformat of NvRam. SO if any project which has
nvram version less than 25 assumed to Non Tlv version . Mapper is required to
convert from NOn tlv to TLV*/
#define FIRST_TLV_NVRAM_VERSION                         (25)

/*This define need to be supported for the TLV mappers because size of item got changed*/
#define NON_TLV_VERSION_SZ                              (NVRAM_BYTE*4)

#define NEW_NVRAM_HEADER_INFO_SZ                        ((NVRAM_BYTE*6)) \
                                                         + (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE) \
                                                         + (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE)

#define NEW_NVRAM_AUTO_FAV_SERVICE_SZ                    ((NVRAM_BYTE) \
                                                          + (NVRAM_SHORT*3))

#define NEW_NVRAM_STORAGE_DEVICE_SZ                     ((NVRAM_BYTE) \
                                                         + (NVRAM_LONG * 3))

#define NEW_NVRAM_FAVORITE_CHANNEL_SZ                   ((NVRAM_BYTE) \
                                                         + (NVRAM_BYTE)  \
                                                         + (NVRAM_SHORT))

#define NEW_NVRAM_REMOTE_BOOKING_SZ                      (NVRAM_BYTE  \
                                                          + NVRAM_LONG \
                                                          + NVRAM_SHORT)

#define NEW_NVRAM_LNB_CONFIG_SZ                        ((NVRAM_BYTE *4)  \
                                                        +(NVRAM_SHORT*4))

/* global variables */

/* g_mapper structure defination is made as const global to keep signle instance
of it in memory. This memory will be used from the code segrament(.rodata) */

#ifdef NVRAM_MAPPER
    const NON_TLV_MAPPER g_mapper[] = NVRAM_MAPPER;
#endif

/*static variables */

static NVRAM_MAPPER_INFO *f_tlv_mapper_info = NULL;

static NON_TLV_ITEM_DESC *f_nv_desc_old = NULL;

/*********************Static function ********************************/
static STATUS InitTLVMapper(void);

static void FinaliazeTLVMapper(void);

static STATUS GetNvDescAndOffsetByItemID(_in_ NVRAM_ITEM_ID item_id,
    _in_out_ USHORT *offset, _in_out_ NON_TLV_ITEM_DESC **nv_desc);

static BOOLEAN IsItemPresentInNVRAM(_in_ NVRAM_ITEM_ID item_id, _out_ USHORT *item_idx);

static STATUS GetSizeAndRecordNumFromNonTLVItemID(_in_ NVRAM_ITEM_ID old_item_id ,
    _in_ USHORT item_idx ,_out_ USHORT *no_of_rec ,_out_ USHORT *item_size);

static void DoNvRamTLVMapping(void);

static STATUS MapVersionToHeaderInfo(void);

static STATUS MapLnbConfig(void);

static STATUS MapFavourite(void);

static STATUS GetNonTlvVersionInfo(_out_ NON_TLV_VERSION *version);

static STATUS GetNonTlvDesc(void);

static void BufferToNonTLVNetworkInfo(_in_ UBYTE *data, _out_ NON_TLV_NETWORK_INFO *net_info);

static STATUS MapItemWithNoChange(_in_ NVRAM_ITEM_ID item_id);

static STATUS GetDescStartIndex(_out_ UBYTE *currnt_desc_idx);

static STATUS MapOtherNetworkServiceInfo(void);

static STATUS MapSecondaryPinControl(void);

static STATUS CreateHeaderForNonTLVItemID(_in_ NVRAM_ITEM_ID old_item_id,
    USHORT item_idx, _out_ TABLE_HEADER_T *nv_hdr);

static void BufferToNonTLVSecondaryPinControl(_in_ UBYTE *data,
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_sec_pin_cntrl);

static STATUS MapEntryPoint(void);

static void BufferToNonTLVEntryPoint(_in_ UBYTE *data, _out_ NON_TLV_ENTRY_POINT *entry,
    NON_TLV_ITEM_DESC *entrypt_desc);

static void NonTLVEntryPointToBuffer(_out_ BYTE *data, _in_ NON_TLV_ENTRY_POINT *entry,
    _in_ NON_TLV_ITEM_DESC *entrypt_desc);

static STATUS MapBissConfig(void);

static STATUS MapAutoFavServiceSuppressedList(void);

static STATUS MapRemoteBooking(void);

static STATUS MapSorageDeviceInfo(void);

static STATUS MapHdSetting(void);

static void BufferToNonTLVHDSettings (_in_ UBYTE *data, _out_ NON_TLV_HD_SETTINGS *nv_hd_set,
    _in_ NON_TLV_ITEM_DESC *hd_setg_desc);

static void NonTLVHDSettingsToBuffer (_out_ BYTE *data,_in_ NON_TLV_HD_SETTINGS *nvram_hd_settings,
    _in_ NON_TLV_ITEM_DESC *hd_setg_desc);

static STATUS MapBookedProgram(void);

static void BufferToNonTLVBookedProgram(_in_ UBYTE *data, _out_ NON_TLV_BOOKED_PROGRAM *booked,
    _in_ NON_TLV_ITEM_DESC *booked_desc);
static STATUS MapBookedProgramHistory(void);

static void BufferToNonTLVBookedProgramHistory(_in_ UBYTE *data, _out_ NON_TLV_BOOKED_PROGRAM_HISTORY* booked,
    _in_ NON_TLV_ITEM_DESC *booked_prg_desc);

static void NonTLVBookedProgramHistoryToBuffer(_out_ BYTE *data,_in_ NON_TLV_BOOKED_PROGRAM_HISTORY *booked,
    _in_ NON_TLV_ITEM_DESC *booked_prg_desc);

static void NonTLVBookedProgramToBuffer(_out_ BYTE *data,_in_ NON_TLV_BOOKED_PROGRAM *booked,
    _in_ NON_TLV_ITEM_DESC *booked_desc);

static void BufferToNonTLVBoxinfo(_in_ UBYTE *data, _out_ NON_TLV_BOX_INFO *box_info);

static void BufferToNonTLVOtherNetworkServiceInfo(_in_ UBYTE *data,
    _out_ NON_TLV_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ NON_TLV_ITEM_DESC *serv_info_desc);

static void NonTLVOtherNetworkServiceInfoToBuffer( _out_ BYTE* data, _in_ NON_TLV_OTHER_NETWORK_SERVICE_INFO* serv_info,
    _in_ NON_TLV_ITEM_DESC *serv_info_desc);

static void BufferToNonTLVLNBConfig( _in_ UBYTE *data, _out_ NON_TLV_LNB_CONFIG *lnb_config);

static void BufferToNonTLVNetworkConfig(_in_ UBYTE *data, _out_ NON_TLV_NETWORK_CONFIG *serv_info);

static void CreateResetItemList(_in_ UBYTE start_desc_idx);

static void AddItemInResetList(_in_ NVRAM_RESET_SETTINGS *reset_item);

static BOOLEAN CheckTLVMapperNeedToRun(void);

static void BufferToVersion(_in_ UBYTE *data, _out_ NON_TLV_VERSION *version);

static void CorrectHeaderForBookedProgram(void);

/*********************************************************************************************************/

STATUS TLVMap_Start(_in_ NVRAM_RESET_SETTINGS *nvreset_items)
{
    STATUS status                     = ERROR;
    NVRAM_MAPPER_INFO tlv_mapper_info = {0};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"TLVMap_Start()","Entry"));

    if ((!nvreset_items))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMap_Start Input param is NULL "));
        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"TLVMap_Start()","Exit"));
        return status;
    }

    /*copy the stack variable address to static pointer
      this is done to reduce static memory . It should be make sure
      static pointer should not chnaged in middle of the opration */
    f_tlv_mapper_info = &tlv_mapper_info;

#ifdef NVRAM_MAPPER

    /*pass the rest array to mapper structure*/
    tlv_mapper_info.reset_items = nvreset_items;

    f_tlv_mapper_info->mapper_info = g_mapper;
    f_tlv_mapper_info->no_of_mapper = NELEMENTS(g_mapper);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMap_Start f_tlv_mapper_info->no_of_mapper[%d] ", 
        f_tlv_mapper_info->no_of_mapper));

    status = OK;
#else
    f_tlv_mapper_info->mapper_info = NULL;
    f_tlv_mapper_info->no_of_mapper = 0;
#endif

    if ((NULL != f_tlv_mapper_info->mapper_info) && (TRUE == CheckTLVMapperNeedToRun()))
    {
        status = InitTLVMapper();
        if (OK == status)
        {
#if ((defined FEATURE_FFS) && (defined BACKUP_NON_TLV_NVRAM_FILE_TO_FFS))
            NvUtil_BackUpNvRAMData(FILE_TYPE_NON_TLV, f_tlv_mapper_info->old_nvram_area,
                                   f_tlv_mapper_info->old_nvram_size);
#endif
            /* Do map from NonTLV format to TLV form. Its heart and soul of mapper codebase  */
            DoNvRamTLVMapping();

            /* Request new nvram size from core f_tlv_mapper_info->new_offset is new final nvram size
                after nvram mapping */
            status = APIRequestNVRAM(EPG_AREA_NVRAM, f_tlv_mapper_info->new_offset);
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMap_Start APIRequestNVRAM nv_new_size [%d]",
                f_tlv_mapper_info->new_offset));

            if (OK == status)
            {
                /*Update the Nvram with latest NVRAM data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                NvUtil_GetItemNameFromNonTLVItemId(NV_ALL_USER_SETTINGS, nv_item_name);
                status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM, 0, f_tlv_mapper_info->new_offset,
                   (void *)f_tlv_mapper_info->new_nvram_area, nv_item_name);
#else
                status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, f_tlv_mapper_info->new_offset,
                   (void *)f_tlv_mapper_info->new_nvram_area);
#endif
                NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMap_Start APIWriteNVRAM status [%d] ", 
                    status));
            }
        }

        FinaliazeTLVMapper();
    }
    else
    {
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMapper_Start: Either mapper is not defined or box does not"
                   "have non tlv format"));
    }

    f_tlv_mapper_info = NULL;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"TLVMapper_Start: status = %d", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"TLVMap_Start()","Exit"));
    return status;
}

static BOOLEAN CheckTLVMapperNeedToRun(void)
{
    BOOLEAN need_to_run = FALSE;
    NON_TLV_VERSION non_tlv_version_info = {0};

    /* First check whether the box is TLV or not and 
       if it is not then only go and get Non-TLV version info */
    if ((FALSE == NVRAM_CheckForTLV()) && 
        (OK == GetNonTlvVersionInfo(&non_tlv_version_info)) && (non_tlv_version_info.format_version < FIRST_TLV_NVRAM_VERSION))
    {
        need_to_run = TRUE;
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"CheckTLVMapperNeedToRun: %s Run TLV Mapper",
        need_to_run ? "" : "Don't"));
    return need_to_run;
}

/*Nvram Version data should always starts with 0*/
static STATUS GetNonTlvVersionInfo(_out_ NON_TLV_VERSION *version)
{
    STATUS status = ERROR;
    UBYTE data[NON_TLV_VERSION_SZ] = {0};

#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};

    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);
    status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, 0, NON_TLV_VERSION_SZ,
        (void *)data, nv_item_name);
#else
    status = APIReadNVRAM(EPG_AREA_NVRAM, 0, NON_TLV_VERSION_SZ, data);
#endif

    if ((OK == status) && (IS_CHECKSUM_VALID(data, NON_TLV_VERSION_SZ)))
    {
       BufferToVersion(data, version);
    }
    else
    {
        /* if checksum is not valid, Get nvram version should fail */
        status = ERROR;
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetNonTlvVersionInfo()  status [%d] format_version  %d update_version %d",
        status, version->format_version, version->update_version));
    return status;
}

/* Fuction to inilialze the mapper struture
  1. Find matching descriptor for box nvram version
  2. Get the old nvram size
  3. Get new size depending on item present in nvram
  4. Allocate the memory for both old size and new size */
static STATUS InitTLVMapper(void)
{
    STATUS status = ERROR;
    UBYTE tag = 0;
    USHORT item_idx = 0;
    USHORT no_of_rec = 0;
    USHORT item_size = 0;

    status = GetNonTlvDesc();
    if (OK == status)
    {
        /*Read the old nvram size */
        f_tlv_mapper_info->old_nvram_size = NVRAM_GetNvSize();

        /*Calculate the required size according to nvram descriptor*/
        for (tag = 0; tag < NV_ALL_ITEM; tag++)
        {
            if (TRUE == IsItemPresentInNVRAM(tag, &item_idx))
            {
                /* Adding item header size */
                f_tlv_mapper_info->new_nvram_size += (DEFAULT_HEADER_SZ +
                    (NVRAM_SHORT * f_nv_desc_old[item_idx].var_len));

                GetSizeAndRecordNumFromNonTLVItemID(tag, item_idx, &no_of_rec, &item_size);
                f_tlv_mapper_info->new_nvram_size += (no_of_rec * item_size);
            }
        }

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"InitTLVMapper() old size [%d] new Size [%d]", f_tlv_mapper_info->old_nvram_size,
            f_tlv_mapper_info->new_nvram_size));

        /*Allocate local cache memory for the old Nvram*/
        status = NvUtil_AllocateAndReadNVRAM(&f_tlv_mapper_info->old_nvram_area, 0,
            f_tlv_mapper_info->old_nvram_size);

        /* Allocate the new size calculated from the nvram descriptor*/
        f_tlv_mapper_info->new_nvram_area = (UBYTE *)
            APIMalloc((size_t)f_tlv_mapper_info->new_nvram_size);

        if (!f_tlv_mapper_info->new_nvram_area)
            status |= ERROR;

        if (OK == status)
        {
            memset((void *)f_tlv_mapper_info->new_nvram_area, 0x00,
                f_tlv_mapper_info->new_nvram_size);
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"InitTLVMapper() Malloc failed for size=[%d] new_nv_size [%d]",
                f_tlv_mapper_info->old_nvram_size, f_tlv_mapper_info->new_nvram_size,""));
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"InitTLVMapper() status [%d]", status));
    return status;
}

/*free the local cache memory for the  mapper */
static void FinaliazeTLVMapper(void)
{
    API_MEM_FREE(&f_tlv_mapper_info->old_nvram_area);
    API_MEM_FREE(&f_tlv_mapper_info->new_nvram_area);
}

static STATUS GetNvDescAndOffsetByItemID(_in_ NVRAM_ITEM_ID item_id,
    _in_out_ USHORT *offset, _in_out_ NON_TLV_ITEM_DESC **nv_desc)
{
    STATUS status = ERROR;
    USHORT nv_idx = 0;
    USHORT nv_offset = 0;

    while (f_nv_desc_old[nv_idx].item_id != NV_LAST_ITEM_ID)
    {
        if (item_id == f_nv_desc_old[nv_idx].item_id)
        {
            *offset = nv_offset ;
            *nv_desc = &f_nv_desc_old[nv_idx];

            status = OK;

            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"nv_descriptor  size=[%d] no_of_rec [%d] offset [%d]",
                f_nv_desc_old[nv_idx].size, f_nv_desc_old[nv_idx].no_of_rec,
                nv_offset));
                break;
        }

        nv_offset += (f_nv_desc_old[nv_idx].no_of_rec * f_nv_desc_old[nv_idx].size);
        nv_idx++;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetNVDescByItemID() item_id [%d  ] status =[%d] ", item_id, status));
    return status;
}

static BOOLEAN IsItemPresentInNVRAM(_in_ NVRAM_ITEM_ID item_id, USHORT *item_idx)
{
    BOOLEAN is_item_present = FALSE;
    USHORT nv_idx = 0;

    for (nv_idx = 0; f_nv_desc_old[nv_idx].item_id != NV_LAST_ITEM_ID; nv_idx++)
    {
        /*NV_SPARE is not required in TLV format , hence skipped */
        /*NV_LNB_CONFIGEX is merged with lnb structure in TLV format, hence skipped */
        /*NV_BOX_INFO is merged with nv header in TLV format , hence skipped */
        if ((item_id == f_nv_desc_old[nv_idx].item_id)
            && (item_id != NV_SPARE)
            && (item_id != NV_LNB_CONFIGEX)
            && (item_id != NV_BOX_INFO))
        {
            *item_idx = nv_idx;
            is_item_present = f_nv_desc_old[nv_idx].no_of_rec ? TRUE : FALSE;
            break;
        }
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"IsItemPresentInNVRAM() item_id [%d] is_item_present =[%d] item_idx [%d]",
        item_id, is_item_present, *item_idx));
    return is_item_present;
}

/*TLV format contain meta data (header) for each nvram item. While moving
  to TLV , (meta data)nvram header is added for each nvram item which is
  present in nvram . Secondly few nvram structure got changed got changed
  So those item is also converted in tlv format*/

static void DoNvRamTLVMapping(void)
{
    USHORT status = OK;
    USHORT item_idx = 0;
    TABLE_HEADER_T nv_hdr = {0};
    NVRAM_ITEM_ID non_tlv_item_id = 0;

    for (non_tlv_item_id = 0; ((non_tlv_item_id < NV_ALL_ITEM)
        && (OK == status)); non_tlv_item_id++)
    {
        /*if the item is not present in nvram, skip it.*/
        if (FALSE == IsItemPresentInNVRAM(non_tlv_item_id, &item_idx))
            continue;

        status = CreateHeaderForNonTLVItemID(non_tlv_item_id, item_idx, &nv_hdr);
        if (OK == status)
        {
            NvUtil_UpdateHeader( f_tlv_mapper_info->new_nvram_area,
			                     &f_tlv_mapper_info->new_offset, &nv_hdr );
            /* Below nvram structure got changed from Nontlv to TLV*/
            switch(non_tlv_item_id)
            {
            case NV_VERSION:
            status = MapVersionToHeaderInfo();
            break;

            case NV_ENTRY_POINT:
            status = MapEntryPoint();
            break;

            case NV_FAVORITE_CHANNEL:
            status = MapFavourite();
            break;

            case NV_LNB_CONFIG:
            status = MapLnbConfig();
            break;

            case NV_HD_SETTINGS:
            status = MapHdSetting();
            break;

            case NV_SECONDARY_PIN_CONTROL:
            status = MapSecondaryPinControl();
            break;

            case NV_OTHER_NETWORK_SERVICE_INFO:
            status = MapOtherNetworkServiceInfo();
            break;

            case NV_BOOKED_PROGRAM_HISTORY:
            status = MapBookedProgramHistory();
            break;

            case NV_BOOKED_PROGRAM:
            status = MapBookedProgram();
            break;

            case NV_REMOTE_BOOKING:
            status = MapRemoteBooking();
            break;

            case NV_BISS_CONFIG:
            status = MapBissConfig();
            break;

            case NV_STORAGE_DEVICE_INFO:
            status = MapSorageDeviceInfo();
            break;

            case NV_AUTOFAV_SUPPRESSED_SVCS:
            status = MapAutoFavServiceSuppressedList();
            break;

            default:
            /*if structure does not met the above criteria . There is no change in the structure
            so Copy the data as it is in from old nvram cache to new nvram cache*/
            status = MapItemWithNoChange(non_tlv_item_id);
            break;
            }/*End of switch*/

            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapChangedItemdata() item_id=[%d] status=[%d]",
                non_tlv_item_id, status));
        }/*End of IF */
    }/*END of item present */

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"DoNvRamTLVMapping  EXIT"));
}

static STATUS CreateHeaderForNonTLVItemID(_in_ NVRAM_ITEM_ID old_item_id,
    _out_ USHORT item_idx, _out_ TABLE_HEADER_T *nv_hdr)
{
    UBYTE var_idx = 0;
    USHORT item_size = 0;
    USHORT fixed_size = 0;
    USHORT var_size = 0;
    USHORT no_of_rec = 0;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    const UBYTE * tlv_sign  = NULL;
#endif

    if (item_idx >= NV_ALL_ITEM)
    {
        return ERROR;
    }

    /* To get TLV nvram decriptor, item needs to be converted,
    because order of old item and new item id is changed */
    GetSizeAndRecordNumFromNonTLVItemID(old_item_id, item_idx, &no_of_rec, &item_size);

    nv_hdr->tag = (UBYTE)NvUtil_GetTLVItemIdFromNonTLVItemId(old_item_id);
    nv_hdr->hsize = DEFAULT_HEADER_SZ + (NVRAM_SHORT * f_nv_desc_old[item_idx].var_len);
    nv_hdr->dsize = item_size;
    nv_hdr->no_of_rec = no_of_rec;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    tlv_sign = NVRAM_GetHardcodedTLVSign();
    memcpy(nv_hdr->tlv_sign, tlv_sign, TLV_SIGN_LENGTH);
#endif

    /*fill the offset if there is variable item */
    for (var_idx = 0; var_idx < f_nv_desc_old[item_idx].var_len; var_idx++)
    {
        var_size += f_nv_desc_old[item_idx].var_ele_size[var_idx];
    }

    fixed_size = nv_hdr->dsize - var_size;
    for (var_idx = 0; var_idx < f_nv_desc_old[item_idx].var_len; var_idx++)
    {
        nv_hdr->var_ele_offset[var_idx] = fixed_size;
        fixed_size += f_nv_desc_old[item_idx].var_ele_size[var_idx];
    }
   
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"CreateHeaderForNonTLVItemID nv_hdr->tag [%d] nv_hdr->hsize [%d]"
        "nv_hdr->dsize [%d] nv_hdr->no_of_rec [%d]", nv_hdr->tag, nv_hdr->hsize,
        nv_hdr->dsize, nv_hdr->no_of_rec));

    return OK;
}

static STATUS GetSizeAndRecordNumFromNonTLVItemID(_in_ NVRAM_ITEM_ID old_item_id,
    _in_ USHORT item_idx ,_out_ USHORT *no_of_rec ,_out_ USHORT *item_size)
{

    if (item_idx >= NV_ALL_ITEM)
    {
        return ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetSizeAndRecordNumFromNonTLVItemID item  [%d] DescIdx [%d]",
        old_item_id, item_idx));

    *no_of_rec = 0;
    *item_size = 0;
    switch (old_item_id)
    {
    case NV_VERSION:
         *no_of_rec = SINGLE_ITEM_SIZE;
         *item_size = NEW_NVRAM_HEADER_INFO_SZ;
         break;

    case NV_FAVORITE_CHANNEL:
        *no_of_rec = ((f_nv_desc_old[item_idx].size - NVRAM_BYTE) /
            (NVRAM_SHORT + NVRAM_BYTE));
        *item_size = NEW_NVRAM_FAVORITE_CHANNEL_SZ;
        break;

    case NV_LNB_CONFIG:
        *no_of_rec = f_nv_desc_old[item_idx].no_of_rec;
        *item_size = ((NVRAM_BYTE*4) + (NVRAM_SHORT*4));
         break;

    case NV_REMOTE_BOOKING:
        *no_of_rec = ((f_nv_desc_old[item_idx].size - NVRAM_BYTE) /
            (NVRAM_LONG + NVRAM_SHORT));
        *item_size = NEW_NVRAM_REMOTE_BOOKING_SZ;
        break;

    case NV_BISS_CONFIG:
        *no_of_rec = ((f_nv_desc_old[item_idx].size - NVRAM_BYTE) /
            ((NVRAM_SHORT*3) + f_nv_desc_old[item_idx].var_ele_size[0]));
       *item_size = NVRAM_BYTE +(NVRAM_SHORT*3) +
            f_nv_desc_old[item_idx].var_ele_size[0];
        break;

    case NV_AUTOFAV_SUPPRESSED_SVCS:
        *no_of_rec = ((f_nv_desc_old[item_idx].size - NVRAM_BYTE) /
            (NVRAM_SHORT * 3));
        *item_size = NEW_NVRAM_AUTO_FAV_SERVICE_SZ;
        break;

    case NV_STORAGE_DEVICE_INFO :
        *no_of_rec = ((f_nv_desc_old[item_idx].size - NVRAM_BYTE) /
            (NVRAM_LONG*3));
        *item_size = NEW_NVRAM_STORAGE_DEVICE_SZ;
        break;

    default :
        *no_of_rec = f_nv_desc_old[item_idx].no_of_rec;
        *item_size = f_nv_desc_old[item_idx].size;
        break;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetSizeAndRecordNumFromNonTLVItemID rec num  [%d] item size [%d]",
        *no_of_rec, *item_size));
    return OK;
}

    /*No Need change in Item so copy copy blindly */
static STATUS MapItemWithNoChange(_in_ NVRAM_ITEM_ID item_id)
{
    STATUS status = ERROR;
    USHORT rec_idx = 0;
    USHORT nv_offset = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NON_TLV_ITEM_DESC *nv_desc = NULL;

    status = GetNvDescAndOffsetByItemID( item_id, &nv_offset, &nv_desc);
    if (OK == status)
    {
        for (rec_idx= 0; rec_idx < nv_desc->no_of_rec; rec_idx++)
        {
            if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + nv_offset,
                nv_desc->size))
             {
                memcpy(f_tlv_mapper_info->new_nvram_area + f_tlv_mapper_info->new_offset,
                    f_tlv_mapper_info->old_nvram_area + nv_offset, nv_desc->size);
             }
            else
            {
                /*add to reset item list*/
                reset_item.reset_item_id = item_id;
                reset_item.reset_flag = RESET_LIST_PARTIAL;
                AddItemInResetList(&reset_item);
            }
            nv_offset += nv_desc->size;
            f_tlv_mapper_info->new_offset += nv_desc->size;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapItemWithNoChange  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapItemWithNoChange() item_id=[%d] status=[%d]", item_id, status));
    return status;
}

/* Nvran version and box info is clubbed and new structure is defined as Header Info
it will retain the same version .. Genric mapper will run and update nvram version*/
static STATUS MapVersionToHeaderInfo(void)
{
    STATUS status = ERROR;
    USHORT box_offset = 0;
    USHORT ver_offset = 0;
    BYTE head_buff[NEW_NVRAM_HEADER_INFO_SZ]= {0};
    NVRAM_HEADER_INFO hdr_info = {0};
    NON_TLV_ITEM_DESC *nv_box_desc = NULL;
    NON_TLV_ITEM_DESC *nv_ver_desc = NULL;
    NON_TLV_VERSION nv_version = {0};
    NON_TLV_BOX_INFO nv_box_info = {0};

    status = GetNvDescAndOffsetByItemID(NV_BOX_INFO, &box_offset, &nv_box_desc);
    if (OK == status)
    {
        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + box_offset,
            nv_box_desc->size))
        {
            BufferToNonTLVBoxinfo(f_tlv_mapper_info->old_nvram_area + box_offset, &nv_box_info);
        }
    }

    status = GetNvDescAndOffsetByItemID(NV_VERSION, &ver_offset, &nv_ver_desc);
    if (OK == status)
    {
        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + ver_offset,
            nv_ver_desc->size))
        {
            BufferToVersion(f_tlv_mapper_info->old_nvram_area + ver_offset, &nv_version);
        }
    }

    if (OK == status)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapVersionToHeaderInfo() format_version=[%d] update_version=[%d] set up done [%d]",
            nv_version.format_version,
            nv_version.update_version,
            nv_version.setup_done));

        hdr_info.setup_done = nv_version.setup_done;
        hdr_info.reset_version = 0;
        hdr_info.format_version = nv_version.format_version;
        hdr_info.update_version = nv_version.update_version;
        hdr_info.tlv_version = EPGE_TLV_VERSION;
        memcpy(hdr_info.sw_version, nv_box_info.sw_version, NON_TLV_MAX_SW_VERSION_SIZE);
        memcpy(hdr_info.prev_sw_version, nv_box_info.sw_version, NON_TLV_MAX_SW_VERSION_SIZE);

        NvUtil_NVRAMHeaderInfoToBuffer(head_buff, &hdr_info);
        /*write checksum in data */
        SET_INUSE(head_buff, 1);
        SET_CHECKSUM(head_buff, CheckSum(head_buff, NEW_NVRAM_HEADER_INFO_SZ));

        memcpy((void *)(f_tlv_mapper_info->new_nvram_area + f_tlv_mapper_info->new_offset),
            (void *)head_buff, NEW_NVRAM_HEADER_INFO_SZ);

        /*update the offset */
        f_tlv_mapper_info->new_offset += NEW_NVRAM_HEADER_INFO_SZ;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapVersionToHeaderInfo  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapVersionToHeaderInfo()  status=[%d]", status));
    return status;
}

static STATUS MapEntryPoint(void)
{
   STATUS status = ERROR;
   USHORT entrypt_offset = 0;
   USHORT rec_idx = 0;
   BYTE *entry_buff= NULL;
   NVRAM_RESET_SETTINGS reset_item = {0};
   NON_TLV_ITEM_DESC *entrypt_desc = NULL;
   NON_TLV_ENTRY_POINT entry_pt = {0};

    status = GetNvDescAndOffsetByItemID(NV_ENTRY_POINT, &entrypt_offset, &entrypt_desc);
    if (OK == status)
    {
        entry_pt.satellite_name = (UBYTE *)APIMalloc(entrypt_desc->var_ele_size[0]);
        entry_buff = (BYTE *)APIMalloc(entrypt_desc->size);
        if ((entry_pt.satellite_name != NULL) && (entry_buff != NULL))
        {
             memset(entry_pt.satellite_name, 0x00, entrypt_desc->var_ele_size[0]);
             memset(entry_buff, 0x00, entrypt_desc->size);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapEntryPoint  var size=[%d] ", entrypt_desc->var_ele_size[0]));

            for (rec_idx = 0; rec_idx < entrypt_desc->no_of_rec; rec_idx++)
            {
                if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + entrypt_offset,
                    entrypt_desc->size))
               {
                    BufferToNonTLVEntryPoint(f_tlv_mapper_info->old_nvram_area
                        + entrypt_offset, &entry_pt, entrypt_desc);

                    NonTLVEntryPointToBuffer(entry_buff, &entry_pt, entrypt_desc);

                    /*write checksum in data */
                    SET_INUSE(entry_buff, 1);
                    SET_CHECKSUM(entry_buff, CheckSum(entry_buff, entrypt_desc->size));

                    memcpy((void *)(f_tlv_mapper_info->new_nvram_area + f_tlv_mapper_info->new_offset),
                        (void *)entry_buff, entrypt_desc->size);
               }
               else
               {
                   /*Checksum does match add to reset item list*/
                   reset_item.reset_item_id = E_NV_ENTRY_POINT;
                   reset_item.reset_flag = RESET_LIST_PARTIAL;
                   AddItemInResetList(&reset_item);

                   NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapEntryPoint() EntryPoint checksum Error",""));
               }

                /*Increase the offset */
                f_tlv_mapper_info->new_offset += entrypt_desc->size;
                entrypt_offset += entrypt_desc->size;
            }
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapEntryPoint() APIMalloc fails ",""));
            status = ERROR;
        }
        API_MEM_FREE(&entry_pt.satellite_name);
        API_MEM_FREE(&entry_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapEntryPoint() No EntryPoint ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapEntryPoint f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapEntryPoint status=[%d]", status));
    return status;
}

/*Still validation of checksum is missing */
static STATUS MapLnbConfig(void)
{
   STATUS status = ERROR;
   USHORT rec_count = 0;
   USHORT lnb_offset = 0;
   USHORT net_config_offset = 0;
   USHORT network_config_offset = 0;
   BYTE lnb_buff[NEW_NVRAM_LNB_CONFIG_SZ] = {0};
   NVRAM_RESET_SETTINGS reset_item = {0};
   NON_TLV_ITEM_DESC *net_config_desc = NULL;
   NON_TLV_ITEM_DESC *lnb_desc = NULL;
   NON_TLV_ITEM_DESC *network_config_desc = NULL;
   NVRAM_LNB_CONFIG entry ={0};
   NON_TLV_LNB_CONFIG lnb_config = {0};
   NON_TLV_NETWORK_INFO net_config = {0};
   NON_TLV_NETWORK_CONFIG network_config = {0};

    status = GetNvDescAndOffsetByItemID(NV_NETWORK_CONFIG, &network_config_offset,
        &network_config_desc);
    status |= GetNvDescAndOffsetByItemID(NV_LNB_CONFIG, &lnb_offset, &lnb_desc);
    status |= GetNvDescAndOffsetByItemID(NV_NETWORK_INFO, &net_config_offset,
        &net_config_desc);

    if (OK == status)
    {
        for (rec_count = 0; rec_count < lnb_desc->no_of_rec; rec_count++)
        {
           if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + lnb_offset,
                lnb_desc->size))
            {
                BufferToNonTLVLNBConfig(f_tlv_mapper_info->old_nvram_area + lnb_offset,
                    &lnb_config);
                status = OK ;
            }
            else
            {
                /*Checksum does match add to reset item list*/
                reset_item.reset_item_id = E_NV_LNB_CONFIG;
                reset_item.reset_flag = RESET_LIST_PARTIAL;
                AddItemInResetList(&reset_item);
                status = ERROR;
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapLnbConfig() Lnb config checksum Error ",""));
            }

            if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + net_config_offset,
                net_config_desc->size))
           {
              BufferToNonTLVNetworkInfo(f_tlv_mapper_info->old_nvram_area + net_config_offset,
                &net_config);
              status |= OK;
           }
           else
           {
                /*Checksum does match add to reset item list*/
                reset_item.reset_item_id = E_NV_NETWORK_INFO;
                reset_item.reset_flag = RESET_LIST_PARTIAL;
                AddItemInResetList(&reset_item);
                status |= ERROR;
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapLnbConfig() newtork info checksum Error ",""));
           }

           if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + network_config_offset,
               network_config_desc->size))
           {
                BufferToNonTLVNetworkConfig(f_tlv_mapper_info->old_nvram_area + network_config_offset,
                    &network_config);
                status |= OK ;
           }
           else
           {
                /*Checksum does match add to reset item list*/
                reset_item.reset_item_id = E_NV_NETWORK_CONFIG;
                reset_item.reset_flag = RESET_LIST_PARTIAL;
                AddItemInResetList(&reset_item);
                status |= ERROR;
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapLnbConfig() newtork config checksum Error ",""));
           }

           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapLnbConfig()  rec index [%d] status=[%d]", rec_count, status));
           if (OK == status)
           {
                entry.flag = (lnb_config.lnb.polarisation_mode << NV_POLARISATION_BIT_POS)
                    & NV_FPROP_POLARISATION_MASK;
                entry.flag |= (network_config.tuning_data.network.satellite.west_east_flag
                    << NV_EAST_WEST_BIT_POS) & FLAG_EAST_WEST_MASK;
                if (lnb_config.lnb.invert)
                {
                    entry.flag |= NV_FLAG_INVERT_MASK ;
                }

                entry.lo1 = lnb_config.lnb.lo1;
                entry.lo2 = lnb_config.lnb.lo2;
                entry.sw_point = lnb_config.lnb.sw_point;
                entry.nw_id = net_config.network_id;
                entry.diseqc_port_mapped = (UBYTE)net_config.diseqc_mode;

                NvUtil_LNBConfigToBuffer(lnb_buff, &entry);

                /*write checksum in data */
                SET_INUSE(lnb_buff, 1);
                SET_CHECKSUM(lnb_buff, CheckSum(&entry, NEW_NVRAM_LNB_CONFIG_SZ));

                memcpy((void *)(f_tlv_mapper_info->new_nvram_area + f_tlv_mapper_info->new_offset),
                (void *)lnb_buff, NEW_NVRAM_LNB_CONFIG_SZ);
            }

            net_config_offset += net_config_desc->size;
            network_config_offset += network_config_desc->size;
            lnb_offset += lnb_desc->size;
            f_tlv_mapper_info->new_offset += NEW_NVRAM_LNB_CONFIG_SZ;
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapLnbConfig() No lnB found",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapLnbConfig()  before making valid status =[%d]", status));

    /*if there is error in checksum for LNB skip it . This is required for non
    satellite box. By mistake cable or Ip box also defined LNB for the project
    data for LNb is not proper and not valid checksum .Engine will make
    status as OK Otherwise mapper will stop working*/
    status = OK;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapLnbConfig  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapLnbConfig() status=[%d]", status));
   return status;
}

static STATUS MapFavourite()
{
    STATUS status = ERROR;
    USHORT fav_offset = 0;
    USHORT fav_idx = 0;
    USHORT no_of_rec = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    BYTE fav_buff[NEW_NVRAM_FAVORITE_CHANNEL_SZ] = {0};
    NVRAM_FAVORITE_CHANNEL fav_ch = {0};
    NON_TLV_ITEM_DESC *nv_fav_desc = NULL;

    status = GetNvDescAndOffsetByItemID(NV_FAVORITE_CHANNEL, &fav_offset,
        &nv_fav_desc);
    if (OK == status)
    {
         no_of_rec = ((nv_fav_desc->size - NVRAM_BYTE)/(NVRAM_SHORT + NVRAM_BYTE));
         NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapFavourite: no_of_rec %d", no_of_rec));

        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + fav_offset,
            nv_fav_desc->size))
        {
              /* SKIP the Checksum Byte */
             fav_offset += NVRAM_BYTE;
            for (fav_idx = 0; fav_idx < no_of_rec; fav_idx++)
            {
                /* Copy the nvram data*/
                NVRAM_COPY(&(fav_ch.pseudo_ch), f_tlv_mapper_info->old_nvram_area +
                    fav_offset, fav_offset, NVRAM_SHORT);
                NVRAM_COPY(&(fav_ch.user_id), f_tlv_mapper_info->old_nvram_area +
                    fav_offset, fav_offset, NVRAM_BYTE );

                NvUtil_FavoriteToBuffer(fav_buff, &fav_ch, SINGLE_ITEM_SIZE);
                /*write checksum in data */
                SET_INUSE(fav_buff, 1);
                SET_CHECKSUM(fav_buff, CheckSum(fav_buff, NEW_NVRAM_FAVORITE_CHANNEL_SZ));

                /*write the memory in new buffer*/
                memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), (void *)fav_buff,
                    NEW_NVRAM_FAVORITE_CHANNEL_SZ);

                f_tlv_mapper_info->new_offset += NEW_NVRAM_FAVORITE_CHANNEL_SZ;
            }
        }
        else
        {
            /*Checksum does match reset the element latter skip the memory */
            f_tlv_mapper_info->new_offset += (NEW_NVRAM_FAVORITE_CHANNEL_SZ * no_of_rec);

            /*add to reset item list*/
            reset_item.reset_item_id = E_NV_FAVORITE_CHANNEL;
            AddItemInResetList(&reset_item);
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapFavourite: favourite checksum Error ",""));
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapFavourite: No favourite status %d", status,""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapFavourite: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapFavourite: status=[%d]", status));
    return status;
}

static STATUS MapRemoteBooking()
{
    STATUS status = ERROR;
    USHORT remote_book_offset = 0;
    USHORT remote_book_idx = 0;
    USHORT no_of_rec = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    BYTE remote_buff[NEW_NVRAM_REMOTE_BOOKING_SZ] = {0};
    NVRAM_REMOTE_BOOK_CONFIG remote_book_config = {0};
    NON_TLV_ITEM_DESC *nv_remote_book_desc = NULL;

    status = GetNvDescAndOffsetByItemID(NV_REMOTE_BOOKING, &remote_book_offset,
        &nv_remote_book_desc);
    if (OK == status)
    {
         no_of_rec = ((nv_remote_book_desc->size - NVRAM_BYTE)/(NVRAM_LONG + NVRAM_SHORT));
         NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapRemoteBooking: no_of_rec %d", no_of_rec));

        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + remote_book_offset,
            nv_remote_book_desc->size))
        {
            /*SKIP the byte */
            remote_book_offset += NVRAM_BYTE;

            for (remote_book_idx = 0; remote_book_idx < no_of_rec; remote_book_idx++)
            {
                NVRAM_COPY(&(remote_book_config.cmd_id), f_tlv_mapper_info->old_nvram_area
                    + remote_book_offset, remote_book_offset, NVRAM_LONG);
                NVRAM_COPY(&(remote_book_config.expiry_date), f_tlv_mapper_info->old_nvram_area
                    + remote_book_offset, remote_book_offset, NVRAM_SHORT);

                NvUtil_BufferToRemoteBookConfig(remote_buff, &remote_book_config, SINGLE_ITEM_SIZE);

                /*write checksum in data */
                SET_INUSE(remote_buff, 1);
                SET_CHECKSUM(remote_buff, CheckSum(remote_buff,
                    NEW_NVRAM_REMOTE_BOOKING_SZ));

                memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), (void *)remote_buff,
                    NEW_NVRAM_REMOTE_BOOKING_SZ);

                f_tlv_mapper_info->new_offset += NEW_NVRAM_REMOTE_BOOKING_SZ;
            }
        }
        else
        {
            f_tlv_mapper_info->new_offset += (NEW_NVRAM_REMOTE_BOOKING_SZ * no_of_rec);
            /*add to reset item list*/
            reset_item.reset_item_id = E_NV_REMOTE_BOOKING;
            AddItemInResetList(&reset_item);
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapRemoteBooking() remote booking checksum Error",""));
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapRemoteBooking() No remote event ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapRemoteBooking: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapRemoteBooking: status %d", status));
    return status;
}

static STATUS MapBissConfig()
{
    STATUS status = ERROR;
    USHORT biss_offset = 0;
    USHORT biss_idx = 0;
    USHORT no_of_rec = 0;
    BYTE *biss_buff = NULL;
    USHORT item_size = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NVRAM_BISS_CONFIG biss_config = {0};
    NON_TLV_ITEM_DESC *nv_biss_desc = NULL;

    status = GetNvDescAndOffsetByItemID(NV_BISS_CONFIG, &biss_offset,
        &nv_biss_desc);
    if (OK == status)
    {
        biss_buff =(BYTE *)APIMalloc(nv_biss_desc->size);
        if (biss_buff != NULL)
        {
             memset(biss_buff, 0x00, nv_biss_desc->size);

             no_of_rec = ((nv_biss_desc->size - NVRAM_BYTE)/((NVRAM_SHORT *3) +
                nv_biss_desc->var_ele_size[0]));
             item_size = NVRAM_BYTE + (NVRAM_SHORT *3) + nv_biss_desc->var_ele_size[0];

             NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBissConfig: no_of_rec %d item size %d", no_of_rec, item_size));

            if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + biss_offset,
                nv_biss_desc->size))
            {
                /*SKIP the Byte */
                biss_offset += NVRAM_BYTE;

                for (biss_idx = 0; biss_idx < no_of_rec; biss_idx++)
                {

                    NVRAM_COPY(&(biss_config.service_id), f_tlv_mapper_info->old_nvram_area +
                        biss_offset, biss_offset, NVRAM_SHORT);
                    NVRAM_COPY(&(biss_config.transport_stream_id), f_tlv_mapper_info->old_nvram_area +
                        biss_offset, biss_offset, NVRAM_SHORT);
                    NVRAM_COPY(&(biss_config.original_network_id), f_tlv_mapper_info->old_nvram_area +
                        biss_offset, biss_offset, NVRAM_SHORT);

                    NVRAM_COPY((biss_config.biss_word), f_tlv_mapper_info->old_nvram_area +
                        biss_offset, biss_offset, nv_biss_desc->var_ele_size[0]);

                    NvUtil_BissConfigToBuffer(biss_buff, &biss_config, SINGLE_ITEM_SIZE);
                    /*write checksum in data */
                    SET_INUSE(biss_buff, 1);
                    SET_CHECKSUM(biss_buff, CheckSum(biss_buff, item_size));

                    memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                        f_tlv_mapper_info->new_offset), (void *)biss_buff, item_size);

                    f_tlv_mapper_info->new_offset += item_size;
                }
            }
            else
            {
                f_tlv_mapper_info->new_offset += (item_size * no_of_rec);

                /*add to reset item list*/
                reset_item.reset_item_id = E_NV_BISS_CONFIG;
                AddItemInResetList(&reset_item);

                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBissConfig: biss  checksum Error",""));
            }
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBissConfig: APIMalloc fails ",""));
            status = ERROR;
        }
        API_MEM_FREE(&biss_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBissConfig: No biss element status ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBissConfig: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBissConfig: status %d", status));
    return status;
}

static STATUS MapSorageDeviceInfo()
{
    STATUS status = ERROR;
    USHORT device_list_offset = 0;
    USHORT device_idx = 0;
    USHORT no_of_rec = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    BYTE st_device_buff[NEW_NVRAM_STORAGE_DEVICE_SZ] = {0};
    NVRAM_STORAGE_DEVICE nv_device = {0};
    NON_TLV_ITEM_DESC *nv_device_desc = NULL;

    status = GetNvDescAndOffsetByItemID(NV_STORAGE_DEVICE_INFO,
        &device_list_offset, &nv_device_desc);
    if (OK == status)
    {
        no_of_rec = ((nv_device_desc->size - NVRAM_BYTE)/(NVRAM_LONG * 3));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapSorageDeviceInfo: no_of_rec %d", no_of_rec));

        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + device_list_offset,
            nv_device_desc->size))
        {
            /*Skip the byte*/
            device_list_offset += NVRAM_BYTE;
            for (device_idx = 0; device_idx < no_of_rec; device_idx++)
            {
                /* Copy the nvram data*/
                NVRAM_COPY(&(nv_device.vendor_id), f_tlv_mapper_info->old_nvram_area +
                    device_list_offset, device_list_offset, NVRAM_LONG);
                NVRAM_COPY(&(nv_device.product_id), f_tlv_mapper_info->old_nvram_area +
                    device_list_offset, device_list_offset, NVRAM_LONG);
                NVRAM_COPY(&(nv_device.time), f_tlv_mapper_info->old_nvram_area +
                    device_list_offset, device_list_offset, NVRAM_LONG);

               NvUtil_StorageDeviceInfoToBuffer(st_device_buff, &nv_device, SINGLE_ITEM_SIZE);

                /*write checksum in data */
                SET_INUSE(st_device_buff, 1);
                SET_CHECKSUM(st_device_buff, CheckSum(st_device_buff,
                    NEW_NVRAM_STORAGE_DEVICE_SZ));

               memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), (void *)st_device_buff,
                    NEW_NVRAM_STORAGE_DEVICE_SZ);
                f_tlv_mapper_info->new_offset += NEW_NVRAM_STORAGE_DEVICE_SZ;
            }
        }
        else
        {
            f_tlv_mapper_info->new_offset += (NEW_NVRAM_STORAGE_DEVICE_SZ * no_of_rec);

            /*add to reset item list*/
            reset_item.reset_item_id = E_NV_STORAGE_DEVICE_INFO;
            AddItemInResetList(&reset_item);

            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapSorageDeviceInfo: device  checksum Error ",""));
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapSorageDeviceInfo: No storage element status",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapSorageDeviceInfo:  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapSorageDeviceInfo: status %d", status));
    return status;
}


static STATUS MapAutoFavServiceSuppressedList()
{
    STATUS status = ERROR;
    USHORT auto_offset = 0;
    USHORT auto_idx = 0;
    USHORT no_of_rec = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    BYTE auto_fav_buff[NEW_NVRAM_AUTO_FAV_SERVICE_SZ] = {0};
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE auto_fav = {0};
    NON_TLV_ITEM_DESC *nv_fav_desc = NULL;

    status = GetNvDescAndOffsetByItemID(NV_AUTOFAV_SUPPRESSED_SVCS,
        &auto_offset, &nv_fav_desc);
    if (OK == status)
    {
        no_of_rec = ((nv_fav_desc->size - NVRAM_BYTE)/(NVRAM_SHORT * 3));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapAutoFavServiceSuppressedList: no_of_rec %d", no_of_rec));

        if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + auto_offset,
            nv_fav_desc->size))
        {
            /*Skip the byte*/
            auto_offset += NVRAM_BYTE;
            for (auto_idx = 0; auto_idx < no_of_rec; auto_idx++)
            {

                NVRAM_COPY(&(auto_fav.service_id), f_tlv_mapper_info->old_nvram_area +
                    auto_offset, auto_offset, NVRAM_SHORT);
                NVRAM_COPY(&(auto_fav.transport_stream_id), f_tlv_mapper_info->old_nvram_area +
                    auto_offset, auto_offset, NVRAM_SHORT);
                NVRAM_COPY(&(auto_fav.original_network_id), f_tlv_mapper_info->old_nvram_area +
                    auto_offset, auto_offset, NVRAM_SHORT);

                NvUtil_AutoFavSuppressServiceToBuffer(auto_fav_buff, &auto_fav, SINGLE_ITEM_SIZE);

                /*write checksum in data */
                SET_INUSE(auto_fav_buff, 1);
                SET_CHECKSUM(auto_fav_buff, CheckSum(auto_fav_buff,
                    NEW_NVRAM_AUTO_FAV_SERVICE_SZ));

                memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), (void *)auto_fav_buff,
                    NEW_NVRAM_AUTO_FAV_SERVICE_SZ);
                f_tlv_mapper_info->new_offset += NEW_NVRAM_AUTO_FAV_SERVICE_SZ ;
            }
        }
        else
        {
            f_tlv_mapper_info->new_offset += (NEW_NVRAM_AUTO_FAV_SERVICE_SZ * no_of_rec);

            /*add to reset item list*/
            reset_item.reset_item_id = E_NV_AUTOFAV_SUPPRESSED_SVCS;
            AddItemInResetList(&reset_item);

            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapAutoFavServiceSuppressedList: checksum Error ",""));
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapAutoFavServiceSuppressedList: item not present",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapAutoFavServiceSuppressedList: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapAutoFavServiceSuppressedList: status %d", status));
    return status;
}

static STATUS MapBookedProgram()
{
    STATUS status = ERROR;
    USHORT booked_offset = 0;
    USHORT rec_idx = 0;
    BYTE *booked_prg_buff = NULL;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NON_TLV_ITEM_DESC *booked_desc = NULL;
    NON_TLV_BOOKED_PROGRAM non_tlv_booked = {0};

    /* ULive01475494 : Variable element's offset in header of booked structure will be saved in 
     * the order same as that of the actual data stored in NvRam.   
     * Code CorrectHeaderForBookedProgram() will run only once when the migration from Non TLV 
     * to TLV happens. 
     */
    CorrectHeaderForBookedProgram();       

    status= GetNvDescAndOffsetByItemID(NV_BOOKED_PROGRAM, &booked_offset, &booked_desc);
    if (OK == status)
    {
        non_tlv_booked.extra_data = (UBYTE *)APIMalloc(booked_desc->var_ele_size[0]);
        non_tlv_booked.event_name = (UBYTE *)APIMalloc(booked_desc->var_ele_size[1]);
        booked_prg_buff = (BYTE *)APIMalloc(booked_desc->size);

        if ((non_tlv_booked.extra_data != NULL) && (non_tlv_booked.event_name != NULL)
            && (booked_prg_buff != NULL))
        {
             memset(booked_prg_buff, 0x00, booked_desc->size);
             memset(non_tlv_booked.extra_data, 0x00, booked_desc->var_ele_size[0]);
             memset(non_tlv_booked.event_name, 0x00, booked_desc->var_ele_size[1]);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgram old size [%d] current size [%d] ",
                booked_desc->var_ele_size[0], booked_desc->var_ele_size[1]));

            for (rec_idx = 0; rec_idx < booked_desc->no_of_rec; rec_idx++)
            {
                if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + booked_offset,
                    booked_desc->size))
                {
                    BufferToNonTLVBookedProgram(f_tlv_mapper_info->old_nvram_area
                        + booked_offset, &non_tlv_booked, booked_desc);

                    NonTLVBookedProgramToBuffer(booked_prg_buff, &non_tlv_booked,
                        booked_desc);

                    /*update the checksum*/
                    SET_INUSE(booked_prg_buff, 1);
                    SET_CHECKSUM(booked_prg_buff, CheckSum(booked_prg_buff, booked_desc->size));

                    memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                        f_tlv_mapper_info->new_offset), (void *)booked_prg_buff, booked_desc->size);
                }
                else
                {
                    reset_item.reset_item_id = E_NV_BOOKED_PROGRAM;
                    reset_item.reset_flag = RESET_LIST_PARTIAL;
                    AddItemInResetList(&reset_item);

                    NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgram() Booked  checksum Error",""));
                }

                booked_offset += booked_desc->size;
                f_tlv_mapper_info->new_offset += booked_desc->size;
            }
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgram APIMalloc fails ",""));
        }
        API_MEM_FREE(&non_tlv_booked.extra_data);
        API_MEM_FREE(&non_tlv_booked.event_name);
        API_MEM_FREE(&booked_prg_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgram() Booked  item not present ",""));
        status = ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgram  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgram() status %d", status));
    return status;
}

static STATUS MapBookedProgramHistory()
{
    STATUS status = ERROR;
    USHORT booked_prg_idx = 0;
    USHORT booked_prg_offset = 0;
    BYTE *booked_prg_buff= NULL;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NON_TLV_ITEM_DESC *booked_prg_desc = NULL;
    NON_TLV_BOOKED_PROGRAM_HISTORY non_tlv_booked = {0};

    status= GetNvDescAndOffsetByItemID(NV_BOOKED_PROGRAM_HISTORY, &booked_prg_offset,
        &booked_prg_desc);
    if (OK == status)
    {
        non_tlv_booked.event_name = (UBYTE *)APIMalloc(booked_prg_desc->var_ele_size[0]);
        non_tlv_booked.ex_purchase_data = (UBYTE *)APIMalloc(booked_prg_desc->var_ele_size[1]);
        booked_prg_buff = (BYTE *)APIMalloc(booked_prg_desc->size);

        if ((non_tlv_booked.ex_purchase_data != NULL) && (non_tlv_booked.event_name != NULL)
            && (booked_prg_buff != NULL))
        {
            memset(non_tlv_booked.event_name, 0x00, booked_prg_desc->var_ele_size[0]);
            memset(non_tlv_booked.ex_purchase_data, 0x00, booked_prg_desc->var_ele_size[1]);
            memset(booked_prg_buff, 0x00, booked_prg_desc->size);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgramHistory: old size [%d] current size [%d] , sizetocopy [%d] ",
                booked_prg_desc->var_ele_size[0], booked_prg_desc->var_ele_size[1]));

            for (booked_prg_idx = 0; booked_prg_idx < booked_prg_desc->no_of_rec; booked_prg_idx++)
            {
                if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + booked_prg_offset,
                    booked_prg_desc->size))
                {
                    BufferToNonTLVBookedProgramHistory(f_tlv_mapper_info->old_nvram_area
                        + booked_prg_offset, &non_tlv_booked, booked_prg_desc);

                    NonTLVBookedProgramHistoryToBuffer(booked_prg_buff, &non_tlv_booked, booked_prg_desc);

                    SET_INUSE(booked_prg_buff, 1);
                    SET_CHECKSUM(booked_prg_buff, CheckSum(booked_prg_buff, booked_prg_desc->size));

                    memcpy((void *)(f_tlv_mapper_info->new_nvram_area + f_tlv_mapper_info->new_offset),
                        (void *)booked_prg_buff, booked_prg_desc->size);
                }
                else
                {
                    /*add to reset item list*/
                    reset_item.reset_item_id = E_NV_BOOKED_PROGRAM_HISTORY;
                    reset_item.reset_flag = RESET_LIST_PARTIAL;
                    AddItemInResetList(&reset_item);
                    NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgramHistory: Booked  checksum Error ",""));
                }

                booked_prg_offset += booked_prg_desc->size;
                f_tlv_mapper_info->new_offset += booked_prg_desc->size;

            }
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgramHistory: APIMalloc fails ",""));
            status = ERROR;
        }
        API_MEM_FREE(&non_tlv_booked.ex_purchase_data);
        API_MEM_FREE(&non_tlv_booked.event_name);
        API_MEM_FREE(&booked_prg_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapBookedProgramHistory: Booked  item not present ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgramHistory: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapBookedProgramHistory: status [%d] ", status));
    return status;

}

/*In Old code Checksum is never calaculated So during mapper we need to fill
correct checksum otherwise Disaster recovery will clear all the data */

static STATUS MapOtherNetworkServiceInfo()
{
    STATUS status = ERROR;
    USHORT ch_count = 0;
    USHORT serv_offset = 0;
    BYTE *serv_info_buff = NULL;
    NON_TLV_ITEM_DESC *serv_info_desc = NULL;
    NON_TLV_OTHER_NETWORK_SERVICE_INFO non_tlv_serv_info = {0};

    status= GetNvDescAndOffsetByItemID(NV_OTHER_NETWORK_SERVICE_INFO, &serv_offset, &serv_info_desc);
    if (OK == status)
    {
        non_tlv_serv_info.serv_name = (UBYTE *)APIMalloc(serv_info_desc->var_ele_size[0]);
        serv_info_buff = (BYTE *)APIMalloc(serv_info_desc->size);
        if ((non_tlv_serv_info.serv_name != NULL) && (serv_info_buff != NULL))
        {
            memset(non_tlv_serv_info.serv_name, 0x00, serv_info_desc->var_ele_size[0]);
            memset(serv_info_buff, 0x00, serv_info_desc->size);
            for (ch_count=0; ch_count < serv_info_desc->no_of_rec; ch_count++)
            {
                BufferToNonTLVOtherNetworkServiceInfo((f_tlv_mapper_info->old_nvram_area
                    + serv_offset), &non_tlv_serv_info, serv_info_desc);

                NonTLVOtherNetworkServiceInfoToBuffer(serv_info_buff, &non_tlv_serv_info, serv_info_desc);

                SET_INUSE(serv_info_buff, 1);
                SET_CHECKSUM(serv_info_buff, CheckSum(serv_info_buff, serv_info_desc->size));

                memcpy((void *)(f_tlv_mapper_info->new_nvram_area
                    + f_tlv_mapper_info->new_offset), (void *)serv_info_buff,
                    serv_info_desc->size);

                serv_offset += serv_info_desc->size;
                f_tlv_mapper_info->new_offset += serv_info_desc->size;
            }
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapOtherNetworkServiceInfo APIMalloc fails ",""));
            status = ERROR;
        }
        API_MEM_FREE(&non_tlv_serv_info.serv_name);
        API_MEM_FREE(&serv_info_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapOtherNetworkServiceInfo: other network  item not present",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapOtherNetworkServiceInfo: f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapOtherNetworkServiceInfo: status [%d]", status));
    return status;

}

static STATUS MapHdSetting(void)
{
    STATUS status = ERROR;
    USHORT hd_setg_offset = 0;
    BYTE *hd_setg_buff= NULL;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NON_TLV_ITEM_DESC *hd_setg_desc = NULL;
    NON_TLV_HD_SETTINGS non_tlv_hd_setng = {0};

    status= GetNvDescAndOffsetByItemID(NV_HD_SETTINGS, &hd_setg_offset, &hd_setg_desc);
    if (OK == status)
    {
        non_tlv_hd_setng.pref_res = (UBYTE *)APIMalloc(hd_setg_desc->var_ele_size[0]);
        hd_setg_buff = (BYTE *)APIMalloc(hd_setg_desc->size);

        if ((non_tlv_hd_setng.pref_res != NULL) && (hd_setg_buff != NULL))
        {
            memset(non_tlv_hd_setng.pref_res, 0x00 , hd_setg_desc->var_ele_size[0]);
            memset(hd_setg_buff, 0x00 , hd_setg_desc->size);

            if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + hd_setg_offset,
                hd_setg_desc->size))
            {
                BufferToNonTLVHDSettings(f_tlv_mapper_info->old_nvram_area +
                    hd_setg_offset, &non_tlv_hd_setng, hd_setg_desc);

                NonTLVHDSettingsToBuffer (hd_setg_buff, &non_tlv_hd_setng,
                    hd_setg_desc);

                SET_INUSE(hd_setg_buff, 1);
                SET_CHECKSUM(hd_setg_buff, CheckSum(hd_setg_buff, hd_setg_desc->size));

                memcpy((void *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), (void *)hd_setg_buff,
                    hd_setg_desc->size);
            }
            else
            {
                /*add to reset item list*/
                reset_item.reset_item_id = E_NV_HD_SETTINGS;
                AddItemInResetList(&reset_item);
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHdSetting() HD  checksum Error ",""));
            }
            hd_setg_offset += hd_setg_desc->size;
            f_tlv_mapper_info->new_offset += hd_setg_desc->size;
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHdSetting: APIMalloc fails ",""));
            status = ERROR;
        }
        API_MEM_FREE(&non_tlv_hd_setng.pref_res);
        API_MEM_FREE(&hd_setg_buff);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHdSetting() HD item not present ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapHdSetting  f_nv_mapper_info.new_offset=[%d]", f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapHdSetting status [%d]", status));
    return status;
}

static STATUS MapSecondaryPinControl(void)
{
    STATUS status = ERROR;
    USHORT sec_pin_idx = 0;
    USHORT sec_pin_offset = 0;
    NVRAM_RESET_SETTINGS reset_item = {0};
    NON_TLV_ITEM_DESC *sec_pin_desc = NULL;
    NVRAM_SECONDARY_PIN_CONTROL  sec_pin_cntrl ={0};

    status = GetNvDescAndOffsetByItemID(NV_SECONDARY_PIN_CONTROL, &sec_pin_offset, &sec_pin_desc);
    if (OK == status)
    {
        for (sec_pin_idx= 0; sec_pin_idx < sec_pin_desc->no_of_rec; sec_pin_idx++)
        {
            if (IS_CHECKSUM_VALID(f_tlv_mapper_info->old_nvram_area + sec_pin_offset,
                sec_pin_desc->size))
            {
                 BufferToNonTLVSecondaryPinControl(f_tlv_mapper_info->old_nvram_area +
                    sec_pin_offset, &sec_pin_cntrl);

                 NvUtil_SecondaryPinControlToBuffer((BYTE *)(f_tlv_mapper_info->new_nvram_area +
                    f_tlv_mapper_info->new_offset), &sec_pin_cntrl);
             }
            else
            {
                /*add to reset item list*/
                reset_item.reset_item_id = E_NV_SECONDARY_PIN_CONTROL;
                reset_item.reset_flag = RESET_LIST_PARTIAL;
                AddItemInResetList(&reset_item);
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapSecondaryPinControl() Secondary pin checksum Error ",""));
            }
            f_tlv_mapper_info->new_offset += sec_pin_desc->size;
            sec_pin_offset += sec_pin_desc->size;
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapSecondaryPinControl() Secondary pin  item not present ",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapSecondaryPinControl  f_nv_mapper_info.new_offset=[%d]",
        f_tlv_mapper_info->new_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapSecondaryPinControl status [%d]", status));
    return status;
}


static void BufferToVersion(_in_ UBYTE *data, _out_ NON_TLV_VERSION *version)
{
     USHORT nv_offset = 0;

    NVRAM_COPY(&(version->_inuse_and_checksum), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->format_version),      data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->update_version),      data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(version->setup_done),          data + nv_offset, nv_offset, NVRAM_BYTE);
}

static void BufferToNonTLVEntryPoint(_in_ UBYTE *data, _out_ NON_TLV_ENTRY_POINT *entry,
    _in_ NON_TLV_ITEM_DESC *entrypt_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(entry->_inuse_and_checksum), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY( (entry->satellite_name),      data + nv_offset, nv_offset, entrypt_desc->var_ele_size[0]);
    NVRAM_COPY(&(entry->tuning_data.tag),     data + nv_offset, nv_offset, NVRAM_BYTE);

    switch (entry->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(entry->tuning_data.network.satellite.frequency),        data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.symbol_rate),      data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.orbital_position), data + nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.modulation),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.FEC_inner),        data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.west_east_flag),   data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.satellite.polarisation),     data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(entry->tuning_data.network.cable.frequency),   data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.cable.symbol_rate), data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.cable.modulation),  data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.cable.FEC_inner),   data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.cable.FEC_outer),   data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.frequency),            data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.bandwidth),            data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.hierarchy_info),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.code_rate_lo),         data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.code_rate_hi),         data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.constellation),        data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.guard_interval),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.transmission_mode),    data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(entry->tuning_data.network.terrestrial.other_frequency_flag), data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.frequency),                data+nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.plp_id),                    data+nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.bandwidth),                 data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.siso_miso),                  data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.guard_interval),           data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.transmission_mode),    data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(entry->tuning_data.network.t2_terrestrial.other_frequency_flag), data+nv_offset, nv_offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
}

static void NonTLVEntryPointToBuffer(_out_ BYTE *data, _in_ NON_TLV_ENTRY_POINT *entry,
    _in_ NON_TLV_ITEM_DESC *entrypt_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(data+nv_offset, &(entry->_inuse_and_checksum), nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(entry->tuning_data.tag),      nv_offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"EntryPointToBuffer() entry->tuning_data.tag=[%d]", entry->tuning_data.tag));

    switch (entry->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.frequency),        nv_offset, NVRAM_LONG);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.symbol_rate),      nv_offset, NVRAM_LONG);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.orbital_position), nv_offset, NVRAM_SHORT);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.modulation),       nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.FEC_inner),        nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.west_east_flag),   nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.satellite.polarisation),     nv_offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.cable.frequency),   nv_offset, NVRAM_LONG);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.cable.symbol_rate), nv_offset, NVRAM_LONG);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.cable.modulation),  nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.cable.FEC_inner),   nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.cable.FEC_outer),   nv_offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.frequency),            nv_offset, NVRAM_LONG);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.bandwidth),            nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.hierarchy_info),       nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.code_rate_lo),         nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.code_rate_hi),         nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.constellation),        nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.guard_interval),       nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.transmission_mode),    nv_offset, NVRAM_BYTE);
        NVRAM_COPY(data+nv_offset, &(entry->tuning_data.network.terrestrial.other_frequency_flag), nv_offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.frequency),               nv_offset, NVRAM_LONG);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.plp_id),                     nv_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.bandwidth),               nv_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.siso_miso),                nv_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.guard_interval),          nv_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.transmission_mode),   nv_offset, NVRAM_BYTE);
        NVRAM_COPY (data+nv_offset, &(entry->tuning_data.network.t2_terrestrial.other_frequency_flag), nv_offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
    NVRAM_COPY(data+nv_offset, (entry->satellite_name), nv_offset, entrypt_desc->var_ele_size[0]);
}

static void BufferToNonTLVNetworkConfig(_in_ UBYTE *data, _out_ NON_TLV_NETWORK_CONFIG *serv_info)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum),      data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->tuning_data.tag),          data + nv_offset, nv_offset, NVRAM_BYTE);

    switch (serv_info->tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.frequency),        data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.symbol_rate),      data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.orbital_position), data + nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.modulation),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.FEC_inner),        data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.west_east_flag),   data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.satellite.polarisation),     data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.frequency),      data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.symbol_rate),    data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.modulation),     data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.FEC_inner),      data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.cable.FEC_outer),      data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.frequency),            data + nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.bandwidth),            data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.hierarchy_info),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.code_rate_lo),         data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.code_rate_hi),         data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.constellation),        data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.guard_interval),       data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.transmission_mode),    data + nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY(&(serv_info->tuning_data.network.terrestrial.other_frequency_flag), data + nv_offset, nv_offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.frequency),                data+nv_offset, nv_offset, NVRAM_LONG);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.plp_id),                    data+nv_offset, nv_offset, NVRAM_SHORT);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.bandwidth),                 data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.siso_miso),                  data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.guard_interval),           data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.transmission_mode),    data+nv_offset, nv_offset, NVRAM_BYTE);
        NVRAM_COPY (&(serv_info->tuning_data.network.t2_terrestrial.other_frequency_flag), data+nv_offset, nv_offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
    NVRAM_COPY(&(serv_info->network_id),    data + nv_offset, nv_offset, NVRAM_SHORT);
}

static void BufferToNonTLVHDSettings (_in_ UBYTE *data, _out_ NON_TLV_HD_SETTINGS *nv_hd_set,
    _in_ NON_TLV_ITEM_DESC *hd_setg_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(nv_hd_set->_inuse_and_checksum),        data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hd_set->screen_horizontal_offset),   data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(nv_hd_set->screen_vertical_offset),     data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY( (nv_hd_set->pref_res),                   data + nv_offset, nv_offset, hd_setg_desc->var_ele_size[0]);
    NVRAM_COPY(&(nv_hd_set->display_format),             data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hd_set->aspect_ratio),               data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hd_set->port_type),                  data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(nv_hd_set->active_video_mode),          data + nv_offset, nv_offset, NVRAM_BYTE);
}

static void NonTLVHDSettingsToBuffer (BYTE *data, NON_TLV_HD_SETTINGS *nvram_hd_settings,
    _in_ NON_TLV_ITEM_DESC *hd_setg_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->_inuse_and_checksum),      nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->screen_horizontal_offset), nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->screen_vertical_offset),   nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->display_format),           nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->aspect_ratio),             nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->port_type),                nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  &(nvram_hd_settings->active_video_mode),        nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,   (nvram_hd_settings->pref_res),                 nv_offset, hd_setg_desc->var_ele_size[0]);

}

static void BufferToNonTLVOtherNetworkServiceInfo(_in_ UBYTE* data,
     _out_ NON_TLV_OTHER_NETWORK_SERVICE_INFO *serv_info, _in_ NON_TLV_ITEM_DESC *serv_info_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(serv_info->_inuse_and_checksum),         data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->network_info_index),          data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->desc.desc_frequency),         data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(serv_info->desc.desc_symbol_rate),       data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(serv_info->desc.desc_flags),             data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(serv_info->serv_ref.service_id),         data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->serv_ref.transport_stream_id),data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->serv_ref.original_network_id),data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(serv_info->serv_type),                   data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY((serv_info->serv_name),                    data + nv_offset, nv_offset, serv_info_desc->var_ele_size[0]);
    NVRAM_COPY(&(serv_info->free_ca_mode),                data + nv_offset, nv_offset, NVRAM_BYTE);

}

static void NonTLVOtherNetworkServiceInfoToBuffer( _out_ BYTE* data, _in_ NON_TLV_OTHER_NETWORK_SERVICE_INFO* serv_info,
    _in_ NON_TLV_ITEM_DESC *serv_info_desc)
{
    USHORT nv_offset = 0;
    USHORT service_num  = 0;

    NVRAM_COPY(data+nv_offset, &(serv_info[service_num]._inuse_and_checksum),   nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].network_info_index),    nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].desc.desc_frequency),   nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].desc.desc_symbol_rate), nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].desc.desc_flags),       nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].serv_ref.service_id),   nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].serv_ref.transport_stream_id), nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].serv_ref.original_network_id), nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].serv_type),             nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(serv_info[service_num].free_ca_mode),          nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  (serv_info[service_num].serv_name),             nv_offset, serv_info_desc->var_ele_size[0]);
}
static void BufferToNonTLVSecondaryPinControl(_in_ UBYTE *data, _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_sec_pin_cntrl)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(nv_sec_pin_cntrl->_inuse_and_checksum), (data + nv_offset), nv_offset, NVRAM_BYTE);
    NVRAM_COPY((nv_sec_pin_cntrl->password),             (data + nv_offset), nv_offset, (NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH));
    NVRAM_COPY(&(nv_sec_pin_cntrl->pin_control_state),   (data + nv_offset), nv_offset, NVRAM_BYTE);
}

static void BufferToNonTLVBookedProgram(_in_ UBYTE *data, _out_ NON_TLV_BOOKED_PROGRAM *booked,
    _in_ NON_TLV_ITEM_DESC *booked_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(booked->_inuse_and_checksum), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->booking_status),      data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->event_ref),           data + nv_offset, nv_offset, NVRAM_DVB_EVENT_REF_SZ);
    NVRAM_COPY( (booked->extra_data),          data + nv_offset, nv_offset, booked_desc->var_ele_size[0]);
    NVRAM_COPY(&(booked->pseudo_ch),           data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY( (booked->event_name),          data + nv_offset, nv_offset, booked_desc->var_ele_size[1]);
    NVRAM_COPY(&(booked->content),             data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->rating),              data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->booking_flags),       data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->start_date),          data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->start_time),          data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->duration),            data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->ppv_slot),            data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->currency_format_num), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->price_value),         data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->prog_handle),         data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(booked->commited),            data + nv_offset, nv_offset, NVRAM_BYTE);

}

static void NonTLVBookedProgramToBuffer(BYTE *data, NON_TLV_BOOKED_PROGRAM *booked,
    _in_ NON_TLV_ITEM_DESC *booked_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(data+nv_offset, &(booked->_inuse_and_checksum),  nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->booking_status),       nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->event_ref),            nv_offset, NVRAM_DVB_EVENT_REF_SZ);
    NVRAM_COPY(data+nv_offset, &(booked->pseudo_ch),            nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->content),              nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->rating),               nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->booking_flags),        nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->start_date),           nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->start_time),           nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(booked->duration),             nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->ppv_slot),             nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->currency_format_num),  nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->price_value),          nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(booked->prog_handle),          nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset, &(booked->commited),             nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset,  (booked->event_name),            nv_offset, booked_desc->var_ele_size[1]);
    NVRAM_COPY(data+nv_offset,  (booked->extra_data),           nv_offset, booked_desc->var_ele_size[0]);

}
/* This function converts packed buffer to NVRAM_BOOKED_PROGRAM_HISTORY structure  */
static void BufferToNonTLVBookedProgramHistory(_in_ UBYTE *data, _out_ NON_TLV_BOOKED_PROGRAM_HISTORY *booked,
    _in_ NON_TLV_ITEM_DESC *booked_prg_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(booked->_inuse_and_checksum), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY( (booked->event_name),          data + nv_offset, nv_offset, booked_prg_desc->var_ele_size[0]);
    NVRAM_COPY(&(booked->price_value),         data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->currency_format_num), data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->content_type),        data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(booked->program_id),          data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(booked->catalog_id),          data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY( (booked->ex_purchase_data),    data + nv_offset, nv_offset, booked_prg_desc->var_ele_size[1]);
}

static void NonTLVBookedProgramHistoryToBuffer(BYTE * data,  NON_TLV_BOOKED_PROGRAM_HISTORY *booked,
    _in_ NON_TLV_ITEM_DESC *booked_prg_desc)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(data+nv_offset, &(booked->_inuse_and_checksum), nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->price_value),         nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(booked->currency_format_num), nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->content_type),        nv_offset, NVRAM_BYTE);
    NVRAM_COPY(data+nv_offset, &(booked->program_id),          nv_offset, NVRAM_LONG);
    NVRAM_COPY(data+nv_offset, &(booked->catalog_id),          nv_offset, NVRAM_SHORT);
    NVRAM_COPY(data+nv_offset,  (booked->event_name),          nv_offset, booked_prg_desc->var_ele_size[0]);
    NVRAM_COPY(data+nv_offset,  (booked->ex_purchase_data),    nv_offset, booked_prg_desc->var_ele_size[1]);
}

static void BufferToNonTLVBoxinfo(_in_ UBYTE *data, _out_ NON_TLV_BOX_INFO *box_info)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(box_info->_inuse_and_checksum),    data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY((box_info->sw_version),              data + nv_offset, nv_offset, NON_TLV_MAX_SW_VERSION_SIZE);
    NVRAM_COPY((box_info->previous_sw_version),     data + nv_offset, nv_offset, NON_TLV_MAX_SW_VERSION_SIZE);
    NVRAM_COPY(&(box_info->previous_format_version),data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(box_info->previous_update_version),data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(box_info->diagnostic),             data + nv_offset, nv_offset, NVRAM_LONG);
}

static void BufferToNonTLVLNBConfig(_in_ UBYTE *data, _out_ NON_TLV_LNB_CONFIG *lnb_config)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(lnb_config->_inuse_and_checksum),      data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(lnb_config->lnb.lo1),                  data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(lnb_config->lnb.lo2),                  data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(lnb_config->lnb.sw_point),             data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(lnb_config->lnb.invert),               data + nv_offset, nv_offset, NVRAM_LONG);
    NVRAM_COPY(&(lnb_config->lnb.polarisation_mode),    data + nv_offset, nv_offset, NVRAM_LONG);

}

static void BufferToNonTLVNetworkInfo(_in_ UBYTE *data, _out_ NON_TLV_NETWORK_INFO *net_info)
{
    USHORT nv_offset = 0;

    NVRAM_COPY(&(net_info->_inuse_and_checksum),      data + nv_offset, nv_offset, NVRAM_BYTE);
    NVRAM_COPY(&(net_info->index),                    data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(net_info->network_id),               data + nv_offset, nv_offset, NVRAM_SHORT);
    NVRAM_COPY(&(net_info->diseqc_mode),              data + nv_offset, nv_offset, NVRAM_LONG);
}

static STATUS GetNonTlvDesc(void)
{
    STATUS status = ERROR;
    UBYTE start_desc_idx = 0;

    status = GetDescStartIndex(&start_desc_idx);
    if (OK == status)
    {
        CreateResetItemList(start_desc_idx);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetNonTlvDesc status [%d]", status));
    return status;
}

/* Function to find nvram descriptor index matching with box's nvram version.*/
static STATUS GetDescStartIndex(_out_ UBYTE *currnt_desc_idx)
{
    STATUS status = ERROR;
    UBYTE desc_idx = 0;
    NON_TLV_VERSION version ={0};

    status = GetNonTlvVersionInfo(&version);
    if (OK == status)
    {
        status = ERROR;
        for (desc_idx = 0; desc_idx < f_tlv_mapper_info->no_of_mapper; desc_idx++)
        {
            if ((version.update_version == f_tlv_mapper_info->mapper_info[desc_idx].nv_update_version)
                && (version.format_version == f_tlv_mapper_info->mapper_info[desc_idx].nv_format_version))
            {
                if (f_tlv_mapper_info->mapper_info[desc_idx].nv_desc[NV_VERSION].no_of_rec != 0)
                {
                    *currnt_desc_idx = desc_idx;
                    f_nv_desc_old = f_tlv_mapper_info->mapper_info[desc_idx].nv_desc;
                    status = OK;
                }
                else
                {
                    NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"GetDescStartIndex NVram Descriptor is not defined"
                        "for Box's nvram version. Box will go to FTI",""));
                }
                break;
            }
        }
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"GetDescStartIndex: nvram version read failed",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"GetDescStartIndex() desc found index=[%d] status=[%d]", desc_idx, status));
    return status;
}

static void CreateResetItemList(_in_ UBYTE start_desc_idx)
{
    UBYTE desc_idx = 0;
    UBYTE item_idx = 0;
    UBYTE core_item_id = 0;
    ULONG item_id = 0;
    NVRAM_RESET_SETTINGS *reset_items = NULL;

    /* Reset item search should start from start_desc_idx + 1. Otherwise it will reset the
    first item which is already present in the box*/
    for (desc_idx = start_desc_idx + 1; desc_idx < f_tlv_mapper_info->no_of_mapper; desc_idx++)
    {
        reset_items = f_tlv_mapper_info->mapper_info[desc_idx].reset_items;

        for (item_idx = 0; item_idx < NV_MAX_ITEM; item_idx++)
        {
            item_id = reset_items[item_idx].reset_item_id;

            /* NvRam version should be skipped */
            if (!item_id)
                continue;

            /* Since reset_item_id is used as index to reset_items array, if
                reset_item_id >= NV_CORE_GENERAL_SETTINGS,
               The indexing for that reset_iteam_id should follow below logic*/
                if (item_id >= NV_CORE_GENERAL_SETTINGS)
                {
                    /*No of item in TLV is more than TLV items .To add
                    core item , core item need to added at appended next to Non TLV item
                    (E_NV_ALL_ITEM) . This is the conversion logic */

                    core_item_id = E_NV_ALL_ITEM + (item_id - NV_CORE_GENERAL_SETTINGS);
                    f_tlv_mapper_info->reset_items[core_item_id].reset_item_id = item_id;
                    f_tlv_mapper_info->reset_items[core_item_id].field_reset_mask |=
                        f_tlv_mapper_info->reset_items[core_item_id].field_reset_mask;
                }
                else
                {
                    item_id = NvUtil_GetTLVItemIdFromNonTLVItemId(reset_items[item_idx].reset_item_id);
                    f_tlv_mapper_info->reset_items[item_id].reset_item_id = item_id;
                    f_tlv_mapper_info->reset_items[item_id].field_reset_mask |=
                        reset_items[item_idx].field_reset_mask;

                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"CreateResetItemList ItemId:%d Mask:%0x%x",
                        f_tlv_mapper_info->reset_items[item_id].reset_item_id,
                        f_tlv_mapper_info->reset_items[item_id].field_reset_mask));
                }
        }
    }
}

static void AddItemInResetList(_in_ NVRAM_RESET_SETTINGS *reset_item)
{
    ULONG item_id = reset_item->reset_item_id;
    E_NVRAM_ITEM_ID nv_item_id = 0;

    if (f_tlv_mapper_info->reset_items[item_id].reset_item_id != reset_item->reset_item_id)
    {
        f_tlv_mapper_info->reset_items[item_id].reset_item_id = reset_item->reset_item_id;
        f_tlv_mapper_info->reset_items[item_id].field_reset_mask = NV_ALL_FIELD_MASK;
        f_tlv_mapper_info->reset_items[item_id].reset_flag = reset_item->reset_flag;
    }

    /*Add Item to recovery list*/
    /* mapping is need since item is rearranged*/
    nv_item_id = NvUtil_GetTLVItemIdFromNonTLVItemId(item_id);
    NvRecover_AddItem(nv_item_id);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"AddItemInResetList() item_id=[%d] ", reset_item->reset_item_id));
}

static void CorrectHeaderForBookedProgram(void)
{
    USHORT item_idx = 0;
    TABLE_HEADER_T nv_hdr = {0};
    UBYTE hdr_buff[MAX_HEADER_SIZE] = {0};

    if ((IsItemPresentInNVRAM(NV_BOOKED_PROGRAM, &item_idx)) == TRUE)
    {
        if ((CreateHeaderForNonTLVItemID(NV_BOOKED_PROGRAM, item_idx, &nv_hdr)) == OK )
        {
            nv_hdr.var_ele_offset[1] = nv_hdr.var_ele_offset[0] + 
                                    (nv_hdr.dsize - nv_hdr.var_ele_offset[1]);
            NvUtil_HeaderToBuffer(hdr_buff, &nv_hdr);
            SET_INUSE(hdr_buff, 1);
            SET_CHECKSUM(hdr_buff, CheckSum(hdr_buff, nv_hdr.hsize));            
            memcpy(f_tlv_mapper_info->new_nvram_area + (f_tlv_mapper_info->new_offset - nv_hdr.hsize), 
                        hdr_buff, nv_hdr.hsize);    
        }
    }
}


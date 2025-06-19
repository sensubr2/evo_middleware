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
*  Task/Module Name    :  Engine NVRAM Generic Mapper Module                  *
*  File Name           :  engnvmapper.c                                       *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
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
#include "apinvram.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "locator.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidlddg.h"
#include "apicontext.h"

#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvrammapper.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "storage_ffs.h"
#include "storage_config.h"
#include "storage_debug.h"
#include "client_cfg.h"


#ifdef FEATURE_GLOBAL_SEARCH
#define SOURCE_MASK_GROUP               (0x000000100)

#define RESULT_ELEMENT_TYPE_INDIVIDUAL  (0x00000001)
#define RESULT_ELEMENT_TYPE_GROUP       (0x00000002)
#endif

static void RunGenericMapper(_in_ USHORT cur_nv_map_id);
static void MapNVRAMOnsChecksum(void);
static void CheckAndWriteChecksum(NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer);
static void Map_display_type(void);
static void MapFrontEndType(void);
static void MapStartEntryPointIndex(void);

#ifdef FEATURE_GLOBAL_SEARCH
static void MapGlobalSearchHistory(void);
#endif

static void MapSystemSettings(void);

static void UpdateAudioVolumeLevel(_out_ BYTE *volume_level);

static void UpdateLineStandard(_out_ UBYTE *line_standard, _out_ UBYTE *video_standard);

static void UpdateAudioPrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

static void UpdateSubtitlePrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

static void UpdateCompositeVideoOutput(_out_ UBYTE *channel_mode,
    _out_ UBYTE *channel_number);

static void UpdateFreezeFrameMode(_out_ UBYTE *video_stop_mode);

static void ConvertAudioValueToAudioPercentage(_in_ BYTE leftLevel, _in_ BYTE rightLevel,
    _in_ BYTE minLevel, _in_ BYTE maxLevel, _out_ BYTE* percentage_level);

STATUS ENGNVMAPPER_Run(BOOLEAN first_time_boot)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = NVRAM_GetGeneralSettings(&general_settings);

    /*  If general settings is marked for recovery, then run only those mappers
        that are not dependent on GENERAL SETTINGS.
     */
    if(NvRecover_IsItemMarkedForRecovery(NV_GENERAL_SETTINGS) == TRUE)
    {
        MapNVRAMOnsChecksum();
        MapFrontEndType();
    }
    else if (status == OK)
    {
        if (general_settings.ffs_list_start_index != GENERIC_MAPPER_VALUE_CURRENT)
        {
            /* if first time bootup then there is no need to run generic mapper */
            if (FALSE == first_time_boot)
            {
                /* ffs_list_start_index value in general settings is used as
                   mapper id - This mappers will be used for data conversions alone */
                RunGenericMapper(general_settings.ffs_list_start_index);

                /* Re-read the general settings as they might have been updated by the mappers */
                status = NVRAM_GetGeneralSettings(&general_settings);
            }
            if(status == OK)
            {
                general_settings.ffs_list_start_index = GENERIC_MAPPER_VALUE_CURRENT;
                status = NVRAM_PutGeneralSettings(&general_settings);
            }
        }
    }

    return status;
}

static void RunGenericMapper(_in_ USHORT cur_nv_map_id)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RunGenericMapper","Current Generic Mapper Version [%d] ", cur_nv_map_id));
    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_1)
    {
        MapNVRAMOnsChecksum();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_1;
    }

    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_2)
    {
        Map_display_type();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_2;
    }

    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_3)
    {
        MapFrontEndType();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_3;
    }

    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_4)
    {
        MapStartEntryPointIndex();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_4;
    }

    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_5)
    {
        MapSystemSettings();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_5;
    }

#ifdef FEATURE_GLOBAL_SEARCH
    if (cur_nv_map_id < GENERIC_MAPPER_VALUE_7)
    {
        MapGlobalSearchHistory();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_7;
    }
#endif
}

#ifdef FEATURE_GLOBAL_SEARCH
static void MapGlobalSearchHistory(void)
{
    NVRAM_SEARCH_HISTORY nv_search_history = {0};
    USHORT count = 0;
    STATUS status = ERROR;

    for (count = 0; count < EPGE_MAX_SEARCH_HISTORY_INFO; count++)
    {
        status = NVRAM_GetSearchHistory(&nv_search_history, count);
        if (status == OK)
        {
            if (nv_search_history.source & SOURCE_MASK_GROUP)
            {
                nv_search_history.source &= ~SOURCE_MASK_GROUP;
                nv_search_history.result_element_type = RESULT_ELEMENT_TYPE_INDIVIDUAL |
                                                            RESULT_ELEMENT_TYPE_GROUP;

                NVRAM_PutSearchHistory(&nv_search_history, count);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,
                    "MapGlobalSearchHistory"," History with Group info stored."));
            }
        }
    }
}
#endif

static void Map_display_type(void)
{
    STATUS status = ERROR;
    TV_ASPECT_RATIOS tv_aspect_ratio=0;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = APIGetDisplayType(&tv_aspect_ratio);

    if (status == OK)
    {
	 status = NVRAM_GetGeneralSettings(&general_settings);

	if (status == OK)
	{
	     general_settings.display_type 	&= DISPLAY_FORMAT_MASK;;
		/* tv_aspect_ratio & 0x03 , since aspect ratio  occupies 2 bits , we need to extract only 2 bits*/
	     general_settings.display_type |= ((tv_aspect_ratio & 0x03)<< ASPECT_RATIO_SHIFT);
            status = NVRAM_PutGeneralSettings(&general_settings);

	}
    }
}

/* Method gets the current front end type from the NVRAM, and convert the same
into the hexadecimal format and put it back into the NVRAM to support the multiple
front ends. Ex:- if the current front end type is SAT(0) then the method restore the
same into 0xFFFFFFF0 format.*/
static void MapFrontEndType(void)
{
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    if (OK == NVRAM_GetFrontEndType(&nv_front_end_type))
    {
        if (OK == NvUtil_MapFrontEndType(&nv_front_end_type))
        {
            NVRAM_PutFrontEndType(&nv_front_end_type);
        }
    }
}

static void MapNVRAMOnsChecksum(void)
{
    NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer = NULL;
    ULONG nv_buffer_size = 0;
    STATUS status = ERROR;

    if (CLIENT_GetOtherNetworkServicesStorage() == OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM)
    {
        nv_buffer_size = (sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO) * EPGE_NV_MAX_OTHER_NETWORK_SERVICES);
        if (nv_buffer_size > 0)
        {
            nv_buffer = (NVRAM_OTHER_NETWORK_SERVICE_INFO*)APIMalloc(nv_buffer_size);
            if (nv_buffer != NULL)
            {
                memset(nv_buffer, 0, nv_buffer_size);
                status = NVRAM_GetOtherNetworkServiceInfo(nv_buffer);
                if (status == OK)
                {
                    CheckAndWriteChecksum(nv_buffer);
                }
                APIFree(nv_buffer);
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapNVRAMOnsChecksum: Unable to allocate Memory"
                    " of size [%d] ", nv_buffer_size));
            }
        }
    }
}

static void CheckAndWriteChecksum(NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer)
{
    ULONG nv_index = 0;
    UBYTE checksum = 0;
    BOOLEAN is_modified = FALSE;
    STATUS status = ERROR;
    USHORT max_nv_value = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;

    for (nv_index = 0; nv_index < max_nv_value; nv_index++)
    {
        if (NvUtil_IsValidServiceRef(&nv_buffer[nv_index].serv_ref) == TRUE)
        {
            checksum = CheckSum((const void*)&nv_buffer[nv_index],
                sizeof(NVRAM_OTHER_NETWORK_SERVICE_INFO));
            if (checksum == (nv_buffer[nv_index]._inuse_and_checksum & 0x7f))
            {
                /* Checksum matches continue */
            }
            else
            {
                /* Checksum not matching - rewrite */
                nv_buffer[nv_index]._inuse_and_checksum = 0x80 | checksum;
                is_modified = TRUE;
            }
        }
    }

    if (is_modified == TRUE)
    {
        status = NVRAM_PutOtherNetworkServiceInfo(nv_buffer);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckAndWriteChecksum","NVRAM Checksum is updated - status[%d] ", status));
    }
}

static void MapStartEntryPointIndex(void)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    ULONG recovery_item[NV_ALL_ITEM -1] = {0};
    ULONG list_size = NV_ALL_ITEM -1;
    UBYTE tag = 0;
    BOOLEAN gen_settings_recovered = FALSE;

    status = NVRAM_GetGeneralSettings(&general_settings);

    if (OK == status)
    {
        /* figure out from recovery list if general settings was recovered */
        NvRecover_GetItemList(recovery_item , list_size);
        if (recovery_item[tag] != CHECK_ALL_ITEMS_OK)
        {
            for (tag = 1; tag < NV_ALL_ITEM -1; tag++)
            {
                if (recovery_item[tag] == NV_GENERAL_SETTINGS)
                {
                    gen_settings_recovered = TRUE;
                    break;
                }
            }
        }

        /* if general settings was recovered as part of disaster recovery dont run the mapper */
        if (FALSE == gen_settings_recovered)
        {
            /* as reserved_byte has the actual value of entry point index update the same in startup_entry_point_index  */
            general_settings.startup_entry_point_index = general_settings.reserved_byte;
            /* update the general settings in NVRAM */
            status = NVRAM_PutGeneralSettings(&general_settings);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapStartEntryPointIndex "," status = [0x%x] ", status));
}

static void MapSystemSettings(void)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "MapSystemSettings", " "));

    /* Fill it up with the default settings.  Only if valid data is received from
       core overrite those values.  This is to handle corrupted core nvram
       scenario */
    STORAGECONFIG_SystemSettings(&nvram_system_settings, E_NV_ALL_FIELD_MASK);

    UpdateAudioPrefLang(&nvram_system_settings);
    UpdateSubtitlePrefLang(&nvram_system_settings);
    UpdateCompositeVideoOutput(&nvram_system_settings.channel_mode,
        &nvram_system_settings.channel_number);
    UpdateAudioVolumeLevel(&nvram_system_settings.volume_level);
    UpdateLineStandard(&nvram_system_settings.line_standard,
            &nvram_system_settings.video_standard);
    /* Init the video stop mode */
    UpdateFreezeFrameMode(&nvram_system_settings.video_stop_mode);

    status = NVRAM_PutSystemSettings(&nvram_system_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "MapSystemSettings: ",
        "NVRAM_PutSystemSettings status[%d]", status));
}

/* Update the volume level */
static void UpdateAudioVolumeLevel(_out_ BYTE *volume_level)
{
    STATUS status = ERROR;
    BYTE percentage_level = 0;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BYTE left_level = 0;
    BYTE right_level = 0;
    BOOLEAN balance = FALSE;

    status = APIGetDefaultVolume(&left_level, &right_level);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateAudioVolumeLevel: "
        "APIGetDefaultVolume: status[%d] left[%d] right[%d]", status, left_level, right_level));

    status |= APIEnquireAudioLimits(&min_level, &max_level, &balance);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateAudioVolumeLevel: ",
        "APIEnquireAudioLimits: status[%d] min[%d] max[%d] balance[%d]",
        status, min_level, max_level, balance));

    if ((status == OK) && ((left_level & 0x7F) >= 0) && ((left_level & 0x7F) <= 100) &&
        (right_level >= 0) && (right_level <= 100))
    {
        if (((left_level & 0x80) == 0) || (left_level == right_level))
        {
            ConvertAudioValueToAudioPercentage(left_level, right_level,
                min_level, max_level, &percentage_level);
        }
        else
        {
            percentage_level = right_level;
        }

        *volume_level = (percentage_level <= 100) ? percentage_level : *volume_level;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateAudioVolumeLevel: ",
        "volume_level[%d] status[%d]", *volume_level, status));
}

/* Update the line standard and video standard type */
static void UpdateLineStandard(_out_ UBYTE *line_standard, _out_ UBYTE *video_standard)
{
    STATUS status = ERROR;
    DEF_LINE_STD def_standard = dls_525_line;
    BOOLEAN allowed_525 = FALSE;
    BOOLEAN allowed_625 = FALSE;
    VIDEO_STANDARDS video_standard_type = CS_PAL_BG;

    status = APIGetDefLineStandard(&def_standard);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateLineStandard: ",
        "APIGetDefLineStandard: status[%d] def_standard[%d]", status, def_standard));

    if((status == OK) && (def_standard >= dls_525_line) && (def_standard <= dls_625_line))
    {
        if (def_standard == dls_525_line)
        {
            (*line_standard) |= 0x01;
        }
        else if (def_standard == dls_625_line)
        {
            (*line_standard) &= 0xfe;
        }
    }

    if(status == OK)
    {
        status = APIGetLineStandard (&allowed_625, &allowed_525);

        if (status == OK)
        {
            if(allowed_625 == TRUE) (*line_standard ) |= 0x02;
            if(allowed_525 == TRUE) (*line_standard ) |= 0x04;
        }
    }

    if(status == OK)
    {
        status = (def_standard == dls_625_line) ? APIGet625LineCompStd(&video_standard_type) :
            APIGet525LineCompStd(&video_standard_type);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateLineStandard: ",
            "status[%d] video_standard_type[%d]", status, video_standard_type));

        if((status == OK) && (video_standard_type <= CS_SECAM_DK))
        {
            *video_standard = video_standard_type;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateLineStandard: ",
        "line_std[%d] video_std[%d] status[%d]", *line_standard, *video_standard, status));
}

static void UpdateAudioPrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    ISO639 lang = {{0}};

    /* Update the audio preference language */
    if(OK == APIEnquireAudioPreferenceLanguage(PREF1_LANG, &lang))
    {
        nvram_system_settings->audio_language_1 = lang;
    }
    if(OK == APIEnquireAudioPreferenceLanguage(PREF2_LANG, &lang))
    {
        nvram_system_settings->audio_language_2 = lang;
    }
    if(OK == APIEnquireAudioPreferenceLanguage(PREF3_LANG, &lang))
    {
        nvram_system_settings->audio_language_3 = lang;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateAudioPrefLang: ",
        "Audio Pref[%c%c%c %c%c%c %c%c%c]",
        nvram_system_settings->audio_language_1.lang[0],
        nvram_system_settings->audio_language_1.lang[1],
        nvram_system_settings->audio_language_1.lang[2],
        nvram_system_settings->audio_language_2.lang[0],
        nvram_system_settings->audio_language_2.lang[1],
        nvram_system_settings->audio_language_2.lang[2],
        nvram_system_settings->audio_language_3.lang[0],
        nvram_system_settings->audio_language_3.lang[1],
        nvram_system_settings->audio_language_3.lang[2]));
}

static void UpdateSubtitlePrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    ISO639 lang = {{0}};

    /* Update the subtitle preference language */
    if(OK == APIEnquireSubtitlePreferenceLanguage(PREF1_LANG, &lang))
    {
        nvram_system_settings->subtitle_language_1 = lang;
    }
    if(OK == APIEnquireSubtitlePreferenceLanguage(PREF2_LANG, &lang))
    {
        nvram_system_settings->subtitle_language_2 = lang;
    }
    if(OK == APIEnquireSubtitlePreferenceLanguage(PREF3_LANG, &lang))
    {
        nvram_system_settings->subtitle_language_3 = lang;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateSubtitlePrefLang: ",
        "Subtitle Pref[%c%c%c %c%c%c %c%c%c]",
        nvram_system_settings->subtitle_language_1.lang[0],
        nvram_system_settings->subtitle_language_1.lang[1],
        nvram_system_settings->subtitle_language_1.lang[2],
        nvram_system_settings->subtitle_language_2.lang[0],
        nvram_system_settings->subtitle_language_2.lang[1],
        nvram_system_settings->subtitle_language_2.lang[2],
        nvram_system_settings->subtitle_language_3.lang[0],
        nvram_system_settings->subtitle_language_3.lang[1],
        nvram_system_settings->subtitle_language_3.lang[2]));
}

static void UpdateCompositeVideoOutput(_out_ UBYTE *channel_mode,
    _out_ UBYTE *channel_number)
{
    CHANNEL_MODE ch_mode = EUR_UHF;
    UBYTE ch_number = 0;
    STATUS status = ERROR;

    /* Update the composite video output */
    status = APIGetCompositeVideoOutput(&ch_mode, &ch_number);
    if((status == OK) && (ch_mode >= EUR_UHF) && (ch_mode <= WEU_VHF))
    {
        /* Update the channel mode and number only if set success */
        status = APISetCompositeVideoOutput(ch_mode, ch_number);
        if (status == OK)
        {
            *channel_number = ch_number;
            *channel_mode = ch_mode;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateCompositeVideoOutput: ",
        "APIGetCompositeVideoOutput: status[%d] mode[%d] channel_number[%d]",
        status, ch_mode, channel_number));
}

static void UpdateFreezeFrameMode(_out_ UBYTE *video_stop_mode)
{
    VIDEO_STOP_MODES stop_mode = FZ_DEFAULT;
    STATUS status = ERROR;

    status = APIGetDefaultFreezeFrameMode(&stop_mode);
    if((status == OK) && (stop_mode >= FZ_FRAME) && (stop_mode <= FZ_DEFAULT))
    {
        *video_stop_mode = stop_mode;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "UpdateFreezeFrameMode: ",
        "APIGetDefaultFreezeFrameMode: status[%d] video_stop_mode[%d]",
        status, video_stop_mode));
}

/*Below function will use to calculate the audio percenatge based on audio values and audio limits.*/
/*  Gets the audio volume from Core NVRAM value and convert it to percentage */
static void ConvertAudioValueToAudioPercentage(_in_ BYTE leftLevel, _in_ BYTE rightLevel,
    _in_ BYTE minLevel, _in_ BYTE maxLevel, _out_ BYTE* percentage_level)
{
    SHORT   x       = 0;
    BYTE    y       = 0;

    x = (SHORT)((((leftLevel + rightLevel) / 2) - minLevel) * 100);
    y = maxLevel - minLevel;

    if (0 != y)
    {
        *percentage_level = x / y;
        if ((2 * (x % y)) >= y)
        {
            (*percentage_level)++;
        }
    }
    else
    {
        *percentage_level = 0;
    }
}

/* Generic Mapper Related Static Functions End */


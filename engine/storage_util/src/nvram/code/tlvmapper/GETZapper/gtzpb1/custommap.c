/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : App Engine
 *  Task/Module Name     : Application/NON-TLV MAPPER
 *  File Name            : custommap.c
 *  Author               : Abhoy Goyal
 *  Originated           : 24-02-2012
 *
 *  Description          : Interface to deal with Application nvram mapping
 *                         for GET HD MicroZapper PACE EPG.
 *
 *******************************************************************************/
/* System includes */
#include <string.h>
#include <stdlib.h>
/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apinvram.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisienq.h"

/*Nvram Includes*/
#include "memcfg.h"
#include "locator.h"
#include "storage_ffs.h"
#include "psclite_nvram.h"
#include "storage_debug.h"
#include "storage_api.h"
#include "nvram.h"
#include "storage_config.h"
#include "nvutil.h"
#include "nvrecover.h"
#include "nvmap.h"
#include "client_cfg.h"

/********************************* Defines *************************************/
#define Fav_ALL_USER_ID					(0xfd)
#define MAX_SETTING_FILE_NAME_SIZE                  (40)
#define SETUP_DONE_FILE_NAME                        "80_0007.stg"
#define EPG_LANGUAGE_FILE_NAME                      "52_0000.stg"
#define REGION_ID_FILE_NAME                         "52_0003.stg"
#define DISPLAY_FORMAT_FILE_NAME                    "80_0049.stg"
#define AUDIO_SUBTITLE_LANGUAGE_FILE_NAME           "80_0003.stg"
#define CHANNEL_LIST_ROOT_FILE_NAME                 "43_0000.stg"
#define AUDIO_CONTROL_SETTINGS_FILE_NAME            "80_0003.stg"
#define VIDEO_RESOLUTION_FILE_NAME                  "40_5555.stg"
#define FAVOURITE_FILE_NAME_PREFIX                  "43_"
#define FILE_NAME_SUFFIX                            ".stg"

#define AUDIO_LANGUAGE_OFFSET                       (20)
#define SUBTITLE_LANGUAGE_OFFSET                    (28)
#define NUM_OF_CHANNEL_LISTS_OFFSET                 (2)
#define NUM_OF_CHANNELS_OFFSET                      (5)
#define START_ENTITY_OFFSET                         (7)
#define AUDIO_DELAY_OFFSET                          (32)
#define AUDIO_OUTPUT_SELECTOR_OFFSET                (24)
#define VIDEO_RESOLUTION_OFFSET                     (12)
#define SERVICE_ENTITY_ID_INDEX_START               (13)
#define PSEUDO_CHANNEL_NUMBER_OFFSET                (11)

#define MAX_CHANNELS_LIST                           (12)
#define MAX_NON_FAV_LISTS                           (5)
#define MAX_AUDIO_DELAY                             (200)
#define AUDIO_DELAY_STEP_SIZE                       (20)

/* PACE defined video resolutions. */
typedef enum _VIDEO_RESOLUTION
{
    VIDEO_RESOLUTION_NONE       = 0,
    VIDEO_RESOLUTION_480i_50hz  = 1 << 0,
    VIDEO_RESOLUTION_480p_50hz  = 1 << 1,
    VIDEO_RESOLUTION_576i_50hz  = 1 << 2,
    VIDEO_RESOLUTION_576p_50hz  = 1 << 3,
    VIDEO_RESOLUTION_720p_50hz  = 1 << 4,
    VIDEO_RESOLUTION_1080i_50hz = 1 << 5,
    VIDEO_RESOLUTION_1080p_50hz = 1 << 6,
    VIDEO_RESOLUTION_1080p_30hz = 1 << 7
} VIDEO_RESOLUTION;

/* Imp Note: This should be same as system.h typedef enum _DisplayModeType */
typedef enum _STORAGE_DISPLAY_MODE_TYPE
{
    STORAGE_DISPLAY_MODE_HORIZ_EXPANSION = 0,
    STORAGE_DISPLAY_MODE_PILLARBOX = 1,
    STORAGE_DISPLAY_MODE_VERT_PAN_SCAN = 2,
    STORAGE_DISPLAY_MODE_HORIZ_COMPRESSION = 3,
    STORAGE_DISPLAY_MODE_LETTERBOX = 4,
    STORAGE_DISPLAY_MODE_HORIZ_PAN_SCAN = 5,
    STORAGE_DISPLAY_MODE_PILLAR_BOX = 6,
    STORAGE_DISPLAY_MODE_LETTER_BOX = 7,
    STORAGE_DISPLAY_MODE_CENTER_CUT = 8,
    STORAGE_DISPLAY_MODE_FIT_TO_SCREEN = 9,
    STORAGE_DISPLAY_MODE_LAST_VALUE
}STORAGE_DISPLAY_MODE_TYPE;
/* PACE defined aspect ration convertions. */
typedef enum _ASPECT_RATIO_CONVERSION_FORMAT
{
    ASPECT_RATIO_CONVERSION_FORMAT_PILLAR_BOX = 0x10,
    ASPECT_RATIO_CONVERSION_FORMAT_STRETCHED  = 0x11,
    ASPECT_RATIO_CONVERSION_FORMAT_ZOOMED     = 0x12
} ASPECT_RATIO_CONVERSION_FORMAT;

typedef enum _AUDIO_OUTPUT_SELECTOR
{
    AUDIO_OUTPUT_SELECTOR_STEREO        = 0,
    AUDIO_OUTPUT_SELECTOR_MULTI_CHANNEL = 1
} AUDIO_OUTPUT_SELECTOR;

/******************************* Static Methods *******************************/
static void GetEPGLanguage(_in_out_ ISO639 *box_lang);

static STATUS GetAudioSubTitlePref(_out_ ISO639 *audio_lang,
    _out_ ISO639 *subtitle_lang);

static void GetRegionId(_out_ USHORT *region_id);

static void GetFavouriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_list);

static USHORT GetItemSize(_in_ USHORT item_tag);

static USHORT GetRequiredNvramSize(void);

static STATUS MapHeaderInfoSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset);

static STATUS MapGeneralSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset);

static void GetNvramGenSettings (_out_ NVRAM_GENERAL_SETTINGS *nvram_gen_settings);

static STATUS MapFavouriteSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset);

static STATUS UpdateNvram(_in_ BYTE *nv_data, _in_ USHORT nv_size,
    _in_out_ USHORT *old_nvram_size);

static void FinalizeMapper(void);

static void ChangeEndianShort(_in_out_ USHORT *data);

static STATUS GetFileData(_in_ UBYTE *fl_name, _in_out_ UBYTE **fl_data,
    _out_ ULONG *fl_size);

static void GetDisplayFormat(_out_ UBYTE *display_format);

static void GetNumberOfChannelLists(_out_ UBYTE *num_of_channel_lists);

static void GetAudioControlSettings(_out_ ULONG *audio_delay,
    _out_ ULONG *audio_output_pref);

static void GetVideoResolution(_out_ ULONG *video_resolution);

static void MapPACEDisplayFormatToNDSDisplayFormat(ULONG pace_format,
    _out_ UBYTE *display_format);

static void MapPACEResolutionToNDSResolution(ULONG pace_format,
    _out_ UBYTE *video_output_mode);

static void ResetEntryPoint(_in_ NVRAM_ENTRY_POINT *entry_point_list);

static void SetAudioControl(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device_type,
    _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control);

static void SetAudioOutputPref(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device_type,
    _in_ NVRAM_DOLBY_DIGITAL_SETTINGS *nvram_dd_setting, _in_ UBYTE audio_output_pref);

static STATUS MapAudioControlSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset,
    _in_ ULONG audio_delay);

static STATUS MapDolbySettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset,
    _in_ ULONG audio_output_mode);

static STATUS MapAudioControlAndDolbySettings(_in_out_ BYTE *nv_data,
    _in_out_ USHORT* offset);

static STATUS MapHDSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset);

static STATUS MapEntryPointSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset);

static STATUS DeleteTSFile(_in_ UBYTE ts_index, _in_ UBYTE service_index);

static void DeleteChannels(_in_ USHORT num_channels, _in_ USHORT start_entity);

static void GetChannelInfo(_in_ UBYTE *file_name, _out_ USHORT *start_entity,
    _out_ USHORT *num_channels);

static void DeleteChannelLists(_in_ UBYTE num_of_channel_lists);

static void DeleteFavChannelList(void);

static void DumpData(UBYTE* file_data, ULONG file_size);

static STATUS GetPsuedoChannelNumber(_in_ UBYTE ts_index, _in_ UBYTE service_index,
    _out_ USHORT *pseudo_ch);

static STATUS SetPreferenceLanguageInCore(LANG_TYPE langType, LANG_PREF pref, ISO639* lang);

static void DumpData(UBYTE* file_data, ULONG file_size)
{
#ifdef EPGE_DEBUG_NVRAM
    ULONG count = 0;

    for (count = 0; count < file_size; count++)
    {
        if (count%16 == 0)
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"\n",""));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"%02x ", file_data[count],""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"","\n"));
#endif /* EPGE_DEBUG_NVRAM */

    return;
}

static void ChangeEndianShort(_in_out_ USHORT *data)
{
    USHORT tmp32_long = 0;

    if (data != NULL)
    {
        tmp32_long = *data;
        ((char *)data)[1] = ((char *)&tmp32_long)[0];
        ((char *)data)[0] = ((char *)&tmp32_long)[1];
    }

    return;
}

static STATUS GetFileData(_in_ UBYTE *fl_name, _in_out_ UBYTE **fl_data,
    _out_ ULONG *fl_size)
{
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;
    UBYTE *file_data = NULL;
    ULONG file_id = 0;
    ULONG file_size = 0;

    ffs_status = FFSINFGetFile(fl_name, O_RDONLY, file_size, FALSE, &file_id);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFileData: FFSINFGetFile()"," fl_name: [%s] ffs_status: [%u]",
        fl_name, ffs_status));
    if (FFS_ERR_OK == ffs_status)
    {
        ffs_status = FFSINFGetSize(file_id, &file_size);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFileData: FFSINFGetSize()"," returned ffs_status: [%u]"
            " file_size: [%u]", ffs_status, file_size));
        if (FFS_ERR_OK == ffs_status)
        {
            file_data = (UBYTE *)APIMalloc(file_size);

            if (file_data != NULL)
            {
                ffs_status = FFSINFRead(file_id, 0, file_data, &file_size);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFileData: FFSINFRead()"," returned ffs_status: [%u]"
                    " data read: [%u]", ffs_status, file_size));
                if (FFS_ERR_OK == ffs_status)
                {
                    /* Memory will be freed by the caller in case data is read
                       successfully. */
                    *fl_data = file_data;
                    *fl_size = file_size;

                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Dumping %s File data:", fl_name,""));
                    DumpData(file_data, file_size);
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetFileData FFSINFRead()","Failed"));

                    /* Free the memory associated as read failed. */
                    API_MEM_FREE(&file_data);
                }
            }
            else
            {
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"GetFileData: Malloc failed for size [%u]",file_size));
            }
        }

        /* Close the file. */
        FFSINFClose(file_id);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetFileData: FFSINFGetFile()", \
            "Failed with status: [%u]",ffs_status));
    }

    return ((FFS_ERR_OK == ffs_status) ? OK : ERROR);
}

static void GetEPGLanguage(_in_out_ ISO639 *box_lang)
{
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;
    STORAGE_DEF_BOX_LANG storage_box_lang = {0};

    storage_box_lang.status = CLIENT_getDefaultBoxLang (&storage_box_lang.box_lang);
    status = GetFileData((UBYTE *)EPG_LANGUAGE_FILE_NAME, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the 1st 3 bytes and copy it into general settings. */
        memcpy(box_lang->lang, file_data, LANG_CODE_STR_LEN);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetEPGLanguage:"," BoxLang: [%c%c%c]", box_lang->lang[0],
            box_lang->lang[1], box_lang->lang[2]));

        /* GET support only "eng" and "nor" languages. Hence if any other
           language code being set by PACE, take the client default values. */
        if ((strncmp((const char *)box_lang->lang, "eng", 3) != 0) &&
            (strncmp((const char *)box_lang->lang, "nor", 3) != 0))
        {
        	if (storage_box_lang->status == OK)
			{ 
				box_lang = &(storage_box_lang->box_lang) ;
        	} 		
        }

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetEPGLanguage GetFileData()","Failed. Updating default value")); 
		if (storage_box_lang->status == OK)
		{ 
			box_lang = &(storage_box_lang->box_lang) ;
		}
    }

    return;
}

static STATUS GetAudioSubTitlePref(_out_ ISO639 *audio_lang, _out_ ISO639 *subtitle_lang)
{
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;

    status = GetFileData((UBYTE *)AUDIO_SUBTITLE_LANGUAGE_FILE_NAME, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the 1st 3 bytes and copy it into general settings. */
        memcpy(audio_lang->lang, file_data + AUDIO_LANGUAGE_OFFSET, LANG_CODE_STR_LEN);
        memcpy(subtitle_lang->lang, file_data + SUBTITLE_LANGUAGE_OFFSET, LANG_CODE_STR_LEN);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetAudioSubTitlePref:"," audio_lang->lang: [%c%c%c]", audio_lang->lang[0],
            audio_lang->lang[1], audio_lang->lang[2]));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetAudioSubTitlePref:"," subtitle_lang->lang: [%c%c%c]", subtitle_lang->lang[0],
            subtitle_lang->lang[1], subtitle_lang->lang[2]));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetAudioSubTitlePref GetFileData() Failed.",""));
        status = ERROR;
    }

    return status;
}

static void GetRegionId(_out_ USHORT *region_id)
{
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;

    status = GetFileData((UBYTE *)REGION_ID_FILE_NAME, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the 1st bytes and copy it into out pointer. */
        *region_id = file_data[0];
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetRegionId:"," region_id: [%d]", *region_id));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetRegionId GetFileData()"," Failed. Updating default values.")); 
        *region_id = CLIENT_DefaultRegionId();
    }

    return;
}

static void GetDisplayFormat(_out_ UBYTE *display_format)
{
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;

    status = GetFileData((UBYTE *)DISPLAY_FORMAT_FILE_NAME, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the 1st bytes and copy it into out pointer. */
        *display_format = file_data[0];
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetDisplayFormat"," display_format: [%d]", *display_format));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetDisplayFormat GetFileData()","Failed"));
    }

    return;
}

static void GetNumberOfChannelLists(_out_ UBYTE *num_of_channel_lists)
{
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;

    status = GetFileData((UBYTE *)CHANNEL_LIST_ROOT_FILE_NAME, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        *num_of_channel_lists = file_data[NUM_OF_CHANNEL_LISTS_OFFSET];
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetNumberOfChannelLists:"," num_of_channel_lists: [%d]",
            *num_of_channel_lists));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetNumberOfChannelLists GetFileData()","Failed"));
    }

    return;
}

static STATUS GetPsuedoChannelNumber(_in_ UBYTE ts_index, _in_ UBYTE service_index,
    _out_ USHORT *pseudo_ch)
{
    UBYTE *file_data = NULL;
    UBYTE *temp_data = NULL;
    UBYTE file_name[MAX_SETTING_FILE_NAME_SIZE] = {0};
    ULONG file_size = 0;
    USHORT service_entity_id = 0;
    USHORT ts_file_entity_id = 0x0064;
    STATUS status = ERROR;

    /* Read the transport stream index file. */
    snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
        FAVOURITE_FILE_NAME_PREFIX, (ts_file_entity_id + ts_index),
        FILE_NAME_SUFFIX);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetPsuedoChannelNumber:"," TS Index FileName: [%s]", file_name));

    status = GetFileData(file_name, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the corresponding service entity id for the supplied service index. */
        temp_data = file_data;

        temp_data += (SERVICE_ENTITY_ID_INDEX_START + (service_index * sizeof(USHORT)));

        memcpy((UBYTE *)&service_entity_id, temp_data, sizeof(USHORT));
        ChangeEndianShort(&service_entity_id);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetPsuedoChannelNumber"," service_entity_id: [%u]", service_entity_id));

        /* Free the TS index file data as it is not requried any more. */
        API_MEM_FREE(&file_data);
        memset(file_name, 0, MAX_SETTING_FILE_NAME_SIZE);

        /* Construct the service entity filename and read the file data. Pseudo
           channel number can be read from this file only */
        snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
            FAVOURITE_FILE_NAME_PREFIX, service_entity_id,
            FILE_NAME_SUFFIX);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetPsuedoChannelNumber "," Service Entity ID FileName: [%s]",
            file_name,""));

        status = GetFileData(file_name, &file_data, &file_size);
        if ((OK == status) && (file_size > 0) && (file_data != NULL))
        {
            temp_data = file_data + PSEUDO_CHANNEL_NUMBER_OFFSET;
            memcpy((UBYTE *)pseudo_ch, temp_data, sizeof(USHORT));

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetPsuedoChannelNumber"," pseudo_ch: [%u]", *pseudo_ch));
            API_MEM_FREE(&file_data);
        }
    }

    return status;
}

static void GetFavouriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_list)
{
    UBYTE *file_data = NULL;
    UBYTE *temp_data = NULL;
    UBYTE file_name[MAX_SETTING_FILE_NAME_SIZE] = {0};
    ULONG file_size = 0;
    USHORT start_entity = 0;
    USHORT list_file_number = 0x0037;
    USHORT num_of_channels = 0;
    USHORT count = 0;
    ULONG offset = 0;
    STATUS status = ERROR;
    UBYTE ts_index = 0;
    UBYTE service_index = 0;

    /* Construct the favourite channel list header filename. */
    snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
        FAVOURITE_FILE_NAME_PREFIX, list_file_number, FILE_NAME_SUFFIX);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFavouriteList "," Channel List Header FileName: [%s]", file_name));

    status = GetFileData(file_name, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        memcpy((UBYTE *)&num_of_channels, file_data + NUM_OF_CHANNELS_OFFSET,
            sizeof(USHORT));
        ChangeEndianShort(&num_of_channels);

        memcpy((UBYTE *)&start_entity, file_data + START_ENTITY_OFFSET,
            sizeof(USHORT));
        ChangeEndianShort(&start_entity);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFavouriteList "," num_of_channels: [%u]", num_of_channels));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFavouriteList "," start_entity: [%u]", start_entity));

        /* Free the file data as it is not needed anymore. */
        API_MEM_FREE(&file_data);
        memset(file_name, 0, MAX_SETTING_FILE_NAME_SIZE);
        file_size = 0;

        if (num_of_channels > 0)
        {
            /* Construct the favourite channel list filename. */
            snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
                FAVOURITE_FILE_NAME_PREFIX, start_entity, FILE_NAME_SUFFIX);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFavouriteList: FavFileName: [%s]", file_name));

            status = GetFileData(file_name, &file_data, &file_size);
            temp_data = file_data;

            if ((OK == status) && (file_size > 0) && (temp_data != NULL))
            {
                /* Map those many channels. */
                count = 0;
                offset = 0;
                while((count < num_of_channels) &&
                      (count < EPGE_NV_MAX_FAV_SERVICES) &&
                      (offset < file_size))
                {
                    /* Get the Transport Stream Index and Service Index for each channel. */
                    ts_index = temp_data[offset++];
                    service_index = temp_data[offset++];
                    offset += 2;

                    GetPsuedoChannelNumber(ts_index, service_index, &fav_list[count].pseudo_ch);
                    fav_list[count].user_id = ALL_USER_ID;

                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFavouriteList"," pseudo_ch: [%u]",
                        fav_list[count].pseudo_ch));

                    count++;
                }

                API_MEM_FREE(&file_data);
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetFavouriteList GetFileData()" ,"Failed"));
    }

    return;
}

static void GetAudioControlSettings(_out_ ULONG *audio_delay,
    _out_ ULONG *audio_output_pref)
{
    STATUS status = ERROR;
    UBYTE *file_data = NULL;
    ULONG file_size = 0;

    status = GetFileData((UBYTE *)AUDIO_CONTROL_SETTINGS_FILE_NAME, &file_data,
        &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        memcpy((UBYTE *)audio_delay,
            file_data + AUDIO_DELAY_OFFSET, sizeof(ULONG));

        memcpy((UBYTE *)audio_output_pref,
            file_data + AUDIO_OUTPUT_SELECTOR_OFFSET, sizeof(ULONG));

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetAudioControlSettings "," audio_delay: [%u] "
            "audio_output_pref: [%u]",
            *audio_delay, *audio_output_pref));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetAudioControlSettings ReadDataFromFFS: Failed"," "));
        status = ERROR;
    }

    return;
}

static void GetVideoResolution(_out_ ULONG *video_resolution)
{
    STATUS status = ERROR;
    UBYTE *file_data = NULL;
    ULONG file_size = 0;

    status = GetFileData((UBYTE *)VIDEO_RESOLUTION_FILE_NAME, &file_data,
        &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        memcpy((UBYTE *)video_resolution,
            file_data + VIDEO_RESOLUTION_OFFSET, sizeof(ULONG));

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetVideoResolution "," video_resolution: [%u] ",
            *video_resolution));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetVideoResolution ReadDataFromFFS","Failed"));
    }

    return;
}

static void MapPACEDisplayFormatToNDSDisplayFormat(ULONG pace_format,
    _out_ UBYTE *display_format)
{
    switch (pace_format)
    {
        case ASPECT_RATIO_CONVERSION_FORMAT_PILLAR_BOX:
            *display_format = STORAGE_DISPLAY_MODE_PILLARBOX;
            break;
        case ASPECT_RATIO_CONVERSION_FORMAT_STRETCHED:
            *display_format = STORAGE_DISPLAY_MODE_HORIZ_COMPRESSION;
            break;
        case ASPECT_RATIO_CONVERSION_FORMAT_ZOOMED:
        default:
            break;
    }

    return;
}

static void MapPACEResolutionToNDSResolution(_in_ ULONG pace_format,
    _out_ UBYTE *video_output_mode)
{
    switch (pace_format)
    {
        case VIDEO_RESOLUTION_576i_50hz:
            *video_output_mode = (UBYTE)
                RF_50HZ | (DR_720X576I << BIT_TO_SHIFT);
            break;
        case VIDEO_RESOLUTION_576p_50hz:
            *video_output_mode = (UBYTE)
                RF_50HZ | (DR_720X576P << BIT_TO_SHIFT);
            break;
        case VIDEO_RESOLUTION_720p_50hz:
            *video_output_mode = (UBYTE)
                RF_50HZ | (DR_1280X720P << BIT_TO_SHIFT);
            break;
        case VIDEO_RESOLUTION_1080i_50hz:
            *video_output_mode = (UBYTE)
                RF_50HZ | (DR_1920X1080I << BIT_TO_SHIFT);
            break;
        case VIDEO_RESOLUTION_NONE:
        /* Below settings are only supported by PACE and not by NDS. */
        case VIDEO_RESOLUTION_480i_50hz:
        case VIDEO_RESOLUTION_480p_50hz:
        case VIDEO_RESOLUTION_1080p_50hz:
        case VIDEO_RESOLUTION_1080p_30hz:
        default:
            *video_output_mode = CLIENT_GetDefaultVideoMode();
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapPACEResolutionToNDSResolution"," VIDEO_RESOLUTION_NONE"));
            break;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapPACEResolutionToNDSResolution "," video_output_mode: [%x]", *video_output_mode));

    return;
}

static USHORT GetItemSize(_in_ USHORT item_tag)
{
    STATUS status = ERROR;
    USHORT item_size = 0;
    TABLE_HEADER_T item_header = {0};

    status = NVRAM_CreateHeaderByItemID(item_tag, &item_header);
    if (OK == status)
    {
        item_size = item_header.hsize +
            (item_header.dsize * item_header.no_of_rec);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetItemSize:"," total size returned: [%u] for item_tag: [%u]",
        item_size, item_tag));

    return item_size;
}

static USHORT GetRequiredNvramSize(void)
{
    USHORT total_size = 0;

    total_size += GetItemSize(E_NV_HEADER_INFO);
    total_size += GetItemSize(E_NV_GENERAL_SETTINGS);
    total_size += GetItemSize(E_NV_FAVORITE_CHANNEL);
    total_size += GetItemSize(E_NV_AUDIO_CONTROL);
    total_size += GetItemSize(E_NV_DOLBY_DIGITAL_SETTINGS);
    total_size += GetItemSize(E_NV_HD_SETTINGS);
    total_size += GetItemSize(E_NV_ENTRY_POINT);

    return total_size;
}

static STATUS MapHeaderInfoSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    NVRAM_HEADER_INFO header_info = {0};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_HEADER_INFO);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_HEADER_INFO, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        /* Mark as setup done and update with invalid format and update
           versions. */
        header_info.setup_done = TRUE;
        header_info.reset_version = 0;
        header_info.format_version = ILLEGAL_FORMAT_VERSION;
        header_info.update_version = ILLEGAL_UPDATE_VERSION;
        memcpy(header_info.sw_version, INVALID_SW_VERSION, 2);
        memcpy(header_info.prev_sw_version, INVALID_SW_VERSION, 2);

        NvUtil_NVRAMHeaderInfoToBuffer(item_data + nv_offset, &header_info);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHeaderInfoSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapGeneralSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    NVRAM_GENERAL_SETTINGS client_general_settings = {0};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    ISO639 audio_pref = {{0,},};
    ISO639 subtitle_pref = {{0,},};
    UBYTE pace_display_format = 0;
    UBYTE display_format = 0;

    item_size = GetItemSize(E_NV_GENERAL_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_GENERAL_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        GetNvramGenSettings (&client_general_settings);
        GetEPGLanguage(&client_general_settings.box_language);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapGeneralSettings"," box_language: [%c%c%c]",
            client_general_settings.box_language.lang[0], client_general_settings.box_language.lang[1],
            client_general_settings.box_language.lang[2]));
        GetRegionId((USHORT *)&client_general_settings.region_id);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapGeneralSettings"," region_id: [%u]",
            client_general_settings.region_id));
		
/* Read from FFS. */
        GetDisplayFormat(&pace_display_format);
        display_format = CLIENT_GetDefaultVideoDisplayMode();
        MapPACEDisplayFormatToNDSDisplayFormat(pace_display_format,
            &display_format);

        client_general_settings.display_type = 0;
        client_general_settings.display_type |= (display_format & DISPLAY_FORMAT_MASK);
        client_general_settings.display_type |= (TV_16_9 & 0x03) << ASPECT_RATIO_SHIFT;

        NvUtil_GeneralSettingsToBuffer(item_data + nv_offset, &client_general_settings);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Load all the default values as per client requirement in Core NVRAM */
        NvReset_GeneralSettingsInCore(E_NV_ALL_FIELD_MASK);

        /* Update the Audio Pref and SubTitle Pref with CORE NVRAM. */
        if (OK == GetAudioSubTitlePref(&audio_pref, &subtitle_pref))
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapGeneralSettings "," audio_pref: [%c%c%c] subtitle_pref: [%c%c%c]",
                audio_pref.lang[0], audio_pref.lang[1], audio_pref.lang[2],
                subtitle_pref.lang[0], subtitle_pref.lang[1], subtitle_pref.lang[2]));
            SetPreferenceLanguageInCore(LANG_TYPE_AUDIO, PREF1_LANG, &audio_pref);
            SetPreferenceLanguageInCore(LANG_TYPE_SUBTITLE, PREF1_LANG, &subtitle_pref);
        }
        else
        {
            /* No need to set with CORE the default values. It is already done
               previously by calling NvReset_GeneralSettingsInCore(). */
        }

        APISetDisplayType(TV_16_9);

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapGeneralSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapFavouriteSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    NVRAM_FAVORITE_CHANNEL fav_channel[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    USHORT count = 0;
    UBYTE num_of_channel_lists = 0;

    item_size = GetItemSize(E_NV_FAVORITE_CHANNEL);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_FAVORITE_CHANNEL, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        for (count = 0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
        {
            fav_channel[count].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            fav_channel[count].user_id = ILLEGAL_USER_ID;
        }

        GetNumberOfChannelLists(&num_of_channel_lists);
        if (num_of_channel_lists > MAX_NON_FAV_LISTS)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapFavouriteSettings "," Favourites are present."));
            /* As favourite lists are available, just map the favourites from the
               1st Favourite list, ignore other favourite lists. */
            GetFavouriteList(fav_channel);
        }

        NvUtil_FavoriteToBuffer(item_data + nv_offset, fav_channel,
            EPGE_NV_MAX_FAV_SERVICES);

        for (count = 0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
        {
            /* update the checksum */
            SET_INUSE(item_data + nv_offset, 1);
            SET_CHECKSUM(item_data + nv_offset,
                CheckSum(item_data + nv_offset, table_header.dsize));
            nv_offset += table_header.dsize;
        }

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapFavouriteSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static void ResetEntryPoint(_in_ NVRAM_ENTRY_POINT *entry_point_list)
{
    STATUS status = ERROR;
    NVRAM_ENTRY_POINT nv_def_entry_point = {0};
    USHORT nvram_index =   0;
    UBYTE *entry_point_name = NULL;
    USHORT entry_point_type = CLIENT_EntryPointType();

    if (entry_point_list != NULL)
    {
        for (nvram_index = 0; nvram_index < EPGE_NV_MAX_ENTRY_POINTS; nvram_index++)
        {
            nv_def_entry_point.tuning_data.tag = entry_point_type;
            status  = CLIENT_getDefaultTuningData (nvram_index, &nv_def_entry_point.tuning_data);
            /* get default entry point at index */
            if (status == OK)
            {
                /* default descriptor name at index */
                entry_point_name = (UBYTE*) CLIENT_DefaultEntryPointName (nvram_index);
                if (entry_point_name != NULL)
                {
                    memcpy(nv_def_entry_point.satellite_name,
                    entry_point_name,
                    EPGE_NV_MAX_SATELLITE_NAME);
                }
                nv_def_entry_point._inuse_and_checksum = 0;
            }
        }
        memcpy((void*)entry_point_list, (void*)nv_def_entry_point,
       (sizeof(NVRAM_ENTRY_POINT)*EPGE_NV_MAX_ENTRY_POINTS));
        status = OK;
    }	

}

static void SetAudioControl(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device_type,
    _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control)
{
    STATUS status = ERROR ;

    status = NvUtil_SetAudioOutputDelay(audio_device_type,
        nvram_audio_control->audio_delay);
    if (status != OK)
    {
        nvram_audio_control->audio_delay = 0;
    }

    nvram_audio_control->audio_delay =
        nvram_audio_control->audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;

    return;
}

static void SetAudioOutputPref(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device_type,
    _in_ NVRAM_DOLBY_DIGITAL_SETTINGS *nvram_dd_setting, _in_ UBYTE audio_output_pref)
{
    STATUS status = ERROR ;
    DIGITAL_AUDIO_OUTPUT_FORMAT audio_device_support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    UBYTE audio_output_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
    BOOLEAN is_dolby_decoder_present = FALSE;
    OPMODE_SUPPORT op_mode_switching = OPMODE_SWITCHABLE_NONE;

    switch (audio_output_pref)
    {
        case AUDIO_OUTPUT_SELECTOR_STEREO:
            audio_output_preference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
            break;
        case AUDIO_OUTPUT_SELECTOR_MULTI_CHANNEL:
        default:
            audio_output_preference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
            break;
    }

    status = NvUtil_GetDolbyDecoderSupport(audio_device_type, &is_dolby_decoder_present,
        &audio_device_support, &op_mode_switching);

    if (status == OK)
    {
        if (!is_dolby_decoder_present && audio_device_support == DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
            nvram_dd_setting->dolbyDigitalEnableStatus = DD_NEVER;
        }
        else
        {
            nvram_dd_setting->dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();
            nvram_dd_setting->dolbyDigitalEnableStatus = CLIENT_GetDefaultDolbydigitalEnableStatus();
            nvram_dd_setting->audioOutputPreference = audio_output_preference;

            if (!is_dolby_decoder_present || op_mode_switching == OPMODE_SWITCHABLE_NONE)
            {
                nvram_dd_setting->dolbyDigitalOperationalMode = OPMODE_SWITCHABLE_NONE;
            }

            status |=
                APISetDolbyDigitalOperationalMode(
                    (DOLBYDIGITAL_OPMODE)nvram_dd_setting->dolbyDigitalOperationalMode);
        }

        if (audio_device_support != DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
             status |= NvUtil_SetAudioOutputPreference(audio_device_type,
                nvram_dd_setting->audioOutputPreference);
        }

        status |=
            APISetDolbyDigitalEnableStatus(
                (DOLBYDIGITAL_STATUS)nvram_dd_setting->dolbyDigitalEnableStatus);
    }

    return;
}

static STATUS MapAudioControlSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset,
    _in_ ULONG audio_delay)
{
    NVRAM_AUDIO_CONTROL nv_audio_control = {0};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    USHORT count = 0;

    item_size = GetItemSize(E_NV_AUDIO_CONTROL);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_AUDIO_CONTROL, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        /* As NDS support max audio delay value as 200, hence restrict it to that
           value. */
        audio_delay = (UBYTE)
            ((audio_delay > MAX_AUDIO_DELAY) ? MAX_AUDIO_DELAY : audio_delay);

        /* Round off audio delay to multiples of 20, as NDS support audio delay
           in multiple of 20. */
        nv_audio_control.audio_delay = (UBYTE)
            ((audio_delay%AUDIO_DELAY_STEP_SIZE == 0) ? audio_delay : ((audio_delay/AUDIO_DELAY_STEP_SIZE)*AUDIO_DELAY_STEP_SIZE));

        for (count = 0; count < table_header.no_of_rec; count++)
        {
            /* Set the audio control with both devices. */
            /* count == 0 ==> STORAGE_DIGITAL_AUDIO_DEVICE_IEC958 */
            /* count == 1 ==> STORAGE_DIGITAL_AUDIO_DEVICE_HDMI */
            SetAudioControl(count, &nv_audio_control);

            NvUtil_AudioControlToBuffer(item_data + nv_offset,
                &nv_audio_control);

            /* update the checksum */
            SET_INUSE(item_data + nv_offset, 1);
            SET_CHECKSUM(item_data + nv_offset,
                CheckSum(item_data + nv_offset, table_header.dsize));

            nv_offset += table_header.dsize;
        }

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapAudioControlSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapDolbySettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset,
    _in_ ULONG audio_output_mode)
{
    NVRAM_DOLBY_DIGITAL_SETTINGS nv_dd_setting = {0};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    USHORT count = 0;

    item_size = GetItemSize(E_NV_DOLBY_DIGITAL_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_DOLBY_DIGITAL_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        for (count = 0; count < table_header.no_of_rec; count++)
        {
            /* Set the dobly settings with both devices. */
            /* count == 0 ==> STORAGE_DIGITAL_AUDIO_DEVICE_IEC958 */
            /* count == 1 ==> STORAGE_DIGITAL_AUDIO_DEVICE_HDMI */
            SetAudioOutputPref(count, &nv_dd_setting, audio_output_mode);

            NvUtil_DolbyDigitalSettingsToBuffer(item_data + nv_offset,
                &nv_dd_setting);

            /* update the checksum */
            SET_INUSE(item_data + nv_offset, 1);
            SET_CHECKSUM(item_data + nv_offset,
                CheckSum(item_data + nv_offset, table_header.dsize));

            nv_offset += table_header.dsize;
        }

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapDolbySettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapAudioControlAndDolbySettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    STATUS status = ERROR;
    ULONG audio_delay = 0;
    ULONG audio_output_pref = 0;

    GetAudioControlSettings(&audio_delay, &audio_output_pref);

    status = MapAudioControlSettings(nv_data, offset, audio_delay);
    status |= MapDolbySettings(nv_data, offset, audio_output_pref);

    return status;
}

static STATUS MapHDSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    NVRAM_HD_SETTINGS nv_hd_settings = {0};
    NVRAM_HD_SETTINGS nv_def_hd_settings = {0};
    PERSISTENT_HD_CONTROL persistent_hd_control = {0};
    PERSISTENT_HD_PORT persistent_hd_port = {{0}} ;
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    ULONG video_resolution = 0;
    UBYTE pace_display_format = 0;

    item_size = GetItemSize(E_NV_HD_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_HD_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        GetVideoResolution(&video_resolution);
        STORAGECONFIG_GetHDSettings(&nv_def_hd_settings);
        MapPACEResolutionToNDSResolution(video_resolution,
            &nv_hd_settings.active_video_mode);
        nv_hd_settings.aspect_ratio = TV_16_9;
        nv_hd_settings.display_format = nv_def_hd_settings->display_format;

        /* Read from FFS. */
        GetDisplayFormat(&pace_display_format);
        MapPACEDisplayFormatToNDSDisplayFormat(pace_display_format,
            &nv_hd_settings.display_format);

        /* Reset other properties. */
        nv_hd_settings.screen_vertical_offset = nv_def_hd_settings->screen_vertical_offset;
        nv_hd_settings.screen_horizontal_offset = nv_def_hd_settings->screen_horizontal_offset;
        nv_hd_settings.port_type = nv_def_hd_settings->port_type;

        persistent_hd_control.screen_horizontal_offset =
            nv_hd_settings.screen_horizontal_offset;
        persistent_hd_control.screen_vertical_offset =
            nv_hd_settings.screen_vertical_offset;
        persistent_hd_port.display_format = nv_hd_settings.display_format;
        persistent_hd_port.aspect_ratio = nv_hd_settings.aspect_ratio;
        persistent_hd_port.port_type = nv_hd_settings.port_type;
        persistent_hd_port.active_video_mode = nv_hd_settings.active_video_mode;

        /* Initialize core with the client default HD values */
        HIDEF_SetHDControlPropertiesWithCore(&persistent_hd_control);
        STORAGE_SetHDValuesToCore(&persistent_hd_port);
        ENGAPIHIDEFSetAspectRatioDisplayFormat(nv_hd_settings.aspect_ratio,
            nv_hd_settings.display_format);

        NvUtil_HDSettingsToBuffer(item_data + nv_offset, &nv_hd_settings);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHDSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapEntryPointSettings(_in_out_ BYTE *nv_data, _in_out_ USHORT* offset)
{
    NVRAM_ENTRY_POINT nv_entry_point[EPGE_NV_MAX_ENTRY_POINTS] = {{0,},};
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_ENTRY_POINT);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_ENTRY_POINT, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        ResetEntryPoint(&nv_entry_point[0]);

        temp_data = item_data + nv_offset;
        for (count = 0; count < EPGE_NV_MAX_ENTRY_POINTS; count++)
        {
            NvUtil_EntryPointToBuffer(temp_data + temp_offset, &nv_entry_point[count]);

            /* update the checksum */
            SET_INUSE(temp_data + temp_offset, 1);
            SET_CHECKSUM(temp_data + temp_offset,
                CheckSum(temp_data + temp_offset, table_header.dsize));

            temp_offset += table_header.dsize;
        }

        memcpy(nv_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapEntryPointSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS UpdateNvram(_in_ BYTE *nv_data, _in_ USHORT nv_size,
    _in_out_ USHORT *old_nvram_size)
{

    STATUS status = ERROR;

    status = APIRequestNVRAM(EPG_AREA_NVRAM, nv_size);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIRequestNVRAM ","status [%u] nv_size [%u]",
        status, nv_size));

    if (OK == status)
    {
        /*Update the Nvram with latest data */
        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)nv_size,
           (void *)nv_data);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIWriteNVRAM ","status [%u] ", status));

        *old_nvram_size = nv_size;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIWriteNVRAM ","status [%u] ", status));
    return status;
}

static STATUS DeleteTSFile(_in_ UBYTE ts_index, _in_ UBYTE service_index)
{
    UBYTE *file_data = NULL;
    UBYTE *temp_data = NULL;
    UBYTE file_name[MAX_SETTING_FILE_NAME_SIZE] = {0};
    ULONG file_size = 0;
    USHORT service_entity_id = 0;
    USHORT ts_file_entity_id = 0x0064;
    STATUS status = ERROR;

    /* Read the transport stream index file. */
    snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
        FAVOURITE_FILE_NAME_PREFIX, (ts_file_entity_id + ts_index),
        FILE_NAME_SUFFIX);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteTSFile:"," TS Index FileName: [%s]", file_name));

    status = GetFileData(file_name, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        /* Read the corresponding service entity id for the supplied service index. */
        temp_data = file_data;

        temp_data += (SERVICE_ENTITY_ID_INDEX_START + (service_index * sizeof(USHORT)));
        memcpy((UBYTE *)&service_entity_id, temp_data, sizeof(USHORT));

        ChangeEndianShort(&service_entity_id);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteTSFile","service_entity_id: [%u]", service_entity_id));

        API_MEM_FREE(&file_data);

        /* Remove the file from FFS. */
        FFSINFDelete(file_name);

        memset(file_name, 0, MAX_SETTING_FILE_NAME_SIZE);

        /* Construct the service filename and read the file data. Pseudo channel
           number can be read from this file only */
        snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
            FAVOURITE_FILE_NAME_PREFIX, service_entity_id,
            FILE_NAME_SUFFIX);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteTSFile"," Service FileName: [%s]", file_name));

        /* Remove the file from FFS. */
        FFSINFDelete(file_name);
    }

    return status;
}

static void DeleteChannels(_in_ USHORT num_channels, _in_ USHORT start_entity)
{
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;
    UBYTE file_name[MAX_SETTING_FILE_NAME_SIZE] = {0,};
    STATUS status = ERROR;
    UBYTE *fl_data = NULL;
    UBYTE *temp_data = NULL;
    ULONG fl_size = 0;
    USHORT count = 0;
    ULONG offset = 0;
    UBYTE ts_index = 0;
    UBYTE service_index = 0;

    snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
        FAVOURITE_FILE_NAME_PREFIX, start_entity, FILE_NAME_SUFFIX);

    status = GetFileData(file_name, &fl_data, &fl_size);

    if ((OK == status) && (fl_size > 0) && (fl_data != NULL))
    {
        temp_data = fl_data;
        /* Map those many channels. */
        count = 0;
        offset = 0;
        while((count < num_channels) &&
              (offset < fl_size))
        {
            /* Get the Transport Stream Index and Service Index for each channel. */
            ts_index = temp_data[offset++];
            service_index = temp_data[offset++];
            offset += 2;

            DeleteTSFile(ts_index, service_index);

            count++;
        }

        API_MEM_FREE(&fl_data);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteChannels"," FileName: [%s]", file_name));

    ffs_status = FFSINFDelete(file_name);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteChannels"," FFSINFDelete %u", ffs_status));

    return;
}

static void GetChannelInfo(_in_ UBYTE *file_name, _out_ USHORT *start_entity,
    _out_ USHORT *num_channels)
{
    STATUS status = ERROR;
    UBYTE *file_data = NULL;
    ULONG file_size = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetChannelInfo"," FileName: [%s]", file_name));
    status = GetFileData(file_name, &file_data, &file_size);
    if ((OK == status) && (file_size > 0) && (file_data != NULL))
    {
        memcpy((UBYTE *)num_channels, file_data + NUM_OF_CHANNELS_OFFSET,
            sizeof(USHORT));
        ChangeEndianShort(num_channels);

        memcpy((UBYTE *)start_entity, file_data + START_ENTITY_OFFSET,
            sizeof(USHORT));
        ChangeEndianShort(start_entity);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetChannelInfo "," num_of_channels: [%u]", *num_channels));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetChannelInfo "," start_entity: [%u]", *start_entity));

        API_MEM_FREE(&file_data);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetChannelInfo ReadDataFromFFS", "Failed"));
    }

    return;
}

static void DeleteChannelLists(_in_ UBYTE num_of_channel_lists)
{
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;
    UBYTE file_name[MAX_SETTING_FILE_NAME_SIZE] = {0};
    USHORT file_number = 0x0032;
    USHORT count = 0;
    USHORT num_services = 0;
    USHORT file_start_entity = 0;

    while (count < num_of_channel_lists)
    {
        /* Construct the channel list filename. */
        snprintf((char *)file_name, MAX_SETTING_FILE_NAME_SIZE, "%s%04x%s",
            FAVOURITE_FILE_NAME_PREFIX, (USHORT)(file_number + count), FILE_NAME_SUFFIX);

        GetChannelInfo(file_name, &file_start_entity, &num_services);
        DeleteChannels(num_services, file_start_entity);

        ffs_status = FFSINFDelete(file_name);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteChannelLists"," FFSINFDelete %u", ffs_status));

        /* Increment the file number and construct the file name again. */
        count++;
        num_services = 0;
        file_start_entity = 0;
    }

    return;
}

static void DeleteFavChannelList(void)
{
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;
    UBYTE num_of_channel_lists = 0;

    GetNumberOfChannelLists(&num_of_channel_lists);
    DeleteChannelLists(num_of_channel_lists);

    /* Delete the root channel list file. */
    ffs_status = FFSINFDelete((UBYTE *)CHANNEL_LIST_ROOT_FILE_NAME);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DeleteFavChannelList"," FFSINFDelete %u", ffs_status));

    return;
}

static void FinalizeMapper(void)
{
    FFS_ERROR ffs_status = FFS_ERR_OK;

    /* Delete all the files from flash. */
    ffs_status = FFSINFDelete((UBYTE*)EPG_LANGUAGE_FILE_NAME);
    ffs_status |= FFSINFDelete((UBYTE*)REGION_ID_FILE_NAME);
    ffs_status |= FFSINFDelete((UBYTE*)AUDIO_SUBTITLE_LANGUAGE_FILE_NAME);
    DeleteFavChannelList();
    ffs_status |= FFSINFDelete((UBYTE*)AUDIO_CONTROL_SETTINGS_FILE_NAME);
    ffs_status |= FFSINFDelete((UBYTE*)VIDEO_RESOLUTION_FILE_NAME);
    ffs_status |= FFSINFDelete((UBYTE*)DISPLAY_FORMAT_FILE_NAME);
    ffs_status = FFSINFDelete((UBYTE*)SETUP_DONE_FILE_NAME);

    return;
}

static STATUS SetPreferenceLanguageInCore(LANG_TYPE langType, LANG_PREF pref, ISO639* lang)
{
    STATUS status = ERROR;
    SUBTITLE_INFO subt_info = {0};

    if ((pref >= PREF1_LANG) && (pref <= PREF3_LANG) && (lang != NULL))
    {
        switch (langType)
        {
        case LANG_TYPE_AUDIO:
            status = APISetAudioPreferenceLanguage(pref, lang);
            break;

        case LANG_TYPE_SUBTITLE:
            status = APISetSubtitlePreferenceLanguageEx(pref, lang,
                        XCONNECTION_INVALID, &subt_info);
            break;

        default:
            EPGE_ERROR_DBG((" Invalid Language Type"));
            break;
        }
    }

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetPreferenceLanguageInCore",
	 	"status = %d", status));
    
	return status;
}

/*******************************************************************************
 *  Function Name : CUSTOMMAP_DoMapping
 * Description :   This function do the project specific mapper based on mapping
 *                 criteria defined by CUSTOMMAP_IsMappingRequired(). If TRUE,
 *                 this method will be called at the time of bootup from NVRAM_Init().
 *                 There could be cases where this function will be called.
 *                 They are described below:
 *                 1. NON-NDS m/w to NDS m/w migration (Both Flash and NVRAM based).
 *                 2. CEPG to TLV NVRAM migration.
 *
 *                 In both the scenarios this method will be called from NVRAM_Init()
 *                 during the boot up.
 *
 *                 This function is implemented differently for different projects
 *                 based on the above criteria.
 *
 *                 Only the required mapper structures need to be updated to NVRAM
 *                 in this function, rest other will be added by NormalBootup()
 *                 function.
 *
 *  Parameters    : _in_out_ USHORT *old_nvram_size - old nvram size which will be
 *                                                    updated after mapping.
 *
 *  Returns       : Return Ok on successful mapping else ERROR.
 *******************************************************************************/
STATUS CUSTOMMAP_DoMapping(_in_out_ USHORT *old_nvram_size)
{
    STATUS status = ERROR;
    ULONG req_nvram_size = 0;
    BYTE* map_data = NULL;
    USHORT nv_offset = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping","Entry"));

    if (old_nvram_size == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping:","Invalid params passed"));
        return status;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping"," old_nvram_size: [%u]", *old_nvram_size));

    /*
     * 1. Calculate the size of buffer based on the items to mapped.
     * 2. Create the map table and copy the data.
     */
    req_nvram_size = GetRequiredNvramSize();
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping"," req_nvram_size: [%u]", req_nvram_size));

    /* Allocate memory. */
    map_data = (BYTE *)APIMalloc(req_nvram_size);
    if (map_data != NULL)
    {
        memset(map_data, 0, req_nvram_size * sizeof(BYTE));

        status = MapHeaderInfoSettings(map_data, &nv_offset);
        status |= MapGeneralSettings(map_data, &nv_offset);
        status |= MapFavouriteSettings(map_data, &nv_offset);
        status |= MapAudioControlAndDolbySettings(map_data, &nv_offset);
        status |= MapHDSettings(map_data, &nv_offset);
        status |= MapEntryPointSettings(map_data, &nv_offset);

        if (status == OK)
        {
            status = UpdateNvram(map_data, req_nvram_size, old_nvram_size);

            /* Finalize the mapper. */
            FinalizeMapper();
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping",
                "Error while mappin Not updating NVRAM."));
        }

        /* Free the memory allocated and set it to NULL. */
        API_MEM_FREE(&map_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"CUSTOMMAP_DoMapping: APIMalloc() failed for %u size",req_nvram_size));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping "," status [%u]",status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping","Exit"));

    return status;
}

/**********************************************************************
* Function    :   CUSTOMMAP_IsMappingRequired
* Description :   This function check whether project specific mapper need
*                 to run or not for the first time. There could be cases where
*                 this function will be called. They are described below:
*                 1. NON-NDS m/w to NDS m/w migration (Both Flash and NVRAM based).
*                 2. CEPG to TLV NVRAM migration.
*
*                 In both the scenarios this method will be called from NVRAM_Init()
*                 during the boot up.
*
*                 This function is implemented differently for different projects
*                 based on the above criteria.
*
* Parameters    : void
*
* Return :
*         TRUE :- If Mapping is required
*         FALSE :- If Mapping is not required
************************************************************************/
BOOLEAN CUSTOMMAP_IsMappingRequired(void)
{
    BOOLEAN is_required = FALSE;
    UBYTE *file_data = NULL;
    ULONG file_size = 0;
    STATUS status = ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"CUSTOMMAP_IsMappingRequired","Entry"));

    /* Read the file and check whether setup done or not. */
    status = GetFileData((UBYTE *)SETUP_DONE_FILE_NAME, &file_data,
        &file_size);
    if ((status == OK) && (file_size > 0) && (file_data != NULL))
    {
        is_required = (file_data[0] == 0)? TRUE : FALSE;

        /* Release the memory allocated for the file data. */
        API_MEM_FREE(&file_data);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CUSTOMMAP_IsMappingRequired ","!%s !",
        ((is_required == TRUE)? "TRUE" : "FALSE")));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"CUSTOMMAP_IsMappingRequired","Exit"));

    return is_required;
}

static void GetNvramGenSettings (_out_ NVRAM_GENERAL_SETTINGS *nvram_gen_settings)
{
    STATUS status = ERROR;
    ISO639 def_lang = {{0}};

    nvram_gen_settings->startup_entry_point_index = CLIENT_DefaultStartupEntryPointIndex () ;
    nvram_gen_settings->local_time_offset = CLIENT_DefaultLocalTimeOffsetMins ();
    nvram_gen_settings->banner_timeout = CLIENT_DefaultBannerTimeoutSecs ();
    nvram_gen_settings->booked_program_alert_time = CLIENT_DefaultBookedProgramAlertTime ();

    status = CLIENT_getDefaultBoxLang (&def_lang);
    if (status == OK)
    {
        memcpy((void*)&nvram_gen_settings->box_language, (void*)&def_lang, sizeof(ISO639));
    }
    nvram_gen_settings->auto_tune_option = CLIENT_DefaultAutoTuneOption ();
    nvram_gen_settings->no_subtitles_on_same_audio = CLIENT_DefaultNoSubtitlesOnSameAudioOption ();
    nvram_gen_settings->urgent_mail_on = CLIENT_DefaultUrgentMailOn ();
    nvram_gen_settings->region_id = CLIENT_DefaultRegionId ();
    nvram_gen_settings->broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    nvram_gen_settings->remote_tv_enabled = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();
    nvram_gen_settings->num_of_lnb_config = (UBYTE)EPGE_DEFAULT_ACTIVE_NUM_OF_LNB;
    nvram_gen_settings->active_ir_unit = CLIENT_GetDefaultIRUnitProtocol();
    /* Set the PPV Password Setting Status to ON */
    CLIENT_getPPVPasswordStatus(&nvram_gen_settings->PPV_password_on);
    nvram_gen_settings->display_type = 0;
    nvram_gen_settings->display_type |= ((UBYTE) CLIENT_GetDefaultVideoDisplayMode() & DISPLAY_FORMAT_MASK);
    nvram_gen_settings->display_type |= ( CLIENT_DefaultAspectRatio() & 0x03) << ASPECT_RATIO_SHIFT;
    nvram_gen_settings->emm_based_bouquet_offset = CLIENT_EMMBasedBouquetOffset();
    nvram_gen_settings->top_of_search_history = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    nvram_gen_settings->audio_routing = CLIENT_GetDefaultAudioRouting();
    CLIENT_GetDefaultPinStatus(&nvram_gen_settings->pin_status);
    nvram_gen_settings->tv_type = CLIENT_GetDefaultTVType();
    nvram_gen_settings->satcr_mode = (CLIENT_GetDefaultLNBMode() & 0x0F);
}



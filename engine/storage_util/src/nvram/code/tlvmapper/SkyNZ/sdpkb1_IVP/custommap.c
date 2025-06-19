#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_debug.h"
#include "storage_api.h"
#include "apinvram.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvmap.h"
#include "client_cfg.h"
#include "storage_config.h"
#include "nvreset.h"
#include "custommap.h"
#include "migration_custommap.h"

#define WORD_LENGTH 4
#define SHORT_LENGTH 2
#define BYTE_LENGTH 1

#define NVRAM_MIGRATION_SETTING_PARAM_FILE_NAME    "/NDS/nv"
#define NVRAM_MIGRATION_TUNNING_PARAM_FILE_NAME    "/NDS/dt"
#define ntohs(a) ( ((a >> 8 ) & 0x00FF) | ((a << 8 ) & 0xFF00) )

#define ntohl(x) (    ((x >> 24 ) & 0x000000FF) | \
                ((x << 24 ) & 0xFF000000) | \
                ((x << 8 ) & 0x00FF0000) | \
                ((x >> 8 ) & 0x0000FF00))

static ULONG GetIntValue(ULONG * val, ULONG len, UBYTE *nvram_buf);
static void ParseNvramTuneInfo(UBYTE *nvram_data_buffer, ULONG nvram_data_len, NVRAM_MIGRATION *nvram_migration_data);
static void StartNvramTunerInfoMigration(NVRAM_MIGRATION *nvram_migration_data);
static void StartNvramUserSettingMigration(void);
static void ParseNvramUsersetting (UBYTE *nvram_data_buffer, ULONG nvram_data_len);
static STATUS TimeString2Decimal(const UBYTE *nvram_time_buffer, SYSTEMTIME_TIMEDATE *system_time, ULONG *size);
static UBYTE ReadByte ( UBYTE *nvram_buffer, ULONG *nvram_buffer_pos);
static USHORT ReadShort ( UBYTE *nvram_buffer, ULONG *nvram_buffer_pos);
static void StarNvramUserSettingMigration (NVRAM_MIGRATION *nvram_migration, PREFS_NVRAM_PROPERTY nvram_fusion_property);
static STATUS GetFileData(_in_ BYTE *nvram_file_name, _in_out_ UBYTE **nvram_file_data, _out_ ULONG *nvram_file_size);
static STATUS MapHeaderInfoSettings(NVRAM_HEADER_INFO header_info,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapGeneralSettings(NVRAM_GENERAL_SETTINGS  nvram_general_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapAudioControl(NVRAM_AUDIO_CONTROL nvram_audio_control,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapDolbyDigitalSetting(NVRAM_DOLBY_DIGITAL_SETTINGS    *nvram_digitaldolby_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapHDSetting(NVRAM_HD_SETTINGS   nvram_hd_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapEntryPoint(NVRAM_ENTRY_POINT nvram_entry_point[],NVRAM_NETWORK_CONFIG nvram_network_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapSystemSetting(NVRAM_SYSTEM_SETTINGS nvram_system_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapXTVGeneralSetting(NVRAM_XTV_GENERAL_SETTINGS nvram_xtv_general_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapAutoStandbySetting(NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapPinControl(NVRAM_PIN_CONTROL nvram_pin_control,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapGeneralSettingEx(NVRAM_GENERAL_SETTINGS_EX nvram_general_setting_Ex,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapInstallationMode(NVRAM_INSTALLATION_MODE nvram_installation_mode,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapLNBConfig(NVRAM_LNB_CONFIG *nvram_lnb_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapNetworkConfig(NVRAM_NETWORK_CONFIG *nvram_network_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS MapNetworkInfo(NVRAM_NETWORK_INFO *nvram_network_info,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset);
static STATUS UpdateNvram(_in_ UBYTE *nvram_data, _in_ USHORT nv_size );
static void FinalizeMapper(void);
static void MigrationNvResetGeneralSettings(NVRAM_GENERAL_SETTINGS *nvram_general_setting);
static void MigrationNvResetHeaderInfo(NVRAM_HEADER_INFO *nvram_header_info);
static void MigrationNvResetAudioContrl(NVRAM_AUDIO_CONTROL *nvram_audio_control);
static void MigrationNvResetDigitalDolphy(NVRAM_DOLBY_DIGITAL_SETTINGS    *nvram_digitaldolby_setting);
static void MigrationNvResetHDMISetting ( NVRAM_HD_SETTINGS   *nvram_hd_setting);
static void MigrationNvResetSystemSetting(NVRAM_SYSTEM_SETTINGS *nvram_system_setting);
static void MigrationNvResetSystemSettingEx(NVRAM_GENERAL_SETTINGS_EX *nvram_general_setting_Ex);
static void MigrationNvResetPinControl (NVRAM_PIN_CONTROL *nvram_pin_control);
static void MigrationNvResetSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nvram_secondary_pin_control);
static void MigrationNvResetXTVGeneralSetting (NVRAM_XTV_GENERAL_SETTINGS *nvram_xtv_general_setting);
static void MigrationNvResetInstallationMode (NVRAM_INSTALLATION_MODE *nvram_installation_mode);
static void MigrationNvResetEntryPoint(_in_ NVRAM_ENTRY_POINT *entry_point_list);
static void MigrationNvResetTuningParam(NVRAM_LNB_CONFIG *nvram_lnb_config, NVRAM_NETWORK_CONFIG *nvram_network_config, NVRAM_NETWORK_INFO *nvram_network_info);
static USHORT GetItemSize(_in_ USHORT item_tag);
static USHORT GetRequiredNvramSize(void);
static STATUS  MapRestoredNvramData (NVRAM_MIGRATION *nvram_migration_data, UBYTE *migration_data_buffer );
static int DecimalToHex ( int decimal_value );
static void PrintNvramMigraionData( NVRAM_MIGRATION *nvram_migration );

static int DecimalToHex ( int decimal_value )
{
    int hex_data=0;
    char hex_string[16]={0};

    sprintf(hex_string, "%d", decimal_value/100);
    sscanf(hex_string,"%x", &hex_data);
    return hex_data;
}

static STATUS GetFileData(_in_ BYTE *nvram_file_name, _in_out_ UBYTE **nvram_file_data,
    _out_ ULONG *nvram_file_size)
{
    STATUS  status = ERROR;
    FILE    *fp;
    struct  stat fstat;

    if(nvram_file_name == NULL && nvram_file_size == NULL)
    {
        goto Exit;
    }
    stat(nvram_file_name, &fstat);
    if(fstat.st_size <=0 )
    {
        goto Exit;
    }

    fp = fopen(nvram_file_name, "rb");

    if(fp == NULL)
    {
        goto Exit;
    }

    *nvram_file_size = fstat.st_size;

    *nvram_file_data = APIMalloc(*nvram_file_size);

    if (*nvram_file_data == NULL )
    {
        goto Exit;
    }

    if (fread(*nvram_file_data, 1, *nvram_file_size, fp)<=0)
    {
        goto Exit;
    }
    else
    {
        status = OK;
    }

    Exit:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetFileData: "," returned status: [%u]"
            " file_size: [%u]", status, *nvram_file_size));
        if(fp)
        {
            fclose(fp);
        }
    return status;
}

static void MigrationNvResetGeneralSettings(NVRAM_GENERAL_SETTINGS *nvram_general_setting)
{
    ISO639 def_lang = {{0}};
    STATUS status = ERROR;

    nvram_general_setting->startup_entry_point_index    = CLIENT_DefaultStartupEntryPointIndex ();
    nvram_general_setting->local_time_offset            = CLIENT_DefaultLocalTimeOffsetMins ();
    nvram_general_setting->banner_timeout               = CLIENT_DefaultBannerTimeoutSecs ();
    nvram_general_setting->booked_program_alert_time    = CLIENT_DefaultBookedProgramAlertTime ();
    status = CLIENT_getDefaultBoxLang (&def_lang);
    if (status == OK)
    {
        memcpy((void*)&nvram_general_setting->box_language, (void*)&def_lang, sizeof(ISO639));
    }
    nvram_general_setting->auto_tune_option             = CLIENT_DefaultAutoTuneOption ();
    nvram_general_setting->no_subtitles_on_same_audio   = CLIENT_DefaultNoSubtitlesOnSameAudioOption ();
    nvram_general_setting->urgent_mail_on               = CLIENT_DefaultUrgentMailOn ();
    nvram_general_setting->region_id                    = CLIENT_DefaultRegionId ();
    nvram_general_setting->broadcaster_network_id       = CLIENT_GetPrimaryBroadcasterNetworkId();
    nvram_general_setting->remote_tv_enabled            = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();
    nvram_general_setting->num_of_lnb_config            = (UBYTE)EPGE_DEFAULT_ACTIVE_NUM_OF_LNB;
    nvram_general_setting->active_ir_unit               = CLIENT_GetDefaultIRUnitProtocol();
    /* Set the PPV Password Setting Status to ON */
    CLIENT_getPPVPasswordStatus(&nvram_general_setting->PPV_password_on);
    nvram_general_setting->display_type                 = 0;
    nvram_general_setting->display_type                 |= ((UBYTE) CLIENT_GetDefaultVideoDisplayMode() & DISPLAY_FORMAT_MASK);
    nvram_general_setting->display_type                 |= ( CLIENT_DefaultAspectRatio() & 0x03) << ASPECT_RATIO_SHIFT;
    nvram_general_setting->emm_based_bouquet_offset     = CLIENT_EMMBasedBouquetOffset();
    nvram_general_setting->top_of_search_history        = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    nvram_general_setting->audio_routing                = CLIENT_GetDefaultAudioRouting();
    CLIENT_GetDefaultPinStatus(&nvram_general_setting->pin_status);
    nvram_general_setting->tv_type                      = CLIENT_GetDefaultTVType();

    nvram_general_setting->satcr_mode                   = (CLIENT_GetDefaultLNBMode() & 0x0F);
    nvram_general_setting->ffs_list_start_index         = GENERIC_MAPPER_VALUE_CURRENT;

    NvReset_GeneralSettingsInCore(E_NV_ALL_FIELD_MASK);
}

static void MigrationNvResetHeaderInfo(NVRAM_HEADER_INFO *nvram_header_info)
{
    nvram_header_info->setup_done       = TRUE;
    nvram_header_info->reset_version    = 0;
    nvram_header_info->format_version   = ILLEGAL_FORMAT_VERSION;
    nvram_header_info->update_version   = ILLEGAL_UPDATE_VERSION;
    nvram_header_info->tlv_version      = EPGE_TLV_VERSION;
    memcpy(nvram_header_info->sw_version, INVALID_SW_VERSION, 2);
    memcpy(nvram_header_info->prev_sw_version, INVALID_SW_VERSION, 2);
}

static void MigrationNvResetAudioContrl(NVRAM_AUDIO_CONTROL *nvram_audio_control)
{
    nvram_audio_control->audio_delay = CLIENT_GetIEC958AudioDelay();
}

static void MigrationNvResetDigitalDolphy(NVRAM_DOLBY_DIGITAL_SETTINGS    *nvram_digitaldolby_setting)
{
    nvram_digitaldolby_setting[DIGITAL_AUDIO_HDMI_OUTPUT].dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();
    nvram_digitaldolby_setting[DIGITAL_AUDIO_HDMI_OUTPUT].dolbyDigitalEnableStatus    = CLIENT_GetDefaultDolbydigitalEnableStatus();
    nvram_digitaldolby_setting[DIGITAL_AUDIO_HDMI_OUTPUT].audioOutputPreference       = CLIENT_GetDefaultHDMIOutputPref();

    nvram_digitaldolby_setting[DIGITAL_AUDIO_IEC958_OUTPUT].dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();
    nvram_digitaldolby_setting[DIGITAL_AUDIO_IEC958_OUTPUT].dolbyDigitalEnableStatus    = CLIENT_GetDefaultDolbydigitalEnableStatus();
    nvram_digitaldolby_setting[DIGITAL_AUDIO_IEC958_OUTPUT].audioOutputPreference       = CLIENT_GetDefaultHDMIOutputPref();
}

static void MigrationNvResetHDMISetting ( NVRAM_HD_SETTINGS   *nvram_hd_setting)
{
    nvram_hd_setting->aspect_ratio              = CLIENT_DefaultAspectRatio();
    nvram_hd_setting->active_video_mode         = CLIENT_GetDefaultVideoMode();
    nvram_hd_setting->display_format            = CLIENT_GetHdDisplayFormat();
    nvram_hd_setting->port_type                 = CLIENT_GetActiveHDPort();
    CLIENT_GetScreenOffset(&nvram_hd_setting->screen_vertical_offset, &nvram_hd_setting->screen_horizontal_offset);
}
static void MigrationNvResetSystemSetting(NVRAM_SYSTEM_SETTINGS *nvram_system_setting)
{
    STORAGECONFIG_SystemSettings(nvram_system_setting, E_NV_ALL_FIELD_MASK);
}


static void MigrationNvResetSystemSettingEx(NVRAM_GENERAL_SETTINGS_EX *nvram_general_setting_Ex)
{
    NvUtil_InitGeneralSettingsEx( nvram_general_setting_Ex, E_NV_ALL_FIELD_MASK);
}

static void MigrationNvResetPinControl (NVRAM_PIN_CONTROL *nvram_pin_control)
{
    CLIENT_GetDefaultPinControl(&(nvram_pin_control->num_tries_left), &(nvram_pin_control->num_time_left));
}

static void MigrationNvResetSecondaryPinControl(NVRAM_SECONDARY_PIN_CONTROL *nvram_secondary_pin_control)
{
    USHORT max_entry = EPGE_NV_MAX_SECONDARY_PIN_CONTROL, counter;
    for (counter = 0; counter < max_entry; ++counter)
    {
        memset(&nvram_secondary_pin_control[counter], 0, sizeof(NVRAM_SECONDARY_PIN_CONTROL));
        STORAGECONFIG_SecondaryPinControlToDefault(counter, &nvram_secondary_pin_control[counter]);
    }

}

static void MigrationNvResetXTVGeneralSetting (NVRAM_XTV_GENERAL_SETTINGS *nvram_xtv_general_setting)
{
        nvram_xtv_general_setting->review_buffer_duration   = CLIENT_GetReviewBufferDuration();
        nvram_xtv_general_setting->start_guard_time         = CLIENT_GetStartRecordGuardTime();
        nvram_xtv_general_setting->end_guard_time           = CLIENT_GetEndRecordGuardTime ();
        nvram_xtv_general_setting->disk_event_deletion_mode = CLIENT_GetDeletionMode();
        nvram_xtv_general_setting->rb_start_time            = CLIENT_GetRBStartTime();
        nvram_xtv_general_setting->record_latency_duration  = CLIENT_GetRecordAllowedLatency();
        nvram_xtv_general_setting->transfer_threshold       = CLIENT_GetContentTransferThreshold();
}

static void MigrationNvResetInstallationMode (NVRAM_INSTALLATION_MODE *nvram_installation_mode)
{
    nvram_installation_mode->installation_mode = CLIENT_GetDefaultInstallationMode();
}

static void MigrationNvResetEntryPoint(_in_ NVRAM_ENTRY_POINT *entry_point_list)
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
            entry_point_list[nvram_index].tuning_data.tag = entry_point_type;
            status  = CLIENT_getDefaultTuningData (nvram_index, &entry_point_list[nvram_index].tuning_data);

            /* get default entry point at index */
            if (status == OK)
            {
                /* default descriptor name at index */
                entry_point_name = (UBYTE*) CLIENT_DefaultEntryPointName (nvram_index);
                if (entry_point_name != NULL)
                {
                    memcpy(entry_point_list[nvram_index].satellite_name,
                    entry_point_name,
                    EPGE_NV_MAX_SATELLITE_NAME);
                }
                entry_point_list[nvram_index]._inuse_and_checksum = 0;
            }
        }
        status = OK;
    }

}

static void MigrationNvResetTuningParam(NVRAM_LNB_CONFIG *nvram_lnb_config, NVRAM_NETWORK_CONFIG *nvram_network_config, NVRAM_NETWORK_INFO *nvram_network_info)
{
    NVRAM_NETWORK_INFO      nv_network_info     = {0};
    NVRAM_NETWORK_CONFIG    nv_network_config   = {0};
    NVRAM_LNB_CONFIG        nv_lnb_config       = {0};
    USHORT                  nvram_index         = 0;
    LNB_CONFIG_EX           lnb_config          = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"NvReset_LNBConfigParamsToDefault()"));

    for(nvram_index = 0; nvram_index < EPGE_NV_MAX_NETWORK_INFO; nvram_index++)
    {
        STORAGECONFIG_GetNetworkInfo(nvram_index, &nv_network_info);
        STORAGECONFIG_GetLnbConfig(nvram_index, &lnb_config);
        STORAGECONFIG_GetNetworkConfig(nvram_index, &nv_network_config);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            nv_lnb_config.flag = (lnb_config.polarisation_mode << NV_POLARISATION_BIT_POS)
                & NV_FPROP_POLARISATION_MASK;
            nv_lnb_config.flag |= (nv_network_config.tuning_data.network.satellite.west_east_flag
                << NV_EAST_WEST_BIT_POS)& FLAG_EAST_WEST_MASK;
            if (lnb_config.invert)
            {
                nv_lnb_config.flag |= NV_FLAG_INVERT_MASK ;
            }

            nv_lnb_config.lo1        = lnb_config.lo1;
            nv_lnb_config.lo2        = lnb_config.lo2;
            nv_lnb_config.extended_info[0]= lnb_config.lnb_type;
            if(EPGE_NV_LNB_CONFIG_SIZE >= 3 )
            {
            memcpy((void *)(&nv_lnb_config.extended_info[1]),(void *)&(lnb_config.lo3),sizeof(USHORT));
            }
            nv_lnb_config.sw_point   = lnb_config.sw_point;
            nv_lnb_config.nw_id      = nv_network_info.network_id;
            nv_lnb_config.diseqc_port_mapped = nv_network_info.diseqc_mode;
            nv_lnb_config.lnb_22khz_tone = lnb_config.lnb_22khz_tone;
#else
            nv_lnb_config.lnb.lo1                = lnb_config.lo1;
            nv_lnb_config.lnb.lo2                = lnb_config.lo2;
            nv_lnb_config.lnb.sw_point           = lnb_config.sw_point;
            nv_lnb_config.lnb.invert             = lnb_config.invert;
            nv_lnb_config.lnb.polarisation_mode  = lnb_config.polarisation_mode;
#endif
            memcpy(&nvram_lnb_config[nvram_index],&nv_lnb_config, sizeof(NVRAM_LNB_CONFIG));
            memcpy(&nvram_network_config[nvram_index],&nv_network_config, sizeof(NVRAM_NETWORK_CONFIG));
            memcpy(&nvram_network_info[nvram_index],&nv_network_info, sizeof(NVRAM_NETWORK_INFO));
        }
}

static void MigrationNvRamWithDefaultData(NVRAM_MIGRATION   *nvram_migration_data)
{
    /*Reset to default value and update required field from parsed content */
    MigrationNvResetHeaderInfo(&nvram_migration_data->nvram_header_info);
    MigrationNvResetGeneralSettings(&nvram_migration_data->nvram_general_setting);
    MigrationNvResetAudioContrl(&nvram_migration_data->nvram_audio_control);
    MigrationNvResetDigitalDolphy(&nvram_migration_data->nvram_digital_dolby_control[0]);
    MigrationNvResetHDMISetting(&nvram_migration_data->nvram_hd_setting);
    MigrationNvResetSystemSetting(&nvram_migration_data->nvram_system_setting);
    MigrationNvResetSystemSettingEx(&nvram_migration_data->nvram_general_settingEx);
    MigrationNvResetXTVGeneralSetting(&nvram_migration_data->nvram_xtv_general_setting);
    MigrationNvResetPinControl (&nvram_migration_data->nvram_pin_control);
    MigrationNvResetSecondaryPinControl (&nvram_migration_data->nvram_secondary_pin_control[0]);
    MigrationNvResetInstallationMode(&nvram_migration_data->nvram_installation_mode);
    MigrationNvResetEntryPoint(&nvram_migration_data->nvram_entry_point[0]);
    MigrationNvResetTuningParam(&nvram_migration_data->nvram_lnb_config[0], &nvram_migration_data->nvram_network_config[0], &nvram_migration_data->nvram_network_info[0]);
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
    status = GetFileData((BYTE *)NVRAM_MIGRATION_TUNNING_PARAM_FILE_NAME, &file_data,
        &file_size);

    if ((status == OK) && (file_size > 0) && (file_data != NULL))
    {
        is_required = (file_size > 0)? TRUE : FALSE;
        /* Release the memory allocated for the file data. */
        API_MEM_FREE(&file_data);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CUSTOMMAP_IsMappingRequired ","!%s !",
        ((is_required == TRUE)? "TRUE" : "FALSE")));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"CUSTOMMAP_IsMappingRequired","Exit"));

    return is_required;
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
    StartNvramUserSettingMigration();
    status = APIGetNVRAMSize(EPG_AREA_NVRAM, old_nvram_size);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CUSTOMMAP_DoMapping ",
        " status [%d] f_nv_size [%d]",
        status, *old_nvram_size));

    return status;
}


static ULONG GetIntValue(ULONG * val, ULONG len, UBYTE *nvram_buf)
{
    if(len == WORD_LENGTH)
        *val = *((ULONG*)&nvram_buf[0]);
    else if (len == SHORT_LENGTH)
        *val = (SHORT)*((SHORT*)&nvram_buf[0]);
    else if (len == BYTE_LENGTH)
        *val = nvram_buf[0];
    return *val;
}

static void ParseNvramTuneInfo(UBYTE *nvram_data_buffer, ULONG nvram_data_len, NVRAM_MIGRATION *nvram_migration_data)
{
    ULONG current_position = 0, count;
    BYTE string_buffer[512];
    ULONG  data_length = 0;
    ULONG property_value, nvram_type, nvram_parameter_id;
    NVRAM_LNB_CONFIG migration_lnb_config = {0};
    NVRAM_NETWORK_CONFIG migration_network_config  = {0};

    migration_lnb_config.nw_id = migration_network_config.network_id = CLIENT_GetPrimaryBroadcasterNetworkId();

    while( current_position != nvram_data_len)
    {
        data_length = *((ULONG*)&nvram_data_buffer[current_position]);
        current_position += WORD_LENGTH;
        memset(string_buffer,0,sizeof(string_buffer));
        memcpy(string_buffer,&nvram_data_buffer[current_position],data_length);
        current_position += data_length;
        if (strncmp((const char *)string_buffer, "L", 1) == 0)
        {
            /* parsing LND details. */
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            nvram_type = nvram_data_buffer[current_position]-'0';
            nvram_parameter_id = nvram_data_buffer[current_position+1]-'0';
            current_position += data_length;
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            if( nvram_type ==  0 )
            {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " ParseNvramTuneInfo :","Low Frequency :[%d] High Frequency :[%d] Switch :[%d] Type :[%d]" ,
                        migration_lnb_config.lo1,
                            migration_lnb_config.lo2,
                        migration_lnb_config.sw_point,
                            migration_lnb_config.extended_info[0]));

                switch ( nvram_parameter_id )
                {
                    case SPM_LNB_PROPID_LNB_TYPE:
                        migration_lnb_config.extended_info[0] = LNB_TYPE_UNIVERSAL;
                    break;

                    case SPM_LNB_PROPID_LOW_BAND_LO_FREQ_MHZ:
                        migration_lnb_config.lo1 = property_value;
                        nvram_migration_data->nvram_lnb_config_ex.lo1 = property_value;
                    break;

                    case SPM_LNB_PROPID_HI_BAND_LO_FREQ_MHZ:
                        migration_lnb_config.lo2 = property_value;
                        nvram_migration_data->nvram_lnb_config_ex.lo2 = property_value;
                    break;

                    case SPM_LNB_PROPID_22KHZ_COMMAND:
                        migration_lnb_config.sw_point = property_value;
                        nvram_migration_data->nvram_lnb_config_ex.sw_point = property_value;
                    break;

                    case SPM_LNB_PROPID_DUAL_THROAT_ORBIATL_POSITION:
                        nvram_migration_data->nvram_lnb_config_ex.orbital_position= property_value;
                    break;

                    case SPM_LNB_PROPID_DUAL_THROAT_W_E_FLAG:
                        migration_lnb_config.flag |= (0xF & property_value) << NV_EAST_WEST_BIT_POS;
                        nvram_migration_data->nvram_lnb_config_ex.west_east_flag = property_value;
                    break;

                    case SPM_LNB_PROPID_1ST_WB_LNB_POLARISATION:
                        migration_lnb_config.flag |= (0xF & property_value)<<NV_POLARISATION_BIT_POS;
                        nvram_migration_data->nvram_lnb_config_ex.polarisation_mode = property_value;
                    break;
                    default:
                    /* invalide data to reject */
                    break;
                }
            }

            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "S", 1) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;

            current_position += data_length;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "DiSEqC", 6) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;

            current_position += data_length;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "SATCR", 5) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;

            current_position += data_length;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "M", 1) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;

            current_position += data_length;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "D", 1) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            nvram_type = nvram_data_buffer[current_position]-'0';
            nvram_parameter_id = nvram_data_buffer[current_position+1]-'0';

            current_position += data_length;
            if (data_length<=WORD_LENGTH)
            {
                GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            }
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            if (nvram_type == 3)
            {
                switch (nvram_parameter_id)
                {
                     case SPM_DEFAULT_TRANSPONDER_PROPID_FREQ:
                        migration_network_config.tuning_data.network.satellite.frequency = DecimalToHex(property_value*10);
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_FEC:
                    {
                        if(property_value == TUNER_FEC_1_4)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_1_4;
                        else if(property_value == TUNER_FEC_1_3)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_1_3;
                        else if(property_value == TUNER_FEC_2_5)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_2_5;
                        else if(property_value == TUNER_FEC_5_11)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_NONE;
                        else if(property_value == TUNER_FEC_1_2)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_1_2;
                        else if(property_value == TUNER_FEC_3_5)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_3_5;
                        else if(property_value == TUNER_FEC_2_3)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_2_3;
                        else if(property_value == TUNER_FEC_3_4)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_3_4;
                        else if(property_value == TUNER_FEC_4_5)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_4_5;
                        else if(property_value == TUNER_FEC_5_6)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_5_6;
                        else if(property_value == TUNER_FEC_6_7)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_NONE;
                        else if(property_value == TUNER_FEC_7_8)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_7_8;
                        else if(property_value == TUNER_FEC_8_9)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_8_9;
                        else if(property_value == TUNER_FEC_9_10)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_9_10;
                        else if(property_value == TUNER_FEC_AUTO)
                            migration_network_config.tuning_data.network.satellite.FEC_inner = DVB_FEC_INNER_AUTO;
                    }
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_SYMBOL_RATE:
                       migration_network_config.tuning_data.network.satellite.symbol_rate =  DecimalToHex(property_value);
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_POLARISATION:
                        migration_network_config.tuning_data.network.satellite.polarisation = property_value;
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_MODULATION:
                        migration_network_config.tuning_data.network.satellite.modulation = property_value;
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_ROLLOFF:
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_MODE:
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_OP:
                        migration_network_config.tuning_data.network.satellite.orbital_position = property_value;
                    break;

                    case SPM_DEFAULT_TRANSPONDER_PROPID_W_E_FLAG:
                        migration_network_config.tuning_data.network.satellite.west_east_flag = property_value;
                    break;

                    /* undefined used validate the values and print */
                    case SPM_DEFAULT_TRANSPONDER_PROPID_UNDEF:
                    default:
                    break;

                }
            }
            current_position += data_length;
        }
        else if (strncmp((const char *)string_buffer, "F", 1) == 0)
        {
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            current_position += data_length;
            GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            data_length = *((ULONG*)&nvram_data_buffer[current_position]);
            current_position += WORD_LENGTH;
            if(data_length<=WORD_LENGTH)
            {
                GetIntValue(&property_value, data_length, &nvram_data_buffer[current_position]);
            }
            current_position += data_length;
        }

    }
    for(count = 0; count < EPGE_NV_MAX_NETWORK_INFO; count++)
    {
       memcpy(&nvram_migration_data->nvram_lnb_config[count], &migration_lnb_config, sizeof(NVRAM_LNB_CONFIG));
       memcpy(&nvram_migration_data->nvram_network_config[count], &migration_network_config , sizeof(NVRAM_NETWORK_CONFIG));
       APISetConfigLNBEx(count, nvram_migration_data->nvram_lnb_config_ex);
    }
}

static void StartNvramTunerInfoMigration(NVRAM_MIGRATION *nvram_migration_data)
{
    ULONG size;
    UBYTE *buf=NULL;
    STATUS status = ERROR;

    /* Read the file and check whether setup done or not. */
    status = GetFileData((BYTE *)NVRAM_MIGRATION_TUNNING_PARAM_FILE_NAME, &buf,
        &size);
    if ((status == OK) && (size > 0) && (buf != NULL))
    {
        ParseNvramTuneInfo(buf, size, nvram_migration_data);
    }
    /* Release the memory allocated for the file data. */
    API_MEM_FREE(&buf);
}

static UBYTE ReadByte ( UBYTE *nvram_buffer, ULONG *nvram_buffer_pos)
{
    UBYTE data;
    
    data = nvram_buffer[*nvram_buffer_pos];
    (*nvram_buffer_pos)++;
    return data;
}

static USHORT ReadShort ( UBYTE *nvram_buffer, ULONG * nvram_buffer_pos)
{
    USHORT data;
    
    data = ntohs(*(USHORT*)&nvram_buffer[*nvram_buffer_pos]);
    *nvram_buffer_pos += SHORT_LENGTH;
    return data;
}

/** @link TimeString2Decimal TimeString2Decimal @endlink */
static STATUS TimeString2Decimal(const UBYTE *nvram_time_buffer,
                                     SYSTEMTIME_TIMEDATE *system_time,
                                     ULONG *size)
{
    STATUS status = ERROR;

    if ( (nvram_time_buffer == NULL) || (system_time == NULL) || (size == NULL))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " TimeString2Decimal :","nvram_time_buffer :[%d] system_time :[%d] size :[%d]" ,
            nvram_time_buffer,
            system_time,
            size));

    }
    else
    {
        ULONG network_order;
        (void)memcpy(&network_order, nvram_time_buffer, (size_t)SYSTEMTIME_MIN_SERIALIZE_BUFFER_SIZE);
        *system_time = ntohl(network_order);
        *size = SYSTEMTIME_MIN_SERIALIZE_BUFFER_SIZE;
        status = OK;
    }

    return status;
}
static ULONG UpdatePropertyInfo ( PREFS_NVRAM_PROPERTY *property )
{
    ULONG ret = TRUE;

    if ( property->module_id == PREFS_MODULE_CA )
    {
        if ( property->property_id >= PREFS_API_CA_PROPID_SYSTEMSTRING_MASTER_PIN_INSTANCE && property->property_id <= PREFS_API_CA_PROPID_SYSTEMSTRING_ADULT_PIN_INSTANCE )
            property->type = PREFS_API_DATA_TYPE_STRING;
        else
            property->type = PREFS_API_DATA_TYPE_UINT32;
    }
    else if ( property->module_id ==PREFS_MODULE_LANG )
    {
        if ( property->property_id == PREFS_API_LANG_PROPID_ISO3166_COUNTRY )
            property->type = PREFS_API_DATA_TYPE_COUNTRY;
        else
            property->type = PREFS_API_DATA_TYPE_LANG;
    }
    else if ( property->module_id == PREFS_MODULE_TERMINAL )
    {
        if ( property->property_id == PREFS_API_TERMINAL_PROPID_SYSTEMSTRING_FRIENDLY_NAME )
            property->type = PREFS_API_DATA_TYPE_STRING;
        else
            property->type = PREFS_API_DATA_TYPE_UINT32;
    }
    else if ( property->module_id ==PREFS_MODULE_RECORD )
    {
        if ( property->property_id == PREFS_API_TERMINAL_PROPID_SYSTEMSTRING_FRIENDLY_NAME )
            property->type = PREFS_API_DATA_TYPE_SYSTEMTIME;
        else
            property->type = PREFS_API_DATA_TYPE_UINT32;
    }
    else if ( property->module_id ==PREFS_MODULE_UI )
    {
        switch( property->property_id ){
            case PREFS_API_UI_PROPID_SYSTEMSTRING_APPEARANCE:
            case PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_STORE:
            case PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_LIBRARY:
                property->type = PREFS_API_DATA_TYPE_STRING;
            break;
            default:
                property->type = PREFS_API_DATA_TYPE_UINT32;
            break;
        }
    }
    else if ( property->module_id == PREFS_MODULE_ACCOUNT )
    {
        switch( property->property_id ) {
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_NAME:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_PPIN:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_EMAIL:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_VISUAL_ELEMENT:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_LAST_VIEWED_CHANNEL:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_USER_LOGIN_CHANNEL:
            case PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_DEFAULT_START_CHANNEL:
                property->type = PREFS_API_DATA_TYPE_STRING;
            break;
            default:
                property->type = PREFS_API_DATA_TYPE_UINT32;
            break;
            }
    }
    else if ( property->module_id == PREFS_MODULE_NETWORK_SERVICES )
    {
        switch( property->property_id ) {
            case PREFS_API_LANG_PROPID_ISO639_SIDELOAD_AUDIO_LANGUAGE:
            case PREFS_API_LANG_PROPID_ISO639_SIDELOAD_SUBTITLE_LANGUAGE:
                property->type = PREFS_API_DATA_TYPE_STRING;
            break;

            default:
                property->type = PREFS_API_DATA_TYPE_UINT32;
                break;
            }
    }
    else
    {
        ret = FALSE;
    }
    return ret;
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
    total_size += GetItemSize(E_NV_AUDIO_CONTROL);
    total_size += GetItemSize(E_NV_DOLBY_DIGITAL_SETTINGS);
    total_size += GetItemSize(E_NV_HD_SETTINGS);
    total_size += GetItemSize(E_NV_ENTRY_POINT);
    total_size += GetItemSize(E_NV_SYSTEM_SETTINGS);
    total_size += GetItemSize(E_NV_XTV_GENERAL_SETTINGS);
    total_size += GetItemSize(E_NV_AUTO_STANDBY_SETTINGS);
    total_size += GetItemSize(E_NV_PIN_CONTROL);
    total_size += GetItemSize(E_NV_GENERAL_SETTINGS_EX);
    total_size += GetItemSize(E_NV_INSTALLATION_MODE);
    total_size += GetItemSize(E_NV_LNB_CONFIG);
    total_size += GetItemSize(E_NV_NETWORK_CONFIG);
    total_size += GetItemSize(E_NV_NETWORK_INFO);

    return total_size;
}

static STATUS MapHeaderInfoSettings(NVRAM_HEADER_INFO header_info,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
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

        NvUtil_NVRAMHeaderInfoToBuffer(item_data + nv_offset, &header_info);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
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

static STATUS MapGeneralSettings(NVRAM_GENERAL_SETTINGS  nvram_general_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_GENERAL_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_GENERAL_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_GeneralSettingsToBuffer(item_data + nv_offset, &nvram_general_setting);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapGeneralSettings: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapAudioControl(NVRAM_AUDIO_CONTROL nvram_audio_control,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    int count;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_AUDIO_CONTROL);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_AUDIO_CONTROL, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);
        temp_data = item_data + nv_offset;

        for (count = 0; count < table_header.no_of_rec; count++)
        {
           NvUtil_AudioControlToBuffer(temp_data + temp_offset, &nvram_audio_control);

          /* update the checksum */
           SET_INUSE(temp_data + temp_offset, 1);
           SET_CHECKSUM(temp_data + temp_offset,
           CheckSum(temp_data + temp_offset, table_header.dsize));
           temp_offset += table_header.dsize;
        }
        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapAudioControl: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapDolbyDigitalSetting(NVRAM_DOLBY_DIGITAL_SETTINGS    *nvram_digitaldolby_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;
    BYTE *temp_data = NULL;
    int count;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_DOLBY_DIGITAL_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_DOLBY_DIGITAL_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);
        temp_data = item_data + nv_offset;

        for (count = 0; count < table_header.no_of_rec; count++)
        {
           NvUtil_DolbyDigitalSettingsToBuffer(temp_data + temp_offset, &nvram_digitaldolby_setting[count]);

           /* update the checksum */
           SET_INUSE(temp_data + temp_offset, 1);
           SET_CHECKSUM(temp_data + temp_offset,
              CheckSum(temp_data + temp_offset, table_header.dsize));
           temp_offset += table_header.dsize;
        }
        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapDolbyDigitalSetting: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapHDSetting(NVRAM_HD_SETTINGS   nvram_hd_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_HD_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_HD_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_HDSettingsToBuffer(item_data + nv_offset, &nvram_hd_setting);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapHDSetting: APIMalloc() failed for %u size",item_size));
    }

    return status;
}


static STATUS MapEntryPoint(NVRAM_ENTRY_POINT nvram_entry_point[],NVRAM_NETWORK_CONFIG nvram_network_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0,editable_index = 0;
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
        /*To find editable index*/
        for (count = 0; count < EPGE_NV_MAX_ENTRY_POINTS; count++)
        {
             if (strcmp("Editable Entry", &nvram_entry_point[count].satellite_name ) == 0)
             {
                editable_index = count;
                break;
             }
        }

        memcpy(&nvram_entry_point[editable_index].tuning_data,  &nvram_network_config.tuning_data, sizeof(DELIVERY_DESC));

        temp_data = item_data + nv_offset;
        for (count = 0; count < EPGE_NV_MAX_ENTRY_POINTS; count++)
        {
            NvUtil_EntryPointToBuffer(temp_data + temp_offset, &nvram_entry_point[count]);

            /* update the checksum */
            SET_INUSE(temp_data + temp_offset, 1);
            SET_CHECKSUM(temp_data + temp_offset,
                CheckSum(temp_data + temp_offset, table_header.dsize));

            temp_offset += table_header.dsize;
        }

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapEntryPoint: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapSystemSetting(NVRAM_SYSTEM_SETTINGS nvram_system_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_SYSTEM_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_SYSTEM_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_SystemSettingsToBuffer(item_data + nv_offset, &nvram_system_setting);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapSystemSetting: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapXTVGeneralSetting(NVRAM_XTV_GENERAL_SETTINGS nvram_xtv_general_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_XTV_GENERAL_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_XTV_GENERAL_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_XtvSettingsToBuffer(item_data + nv_offset, &nvram_xtv_general_setting);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapXTVGeneralSetting: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapAutoStandbySetting(NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_setting,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_AUTO_STANDBY_SETTINGS);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_AUTO_STANDBY_SETTINGS, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_AutoStandbySettingsToBuffer(item_data + nv_offset, &nvram_auto_standby_setting);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapAutoStandbySetting: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapPinControl(NVRAM_PIN_CONTROL nvram_pin_control,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_PIN_CONTROL);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_PIN_CONTROL, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_PinControlToBuffer(item_data + nv_offset, &nvram_pin_control);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapPinControl: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapGeneralSettingEx(NVRAM_GENERAL_SETTINGS_EX nvram_general_settingEx,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_GENERAL_SETTINGS_EX);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_GENERAL_SETTINGS_EX, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_GeneralSettingsExToBuffer(item_data + nv_offset, &nvram_general_settingEx);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapGeneralSettingEx: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapInstallationMode(NVRAM_INSTALLATION_MODE nvram_installation_mode,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    USHORT item_size = 0;
    STATUS status = ERROR;

    item_size = GetItemSize(E_NV_INSTALLATION_MODE);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_INSTALLATION_MODE, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        NvUtil_InstalledModeToBuffer(item_data + nv_offset, &nvram_installation_mode);

        /* update the checksum */
        SET_INUSE(item_data + nv_offset, 1);
        SET_CHECKSUM(item_data + nv_offset,
            CheckSum(item_data + nv_offset, table_header.dsize));

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapInstallationMode: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapLNBConfig(NVRAM_LNB_CONFIG *nvram_lnb_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0, count = 0;
    STATUS status = ERROR;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_LNB_CONFIG);

    item_data = (BYTE *)APIMalloc(item_size);

    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));


        status = NVRAM_CreateHeaderByItemID(E_NV_LNB_CONFIG, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);


        temp_data = item_data + nv_offset;
        for (count = 0; count < EPGE_NV_MAX_LNB_CONFIG; count++)
        {
            NvUtil_LNBConfigToBuffer(item_data + nv_offset + temp_offset, &nvram_lnb_config[count]);
            /* update the checksum */
            SET_INUSE(temp_data + temp_offset, 1);
            SET_CHECKSUM(temp_data + temp_offset,
                CheckSum(temp_data + temp_offset, table_header.dsize));

            temp_offset += table_header.dsize;
        }

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapLNBConfig: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS MapNetworkConfig(NVRAM_NETWORK_CONFIG *nvram_network_config,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0, count = 0;
    STATUS status = ERROR;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_NETWORK_CONFIG);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_NETWORK_CONFIG, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        temp_data = item_data + nv_offset;
        for (count = 0; count < EPGE_NV_MAX_NETWORK_CONFIG; count++)
        {
            NvUtil_NetworkConfigToBuffer(item_data + nv_offset + temp_offset, &nvram_network_config[count]);

            /* update the checksum */
            SET_INUSE(temp_data + temp_offset, 1);
            SET_CHECKSUM(temp_data + temp_offset,
                CheckSum(temp_data + temp_offset, table_header.dsize));

            temp_offset += table_header.dsize;
        }

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapNetworkConfig: APIMalloc() failed for %u size",item_size));
    }

    return status;
}


static STATUS MapNetworkInfo(NVRAM_NETWORK_INFO *nvram_network_info,_in_out_ UBYTE *nvram_data, _in_out_ USHORT* offset)
{
    TABLE_HEADER_T table_header = {0};
    USHORT nv_offset = 0;
    BYTE* item_data = NULL;
    BYTE *temp_data = NULL;
    USHORT item_size = 0, count = 0;
    STATUS status = ERROR;
    USHORT temp_offset = 0;

    item_size = GetItemSize(E_NV_NETWORK_INFO);

    item_data = (BYTE *)APIMalloc(item_size);
    if (item_data != NULL)
    {
        memset(item_data, 0, item_size * sizeof(BYTE));

        status = NVRAM_CreateHeaderByItemID(E_NV_NETWORK_INFO, &table_header);
        COPY_HEADER((UBYTE *)item_data, table_header, nv_offset, table_header.hsize);

        temp_data = item_data + nv_offset;
        for (count = 0; count < EPGE_NV_MAX_NETWORK_INFO; count++)
        {
            NvUtil_NetworkInfoToBuffer(item_data + nv_offset + temp_offset, &nvram_network_info[count]);

            /* update the checksum */
            SET_INUSE(temp_data + temp_offset, 1);
            SET_CHECKSUM(temp_data + temp_offset,
                CheckSum(temp_data + temp_offset, table_header.dsize));

            temp_offset += table_header.dsize;
        }

        memcpy(nvram_data + *offset, item_data, item_size);
        *offset += item_size;

        /* Release the memory allocated for general settings structure. */
        API_MEM_FREE(&item_data);
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"MapNetworkInfo: APIMalloc() failed for %u size",item_size));
    }

    return status;
}

static STATUS UpdateNvram(_in_ UBYTE *nvram_data, _in_ USHORT nv_size )
{

    STATUS status = ERROR;
    status = APIRequestNVRAM(EPG_AREA_NVRAM, nv_size);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIRequestNVRAM ","status [%u] nv_size [%u]",
        status, nv_size));

    if (OK == status)
    {
        /*Update the Nvram with latest data */
        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)nv_size,
           (void *)nvram_data);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIWriteNVRAM ","status [%u] ", status));

    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram APIWriteNVRAM ","status [%u] ", status));
    return status;
}

static void FinalizeMapper(void)
{
    unlink(NVRAM_MIGRATION_SETTING_PARAM_FILE_NAME);
    unlink(NVRAM_MIGRATION_TUNNING_PARAM_FILE_NAME);

    return;
}


static STATUS  MapRestoredNvramData (NVRAM_MIGRATION *nvram_migration_data, UBYTE *migration_data_buffer )
{
    STATUS status = ERROR;
    USHORT MigOffset = 0;

    status = MapHeaderInfoSettings(nvram_migration_data->nvram_header_info, migration_data_buffer, &MigOffset);
    status != MapGeneralSettings(nvram_migration_data->nvram_general_setting, migration_data_buffer, &MigOffset);
    status != MapAudioControl(nvram_migration_data->nvram_audio_control, migration_data_buffer, &MigOffset);
    status != MapDolbyDigitalSetting(nvram_migration_data->nvram_digital_dolby_control, migration_data_buffer, &MigOffset);
    status != MapHDSetting(nvram_migration_data->nvram_hd_setting, migration_data_buffer, &MigOffset);
    status != MapEntryPoint(nvram_migration_data->nvram_entry_point, nvram_migration_data->nvram_network_config[0], migration_data_buffer, &MigOffset);
    status != MapSystemSetting(nvram_migration_data->nvram_system_setting, migration_data_buffer, &MigOffset);
    status != MapXTVGeneralSetting(nvram_migration_data->nvram_xtv_general_setting, migration_data_buffer, &MigOffset);
    status != MapAutoStandbySetting(nvram_migration_data->nvram_auto_standby_setting, migration_data_buffer, &MigOffset);
    status != MapPinControl(nvram_migration_data->nvram_pin_control, migration_data_buffer, &MigOffset);
    status != MapGeneralSettingEx(nvram_migration_data->nvram_general_settingEx, migration_data_buffer, &MigOffset);
    status != MapInstallationMode(nvram_migration_data->nvram_installation_mode, migration_data_buffer, &MigOffset);
    status != MapLNBConfig(nvram_migration_data->nvram_lnb_config, migration_data_buffer, &MigOffset);
    status != MapNetworkConfig(nvram_migration_data->nvram_network_config, migration_data_buffer, &MigOffset);
    status != MapNetworkInfo(nvram_migration_data->nvram_network_info, migration_data_buffer, &MigOffset);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapRestoredNvramData", "status = %d MigOffset = %d ", status, MigOffset));

    return status;
}

static void ParseNvramUsersetting (UBYTE *nvram_data_buffer, ULONG nvram_data_len)
{
    ULONG current_position = 0;
    ULONG size, migration_data_size = 0;
    UBYTE nv_module ;
    USHORT nv_property ;
    PREFS_NVRAM_PROPERTY nvram_fusion_property = {0};
    UBYTE *property_value_buffer, *migration_data_buffer;
    STATUS status = ERROR;
    NVRAM_MIGRATION *nvram_migration_data;
    /* Skip the header */
    current_position += PREFS_NVRAM_FILE_HEADER_CRC_SIZE + PREFS_NVRAM_FILE_HEADER_VERSION_SIZE + 
                                    PREFS_NVRAM_FILE_HEADER_NUMBER_OF_TERMINALS_SIZE;


    nvram_migration_data = APIMalloc(sizeof(NVRAM_MIGRATION));
    if (nvram_migration_data == NULL)
        goto Exit;

    migration_data_size = GetRequiredNvramSize();
    migration_data_buffer = APIMalloc(migration_data_size);
    if (migration_data_buffer == NULL)
        goto Exit;

    MigrationNvRamWithDefaultData(nvram_migration_data);

    while (nvram_data_len > current_position )
    {
        nv_module   = ReadByte (nvram_data_buffer, &current_position);
        nv_property = ReadShort (nvram_data_buffer, &current_position);

        if (nv_module == (UBYTE)PREFS_MODULE_TERMINAL)
        {
            /* deprecated terminal info */
            current_position++;
        }

        size = ReadShort (nvram_data_buffer, &current_position);
        property_value_buffer = (UBYTE*)APIMalloc (size+1);
        if(property_value_buffer == NULL)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                " ParseNvramUsersetting :","size :[%d]" , size));
            goto Exit;
        }
        memcpy(property_value_buffer,&nvram_data_buffer[current_position], size);
        current_position += size;
        nvram_fusion_property.module_id = nv_module;
        nvram_fusion_property.property_id= nv_property;

        if (UpdatePropertyInfo(&nvram_fusion_property))
        {
            switch (nvram_fusion_property.type)
            {
                case PREFS_API_DATA_TYPE_UINT32:
                    nvram_fusion_property.cache_value.uint32_value = ntohl(((ULONG *)property_value_buffer)[0]);
                    break;
                case PREFS_API_DATA_TYPE_LANG:
                {
                    nvram_fusion_property.cache_value.lang_value = (((USHORT *)property_value_buffer)[0]);
                }
                break;
                case PREFS_API_DATA_TYPE_COUNTRY:
                    nvram_fusion_property.cache_value.country_value = (USHORT)property_value_buffer[0] + (USHORT)((USHORT) property_value_buffer[1] << 8);
                    break;
                case PREFS_API_DATA_TYPE_SYSTEMTIME:
                {
                    ULONG systimesize;
                    TimeString2Decimal(property_value_buffer, &(nvram_fusion_property.cache_value.time_value), &systimesize);
                }
                break;
                default:
                    break;
            } /* switch (property->type) */
        }/* (property != NULL) */

        API_MEM_FREE (property_value_buffer);

        StarNvramUserSettingMigration(nvram_migration_data, nvram_fusion_property);
    }

    StartNvramTunerInfoMigration(nvram_migration_data);
    status = MapRestoredNvramData(nvram_migration_data, migration_data_buffer);
    if (status == OK)
    {
        PrintNvramMigraionData(nvram_migration_data);
        status = UpdateNvram(migration_data_buffer, migration_data_size );
        /* Finalize the mapper. */
        FinalizeMapper();
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"CUSTOMMAP_DoMapping",
            "Error while mappin Not updating NVRAM."));
    }

Exit:
    /* Free the memory allocated and set it to NULL. */
    API_MEM_FREE(&migration_data_buffer);
    API_MEM_FREE(&nvram_migration_data);
}

static void StartNvramUserSettingMigration(void)
{
    ULONG size= 0;

    UBYTE *buf = NULL;
    STATUS status = ERROR;

    /* Read the file and check whether setup done or not. */
    status = GetFileData((BYTE *)NVRAM_MIGRATION_SETTING_PARAM_FILE_NAME, &buf,
        &size);
    if ((status == OK) && (size > 0) && (buf != NULL))
    {
        ParseNvramUsersetting(buf, size);
    }
    /* Release the memory allocated for the file data. */
    API_MEM_FREE(&buf);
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
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"SetPreferenceLanguageInCore","Invalide LANG type"));
            break;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetPreferenceLanguageInCore",
        "status = %d", status));
    return status;
}

static void StarNvramUserSettingMigration (NVRAM_MIGRATION *nvram_migration, PREFS_NVRAM_PROPERTY nvram_fusion_property)
{
         switch(nvram_fusion_property.module_id)
        {
        /* Record and CA related module are not migrated as of now. It will be enabled according to screen impl */
/*
            case PREFS_MODULE_CA:
            {
                switch(nvram_fusion_property.property_id)
                {
                    case PREFS_API_CA_PROPID_UINT32_PURCHASE_PIN:
                        nvram_migration->nvram_general_setting.PPV_password_on = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_CA_PROPID_UINT32_PIN_FAILURE_COUNT:
                        nvram_migration->nvram_pin_control.num_time_left = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_CA_PROPID_UINT32_BLOCK_ADULT_CONTENT:
                        nvram_migration->nvram_secondary_pin_control[0].pin_control_state = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_CA_PROPID_UINT32_ADULT_PIN:
                        nvram_migration->nvram_secondary_pin_control[0].password[0] = (UBYTE)(nvram_fusion_property.cache_value.uint32_value>>24 & 0xFF);
                        nvram_migration->nvram_secondary_pin_control[0].password[1] = (UBYTE)(nvram_fusion_property.cache_value.uint32_value>>16 & 0xFF);
                        nvram_migration->nvram_secondary_pin_control[0].password[2] = (UBYTE)(nvram_fusion_property.cache_value.uint32_value>>8 & 0xFF);
                        nvram_migration->nvram_secondary_pin_control[0].password[3] = (UBYTE)(nvram_fusion_property.cache_value.uint32_value & 0xFF);
                    break;
                    default:
                    break;

                }
            }
            break;

            case PREFS_MODULE_RECORD:
            {
                switch(nvram_fusion_property.property_id)
                {
                    case PREFS_API_RECORD_PROPID_UINT32_REMINDER_TIME:
                        nvram_migration->nvram_general_setting.booked_program_alert_time = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_RECORD_PROPID_UINT32_DELETION_MODES:
                        nvram_migration->nvram_xtv_general_setting.disk_event_deletion_mode = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_RECORD_PROPID_UINT32_REVIEW:
                        nvram_migration->nvram_xtv_general_setting.review_buffer_duration = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","review Buffer Duration :[%d]" , nvram_migration->nvram_xtv_general_setting.review_buffer_duration));
                    break;
                    case PREFS_API_RECORD_PROPID_UINT32_START_GUARD_TIME:
                        nvram_migration->nvram_xtv_general_setting.start_guard_time = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Start Guard Time :[%d]" , nvram_migration->nvram_xtv_general_setting.start_guard_time));
                    break;
                    case PREFS_API_RECORD_PROPID_UINT32_END_GUARD_TIME:
                        nvram_migration->nvram_xtv_general_setting.end_guard_time = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","End Gurad Time :[%d]" , nvram_migration->nvram_xtv_general_setting.end_guard_time));
                    break;
                    case PREFS_API_RECORD_PROPID_UINT32_MAX_LATE_RECORDING_START:
                        nvram_migration->nvram_xtv_general_setting.record_latency_duration = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    default:
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","No need to do anything for probid :[%d]" , nvram_fusion_property.property_id));
                    break;
                }
            }
            break;
*/
            case PREFS_MODULE_UI:
            {
                switch(nvram_fusion_property.property_id)
                {
                    case PREFS_API_UI_PROPID_UINT32_TIME_OUT:
                        nvram_migration->nvram_general_setting.banner_timeout = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Banner Tme out :[%d]" , nvram_migration->nvram_general_setting.banner_timeout));
                    break;
                    case PREFS_API_UI_PROPID_UINT32_EMAIL_NOTIFICATION_FLAG:
                        nvram_migration->nvram_general_setting.urgent_mail_on = nvram_fusion_property.cache_value.uint32_value;
                    break;
                    case PREFS_API_UI_PROPID_UINT32_SUBTITLE:
                        nvram_migration->nvram_general_settingEx.subtitle_preference = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Subtitle Preference :[%d]" , nvram_migration->nvram_general_settingEx.subtitle_preference));
                    break;
                    case PREFS_API_UI_PROPID_UINT32_SUBTITLE_TYPE:
                        nvram_migration->nvram_general_settingEx.subtitle_type_preference = nvram_fusion_property.cache_value.uint32_value;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Subtitle Type Preference :[%d]" , nvram_migration->nvram_general_settingEx.subtitle_type_preference));
                    break;
                    default:
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " StarNvramUserSettingMigration :","No need to do anything for probid :[%d]" , nvram_fusion_property.property_id));
                    break;
                }
            }
            break;

            case PREFS_MODULE_LANG:
            {
                ISO639 isoLang;
                isoLang.lang [0] = 'a' + (   nvram_fusion_property.cache_value.lang_value & 0x1F );
                isoLang.lang [1] = 'a' + ( ( nvram_fusion_property.cache_value.lang_value >> 5   ) & 0x1F );
                isoLang.lang [2] = 'a' + ( ( nvram_fusion_property.cache_value.lang_value >> 10  ) & 0x1F ) ;
                if ( nvram_fusion_property.property_id == PREFS_API_LANG_PROPID_ISO639_UI )
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " StarNvramUserSettingMigration : UI Language","isoLang.lang[0]:[%c] isoLang.lang[1]:[%c] isoLang.lang[2]:[%c]" ,
                        isoLang.lang [0],
                        isoLang.lang [1],
                        isoLang.lang [2]));

                    memcpy(&nvram_migration->nvram_general_setting.box_language, &isoLang, sizeof(ISO639));
                }
                else if ( nvram_fusion_property.property_id == PREFS_API_LANG_PROPID_ISO639_AUDIO )
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " StarNvramUserSettingMigration : Audio Language","isoLang.lang[0]:[%c] isoLang.lang[1]:[%c] isoLang.lang[2]:[%c]" ,
                        isoLang.lang [0],
                        isoLang.lang [1],
                        isoLang.lang [2]));
                    memcpy( &nvram_migration->nvram_system_setting.audio_language_1, &isoLang, sizeof(ISO639));
                    SetPreferenceLanguageInCore(LANG_TYPE_AUDIO, PREF1_LANG, &isoLang);
                }
                else if (nvram_fusion_property.property_id == PREFS_API_LANG_PROPID_ISO639_SUBTITLE )
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " StarNvramUserSettingMigration : SubTitle Language","isoLang.lang[0]:[%c] isoLang.lang[1]:[%c] isoLang.lang[2]:[%c]" ,
                        isoLang.lang [0],
                        isoLang.lang [1],
                        isoLang.lang [2]));
                    memcpy(&nvram_migration->nvram_system_setting.subtitle_language_1, &isoLang, sizeof(ISO639));
                    SetPreferenceLanguageInCore(LANG_TYPE_SUBTITLE, PREF1_LANG, &isoLang);
                }
            }
            break;

            case PREFS_MODULE_TERMINAL:
            {
                switch(nvram_fusion_property.property_id)
                {
                    case PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_FORMAT:
                            /**< The picture format is set to 4:3 mode */
                        if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_4_3 << ASPECT_RATIO_SHIFT);
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_4_3;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_PASS_THROUGH;
                        }
                            /**< The picture format is set to 4:3 letterbox mode */
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3L)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_4_3 << ASPECT_RATIO_SHIFT) | DISPLAY_FORMAT_LETTER_BOX;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_4_3;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_LETTER_BOX;
                        }
                            /**< The picture format is set to 16:9 mode */
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9)
                        {
                            nvram_migration->nvram_general_setting.display_type = TV_16_9<<ASPECT_RATIO_SHIFT;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_16_9;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_PASS_THROUGH;
                        }
                            /**< The picture format is set to 4:3 pan & scan mode */
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3PS)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_4_3 << ASPECT_RATIO_SHIFT) | DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_4_3;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
                        }
                          /**< The picture format is set to 4:3 no conversion mode */
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3NC)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_4_3 << ASPECT_RATIO_SHIFT);
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_4_3;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_PASS_THROUGH;
                        }
                            /**< The picture format is set to 16:9 Zoom mode */
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9Z)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_16_9 << ASPECT_RATIO_SHIFT) | DISPLAY_FORMAT_FIT_TO_SCREEN;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_16_9;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_FIT_TO_SCREEN;
                        }
                            /**< The picture format is set to 14:9 Zoom mode */

                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_14_9Z)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_4_3 << ASPECT_RATIO_SHIFT) | DISPLAY_FORMAT_FIT_TO_SCREEN;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_4_3;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_FIT_TO_SCREEN;
                        }
                            /**< The picture format is set to 16:9 Pillarbox mode */

                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX)
                        {
                            nvram_migration->nvram_general_setting.display_type = (TV_16_9 << ASPECT_RATIO_SHIFT) | DISPLAY_FORMAT_PILLAR_BOX;
                            nvram_migration->nvram_hd_setting.aspect_ratio     = TV_16_9;
                            nvram_migration->nvram_hd_setting.display_format	= DISPLAY_FORMAT_PILLAR_BOX;
                        }
                        APISetDisplayType(nvram_migration->nvram_general_setting.display_type>>ASPECT_RATIO_SHIFT);
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Display Type :[%d]" , nvram_migration->nvram_general_setting.display_type));
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_AUDIO_OUTPUT:
                        if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_AUDIO_OUTPUT_STEREO)
                            nvram_migration->nvram_general_setting.audio_routing = AUDIO_NORMAL;
                        else
                            nvram_migration->nvram_general_setting.audio_routing = AUDIO_MONO;
                            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                " StarNvramUserSettingMigration :","Audio routing :[%d]" , nvram_migration->nvram_general_setting.audio_routing));
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_FORMAT_OUTPUT:
                        if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_PCM)
                           nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_HDMI].audioOutputPreference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
                        else if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD)
                           nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_HDMI].audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                        else if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD_PLUS)
                           nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_HDMI].audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
                         else
                            nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_HDMI].audioOutputPreference = DIGITAL_AUDIO_FORMAT_AUTO;
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_PREFERED_OUTPUT_TYPE:
                        /*{0 = SD, 1 = HD}*/
                        if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_OUTPUT_TYPE_SD)
                            nvram_migration->nvram_general_setting.tv_type= 0;
                        else
                            nvram_migration->nvram_general_setting.tv_type= 1;
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_OUTPUT:
                        if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_PCM)
                            nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_IEC958].audioOutputPreference = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
                        else if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD)
                            nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_IEC958].audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
                        else if (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD_PLUS)
                            nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_IEC958].audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
                        else
                           nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_IEC958].audioOutputPreference = DIGITAL_AUDIO_FORMAT_AUTO;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Audio OutputPreference :[%d]" , nvram_migration->nvram_digital_dolby_control.audioOutputPreference));
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_HD_RESOLUTION:
                        if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_480P)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_640X480P<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_640X480P;
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_1920X1080P<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_1920X1080P;
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_1920X1080I<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_1920X1080I;
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_1280X720P<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_1280X720P;
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_1280X720P<<BIT_TO_SHIFT)&RESOLUTION_MASK; /*Need to check*/
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_1280X720P; /*Need to check*/
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_720X576P<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_720X576P;
                        }
                        else if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I)
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = (DR_720X576I<<BIT_TO_SHIFT)&RESOLUTION_MASK;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_720X576I;
                        }
                        else
                        {
                            nvram_migration->nvram_hd_setting.active_video_mode = DR_AUTO;
                            nvram_migration->nvram_hd_setting.pref_res[0] = DR_AUTO;
                        }
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Prefered Resolution :[%d]" , nvram_migration->nvram_hd_setting.pref_res[0]));
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_HD_PICTURE_FORMAT:
                        if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9)
                            nvram_migration->nvram_hd_setting.display_format = DF_PASS_THROUGH;
                        if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX)
                            nvram_migration->nvram_hd_setting.display_format = DF_PILLAR_BOX;
                        if(nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9Z)
                            nvram_migration->nvram_hd_setting.display_format = DF_FIT_TO_SCREEN;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Display Format :[%d]" , nvram_migration->nvram_hd_setting.display_format));
                    break;

					/* HDMI audio delay is not supported in Fusion */
/*                  case PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_OUTPUT_DELAY:*/
                    case PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_AUDIO_OUTPUT_DELAY:
                        nvram_migration->nvram_audio_control.audio_delay = nvram_fusion_property.cache_value.uint32_value/NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            " StarNvramUserSettingMigration :","Audio Delay :[%d]" , nvram_migration->nvram_audio_control.audio_delay));
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_AUTOMATIC_STANDBY_MODE:
                        nvram_migration->nvram_auto_standby_setting.auto_standby_mode = (nvram_fusion_property.cache_value.uint32_value == PREFS_API_TERMINAL_AUTOMATIC_STANDBY_DISABLED) ? 0 : 1;
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_HOURS:
                        nvram_migration->nvram_auto_standby_setting.operating_period_start_time += nvram_fusion_property.cache_value.uint32_value * 100;//if Hr is 21 =>> 2100
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_MINUTES:
                        nvram_migration->nvram_auto_standby_setting.operating_period_start_time += nvram_fusion_property.cache_value.uint32_value ;//conver if Hr 21 and Minuts 30 ==> 1230
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_HOURS:
                        nvram_migration->nvram_auto_standby_setting.operating_period_end_time += nvram_fusion_property.cache_value.uint32_value*100;//if Hr is 21 =>> 2100
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_MINUTES:
                        nvram_migration->nvram_auto_standby_setting.operating_period_end_time += nvram_fusion_property.cache_value.uint32_value;//conver if Hr 21 and Minuts 30 ==> 1230
                    break;

                    case PREFS_API_TERMINAL_PROPID_UINT32_INACTIVITY_PERIOD:
                        nvram_migration->nvram_auto_standby_setting.auto_standby_inactivity_period =  nvram_fusion_property.cache_value.uint32_value; // store as minutes
                    break;

                    default:
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        " StarNvramUserSettingMigration :","No need to do anything for probid :[%d]" , nvram_fusion_property.property_id));

                    break;
                }
            }
            break;

            default:
            break;
        }

}

static void PrintNvramMigraionData( NVRAM_MIGRATION *nvram_migration )
{
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "operating_period_end_time      = %d", nvram_migration->nvram_auto_standby_setting.operating_period_end_time));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "auto_standby_inactivity_period = %d", nvram_migration->nvram_auto_standby_setting.auto_standby_inactivity_period));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "operating_period_start_time    = %d", nvram_migration->nvram_auto_standby_setting.operating_period_start_time));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "auto_standby_mode              = %d", nvram_migration->nvram_auto_standby_setting.auto_standby_mode));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "audio_delay                    = %d", nvram_migration->nvram_audio_control.audio_delay));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "display_format                 = %d", nvram_migration->nvram_hd_setting.display_format));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "active_video_mode              = %d", nvram_migration->nvram_hd_setting.active_video_mode));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "SPDIF audioOutputPreference    = %d", nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_IEC958].audioOutputPreference));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "HDMI audioOutputPreference     = %d", nvram_migration->nvram_digital_dolby_control[DIGITAL_AUDIO_DEVICE_HDMI].audioOutputPreference));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "tv_type                        = %d", nvram_migration->nvram_general_setting.tv_type));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "audio_routing                  = %d", nvram_migration->nvram_general_setting.audio_routing));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "display_format                 = %d", nvram_migration->nvram_hd_setting.display_format));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "aspect_ratio                   = %d", nvram_migration->nvram_hd_setting.aspect_ratio));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "subtitle_language_1            = %c%c%c", nvram_migration->nvram_system_setting.subtitle_language_1.lang[0],
      nvram_migration->nvram_system_setting.subtitle_language_1.lang[1], nvram_migration->nvram_system_setting.subtitle_language_1.lang[2]));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "audio_language_1               = %c%c%c", nvram_migration->nvram_system_setting.audio_language_1.lang[0],
      nvram_migration->nvram_system_setting.audio_language_1.lang[1],nvram_migration->nvram_system_setting.audio_language_1.lang[2]));	
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "box_language                   = %c%c%c", nvram_migration->nvram_general_setting.box_language.lang[0],
      nvram_migration->nvram_general_setting.box_language.lang[1],nvram_migration->nvram_general_setting.box_language.lang[2]));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "subtitle_type_preference       = %d", vram_migration->nvram_general_settingEx.subtitle_type_preference));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "subtitle_preference            = %d", nvram_migration->nvram_general_settingEx.subtitle_preference));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "urgent_mail_on                 = %d", nvram_migration->nvram_general_setting.urgent_mail_on));
   NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Migration ", "banner_timeout                 = %d", nvram_migration->nvram_general_setting.banner_timeout));

}


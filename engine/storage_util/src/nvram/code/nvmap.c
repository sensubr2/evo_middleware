/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file nvram_tlv.c
*  \brief This NvRam modules is resposible for any changes in Nvram module like
*   Increase and decrease of Nvram item or the change in varaiable member size
*   of an item
*  \author Kunal Kishor
*
********************************************************************************/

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
#include "apirtc.h"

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
#include "nvreset.h"
#include "client_cfg.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Macro to check whether the requested size is available for allocation or not */
#define IS_FREE_SPACE_AVAILABLE(offset,size)                   (offset <= size) ? TRUE :FALSE

/* Header size of booked program(E_NV_BOOKED_PROGRAM) */
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
#define BOOKED_PROGRAM_HEADER_SIZE    (14)
#else
#define BOOKED_PROGRAM_HEADER_SIZE    (11)
#endif

#define VARIABLE_ELEMENT_FIRST_INDEX  (0)
#define VARIABLE_ELEMENT_SECOND_INDEX  (1)

/*This value specifies the EPGE_NVRAM_VERSION from which biss_key_type
is added to NVRAM_BISS_CONFIG */

#define NVRAM_VERSION_BISS_KEY_TYPE (43)

/*This specifies the value of EPGE_NVRAM_VERSION in which transfer_threshold is
added to NVRAM_XTV_GENERAL_SETTINGS*/
#define NVRAM_VERSION_FOR_TRANSFER_THRESHOLD 40

/*This specifies the value of EPGE_NVRAM_VERSION in which client_network_index is
added to NVRAM_SATCR_CONFIG*/
#define NVRAM_VERSION_FOR_CLIENT_NETWORK_IDX 54

/*This specifies the value of EPGE_NVRAM_VERSION in which extended info  is
added to lnb_config which contains lnb type and lo3 values to support noth and sounth lnb*/
#define NVRAM_VERSION_FOR_LNB_CONFIG_EX 57
#define NVRAM_VERSION_FOR_IP_CONFIG_CONTROL_EX 75

#define NVRAM_VERSION_FOR_FRONTPANEL_LUMINOSITY_STANDBY_CONTROL  44

/*  This value specifies the EPGE_NVRAM_VERSION in which user_settings_update_emm_id
is added to NVRAM_GENERAL_SETTINGS_EX */
#define NVRAM_VERSION_USER_SETTINGS_UPDATE_EMMID (46)

/* This specifies the value of EPGE_NVRAM_VERSION in which audio preference
(by language or by type) is added to NVRAM_SYSTEM_SETTINGS */
#define NVRAM_VERSION_FOR_AUDIO_PREFERENCE (79)

#define NVRAM_VERSION_MASTER_LOCK_STATUS (84)

/* This specifies the value of EPGE_NVRAM_VERSION in which activation status
 is added to NVRAM_MOCA_SETTINGS */
#define NVRAM_VERSION_FOR_MOCA_SETTINGS (87)

/* This specifies the value of EPGE_NVRAM_VERSION in which UUID of media server
 is added to MEDIASERVER_SETTINGS */
#define NVRAM_VERSION_FOR_MEDIASERVER_SETTINGS (89)

/*This property is used to know if settings stored in box have been pushed
 to cloud/headend.*/
#define NVRAM_VERSION_CLOUD_SYNC_FLAG (85)

/*This specifies the value of EPGE_NVRAM_VERSION in which epg_transparency_level
is added to NVRAM_GENERAL_SETTINGS_EX*/
#define NVRAM_VERSION_EPG_TRANSPARENCY_LEVEL (94)

/*This specifies the value of EPGE_NVRAM_VERSION in which home_screen_timeout
is added to NVRAM_GENERAL_SETTINGS_EX*/
#define NVRAM_VERSION_HOME_SCREEN_TIMEOUT (95)

/*This specifies the value of EPGE_NVRAM_VERSION in which gen_purpose_flags
is added to NVRAM_GENERAL_SETTINGS_EX*/
#define NVRAM_VERSION_GEN_PUPOSE_FLAGS (99)

#ifdef FEATURE_GLOBAL_SEARCH
#define SOURCE_MASK_GROUP               (0x000000100)

#define RESULT_ELEMENT_TYPE_INDIVIDUAL  (0x00000001)
#define RESULT_ELEMENT_TYPE_GROUP       (0x00000002)
#endif

static GENERIC_MAPPER_INFO *f_nv_mapper_info = NULL;

static STATUS InitializeMapper(void);

static void FinalizerMapper(void);

static STATUS ComapareAndDoNvramMapping(void);

static void CompareStructSchema(_in_ TABLE_HEADER_T *nv_hdr,_in_out_ NV_MAP_EVENT *map_event);

static BOOLEAN IsMemeberAddedOrDelete(_in_ TABLE_HEADER_T *hdr,_in_ TABLE_HEADER_T *nv_hdr);

static BOOLEAN IsItemChanged(_in_ TABLE_HEADER_T *hdr,_in_ TABLE_HEADER_T *nv_hdr);

static STATUS UpdateNvram(void);

static STATUS RunItemIDSpecificMapper(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input);

static STATUS CopyDataFromSourceToDest(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input);

static void CompleteMapper(_in_ UBYTE *data, _out_ UBYTE *item_data , _in_ USHORT item_size);

static void InitChangedItem(UBYTE *item_data);

static void AddFrontPanelField(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

static void VerifyAndAppenedNewStructure(void);

static STATUS ResetItemRecords(_in_ USHORT item_id ,_in_ UBYTE *data, _in_ USHORT client_idx,
    _in_ USHORT rec_count, USHORT _in_ dsize);

static STATUS InitDefaultValuesInBuffer( _in_ USHORT itemID,
    _in_ USHORT client_index ,_in_out_ UBYTE *buff, _in_out_ USHORT *offset );

static void InitEntryPointsToDefaults(_in_ USHORT client_index,
    _in_out_ UBYTE *buff, _in_out_ USHORT *offset );

static void InitDolbyDigitalSettings( _in_ USHORT audioDeviceType,
    _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitAudioControl( _in_ USHORT client_index, _in_out_ UBYTE *buff,
    _in_out_ USHORT *offset);

static void InitNetworkConfigToDefaults( _in_ USHORT client_index,
    _in_out_ UBYTE* buff, _in_out_ USHORT *offset);

#ifdef FEATURE_IP_SUPPORT
static void InitOctServerInfo( _in_ USHORT oct_server_index, _in_out_ UBYTE* buff,
    _in_out_ USHORT *offset);
#endif

static void InitXTVGeneralSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitEPGBuffer(_in_ USHORT client_index , _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitLNB(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitNetworkInfo(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitOtherNwServices(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitIpControl(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

#ifdef FEATURE_AUTO_STANDBY
static void InitAutoStandby(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif

static void InitPPCConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitCardSlotPPVData(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitBookedPrgram(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitCurrencyFormat(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitDuCfg(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitDuDiaganostic(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitBookedProgramHistory(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSearchHistory(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitGirgitEMM(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSEConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitPrepaidServiceExpirationConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSatCR(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitEpgSrvListInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitStorageDevice(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitScrSaverSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitFrontEndType(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitBissConfig(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitReturnPathConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitPsbSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitPinControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitAutoFavSupressedGenre(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitStorageDeveiceControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitProfileServiceList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitGeneralSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSecondaryPinControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitializeScartSetting(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset);

static void InitializeEDIDConfig(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset);


static void InitializeHDSetting(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset);

static void InitUserMonitering(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset);

/* Generic Mapper Related Static Functions Start */
static void RunGenericMapper(_in_ USHORT cur_nv_map_id, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void MapNVRAMOnsChecksum(void);

static void CheckAndWriteChecksum(NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer);

static void MapStartEntryPointIndex(void);

static void Map_display_type(void);

static void MapFrontEndType(void);

static void InitGeneralSettingsEx(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitEpgPrefLangSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static STATUS MapBookedProgramHeader(void);

static STATUS AllocateMemoryForMapper(_in_ USHORT required_size);

static USHORT CalculateSizeForAllocation(void);

static void SetActiveFlagByDefaultInWifiInformation(void);

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
static STATUS MapTlvSignature(void);
#endif

static void InitializeServerURLInfo(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitFrontEndConfiguration(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitNetworkConnectionPath(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitCustomOSDSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitAppMenuBlockConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitUpnpDeviceSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

static void InitBTAdapterDeviceSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

static void InitRecommendationSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

static void InitMOCASettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

static void  InitWifiAPConfigParams(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset);

/* EULA - End User License Agreement */
static void InitEULASettings(_in_ USHORT eula_client_index, _in_out_ UBYTE *buffer, _in_out_ USHORT *offset);
static void InitNUANCESettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static STATUS ReInitializeMapper(void);

static BOOLEAN IsNvramItemAlreadyReset(_in_ E_NVRAM_ITEM_ID item_id, _in_ ULONG field_reset_mask, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void InitActiveVideoOutputPorts(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
static void InitCustomPlaybackControlSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSystemSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void MapSystemSettings(_in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateAudioVolumeLevel(_out_ BYTE *volume_level, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateLineStandard(_out_ UBYTE *line_standard, _out_ UBYTE *video_standard,
    _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateAudioPrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateSubtitlePrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateCompositeVideoOutput(_out_ UBYTE *channel_mode,
    _out_ UBYTE *channel_number, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateFreezeFrameMode(_out_ UBYTE *video_stop_mode, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void UpdateAudioPreference(_out_ UBYTE *aud_preference, _in_ NVRAM_RESET_SETTINGS *reset_items);

static void ConvertAudioValueToAudioPercentage(_in_ BYTE leftLevel, _in_ BYTE rightLevel,
    _in_ BYTE minLevel, _in_ BYTE maxLevel, _out_ BYTE* percentage_level);

static void AddNewMemberToBISSConfig(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr,
    UBYTE prev_format_version);

static void ModifyXTVGeneralSettings(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version);

static void AddContentTransferThresholdbitToXTVGenSetting(UBYTE *data, TABLE_HEADER_T nv_hdr);

static void ModifySATCRConfig(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version);

static void ModifyLNBConfig(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version);
static void ModifyIPConfigControl(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version);

static void AddNewMemberToLNBConfig(UBYTE *data, TABLE_HEADER_T nv_hdr);
static void AddNewMemberToIPConfigControl(UBYTE *data, TABLE_HEADER_T nv_hdr);

static void AddClientNetworkIndexbitToSATCRConfig(UBYTE *data, TABLE_HEADER_T nv_hdr);

static void AddActivationStatusToMoCASettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void AddMediaserverUUIDToMediaserverSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);
#endif
static void InitLNBConnectionConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

#ifdef FEATURE_EPG_ADS
static void InitEpgAdsConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif

#ifdef FEATURE_GLOBAL_SEARCH
static void MapGlobalSearchHistory(void);
#endif

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
static void MapPPVHistory(void);
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
static void InitAccountBalanceInfoEx(_in_out_ UBYTE *data, _in_out_ USHORT *offset);
#endif
static void InitAccountBalanceInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif /* FEATURE_ACCOUNT_BALANCE */

static void InitLowBalanceInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
static void InitAdultFilteringSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
static void InitBlockedServiceCategoryList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
static void AddItemToGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version);
static void AddItemToSystemSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version);
static void AddItemToMoCASettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version);

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void AddItemToMediaserverSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version);
#endif
static void AddAudioPreferencetoSysSettings(UBYTE *data, TABLE_HEADER_T nv_hdr);

static void AddUserSettingsUpdateEmmIdtoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

static void AddMasterLockStatustoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

static void AddCloudSyncStatustoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

static void AddEPGTransparencyLeveltoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

static void AddHomeScreenTimeouttoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
static void InitUnifiedContentIdentifier(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif

static void InitCustomServices(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset);
static void InitBoxPurchaseMode(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSDOSDSafeArea(_out_ UBYTE *buff, _in_out_ USHORT *offset);

#ifdef ENABLE_ADV_REMIND_SUPPORT
static void InitReminderAttributes(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#ifdef FEATURE_TIME_BASED_BLOCK
static void InitTimeBasedBlockConfig(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif

static void InitPPVConfiguration(_out_ UBYTE *buff, _in_out_ USHORT *offset);

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void InitMediaServerSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif

#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
static void MapRegionInfo(void);
static STATUS GetCountryFromBouquetIdStoredInNvram(_out_ COUNTRY_CODE *country_code);
#endif
static void InitParentalSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitSatCRExtendedSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitHouseHoldInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitDAIInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitIpcSwImageInfoList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitLocalPvrEnableStatusInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitOAuthInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
static BOOLEAN DoesLeftReminderEventStartFirst(_in_ UBYTE *reminder_recs, _in_ USHORT left_index, _in_ USHORT right_index, _in_ USHORT rec_size);
static void CopyArray(_in_ USHORT num_rec, _in_ USHORT rec_size, _in_ UBYTE *source_rec, _out_ UBYTE *dest_recs);
static void SortMerge(_in_ int iLeft, _out_ int iRight, _in_ int iEnd,
        _in_ USHORT rec_size, _in_ UBYTE *reminder_recs, _out_ UBYTE *sorted_reminder_recs);
static void GenerateSortedList(_in_ USHORT num_rec, _in_ USHORT rec_size,
        _in_ UBYTE *reminder_recs, _out_ UBYTE *sorted_reminder_recs);
static ITEM_RECORDS_COUNT_CHANGE GetChangeInRecordsCount(_in_ USHORT cd_rec_cnt, _in_ USHORT nv_rec_cnt);
static void GetBookedProgramChangedRecordType(_out_ BOOKED_PROGRAM_ITEM_CHANGE_TYPE *changed_record);
static STATUS CopyNextValidReminder(_in_ USHORT offset, _in_ USHORT reminder_data_offset,
        _in_ UBYTE *item_data, _in_ USHORT data_size ,_out_ UBYTE *reminder_data);
static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time);
static BOOLEAN IsValidReminder(_in_ UBYTE *item_data);
static USHORT GetNvReminderCount(UBYTE *data);
static USHORT BuildValidReminderList(_in_ UBYTE *data, _in_ UBYTE *reminder_data);
static STATUS CopyReminders(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input);
static STATUS RunBookedProgramMapper(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input);
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */
static void MapLnb22KHzInfo(void);
static USHORT SetCloudSyncFlag(void);
#ifdef ALIGN_WITH_OVP
static void ResetXTVGeneralSettingsItem(void);
static void UpdateBoxLanguageFromCustomOSDLanguage(void);
static void EnableWifiByDefaultInWifiInformation(void);
static void UpdateDolbyPreferenceInDolbySettings(void);
#endif
static void AddGenPurposeFlagsToGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr);

/* Generic Mapper Related Static Functions End */

static void InitODUReprogramInfo(_in_out_ UBYTE *buff, USHORT *offset);

static void InitRtnInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitDCSSSLNBInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void updateSatcrDefaultConfiguration(void);

static void updateNumRecInFrontEndConfig(void);

static void InitOnScreenLangEnable(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitNoSignalDescData(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitPeriodicRebootInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitChannelSegmentationInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

static void InitPAITTransponderListVersionInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);

#ifdef FEATURE_HDMI_CEC_SUPPORT
static void InitCECSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

/*************************************External Functions Exposed*****************************************/

STATUS NVMAP_Start(_in_ ULONG mapper_to_run)
{
    STATUS status                      = ERROR;
    BOOLEAN is_hdr_corrupted           = FALSE;
    BOOLEAN is_data_size_invalid       = FALSE;
    BOOLEAN is_hdr_mapper_executed     = FALSE;
#ifdef FEATURE_FFS
    FFS_ERROR ffs_status               = FFS_ERR_OK;
#endif
    GENERIC_MAPPER_INFO nv_mapper_info = {0};

    f_nv_mapper_info = &nv_mapper_info;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVMAP_Start()","Entry"));
    status = InitializeMapper();
    if (OK == status)
    {
#ifdef FEATURE_FFS
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVMAP_Start ","init old_nvram_area[%d],old_nvram_size[%d]",
                   f_nv_mapper_info->old_nvram_area,f_nv_mapper_info->old_nvram_size));
        ffs_status = NvUtil_BackUpNvRAMData(FILE_TYPE_TLV, f_nv_mapper_info->old_nvram_area,
                                            f_nv_mapper_info->old_nvram_size );
#endif
        if (IS_HEADER_MAPPER_NEEDS_TO_RUN(mapper_to_run))
        {
            /* Run internal header mapper on boot-up */
            status = NvMap_TLVHeaderMapper();
            is_hdr_mapper_executed = TRUE;
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVMAP_Start ","HEADER_MAPPER_NEEDS_TO_RUN"));
        }

        if ((OK == status) && (IS_DATA_MAPPER_NEEDS_TO_RUN(mapper_to_run)))
        {
            /* Run internal data mapper on boot-up */
            status = NvMap_TLVDataMapper(is_hdr_mapper_executed);
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVMAP_Start ","DATA_MAPPER_NEEDS_TO_RUN"));
        }

        /* Write data into Nvram */
        if (OK == status)
        {
            status = UpdateNvram();
        }

        if (OK == status)
            status = NVRAM_CreateAndVerifyMapTable(f_nv_mapper_info->new_offset, &is_hdr_corrupted,&is_data_size_invalid);

        if (is_hdr_corrupted || is_data_size_invalid)
            status = ERROR;

        /* if the project has specific requirement .it could be called below.
           update nvram version */
        if (OK == status)
            NvUtil_UpdateNVRAMVersion();

#ifdef FEATURE_FFS
        if ((FFS_ERR_OK == ffs_status) || (FFS_ERR_FILE_EXISTS == ffs_status))
        {
            ffs_status= FFSINFDelete((UBYTE*) NVRAM_FFS_TLV_FILE_NAME);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVMAP_Start "," FFSINFDelete %d", status));
        }
#endif
    }

    FinalizerMapper();
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVMAP_Start "," %d", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVMAP_Start()","Exit"));

    return status;
}

/* This functions performs the data mapping if the NVRAM version has changed or when header of an item is corrupted */
STATUS NvMap_TLVDataMapper(_in_ BOOLEAN is_hdr_mapper_executed)
{
    STATUS status = OK;

    if (is_hdr_mapper_executed)
    {
        /* ReInitialise Mapper */
        status = ReInitializeMapper();
    }

    if (OK == status)
    {
        /* Allocate Memory For New Nvram Area Equal to Code Size */
        /*calculate the required size for current Nvram  */
        f_nv_mapper_info->new_nvram_size = NVRAM_GetCodeSize();
        status = AllocateMemoryForMapper(f_nv_mapper_info->new_nvram_size);
    }

    /* compare each item present in nvram with descriptor present in the code */
    if (OK == status)
    {
        status = ComapareAndDoNvramMapping();
    }

    if (OK == status)
    {
        /* check either new element need to be added which is not present
           in Nvram */
        VerifyAndAppenedNewStructure();
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_TLVDataMapper "," %d", status));
    return status;
}

STATUS NvMap_RunInternalMapper(_in_ NVRAM_RESET_SETTINGS *reset_items)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    BOOLEAN is_item_reset = FALSE;

    status = NVRAM_GetGeneralSettings(&general_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_RunInternalMapper ",
        "Status of NVRAM_GetGeneralSettings %d", status));

    /*  If the general settings is corrupted then the ffs_list_start_index will
        be reset to zero.  In that case all of the generic mappers will be run
        unintentionally.  To avoid this the following condition is in place.
        If the general settings item is corrupted then we will run only specific
        mappers that are not dependent on the general settings.
     */
    if ((NvRecover_IsItemMarkedForRecovery(E_NV_GENERAL_SETTINGS) == TRUE) ||
        (status == NSTATUS_ERROR_CSUM))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_RunInternalMapper ",
            "Header / Data corruption detected for the  E_NV_GENERAL_SETTINGS"));

        MapNVRAMOnsChecksum();

        is_item_reset = IsNvramItemAlreadyReset(E_NV_FRONT_END_TYPE, E_NV_ALL_FIELD_MASK, reset_items);
        if (FALSE == is_item_reset)
        {
            MapFrontEndType();
        }
    }
    else if (OK == status)
    {
        if ((general_settings.ffs_list_start_index & GENERIC_MAPPER_MASK) != GENERIC_MAPPER_VALUE_CURRENT)
        {
            /* ffs_list_start_index value in general settings is used as
               mapper id - This mappers will be used for data conversions alone */
            RunGenericMapper(general_settings.ffs_list_start_index,reset_items);

            status = NvMap_UpdateInternalMapperIndex();
        }
    }

    return status;
}

/* Below function performs the TLV Header mapping if there is changes in TLV version */
STATUS NvMap_TLVHeaderMapper(void)
{
    STATUS status                   = ERROR;
    USHORT offset                   =  0;
    USHORT required_memory          =  0;
    NVRAM_HEADER_INFO nv_version    = {0};
    BYTE data[NVRAM_HEADER_INFO_SZ] = {0};
    TABLE_HEADER_T nv_hdr           = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_TLVHeaderMapper",""));

    status = NVRAM_GetTlvVersionInfo(&nv_version);

    if ((status == OK) && (nv_version.tlv_version < EPGE_TLV_VERSION))
    {
        required_memory = CalculateSizeForAllocation();
        status = AllocateMemoryForMapper(required_memory);
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        if ((status == OK) && (nv_version.tlv_version <= TLV_SIGNATURE_VERSION))
        {
            status = MapTlvSignature();
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_TLVHeaderMapper ","MapTlvSignature status[%d] ",status));
        }
#else
        if (required_memory <= f_nv_mapper_info->old_nvram_size)
        {
            /* Read the old nvram area into new nvram area */
            memcpy(f_nv_mapper_info->new_nvram_area, f_nv_mapper_info->old_nvram_area,required_memory);
            f_nv_mapper_info->new_offset = required_memory;
        }
#endif

        if ((status == OK) && (nv_version.tlv_version <= BOOKED_PROGRAM_VESRION))
        {
            status = MapBookedProgramHeader();
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_TLVHeaderMapper ","MapBookedProgramHeader status[%d] ",status));
        }

        if (status == OK)
        {
            nv_version.tlv_version = EPGE_TLV_VERSION;
            NvUtil_NVRAMHeaderInfoToBuffer(data, &nv_version);
            status = NvUtil_BufferToHeader(f_nv_mapper_info->new_nvram_area + offset, &nv_hdr);
            if (OK == status)
            {
                SET_INUSE(&data[0], 1);
                SET_CHECKSUM(&data[0], CheckSum(data, nv_hdr.dsize));
                memcpy(f_nv_mapper_info->new_nvram_area + nv_hdr.hsize, data, nv_hdr.dsize);
            }
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_TLVHeaderMapper ","status[%d] ",status));
    return status;
}

STATUS NvMap_UpdateInternalMapperIndex()
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = NVRAM_GetGeneralSettings(&general_settings);
    if (OK == status)
    {
        general_settings.ffs_list_start_index = ((general_settings.ffs_list_start_index & PVR_TO_DVRLITE_MAPPER_MASK) |
                                                  GENERIC_MAPPER_VALUE_CURRENT);
        status = NVRAM_PutGeneralSettings(&general_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvMap_UpdateInternalMapperIndex"," status [%d] ",status));
    return status;
}

/*************************STATIC FUCTION************************************/

static STATUS AllocateMemoryForMapper(_in_ USHORT required_size)
{
    STATUS status = ERROR;

    f_nv_mapper_info->new_nvram_area = (UBYTE *)APIMalloc((size_t)required_size);
    f_nv_mapper_info->new_nvram_size = required_size;

    if (NULL != f_nv_mapper_info->new_nvram_area)
    {
        memset((void *)f_nv_mapper_info->new_nvram_area, 0x00,
               (size_t)f_nv_mapper_info->new_nvram_size);
        status = OK;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"AllocateMemoryForMapper","Size allocated [%d],status[%d]",required_size,status));
    return (status);
}

static USHORT CalculateSizeForAllocation(void)
{
    USHORT item_id       = 0;
    USHORT required_size = 0;

    required_size = NVRAM_GetNvSize();
    for (item_id = 0; item_id < E_NV_ALL_ITEM; item_id++)
    {
         if (NVRAM_IsItemAvailable(item_id))
         {
              required_size += TLV_SIGN_LENGTH;
         }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CalculateSizeForAllocation","Size returned [%d]",required_size));
    return required_size;
}

/* This function will free the old nvram memory,allocate and assign memory of size new_offset to old nvram memory,copy the contents of new nvram memory
to old nvram memory then memset the new nvram memory to 0's, also resets the new and old offsets */
static STATUS ReInitializeMapper(void)
{
    STATUS status = OK;
    /* Free previously allocated old nvram memory */
    API_MEM_FREE(&f_nv_mapper_info->old_nvram_area);

    f_nv_mapper_info->old_nvram_size = f_nv_mapper_info->new_offset;
    /* Allocate new nvram memory */
    f_nv_mapper_info->old_nvram_area = (UBYTE*)APIMalloc((size_t)f_nv_mapper_info->old_nvram_size);

    if (NULL != f_nv_mapper_info->old_nvram_area)
    {
        /* Copy data from new nvram area to old nvram area for data mapper */
        memcpy(f_nv_mapper_info->old_nvram_area, f_nv_mapper_info->new_nvram_area, f_nv_mapper_info->old_nvram_size);
        /* Free the Memory Allocated For New Nvram Area */
        API_MEM_FREE(&f_nv_mapper_info->new_nvram_area);
        f_nv_mapper_info->new_nvram_size = 0;
        f_nv_mapper_info->new_offset     = 0;
        f_nv_mapper_info->old_offset     = 0;
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"ReInitializeMapper","f_nv_mapper_info->old_nvram_area is NULL,APIMalloc Failed"));
        status = ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ReInitializeMapper"," status[%d] ",status));
    return status;
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* This function adds TLV Sign to the header of all valid NVRAM items and Updates the map table for corresponding items */
static STATUS MapTlvSignature(void)
{
    STATUS status           = ERROR;
    UBYTE  *write_buff      = f_nv_mapper_info->new_nvram_area;
    UBYTE  *read_buff       = f_nv_mapper_info->old_nvram_area;
    const UBYTE * tlv_sign  = NULL;
    USHORT item             = 0;
    USHORT data_size        = 0;
    USHORT *write_offset    = &(f_nv_mapper_info->new_offset);
    USHORT  read_offset     = 0;
    USHORT item_size        = 0;
    TABLE_HEADER_T nv_hdr   = {0};
    TABLE_INFO_T table_info = {0};

    *write_offset           = 0;

    tlv_sign = NVRAM_GetHardcodedTLVSign();

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"MapTlvSignature()","Entry"));


    for ( ; item < E_NV_ALL_ITEM ; item++)
    {
        status = NVRAM_GetMaptableInfo(item , &table_info);
        if (OK == status && table_info.doffset)
        {
            /* Read current header offset */
            read_offset = table_info.hoffset;
            /* Read header from old nvram area */
            status = NvUtil_BufferToLegacyHeader(read_buff + read_offset, &nv_hdr);
            item_size = (nv_hdr.hsize + TLV_SIGN_LENGTH) + (nv_hdr.dsize * nv_hdr.no_of_rec);

            if (OK == status)
            {
                if (IS_FREE_SPACE_AVAILABLE((*write_offset + item_size) , f_nv_mapper_info->new_nvram_size))
                {
                    /* Add tlv Signature */
                    memcpy(nv_hdr.tlv_sign, tlv_sign, TLV_SIGN_LENGTH);
                    /* Add the tlv signaurte size */
                    nv_hdr.hsize += TLV_SIGN_LENGTH;
                    /* Read current data offset */
                    read_offset   = table_info.doffset;
                    /* Update header offset */
                    table_info.hoffset = *write_offset;
                    /* Update the header check-sum and write back to new nvram area */
                    NvUtil_UpdateHeader(write_buff, write_offset, &nv_hdr);
                    /* Update data offset */
                    table_info.doffset = *write_offset;
                    /* Calculate data size */
                    data_size = nv_hdr.dsize * nv_hdr.no_of_rec;
                    /* Copy data to new nvram area */
                    memcpy(write_buff + *write_offset, read_buff + read_offset, data_size);
                    /* Update Map Table with new header and data offset */
                    NVRAM_SetMaptableInfo(item , &table_info);
                    *write_offset += data_size;
                }
                else
                {
                    status = ERROR;
                    break;
                }
            }
            else
            {
                /* Remove entry from Map Table for the item whose header got corrupted.*/
                table_info.hoffset = 0;
                table_info.doffset = 0;
                NVRAM_SetMaptableInfo(item , &table_info);
            }
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"MapTlvSignature ","status[%d]",status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"MapTlvSignature()","Exit"));

    return status;
}
#endif

static STATUS UpdateNvram()
{

    STATUS status = ERROR;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    status = APIRequestNVRAM(EPG_AREA_NVRAM, f_nv_mapper_info->new_offset);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UpdateNvram"," APIRequestNVRAM status [%d] nv_new_size [%d]",
        status, f_nv_mapper_info->new_offset));

    if (OK == status)
    {
        /*Update the Nvram with latest data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
        NvUtil_GetItemNameFromNonTLVItemId(NV_ALL_USER_SETTINGS, nv_item_name);
        status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM, 0, (USHORT)f_nv_mapper_info->new_offset,
           (void *)f_nv_mapper_info->new_nvram_area, nv_item_name);
#else
        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)f_nv_mapper_info->new_offset,
            (void *)f_nv_mapper_info->new_nvram_area);
#endif
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UpdateNvram","APIWriteNVRAM status [%d] ", status));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UpdateNvram ","APIWriteNVRAM status [%d] ", status));
    return status;
}

static STATUS ComapareAndDoNvramMapping(void)
{
    STATUS status           = ERROR;
    USHORT item_size        = 0;
    USHORT nv_offset        = 0;
    USHORT data_size        = 0;
    UBYTE *item_data        = NULL;
    NV_MAP_EVENT map_event  = MAP_EVENT_NONE;
    TABLE_HEADER_T nv_hdr   = {0};
    NV_ITEM_DESC nvram_desc = {0};

    while (nv_offset < f_nv_mapper_info->old_nvram_size)
    {
        status = NvUtil_BufferToHeader(f_nv_mapper_info->old_nvram_area + nv_offset, &nv_hdr);
        if (OK != status)
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"ComapareAndDoNvramMapping",
                "Nvram is corrupted No chance of recovery , Box will go to FTI"));
            break;
        }
        item_size = nv_hdr.hsize + (nv_hdr.dsize * nv_hdr.no_of_rec);

        CompareStructSchema(&nv_hdr, &map_event);
        if ((map_event != MAP_EVENT_NONE) && (map_event != MAP_EVENT_DELETE_STRUCTURE))
        {
            /* from code descriptor*/
            NVRAM_GetDescriptorByItemID(nv_hdr.tag, &nvram_desc);
            data_size = (DEFAULT_HEADER_SZ + (nvram_desc.var_len*NVRAM_SHORT)) +
                (nvram_desc.size * nvram_desc.no_of_rec);
            item_data = (UBYTE *)APIMalloc(data_size);
            if (!item_data)
            {
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"ComapareAndDoNvramMapping"," APIMalloc fails[%d]", item_size));
                status = ERROR;
                break;
            }
        }

        switch (map_event)
        {
        case MAP_EVENT_NONE:
            data_size = item_size;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ComapareAndDoNvramMapping ","No Mapper is required nv_hdr.tag [%d]",
                nv_hdr.tag));
            break;

            /*Need not do any thing only skip the memory */
        case MAP_EVENT_DELETE_STRUCTURE :
            data_size = 0;
            break;

        default :
            CompleteMapper(f_nv_mapper_info->old_nvram_area + nv_offset, item_data, data_size);
            if ((map_event & MAP_EVENT_NEW_MEMBER_ADDITION) == MAP_EVENT_NEW_MEMBER_ADDITION)
                InitChangedItem(item_data);
            break;
        }

        if (item_data != NULL)
        {
            memcpy((void *)(f_nv_mapper_info->new_nvram_area + f_nv_mapper_info->new_offset),
                (void *)item_data, data_size);
            f_nv_mapper_info->new_offset += data_size;

            API_MEM_FREE(&item_data);
        }
        else if (data_size)
        {
            memcpy((void *)(f_nv_mapper_info->new_nvram_area + f_nv_mapper_info->new_offset),
                (void *)(f_nv_mapper_info->old_nvram_area + f_nv_mapper_info->old_offset),
                data_size);
            f_nv_mapper_info->new_offset += data_size;
        }

        f_nv_mapper_info->old_offset += item_size;
        nv_offset += item_size;

        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ComapareAndDoNvramMapping ",
            " nv_hdr.tag [%d] old_offset [%d] new_offset=[%d]",
            nv_hdr.tag,
            f_nv_mapper_info->old_offset,
            f_nv_mapper_info->new_offset));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ComapareAndDoNvramMapping"," status %d", status));
    return status;
}

static void CompareStructSchema(_in_ TABLE_HEADER_T *nv_hdr, _in_out_ NV_MAP_EVENT *map_event)
{
    STATUS status = ERROR;
    TABLE_HEADER_T hdr = {0};

    *map_event = MAP_EVENT_NONE;
    status = NVRAM_CreateHeaderByItemID(nv_hdr->tag, &hdr);
    if (OK == status)
    {
        if (TRUE == IsItemChanged(&hdr, nv_hdr))
            *map_event = MAP_EVENT_ITEM_CHANGED;

        if (TRUE == IsMemeberAddedOrDelete(&hdr, nv_hdr))
            *map_event |= MAP_EVENT_NEW_MEMBER_ADDITION;
    }
    else
    {
        *map_event = MAP_EVENT_DELETE_STRUCTURE;
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompareStructSchema "," nv_hdr.tag [%d] map_event=[%d]",
        nv_hdr->tag , *map_event));
}

static BOOLEAN IsMemeberAddedOrDelete(_in_ TABLE_HEADER_T *hdr, _in_ TABLE_HEADER_T *nv_hdr)
{
    BOOLEAN item_changed = FALSE;
    USHORT nv_fixed_size = 0;
    USHORT code_fixed_size = 0;
    USHORT nv_var_count = 0;
    USHORT code_var_count = 0;

    code_var_count = (hdr->hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;
    nv_var_count = (nv_hdr->hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;

    if (code_var_count != nv_var_count)
    {
        item_changed = TRUE;
    }
    else
    {
        nv_fixed_size = nv_var_count ? nv_hdr->var_ele_offset[0] : nv_hdr->dsize;
        code_fixed_size = code_var_count ? hdr->var_ele_offset[0] : hdr->dsize;

        if (nv_fixed_size != code_fixed_size)
            item_changed = TRUE;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsMemeberAddedOrDelete","item_changed [%d] hdr.tag=[%d] ",
        item_changed, hdr->tag));
    return item_changed;
}


static BOOLEAN IsItemChanged(_in_ TABLE_HEADER_T *hdr, _in_ TABLE_HEADER_T *nv_hdr)
{
    BOOLEAN item_changed = FALSE;
    UBYTE var_idx = 0;
    USHORT var_count = 0;
    USHORT nv_var_size = 0;
    USHORT code_var_size = 0;

    if (nv_hdr->no_of_rec != hdr->no_of_rec)
        item_changed = TRUE;

    if (!item_changed)
    {
        var_count = (nv_hdr->hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;

        for (var_idx = 1; var_idx <= var_count; var_idx++)
        {
            if (var_idx == var_count)
            {
                nv_var_size = nv_hdr->dsize - nv_hdr->var_ele_offset[var_idx -1];
                code_var_size = hdr->dsize - hdr->var_ele_offset[var_idx -1];
            }
            else
            {
                nv_var_size = nv_hdr->var_ele_offset[var_idx] - nv_hdr->var_ele_offset[var_idx - 1];
                code_var_size = hdr->var_ele_offset[var_idx] - hdr->var_ele_offset[var_idx - 1];
            }

            if (code_var_size != nv_var_size)
            {
                item_changed = TRUE;
                break;
            }
        }/*End of for loop*/
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsVarCountChanged ","item_changed [%d] hdr.tag=[%d] ",
        item_changed, hdr->tag));
    return item_changed;
}


static STATUS InitializeMapper(void)
{
    STATUS status = ERROR;

    f_nv_mapper_info->old_nvram_size = NVRAM_GetNvSize();

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitializeMapper "," nv_old_size = [%d]",f_nv_mapper_info->old_nvram_size));

    /*Read the old NVRAM and copy the data */
    status = NvUtil_AllocateAndReadNVRAM(&f_nv_mapper_info->old_nvram_area,
                                          0, f_nv_mapper_info->old_nvram_size);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitializeMapper ","status=[%d] ", status));
    return status;
}

static void FinalizerMapper(void)
{
    API_MEM_FREE(&f_nv_mapper_info->old_nvram_area);
    API_MEM_FREE(&f_nv_mapper_info->new_nvram_area);
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM

/* This function can be moved nvutil.c  */
static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time)
{
    STATUS status = 0;
    LONG  difference = 0;
    ULONG time_ansi_1 = 0;
    ULONG time_ansi_2 = 0;

    status = APINdsTimeToAnsiTimeType(&ref_time, &time_ansi_1);
    status |= APINdsTimeToAnsiTimeType(&act_time, &time_ansi_2);

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */
    if (OK == status)
        difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    return difference;
}

static BOOLEAN DoesLeftReminderEventStartFirst(_in_ UBYTE *reminder_recs, _in_ USHORT left_index,
        _in_ USHORT right_index, _in_ USHORT rec_size)
{
    BOOLEAN start_first = FALSE;
    USHORT start_date_offset = NVRAM_BYTE + NVRAM_SHORT + NVRAM_DVB_EVENT_REF_SZ
        + NVRAM_SHORT + (NVRAM_BYTE*2) + NVRAM_SHORT;
    USHORT start_time_offset = start_date_offset + NVRAM_SHORT;
    USHORT *start_date = NULL;
    ULONG *start_time = NULL;
    NDS_TIME left_evt_start_time = {0};
    NDS_TIME right_evt_start_time = {0};

    start_date = (USHORT *) (reminder_recs + (left_index * rec_size) + start_date_offset);
    start_time = (ULONG *) (reminder_recs + (left_index * rec_size) + start_time_offset);
    left_evt_start_time.mjd = *start_date;
    left_evt_start_time.mutc = *start_time;

    start_date = (USHORT *)(reminder_recs + (right_index + rec_size) + start_date_offset);
    start_time = (ULONG *) (reminder_recs + (right_index + rec_size) + start_time_offset);
    right_evt_start_time.mjd = *start_date;
    right_evt_start_time.mutc = *start_time;

    if (CalculateTimeDiff(left_evt_start_time, right_evt_start_time) <= 0)
        start_first = TRUE;

    return start_first;
}

static void CopyArray(_in_ USHORT num_rec, _in_ USHORT rec_size, _in_ UBYTE *source_rec, _out_ UBYTE *dest_recs)
{
    USHORT i = 0;
    USHORT offset = 0;

    for (i = 0; i < num_rec; i++)
    {
        offset = i * rec_size;
        memcpy((dest_recs + offset), (source_rec + offset), rec_size);
    }
}

/* Left run is source[iLeft :iRight-1].*/
/* Right run is source[iRight:iEnd-1  ].*/
/* to make use of this function for other use cases, just add record type and based on that lef head and right head value can be comapred */
static void SortMerge(_in_ int iLeft, _out_ int iRight, _in_ int iEnd,
        _in_ USHORT rec_size, _in_ UBYTE *src_recs, _out_ UBYTE *dest_recs)
{
    USHORT i = iLeft;
    USHORT j = iRight;
    USHORT k = 0;

    /*  While there are elements in the left or right runs... */
    for (k = iLeft; k < iEnd; k++)
    {
        /* If left run head exists and is <= existing right run head. */
        if (i < iRight && (j >= iEnd || (TRUE == DoesLeftReminderEventStartFirst(src_recs, i, j, rec_size))))
        {
            /* dest[k] = source[i]; */
            memcpy((dest_recs + (k * rec_size)), (src_recs + (i * rec_size)), rec_size);
            i = i + 1;
        }
        else
        {
            /* dest[k] = source[j]; */
            memcpy((dest_recs + (k * rec_size)), (src_recs + (j * rec_size)), rec_size);
            j = j + 1;
        }
    }
}

/* Merge sort algorithm */
static void GenerateSortedList(_in_ USHORT num_rec, _in_ USHORT rec_size,
        _in_ UBYTE *src_recs, _out_ UBYTE *dest_recs)
{
    USHORT width = 0;
    USHORT i = 0;

    /*  Each 1-element run in source array is already "sorted". */
    /* Make successively longer sorted runs of length 2, 4, 8, 16... until whole array is sorted. */
    for (width = 1; width < num_rec; width = 2 * width)
    {
        /* source array is full of runs of length width.*/
        for (i = 0; i < num_rec; i = i + 2 * width)
        {
            /*  Merge two runs: source[i:i+width-1] and source[i+width:i+2*width-1] to dest[] */
            /* or copy source[i:n-1] to dest[] ( if(i+width >= n) ) */
            SortMerge(i, MIN(i+width, num_rec), MIN(i+2*width, num_rec), rec_size, src_recs, dest_recs);
        }

        /* Now dest array is full of runs of length 2*width. */
        /* Copy dest array to source array for next iteration. */

        CopyArray(num_rec, rec_size, dest_recs, src_recs);

        /* Now source array is full of runs of length 2*width. */
    }
}

/* This function identifies and retunrs change in number of records */
static ITEM_RECORDS_COUNT_CHANGE GetChangeInRecordsCount(_in_ USHORT cd_rec_cnt, _in_ USHORT nv_rec_cnt)
{
    ITEM_RECORDS_COUNT_CHANGE count_change = ITEM_RECORDS_COUNT_NO_CHANGE;

    if (cd_rec_cnt == nv_rec_cnt)
        count_change = ITEM_RECORDS_COUNT_NO_CHANGE;
    else if (cd_rec_cnt < nv_rec_cnt)
        count_change = ITEM_RECORDS_COUNT_DEC;
    else
        count_change = ITEM_RECORDS_COUNT_INC;

    return count_change;
}

static void GetBookedProgramChangedRecordType(_out_ BOOKED_PROGRAM_ITEM_CHANGE_TYPE *changed_record)
{
    STATUS status = ERROR;
    NV_ITEM_DESC nvram_desc = {0};

    /* E_NV_CARD_SLOT_PPVDATA number of records are same as E_NV_BOOKED_PROGRAM
     * ppv records. Read NVRRAM E_NV_CARD_SLOT_PPVDATA's current no_of_rec and compare
     * with nvcfg macro's.
     */
    *changed_record = CHANGE_TYPE_UNKNOWN_RECORD;
    status = NVRAM_GetDescriptorByItemID(E_NV_CARD_SLOT_PPVDATA, &nvram_desc);

    if ((EPGE_NV_NUM_CARD_PPV_SLOT + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS) == nvram_desc.no_of_rec)
    {
        /*No change in number of PPV records. Only reminders changed */
        *changed_record = CHANGE_TYPE_REMINDER_RECORDS;
    }
    /* On need base handle other combinations */
}

static BOOLEAN IsValidReminder(_in_ UBYTE *item_data)
{
    BOOLEAN valid = FALSE;
    USHORT *booking_flag = NULL;
    USHORT booking_flags_offset = NVRAM_BYTE + NVRAM_SHORT + NVRAM_DVB_EVENT_REF_SZ
        + NVRAM_SHORT + (NVRAM_BYTE*2);

    /* Check booking_flags, if it is not illegal then reminder is valid */
    booking_flag = (USHORT *)(item_data + booking_flags_offset);

    if (*booking_flag != NVRAM_ILLEGAL_BOOKING_FLAG)
    {
        valid = TRUE;
    }

    return valid;
}

static STATUS CopyNextValidReminder(_in_ USHORT offset, _in_ USHORT reminder_data_offset,
        _in_ UBYTE *item_data, _in_ USHORT data_size ,_out_ UBYTE *reminder_data)
{
    STATUS status = ERROR;

    if (TRUE == IsValidReminder(item_data + offset))
    {
        status = OK;
        memcpy(reminder_data + reminder_data_offset, item_data + offset, data_size);
    }

    return status;
}

static USHORT GetNvReminderCount(UBYTE *data)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NV_ITEM_DESC ppvData_desc = {0};
    TABLE_HEADER_T nv_hdr = {0};

    if (OK == NvUtil_BufferToHeader(data, &nv_hdr))
    {
        status = NVRAM_GetDescriptorByItemID(E_NV_CARD_SLOT_PPVDATA, &ppvData_desc);
        count = nv_hdr.no_of_rec - ppvData_desc.no_of_rec;
    }

    return count;
}

/* This function will copy all valid reminders from old nvram area */
static USHORT BuildValidReminderList(_in_ UBYTE *data, _in_ UBYTE *reminder_data)
{
    USHORT rem_list_size = 0; /* no of reminders availble in NVRAM */
    USHORT rcount = 0, valid_reminders_cnt = 0;
    USHORT nv_offset = 0;
    USHORT reminder_data_offset = 0;
    TABLE_HEADER_T nv_hdr = {0};

    rem_list_size = GetNvReminderCount(data);

    if (OK == NvUtil_BufferToHeader(data, &nv_hdr))
    {
        for (rcount = 0; rcount < rem_list_size; rcount++)
        {
            nv_offset = nv_hdr.hsize + (nv_hdr.dsize * rcount);
            reminder_data_offset = nv_hdr.dsize * valid_reminders_cnt;
            if (OK == CopyNextValidReminder(nv_offset, reminder_data_offset, data, nv_hdr.dsize, reminder_data))
                valid_reminders_cnt++;
        }
    }

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BuildValidReminderList ","valid_reminders_cnt [%d]",
            valid_reminders_cnt));

    return valid_reminders_cnt;
}

/* This function has logic to copy best fit reminders.
 * 1. it will build list of reminders from old nvram area
 * (Reminders are stored in NVRAM in random order).
 * 2. it will creat sorted list from build list based on best fit, reminders whoes start time is least.
 * 3. it will copy maximum FIRST_NVRAM_PPV_SLOT form sorted list.
 * 4. if number of reminders copied less the FIRST_NVRAM_PPV_SLOT, then remaining slots will be set default data
 */
static STATUS CopyReminders(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input)
{
    STATUS status = OK;
    USHORT rem_list_size = 0; /* no of reminders availble in NVRAM */
    USHORT valid_reminders_cnt = 0;
    USHORT data_size = 0;
    USHORT cd_offset = 0;
    UBYTE *temp_reminder_data = NULL;
    UBYTE *sorted_reminder_list = NULL;
    TABLE_HEADER_T nv_hdr = mapper_input->nv_hdr;

    rem_list_size = GetNvReminderCount(mapper_input->data);

    while (status == OK)
    {
       NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CopyReminders ","code_fixed_sizeid =[%d] nv_fixed_size[%d] fixed_size_to_copy [%d]",
                    mapper_input->code_fixed_size, mapper_input->nv_fixed_size, mapper_input->fixed_size_to_copy));
        /* allocate temp buffer of size equal to number of exiting reminders in NVRAM */
        data_size = nv_hdr.dsize * rem_list_size;

        temp_reminder_data = (UBYTE *)APIMalloc(data_size);

        if (!temp_reminder_data)
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"CopyReminders"," APIMalloc fails[%d]", data_size));
            status = ERROR;
            break;
        }

        memset((void *)temp_reminder_data, 0x00, data_size);

        valid_reminders_cnt = BuildValidReminderList(mapper_input->data, temp_reminder_data);

        data_size = nv_hdr.dsize * valid_reminders_cnt;
        sorted_reminder_list = (UBYTE *)APIMalloc(data_size);
        if (!sorted_reminder_list)
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"CopyReminders"," APIMalloc fails[%d] for merged_reminder_list"));
            status = ERROR;
            break;
        }
        memset((void *)sorted_reminder_list, 0x00, data_size);

        GenerateSortedList(valid_reminders_cnt, nv_hdr.dsize, temp_reminder_data, sorted_reminder_list);

         /* we have to copy max FIRST_NVRAM_PPV_SLOT reminders to new nvram area */
        valid_reminders_cnt = valid_reminders_cnt > FIRST_NVRAM_PPV_SLOT ? FIRST_NVRAM_PPV_SLOT : valid_reminders_cnt;

        mapper_input->count = 0;
        mapper_input->nv_skip_count = 0;
        mapper_input->no_of_rec_to_copy = valid_reminders_cnt;
        mapper_input->data = sorted_reminder_list;
        mapper_input->nv_hdr.hsize = 0; /* set header size to zero as sorted_reminder_list doesn't have header info, so that copyDataFromSourceToDest works fine  */

        CopyDataFromSourceToDest(mapper_input);

        /* If number of reminders are less then FIRST_NVRAM_PPV_SLOT then write defualt
           data in remaining unfilled slots, till size of FIRST_NVRAM_PPV_SLOT.
           We need valid till FIRST_NVRAM_PPV_SLOT */
        if (valid_reminders_cnt < FIRST_NVRAM_PPV_SLOT)
        {
            cd_offset = mapper_input->cd_hdr.hsize + (mapper_input->cd_hdr.dsize * valid_reminders_cnt);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CopyReminders ","free slots are resetted"));
            status = ResetItemRecords(nv_hdr.tag, mapper_input->item_data + cd_offset, valid_reminders_cnt,
                                          (FIRST_NVRAM_PPV_SLOT - valid_reminders_cnt), mapper_input->nvram_desc.size);
        }

        break; /* break single iteartion while loop */
    }
        /* Free malloced items */
    if (NULL != temp_reminder_data)
    {
        APIFree(temp_reminder_data);
        temp_reminder_data = NULL;
    }
    if (NULL != sorted_reminder_list)
    {
        APIFree(sorted_reminder_list);
        sorted_reminder_list = NULL;
    }

    return status;
}

/* Below are the cases currently supported. In feature other scenarioes should be added on demand base.
 * Scenario 1. Decreasing number of reminders and all other records intact
 * How handled: In this case copy reminders till new FIRST_NVRAM_PPV_SLOT to new Nnram area from old nvram area.
 *              Then copy all PPV and box set records from old Nvram area to new NVRAM area.
 */
static STATUS RunBookedProgramMapper(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input)
{
    STATUS status = ERROR;
    USHORT reminder_cnt = 0, added_reminder_cnt = 0;
    USHORT cd_offset = 0;
    BOOKED_PROGRAM_ITEM_CHANGE_TYPE changed_record = CHANGE_TYPE_UNKNOWN_RECORD;

    GetBookedProgramChangedRecordType(&changed_record);

    if (CHANGE_TYPE_REMINDER_RECORDS == changed_record)
    {
        reminder_cnt = GetNvReminderCount(mapper_input->data);

        /* Handling for lesser number of records comapred to previous image */
        if (ITEM_RECORDS_COUNT_DEC == GetChangeInRecordsCount(mapper_input->cd_hdr.no_of_rec, mapper_input->nv_hdr.no_of_rec))
        {
            /* case PPV history count remains same but number of reminders reduced.
               Copy reminder then set skip count.
               (Skip_count + count) should point to nvram first PPV slot of old Nvram area.
               Caller has logic of copying PPV slot information.
            */
            if (OK == CopyReminders(mapper_input))
            {
                /* Skip count should be calculated here */
                mapper_input->nv_skip_count = reminder_cnt - FIRST_NVRAM_PPV_SLOT;
                /* increment count value here */
                mapper_input->count = FIRST_NVRAM_PPV_SLOT;
            }
        }
        else if (ITEM_RECORDS_COUNT_INC == GetChangeInRecordsCount(mapper_input->cd_hdr.no_of_rec, mapper_input->nv_hdr.no_of_rec))
        {
            /* case: no change in PPV history count, number of reminders increased. */
            /* copy all existing reminders from NVRAM as it is*/
            added_reminder_cnt = mapper_input->cd_hdr.no_of_rec - mapper_input->nv_hdr.no_of_rec;
            mapper_input->no_of_rec_to_copy = reminder_cnt;

            CopyDataFromSourceToDest(mapper_input);

            /* newly added reminder slots to be filled with default values */
            cd_offset = mapper_input->cd_hdr.hsize + (mapper_input->cd_hdr.dsize * reminder_cnt);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RunBookedProgramMapper ","reset new slots"));
            status = ResetItemRecords(mapper_input->nv_hdr.tag, mapper_input->item_data + cd_offset, reminder_cnt,
                                          added_reminder_cnt, mapper_input->nvram_desc.size);

            /* Caller will copy PPV data, set count and cd_skip_count */
            mapper_input->count = reminder_cnt;
            mapper_input->cd_skip_count = added_reminder_cnt;
            mapper_input->no_of_rec_to_reset = 0;
         }
    }

    return status;
}

#endif

/* This function again calls NV ITEM specific mappers */
static STATUS RunItemIDSpecificMapper(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input)
{
    STATUS status = OK;
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    if (E_NV_BOOKED_PROGRAM == mapper_input->item_id)
        status = RunBookedProgramMapper(mapper_input);
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */

    return status;

}

static STATUS CopyDataFromSourceToDest(_in_out_ ITEM_SPECIFIC_MAPPER_DATA *mapper_input)
{
    STATUS status = OK;
    USHORT cd_offset = 0;
    USHORT nv_offset = 0;
    USHORT data_offset = 0;
    USHORT var_idx =0;
    USHORT mem_size = 0;
    USHORT size_to_copy = 0;
    USHORT count = mapper_input->count;
    TABLE_HEADER_T nv_hdr = mapper_input->nv_hdr;
    TABLE_HEADER_T cd_hdr = mapper_input->cd_hdr;
    NV_ITEM_DESC nvram_desc = mapper_input->nvram_desc;
    UBYTE *item_data = mapper_input->item_data;
    UBYTE *data = mapper_input->data;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CopyDataFromSourceToDest ","count [%d], no_of_rec_to_copy [%d]",
            count, mapper_input->no_of_rec_to_copy));

    while (count < mapper_input->no_of_rec_to_copy)
    {
        data_offset = cd_offset = cd_hdr.hsize + (cd_hdr.dsize * (count + mapper_input->cd_skip_count));
        nv_offset = nv_hdr.hsize + (nv_hdr.dsize * (count + mapper_input->nv_skip_count));

        if (GET_CHECKSUM(data + nv_offset) == CheckSum(data + nv_offset, nv_hdr.dsize))
        {
            /* Copy fixed size data */
            memcpy((void *)(item_data+cd_offset), (void *)(data+nv_offset), mapper_input->fixed_size_to_copy);
            cd_offset += mapper_input->code_fixed_size;
            nv_offset += mapper_input->nv_fixed_size;

            for (var_idx = 0; var_idx < mapper_input->var_item_to_copy; var_idx++)
            {
                if (var_idx == (mapper_input->nv_var_count - 1))
                {
                    mem_size = nv_hdr.dsize - nv_hdr.var_ele_offset[var_idx];
                }
                else
                {
                    mem_size = nv_hdr.var_ele_offset[var_idx+1] - nv_hdr.var_ele_offset[var_idx];
                }

                size_to_copy = (nvram_desc.var_ele_size[var_idx] < mem_size) ?
                    nvram_desc.var_ele_size[var_idx] : mem_size;

                /* Copy variable size data */
                memcpy((void *)(item_data+cd_offset), (void *)(data+nv_offset), size_to_copy);
                cd_offset += nvram_desc.var_ele_size[var_idx];
                nv_offset += mem_size;
            }
            NvUtil_WriteChecksumInBuffer(item_data + data_offset, nvram_desc.size);
        }
        else
        {
            status = ResetItemRecords(nv_hdr.tag, item_data + cd_offset, count,
                                      1, nvram_desc.size);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CopyDataFromSourceToDest ","item id [%d] record[%d] is resetted",
                       nv_hdr.tag,count));
        }
        count++;
    }
    mapper_input->count = count;
    mapper_input->cd_offset = cd_offset;
    return status;
}

/* Copy Fixed size */
/* Add new fixed size member */
/* Copy varaible size member */
/* Add new varaible size member */
/* Repeat same for no of records */
/*Reset the extra record*/
static void CompleteMapper(_in_ UBYTE *data, _out_ UBYTE *item_data ,_in_ USHORT item_size)
{
    STATUS status             = ERROR;
    USHORT count              = 0;
    USHORT cd_offset          = 0;
    USHORT nv_var_count       = 0;
    USHORT fixed_size_to_copy = 0;
    USHORT code_fixed_size    = 0;
    USHORT nv_fixed_size      = 0;
    USHORT var_item_to_copy   = 0;
    USHORT no_of_rec_to_copy  = 0;
    USHORT no_of_rec_to_reset = 0;
    USHORT nv_skip_count      = 0;
    USHORT cd_skip_count      = 0;
    NV_ITEM_DESC nvram_desc   = {0};
    TABLE_HEADER_T nv_hdr     = {0};
    TABLE_HEADER_T cd_hdr     = {0};
    ITEM_SPECIFIC_MAPPER_DATA mapper_input = {0};

    if (OK == NvUtil_BufferToHeader(data, &nv_hdr))
    {
        status = NVRAM_GetDescriptorByItemID(nv_hdr.tag, &nvram_desc);
        status |= NVRAM_CreateHeaderByItemID(nv_hdr.tag, &cd_hdr);
    }

    if (OK == status)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","item id =[%d] item_size [%d]", nv_hdr.tag, item_size));

        nv_var_count = (nv_hdr.hsize - DEFAULT_HEADER_SZ) / NVRAM_SHORT;
        var_item_to_copy = (nvram_desc.var_len < nv_var_count) ? nvram_desc.var_len : nv_var_count;

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","var count [%d] var_item_to_copy [%d]",
            nv_var_count, var_item_to_copy ));

        code_fixed_size = nvram_desc.var_len ? cd_hdr.var_ele_offset[0] : cd_hdr.dsize;
        nv_fixed_size = nv_var_count ? nv_hdr.var_ele_offset[0] : nv_hdr.dsize;
        fixed_size_to_copy = (nv_fixed_size <= code_fixed_size) ? nv_fixed_size : code_fixed_size;

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","code_fixed_sizeid =[%d] nv_fixed_size[%d] fixed_size_to_copy [%d]",
            code_fixed_size, nv_fixed_size, fixed_size_to_copy));

        memset((void *)item_data, 0x00, item_size);

        /*Header needs to be copied first */
        COPY_HEADER(item_data, cd_hdr, cd_offset, cd_hdr.hsize);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","cd_hdr.no_of_rec [%d] nv_hdr.no_of_rec [%d]",
            cd_hdr.no_of_rec , nv_hdr.no_of_rec));

        no_of_rec_to_copy = (cd_hdr.no_of_rec < nv_hdr.no_of_rec) ? cd_hdr.no_of_rec : nv_hdr.no_of_rec;
        no_of_rec_to_reset = cd_hdr.no_of_rec - no_of_rec_to_copy;

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","no_of_rec_to_copy [%d] no_of_rec_to_reset [%d]",
            no_of_rec_to_copy , no_of_rec_to_reset));

        mapper_input.data = data;
        mapper_input.item_data = item_data;
        mapper_input.item_id = nv_hdr.tag;
        mapper_input.nvram_desc = nvram_desc;
        mapper_input.nv_hdr = nv_hdr;
        mapper_input.cd_hdr = cd_hdr;
        mapper_input.nv_fixed_size = nv_fixed_size;
        mapper_input.code_fixed_size = code_fixed_size;
        mapper_input.fixed_size_to_copy = fixed_size_to_copy;
        mapper_input.nv_var_count = nv_var_count;
        mapper_input.var_item_to_copy = var_item_to_copy;
        mapper_input.count = count;
        mapper_input.nv_skip_count = nv_skip_count;
        mapper_input.cd_skip_count = cd_skip_count;
        mapper_input.no_of_rec_to_copy = no_of_rec_to_copy;
        mapper_input.no_of_rec_to_reset = no_of_rec_to_reset;

        /**
         *  E_NV_BOOKED_PROGRAM should be handled differently. This item supports three different kind of records
         * 1. Reminders/non ppv records will be stored at top
         * 2. Next PPV records will be stored.
         * 3. If box set is supprted those records will stored after ppv records.
         * If there is change in number of records for this item ID, mapper has to take care of shifting records accordingly.
         *
         */
        if (E_NV_BOOKED_PROGRAM == (E_NVRAM_ITEM_ID)nv_hdr.tag)  /*NV ITEM */
        {
            /* fill the input structure with all data */
            RunItemIDSpecificMapper(&mapper_input);
            /* again update this filed as it was changed in RunItemIDSpecificMapper */
            mapper_input.no_of_rec_to_copy = no_of_rec_to_copy;
            mapper_input.nv_hdr = nv_hdr; /* Set again as some value are changed in RunItemIDSpecificMapper, which are not required here */
            mapper_input.data = data; /* data pointer was assigned different buffer in RunItemIDSpecificMapper */

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CompleteMapper ","modified start index [%d] nv_skip_count [%d] cd_skip_count [%d] no_of_rec_to_copy = %d",
                        mapper_input.count , mapper_input.nv_skip_count, mapper_input.cd_skip_count, no_of_rec_to_copy));
        }

        CopyDataFromSourceToDest(&mapper_input);

        if (mapper_input.no_of_rec_to_reset)
            status = ResetItemRecords(nv_hdr.tag, item_data + mapper_input.cd_offset, mapper_input.count,
            mapper_input.no_of_rec_to_reset, nvram_desc.size);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"CompleteMapper()","  GetDescriptor fails"," "));
    }

}



/*if item is mising then add in current nvram  */

static void VerifyAndAppenedNewStructure()
{
    STATUS status       = ERROR;
    USHORT tag          = 0;
    USHORT item_size    = 0;
    USHORT nv_offset    = 0;
    UBYTE *item_data    = NULL;
    TABLE_HEADER_T head = {0};

    for (tag = 0; tag < E_NV_ALL_ITEM; tag++)
    {
        /*Check item is prevent is current desc is present in nvram */
        if (TRUE == NVRAM_IsItemAvailable(tag))
            continue;

        status = NVRAM_CreateHeaderByItemID(tag, &head);
        if (OK == status)
        {
            item_size = head.hsize + (head.dsize * head.no_of_rec);

            item_data =(UBYTE *)APIMalloc(item_size);
            if (!item_data)
            {
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE,"VerifyAndAppenedNewStructure"," APIMalloc fails[%d]", item_size));
                status = ERROR;
                break;
            }

            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"VerifyAndAppenedNewStructure ",
                "item id [%d]item_size=[%d]head.no_of_rec=[%d]",
                tag,
                item_size,
                head.no_of_rec));

            nv_offset = 0;
            memset((void*)item_data, 0x00, item_size);
            COPY_HEADER(item_data, head, nv_offset, head.hsize);

            status = ResetItemRecords(tag, item_data + nv_offset , BASE_INDEX,
                head.no_of_rec, head.dsize);

            memcpy((void *)(f_nv_mapper_info->new_nvram_area + f_nv_mapper_info->new_offset),
                (void *)item_data, item_size);
            f_nv_mapper_info->new_offset += item_size;

            API_MEM_FREE(&item_data);
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"VerifyAndAppenedNewStructure",
                " old_offset [%d] new_offset=[%d]",
                f_nv_mapper_info->old_offset,
                f_nv_mapper_info->new_offset));
        }
    }
}


static STATUS ResetItemRecords(_in_ USHORT item_id ,_in_out_ UBYTE *data,
                               _in_out_ USHORT client_idx , _in_ USHORT rec_count,_in_ USHORT dsize)
{
    STATUS status = OK ;
    USHORT item_index = 0;
    USHORT offset = 0;
    UBYTE *temp_data = NULL;

    for (item_index = 0; (item_index < rec_count && (OK == status)); item_index++)
    {
        temp_data = data + offset;
        offset += NVRAM_BYTE;
        status = InitDefaultValuesInBuffer(item_id, client_idx, data, &offset);
        client_idx++;
        NvUtil_WriteChecksumInBuffer(temp_data, dsize);
    }
    return status;
}

/*This is called when there is change in the interpration of Structure (Either some structure
member is added or deleted ).Note : Format version need to updated (changed ) because
Interpration of struture got changed */

static void InitChangedItem(UBYTE *data)
{
    TABLE_HEADER_T nv_hdr;
    NVRAM_HEADER_INFO hdr = {0};

    if (OK == NvUtil_BufferToHeader(data, &nv_hdr))
    {
        if (OK == NVRAM_GetTlvVersionInfo(&hdr))
        {
            switch (nv_hdr.tag)
            {
                case E_NV_XTV_GENERAL_SETTINGS:
                    ModifyXTVGeneralSettings(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_GENERAL_SETTINGS_EX:
                    AddItemToGenSettingsEx(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_BISS_CONFIG:
                    AddNewMemberToBISSConfig(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_SATCR_CONFIG:
                    ModifySATCRConfig(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_LNB_CONFIG:
                    ModifyLNBConfig(data, nv_hdr, hdr.format_version);
                    break;
                case E_NV_IPCONFIG_CONTROL:
                    ModifyIPConfigControl(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_SYSTEM_SETTINGS:
                    AddItemToSystemSettings(data, nv_hdr, hdr.format_version);
                    break;

                case E_NV_MOCA_SETTINGS:
                    AddItemToMoCASettings(data, nv_hdr, hdr.format_version);
                    break;

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
                case E_NV_MEDIASERVER_SETTINGS:
                    AddItemToMediaserverSettings(data, nv_hdr, hdr.format_version);
                    break;
#endif
                case E_NV_HOUSEHOLD_INFO:
                    /* Nothing to be done, as default HHID value is zero */
                    break;

                default:
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"InitChangedItem()",
                        "Item not present nv_hdr.tag [%d] ",
                        nv_hdr.tag));
                    break;
            }

            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitChangedItem ",
                " nv_hdr.tag [%d] old format version=[%d] New format version=[%d]",
                nv_hdr.tag ,
                EPGE_NVRAM_VERSION,
                hdr.format_version));
        }
    }
}
static void ModifyLNBConfig(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;
    if( (prev_format_version < NVRAM_VERSION_FOR_LNB_CONFIG_EX) &&
           (format_version >= NVRAM_VERSION_FOR_LNB_CONFIG_EX) )
       {
           AddNewMemberToLNBConfig(data, nv_hdr);
       }
}
static void ModifyIPConfigControl(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;
    if( (prev_format_version < NVRAM_VERSION_FOR_IP_CONFIG_CONTROL_EX) &&
           (format_version >= NVRAM_VERSION_FOR_IP_CONFIG_CONTROL_EX) )
       {
           AddNewMemberToIPConfigControl(data, nv_hdr);
       }
}
static void AddNewMemberToLNBConfig(UBYTE *data, TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_LNB_CONFIG config = {0};
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToLNBConfig((BYTE *)temp_buff,&config);
    memset((void*)&config.extended_info[0], 0, EPGE_NV_LNB_CONFIG_SIZE);
    NvUtil_LNBConfigToBuffer((BYTE *)temp_buff, &config);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}
static void AddNewMemberToIPConfigControl(UBYTE *data, TABLE_HEADER_T nv_hdr)
{
    UBYTE nv_index = 0;
    UBYTE *temp_buff = NULL;
    NVRAM_IPCONFIG_CONTROL ip_config= {0};
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};
#else
    NVRAM_IPCONFIG_CONTROL nv_ipconfig_control= {0};
#endif

    temp_buff = data + nv_hdr.hsize;
    /*update Device Type only for the existing IP config structure . For newly added IP Config structures the complete IP config structure
      has read already from client config during Item Reset(InitIpControl). */
    NvUtil_BufferToIPConfigControl((BYTE *)temp_buff,&ip_config);
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    status =  NVRAM_GetReturnPathConfiguration(&nvram_rpath_config);
    if (status == OK)
    {
        ip_config.device_type = nvram_rpath_config.device_type;
    }
    else
    {
        //If get return path config function fails then Reset the entire IP Config structure with client default configuration.
        nv_index = 0;// Read default value from client default configuration for index 0.
        STORAGECONFIG_GetNvramIPConfigControl(&ip_config,nv_index);
    }
#else
    /* For projects which are not defined return path config, and still has non ETHERNET interface as default then during roll forward
      the default device type in client config need to be added properly. */
    nv_index = 0;// Read default value from client default configuration for index 0.
    STORAGECONFIG_GetNvramIPConfigControl(&nv_ipconfig_control,nv_index);
    ip_config.device_type = nv_ipconfig_control.device_type;
#endif
#else
    /*For projects which support MULTI_IF_COEXISTENCE_SUPPORT we can have more than one interface. Because of this new
        member device_type is added and the default value is read from nvram_rpath_config. For projects which do not
       use MULTI_IF_COEXISTENCE_SUPPORT shall have device_type as INVALID_DEV.*/
    ip_config.device_type = INVALID_DEV;
#endif
    NvUtil_IPConfigControlToBuffer((BYTE *)temp_buff, &ip_config);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);

}

static void ModifyXTVGeneralSettings(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;

    if( (prev_format_version < NVRAM_VERSION_FOR_TRANSFER_THRESHOLD) &&
        (format_version >= NVRAM_VERSION_FOR_TRANSFER_THRESHOLD) )
    {
        AddContentTransferThresholdbitToXTVGenSetting(data, nv_hdr);
    }
}
static void AddContentTransferThresholdbitToXTVGenSetting(UBYTE *data, TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_XTV_GENERAL_SETTINGS xtv_general_settings = {0};
    UBYTE transfer_threshold = 0;

    transfer_threshold = CLIENT_GetContentTransferThreshold();
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToXtvSettings((BYTE *)temp_buff, &xtv_general_settings);
    xtv_general_settings.transfer_threshold = transfer_threshold;
    NvUtil_XtvSettingsToBuffer((BYTE *)temp_buff, &xtv_general_settings);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void ModifySATCRConfig(UBYTE *data, TABLE_HEADER_T nv_hdr, UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;

    if( (prev_format_version < NVRAM_VERSION_FOR_CLIENT_NETWORK_IDX) &&
        (format_version >= NVRAM_VERSION_FOR_CLIENT_NETWORK_IDX) )
    {
        AddClientNetworkIndexbitToSATCRConfig(data, nv_hdr);
    }
}

static void AddClientNetworkIndexbitToSATCRConfig(UBYTE *data, TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_SATCR_CONFIG config = {0};
    USHORT idx = 0;

    idx = 0;
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToSATCRConfig((BYTE *)temp_buff, &config);
    config.client_network_index = idx;
    NvUtil_SATCRConfigToBuffer((BYTE *)temp_buff, &config);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}


static void AddFrontPanelField(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

        data += nv_hdr.hsize;
        NvUtil_BufferToGeneralSettingsEx((BYTE *)data, &general_settings);
        general_settings.frontpanel_config = CLIENT_GetFrontPanelDisplaySetting();
        NvUtil_GeneralSettingsExToBuffer((BYTE *)data,&general_settings);
        NvUtil_WriteChecksumInBuffer(data, nv_hdr.dsize);
}

static void AddNewMemberToBISSConfig(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr,
    UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;
    USHORT nv_index = 0;
    UBYTE *temp_buff = NULL;
    NVRAM_BISS_CONFIG biss_config[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORDS)] = {{0}};

    if  ((prev_format_version < NVRAM_VERSION_BISS_KEY_TYPE) &&
            (format_version >= NVRAM_VERSION_BISS_KEY_TYPE))
    {
         temp_buff = data + nv_hdr.hsize;

         NvUtil_BufferToBissConfig((BYTE *)temp_buff, &biss_config[0], EPGE_NV_MAX_BISS_WORDS);

         for (nv_index = 0; nv_index < EPGE_NV_MAX_BISS_WORDS; nv_index++)
         {
             biss_config[nv_index].biss_key_type = (nv_index < BISS_MAX_BROADCASTER_ENTRIES)?
             BISS_KEY_TYPE_BROADCASTED : BISS_KEY_TYPE_USER_EDITED;
         }

         NvUtil_BissConfigToBuffer((BYTE *)temp_buff, &biss_config[0],EPGE_NV_MAX_BISS_WORDS);
         NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
    }
}


static void AddItemToGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;

    if ((prev_format_version < NVRAM_VERSION_FOR_FRONTPANEL_LUMINOSITY_STANDBY_CONTROL)
        && (EPGE_NVRAM_VERSION >= NVRAM_VERSION_FOR_FRONTPANEL_LUMINOSITY_STANDBY_CONTROL))
    {
        AddFrontPanelField(data,nv_hdr);
    }

    if((prev_format_version < NVRAM_VERSION_USER_SETTINGS_UPDATE_EMMID) &&
        (format_version >= NVRAM_VERSION_USER_SETTINGS_UPDATE_EMMID))
    {
        AddUserSettingsUpdateEmmIdtoGenSettingsEx(data, nv_hdr);
    }

	if((prev_format_version < NVRAM_VERSION_MASTER_LOCK_STATUS) &&
        (format_version >= NVRAM_VERSION_MASTER_LOCK_STATUS))
    {
        AddMasterLockStatustoGenSettingsEx(data, nv_hdr);
    }

    if((prev_format_version < NVRAM_VERSION_CLOUD_SYNC_FLAG) &&
        (format_version >= NVRAM_VERSION_CLOUD_SYNC_FLAG))
    {
        AddCloudSyncStatustoGenSettingsEx(data, nv_hdr);
    }

    if((prev_format_version < NVRAM_VERSION_EPG_TRANSPARENCY_LEVEL) &&
        (format_version >= NVRAM_VERSION_EPG_TRANSPARENCY_LEVEL))
    {
        AddEPGTransparencyLeveltoGenSettingsEx(data, nv_hdr);
    }

    if((prev_format_version < NVRAM_VERSION_HOME_SCREEN_TIMEOUT) &&
        (format_version >= NVRAM_VERSION_HOME_SCREEN_TIMEOUT))
    {
        AddHomeScreenTimeouttoGenSettingsEx(data, nv_hdr);
    }

    if((prev_format_version < NVRAM_VERSION_GEN_PUPOSE_FLAGS) &&
        (format_version >= NVRAM_VERSION_GEN_PUPOSE_FLAGS))
    {
        AddGenPurposeFlagsToGenSettingsEx(data, nv_hdr);
    }
}

static void AddItemToSystemSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version)
{
	UBYTE format_version = EPGE_NVRAM_VERSION;

	if((prev_format_version < NVRAM_VERSION_FOR_AUDIO_PREFERENCE)
			&& (format_version >= NVRAM_VERSION_FOR_AUDIO_PREFERENCE))
	{
		AddAudioPreferencetoSysSettings(data, nv_hdr);
	}
}

static void AddItemToMoCASettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;

    if((prev_format_version < NVRAM_VERSION_FOR_MOCA_SETTINGS)
            && (format_version >= NVRAM_VERSION_FOR_MOCA_SETTINGS))
    {
        AddActivationStatusToMoCASettings(data, nv_hdr);
    }
}

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void AddItemToMediaserverSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr, _in_ UBYTE prev_format_version)
{
    UBYTE format_version = EPGE_NVRAM_VERSION;

    if((prev_format_version < NVRAM_VERSION_FOR_MEDIASERVER_SETTINGS)
            && (format_version >= NVRAM_VERSION_FOR_MEDIASERVER_SETTINGS))
    {
        AddMediaserverUUIDToMediaserverSettings(data, nv_hdr);
    }
}
#endif

static void AddAudioPreferencetoSysSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
	NVRAM_SYSTEM_SETTINGS system_settings = {0};
	UBYTE *temp_buff = NULL;
	BOOLEAN aud_pref = FALSE;

	temp_buff = data + nv_hdr.hsize;

	NvUtil_BufferToSystemSettings((BYTE *)temp_buff, &system_settings);
	aud_pref = CLIENT_IsAudioTypePrefOverLanguage();
	system_settings.audio_preference = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;

	if(aud_pref == TRUE){
		system_settings.audio_preference = AUDIO_TYPE_PREFERRED_OVER_LANGUAGE;
	}
	NvUtil_SystemSettingsToBuffer((BYTE *)temp_buff, &system_settings);
	NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddUserSettingsUpdateEmmIdtoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);
    general_settings_ex.user_settings_update_emm_id = 0;
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddMasterLockStatustoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);
    general_settings_ex.master_lock_status = 0;
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddCloudSyncStatustoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);
    general_settings_ex.cloud_sync_flag = SetCloudSyncFlag();
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddEPGTransparencyLeveltoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);
    general_settings_ex.epg_transparency_level = CLIENT_GetDefaultEPGTransparencyLevel();
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddHomeScreenTimeouttoGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};
    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);
    general_settings_ex.home_screen_timeout= CLIENT_GetDefaultHomeScreenTimeout();
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddGenPurposeFlagsToGenSettingsEx(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;

    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToGeneralSettingsEx((BYTE *)temp_buff, &general_settings_ex);

    /* Assign default value to gen_purpose_flags */
    general_settings_ex.gen_purpose_flags = 0;
    NvUtil_GeneralSettingsExToBuffer((BYTE *)temp_buff, &general_settings_ex);

    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

static void AddActivationStatusToMoCASettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    NVRAM_MOCA_SETTINGS moca_settings = {0};
    UBYTE *temp_buff = NULL;

    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToMOCASettings((BYTE *)temp_buff, &moca_settings);
    STORAGECONFIG_MOCASettings(&moca_settings, E_NV_MOCA_ACTIVATION_SETTINGS_ENABLED_MASK);

    NvUtil_MOCASettingsToBuffer((BYTE *)temp_buff, &moca_settings);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void AddMediaserverUUIDToMediaserverSettings(_out_ UBYTE *data, _in_ TABLE_HEADER_T nv_hdr)
{
    UBYTE *temp_buff = NULL;
    NVRAM_MEDIASERVER_SETTINGS mediaserver_settings_data = {0,0,{0},{0},{0}};

    temp_buff = data + nv_hdr.hsize;
    NvUtil_BufferToMediaServerSettings((BYTE *)temp_buff, &mediaserver_settings_data);
    memset((void*)&mediaserver_settings_data.device_uuid[0], 0, EPGE_NV_MAX_UUID_SIZE);
    NvUtil_MediaServerSettingsToBuffer((BYTE *)temp_buff, &mediaserver_settings_data);
    NvUtil_WriteChecksumInBuffer(temp_buff, nv_hdr.dsize);
}
#endif

static STATUS InitDefaultValuesInBuffer( _in_ USHORT itemID, _in_ USHORT client_index ,
                                        _in_out_ UBYTE *buff, _in_out_ USHORT *offset )
{

    STATUS status = ERROR;
    USHORT channel_no = ILLEGAL_CHANNEL_NUMBER;
    UBYTE user_id = ILLEGAL_USER_ID;
    UBYTE to_downalod = 0;
    NVRAM_USER user = {0, {0}};
    NVRAM_ACTIVE_USER active_user = {0};
    NVRAM_LAST_TUNED_CHANNEL last_tuned_ch = {0};
    NVRAM_HOME_TS_REF nvram_home_ts_ref = {0};
    NVRAM_REMOTE_BOOK_CONFIG nvram_remote_book_config = {0};
    SERVICE_REF nvram_auto_fav_supp_svc = {0};
#if ((defined FEATURE_GIRGIT_1_0) || (defined FEATURE_GIRGIT_MANAGER))
    NVRAM_THEME_INFO nvram_theme_info = {0};
#endif
    NVRAM_PASSPHRASE nvram_passphrase = {0};
    NVRAM_MEDIA_CONTROL media_control = {0};
    NVRAM_REGION_INFO region_info = {0, INVALID_REGION_ID, {{0}}};
    NVRAM_USER_PROFILE user_profile = {0};
    NVRAM_STARTUP_SERVICE nv_startup_srv = {0};
    NVRAM_STARTUP_SERVICE_EX nv_startup_srv_ex = {0};
    NVRAM_CALLER_ID_SETTINGS nv_caller_id_settings = {0};
    NVRAM_CORRUPTION_INFO corruption_info = {0};
    NVRAM_CUG_EPG_INFO nv_cug_epg_info = {0};
    NVRAM_STARTUP_SERVICE_REF default_service = {0};
    NVRAM_STARTUP_SERVICE_ENABLE_STATUS nv_startup_srv_status = {0};
    NVRAM_PRIMETIME_SETTINGS nv_primetime_settings = {0};
    NVRAM_PIP_SETTINGS nv_pip_settings = {0};
    NVRAM_INSTALLATION_MODE mode_installed = {0};
    PRIMETIME_CONFIGURATION primetime_config = {0};
#ifdef FEATURE_EPG_ADS
    NVRAM_BOOTUP_AD_CONFIG nv_bootup_ad_config = {0};
#endif
#ifdef FEATURE_HDSUPPORT
	UBYTE video_mode = 0;
#endif /* FEATURE_HDSUPPORT */
#ifdef ERROR_PERSIST_MEDIUM_NVRAM
    UBYTE error_state = (UBYTE)STATE_UNUSED;
    UBYTE default_str[EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE] = {0};
    strncpy(default_str, "No Information Available", strlen("No Information Available"));
#endif
#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    NVRAM_QRCODE_URL_INFO nv_qrcode_url_info = {0};
#endif

    if ((buff == NULL) && (offset == NULL))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitDefaultValuesInBuffer() "," Input is NULL."));
        return status;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitDefaultValuesInBuffer()"," ItemID=[%d] client_index=[%d] newbuf=[%x] offset=[%d] ",
        itemID,
        client_index,
        *buff,
        *offset));

    status = OK;
    /*include cases for nvram_id depending on new structure insertion and default values from
    Client.h and fill in local cache if necessary*/
    switch(itemID)
    {

    case E_NV_GENERAL_SETTINGS:
        InitGeneralSettings(buff, offset);
        break;

    case E_NV_ACTIVE_USER:
        active_user.user_id = 0;
        NVRAM_COPY(buff + *offset, &(active_user.user_id), *offset, NVRAM_SHORT);
        break;

    case E_NV_LAST_TUNED_CHANNEL :

        last_tuned_ch.last_tuned_ch = ILLEGAL_CHANNEL_NUMBER;
        last_tuned_ch.last_tuned_broadcaster_network_ch = ILLEGAL_CHANNEL_NUMBER;

        NVRAM_COPY(buff + *offset, &(last_tuned_ch.last_tuned_ch), *offset, NVRAM_SHORT);
        NVRAM_COPY(buff + *offset, &(last_tuned_ch.last_tuned_broadcaster_network_ch), *offset, NVRAM_SHORT);
        break;

    case E_NV_XTV_GENERAL_SETTINGS :
        InitXTVGeneralSetting(buff, offset);
        break;

    case E_NV_FAVORITE_CHANNEL:
        NVRAM_COPY(buff + *offset, &user_id,    *offset, NVRAM_BYTE);
        NVRAM_COPY(buff + *offset, &channel_no, *offset, NVRAM_SHORT);
        break;

    case E_NV_BLOCKED_CHANNEL:
        NVRAM_COPY((buff + *offset), &channel_no, *offset, NVRAM_SHORT);
        break;

    case E_NV_USER:
        STORAGECONFIG_GetUserConfig(client_index, &user);
        NVRAM_COPY((buff + *offset), user.user_name, *offset, (NVRAM_BYTE*EPGE_NV_MAX_USER_NAME));
        if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
        {
            NVRAM_COPY((buff + *offset), user.cloud_profile_id, *offset, (NVRAM_BYTE*EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE));
        }
        if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
        {
            NVRAM_COPY((buff + *offset), user.avatar_file_name, *offset, (NVRAM_BYTE*EPGE_NV_MAX_AVATAR_FILE_NAME));
        }
        if (EPGE_NV_MAX_AVATAR_ID > 0)
        {
            NVRAM_COPY((buff + *offset), user.avatar_id, *offset, (NVRAM_BYTE * EPGE_NV_MAX_AVATAR_ID));
        }
        break;

    case E_NV_ENTRY_POINT:
        if(CLIENT_EntryPointType() != IP_DELIVERY_TAG)
        {
            InitEntryPointsToDefaults(client_index, buff, offset);
        }
        break;

    case E_NV_EPG_BUFFER :
        InitEPGBuffer(client_index, buff, offset);
        break;

    case E_NV_LNB_CONFIG:
        InitLNB(client_index, buff, offset);
        break;

    case E_NV_NETWORK_CONFIG:
        InitNetworkConfigToDefaults(client_index, buff, offset);
        break;

    case E_NV_NETWORK_INFO :
        InitNetworkInfo(client_index, buff, offset);
        break;

	case E_NV_NETWORK_CONNECTION_PATH:
		InitNetworkConnectionPath(client_index, buff, offset);
		break;

    case E_NV_OTHER_NETWORK_SERVICE_INFO:
        InitOtherNwServices(buff, offset);
        break;

    case E_NV_IPCONFIG_CONTROL:
        InitIpControl(client_index,buff, offset);
        break;
#ifdef FEATURE_AUTO_STANDBY
    case E_NV_AUTO_STANDBY_SETTINGS:
        InitAutoStandby(buff, offset);
        break;
#endif

    case E_NV_PPCCONFIG_PARAMS:
        InitPPCConfig(buff, offset);
        break;

    case E_NV_CARD_SLOT_PPVDATA:
        InitCardSlotPPVData(buff, offset);
        break;

    case E_NV_BOOKED_PROGRAM:
        InitBookedPrgram(buff, offset);
        break;

    case E_NV_CURRENCY_FORMAT:
        InitCurrencyFormat(buff, offset);
        break;

    case E_NV_DU_CFG:
        InitDuCfg(buff, offset);
        break;

    case E_NV_DU_DIAGNOSTICS:
        InitDuDiaganostic(buff, offset);
        break;

    case E_NV_HOME_TS_REF:
        NVRAM_COPY((buff+*offset), &(nvram_home_ts_ref.nw_id), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(nvram_home_ts_ref.ts_id), *offset, NVRAM_SHORT);
        break;

    case E_NV_PIN_CONTROL:
        InitPinControl(buff, offset);
        break;

    case E_NV_BOOKED_PROGRAM_HISTORY:
        InitBookedProgramHistory(buff, offset);
        break;

    case E_NV_BISS_CONFIG:
        InitBissConfig(client_index, buff, offset);
        break;

    case E_NV_REMOTE_BOOKING:
        NVRAM_COPY((buff+*offset), &(nvram_remote_book_config.cmd_id),      *offset, NVRAM_LONG);
        NVRAM_COPY((buff+*offset), &(nvram_remote_book_config.expiry_date), *offset, NVRAM_SHORT);
        break;

    case E_NV_DOLBY_DIGITAL_SETTINGS:
        InitDolbyDigitalSettings(client_index, buff, offset);
        break;

    case E_NV_AUDIO_CONTROL:
        InitAudioControl(client_index, buff, offset);
        break;

#ifdef FEATURE_IP_SUPPORT
    case E_NV_OCT_SERVER_INFO:
        InitOctServerInfo(client_index,buff,offset);
        break;
#endif

#if ((defined FEATURE_GIRGIT_1_0) || (defined FEATURE_GIRGIT_MANAGER))
    case E_NV_THEME_INFO:
        NVRAM_COPY((buff + *offset), &(nvram_theme_info.theme_id), *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nvram_theme_info.reserved_for_girgit), *offset, (NVRAM_BYTE*3));
        break;
#endif

    case E_NV_STORAGE_DEVICE_INFO:
        InitStorageDevice(buff, offset);
        break;

    case E_NV_SCREENSAVER_SETTINGS:
        InitScrSaverSetting(buff, offset);
        break;

    case E_NV_STORAGE_DEVICE_CONTROL:
        InitStorageDeveiceControl(buff, offset);
        break;

    case E_NV_FRONT_END_TYPE:
        InitFrontEndType(buff, offset);
        break;

    case E_NV_FRONTEND_CONFIGURATION :
        InitFrontEndConfiguration( client_index, buff, offset );
        break ;

    case E_NV_PSB_SETTINGS:
        InitPsbSetting(buff, offset);
        break;

    case E_NV_NIT_PASSPHRASE:
    case E_NV_BAT_PASSPHRASE:
        NVRAM_COPY((buff + *offset), (nvram_passphrase.passphrase),
            *offset, NVRAM_BYTE * EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES);
        break;

    case E_NV_AUTOFAV_SUPPRESSED_SVCS:
        NVRAM_COPY((buff+*offset), &(nvram_auto_fav_supp_svc.service_id),*offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(nvram_auto_fav_supp_svc.transport_stream_id),*offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(nvram_auto_fav_supp_svc.original_network_id),*offset, NVRAM_SHORT);
        break;

    case E_NV_AUTOFAV_SUPPRESSED_GENRES:
        InitAutoFavSupressedGenre(buff, offset);
        break;

    case E_NV_RETURNPATH_CONFIG:
        InitReturnPathConfig(buff, offset);
        break;

    case E_NV_REGION_INFO:
        if (CLIENT_GetCountryCode(&(region_info.country_code)) == OK)
        {
            NVRAM_COPY((buff+*offset), &(region_info.region_id),         *offset, NVRAM_BYTE);
            NVRAM_COPY((buff+*offset), region_info.country_code.country, *offset, NVRAM_BYTE * 3);
        }
        break;

    case E_NV_USER_PROFILE:
        if (CLIENT_IsUserProfileEnabled() == TRUE)
        {
            NVRAM_COPY((buff+*offset), &user_profile.user_config,*offset, NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES);
        }
        break;

    case E_NV_MEDIA_CONTROL:
        media_control.slideshow_delay = CLIENT_GetDefaultSlideShowDelay();

        NVRAM_COPY((buff+*offset), &(media_control.slideshow_delay), *offset, (NVRAM_BYTE));
        NVRAM_COPY((buff+*offset), &(media_control.reserved_1),      *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(media_control.reserved_2),      *offset, NVRAM_LONG);
        break;

    case E_NV_EPG_SRV_LIST_INFO:
        InitEpgSrvListInfo(buff, offset);
        break;

    case E_NV_STARTUP_SERVICE:
        nv_startup_srv.pseudo_channel_num = CLIENT_GetDefaultStartupService();
        NVRAM_COPY((buff+*offset), &(nv_startup_srv.pseudo_channel_num), *offset, NVRAM_SHORT);
        break;

    case E_NV_STARTUP_SERVICE_EX:
        NVRAM_COPY((buff+*offset), &(nv_startup_srv_ex.is_updated_via_emm), *offset, NVRAM_BYTE);
        break;

    case E_NV_SATCR_CONFIG:
        InitSatCR(client_index, buff, offset);
        break;

    case E_NV_SUBSCRIPTION_EXPIRATION_INFO:
        InitSEConfig(buff, offset);
        break;

    case E_NV_GIRGIT_EMM_CFG:
        InitGirgitEMM(buff, offset);
        break;

    case E_NV_GLOBAL_SEARCH_HISTORY:
        InitSearchHistory(buff, offset);
        break;

    case E_NV_PROFILE_SERVICE_LIST:
        InitProfileServiceList(buff, offset);
        break;

    case E_NV_SECONDARY_PIN_CONTROL :
        InitSecondaryPinControl(buff, offset);
        break;

#ifdef FEATURE_AUTO_FAVOURITES
    case E_NV_AUTOFAV_CONFIG:
        NvUtil_InitializeAutoFavConfig(buff, offset);
        break;
#endif

    case E_NV_WIFI_INFORMATION:
        NvUtil_InitializeWifiInformation(buff, offset);
        break;

    case E_NV_WIFI_AP_SETTINGS:
        InitWifiAPConfigParams(buff, offset);
     break;

    case E_NV_PREPAID_SERVICE_EXPIRATION_INFO:
        InitPrepaidServiceExpirationConfig(buff, offset);
        break;

    case E_NV_WISH_LIST:
        NvUtil_InitializeWishList(buff,offset);
        break;

    case E_NV_UPNP_DEVICE_SETTINGS:
        InitUpnpDeviceSettings(buff, offset);
        break;

    case E_NV_BT_ADAPTER_DEVICE_SETTINGS:
        InitBTAdapterDeviceSettings(buff, offset);
        break;

    case E_NV_RECOMMENDATION_SETTINGS:
        InitRecommendationSettings(buff, offset);
        break;

    case E_NV_EULA_SETTINGS:
        InitEULASettings(client_index, buff, offset);
        break;

    case E_NV_MOCA_SETTINGS:
        InitMOCASettings(buff, offset);
        break;

    case E_NV_NUANCE_SETTINGS:
        InitNUANCESettings(buff,offset);
        break;
    case E_NV_SCART_SETTINGS:
        InitializeScartSetting(buff, offset);
        break;

    case E_NV_HD_SETTINGS:
        InitializeHDSetting(buff, offset);
        break;

    case E_NV_CALLER_ID:
        {
            nv_caller_id_settings.display_duration = CLIENT_GetDefaultCallerIDDisplayDuration();

            NVRAM_COPY(buff+ *offset, &(nv_caller_id_settings.display_duration),*offset, NVRAM_BYTE);
            NVRAM_COPY(buff+ *offset, (nv_caller_id_settings.reserved), *offset, (NVRAM_BYTE * EPGE_NV_CALLER_ID_BUFFER_SIZE));
        }
        break;

    case E_NV_USER_MONITORING:
        InitUserMonitering(buff, offset);
        break;

    case E_NV_DATA_CORRUPTION:
        NVRAM_COPY((buff+*offset), &(corruption_info.date), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(corruption_info.counter), *offset, NVRAM_SHORT);
        break;

    case E_NV_GENERAL_SETTINGS_EX:
        InitGeneralSettingsEx(buff, offset);
        break;

    case E_NV_CUG_EPG_INFO:
        NVRAM_COPY((buff+*offset), &(nv_cug_epg_info.cug_epg_info), *offset, (NVRAM_BYTE * EPGE_NV_MAX_CUG_INFO_LENGTH));
        break;

    case E_NV_SERVER_URL_INFO:
        InitializeServerURLInfo(client_index,buff,offset);
        break;

    case E_NV_CUSTOM_OSD_SETTINGS:
        InitCustomOSDSettings(buff, offset);
        break;

    case E_NV_EPG_PREF_LANG_SETTINGS:
        InitEpgPrefLangSettings(buff, offset);
        break;

    case E_NV_APP_MENU_BLOCK_CONFIG:
        InitAppMenuBlockConfig(buff, offset);
        break;

    case E_NV_ACTIVE_VIDEO_OUTPUT_PORT:
        InitActiveVideoOutputPorts(buff, offset);
        break;
    case E_NV_PLAYBACK_CONTROL:
        InitCustomPlaybackControlSettings(buff, offset);
        break;

    case E_NV_SYSTEM_SETTINGS:
        InitSystemSettings(buff, offset);
        break;

    case E_NV_LNB_CONNECTION_CONFIG:
        InitLNBConnectionConfig(buff,offset);
        break;

#ifdef FEATURE_EPG_ADS
    case E_NV_EPG_ADS_CONFIG:
        InitEpgAdsConfig(buff, offset);
        break;
    case E_NV_BOOTUP_AD_CONFIG:
	  nv_bootup_ad_config.ad_duration = CLIENT_GetDefaultBootupAdDuration();
        NVRAM_COPY((buff+*offset), &(nv_bootup_ad_config.ad_duration), *offset, NVRAM_BYTE);
        break;
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
        case E_NV_ACCOUNT_BALANCE_INFO_EX:
            InitAccountBalanceInfoEx(buff,offset);
            break;
#else
    case E_NV_ACCOUNT_BALANCE_INFO:
        InitAccountBalanceInfo(buff, offset);
        break;
#endif
#endif /* FEATURE_ACCOUNT_BALANCE */

    case E_NV_UNIFIED_CONTENT_IDENTIFIER:
#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
        InitUnifiedContentIdentifier(buff, offset);
#endif
        break;

#ifdef FEATURE_TIME_BASED_BLOCK
    case E_NV_TIME_BASED_BLOCK_CONFIG:
        InitTimeBasedBlockConfig(client_index,buff, offset);
        break;
#endif
    case E_NV_CUSTOM_SERVICE:
        InitCustomServices(client_index, buff, offset);
        break;

    case E_NV_BOX_PURCHASE_MODE:
        InitBoxPurchaseMode(buff, offset);
        break;

    case E_NV_SD_OSD_SAFE_AREA:
        InitSDOSDSafeArea(buff, offset);
        break;

#ifdef ENABLE_ADV_REMIND_SUPPORT
    case E_NV_REMINDER_ATTRIBUTES:
        InitReminderAttributes(buff, offset);
        break;
#endif /* ENABLE_ADV_REMIND_SUPPORT */

    case E_NV_PPV_CONFIGURATION:
        InitPPVConfiguration(buff, offset);
        break;

#ifdef FEATURE_SKIPPED_SERVICE
    case E_NV_SKIPPED_CHANNEL:
         NVRAM_COPY(buff + *offset, &user_id,	*offset, NVRAM_BYTE);
         NVRAM_COPY(buff + *offset, &channel_no, *offset, NVRAM_SHORT);
         break;
#endif /* FEATURE_SKIPPED_SERVICE */

    case E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG:
        NVRAM_COPY((buff + *offset), &to_downalod, *offset, NVRAM_BYTE);
        break;

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
    case E_NV_CRITICAL_ERROR:
        NVRAM_COPY(buff + *offset, &error_state, *offset, NVRAM_BYTE);
        NVRAM_COPY(buff + *offset, default_str, *offset, NVRAM_BYTE*EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE);
        break;
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
    case E_NV_MEDIASERVER_SETTINGS:
        InitMediaServerSettings(buff, offset);
        break;
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

    case E_NV_WISH_LIST_EX:
        NvUtil_InitializeWishListEx(buff, offset);
        break;

    case E_NV_STARTUP_SERVICE_REF:
        default_service.service_id = NVRAM_ILLEGAL_SERVICE_ID;
        default_service.transport_stream_id = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
        default_service.original_network_id = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
        NVRAM_COPY(buff + *offset, &(default_service.service_id), *offset, NVRAM_SHORT);
        NVRAM_COPY(buff + *offset, &(default_service.transport_stream_id), *offset, NVRAM_SHORT);
        NVRAM_COPY(buff + *offset, &(default_service.original_network_id), *offset, NVRAM_SHORT);
        break;

    case E_NV_STARTUP_SERVICE_ENABLE_STATUS:
        nv_startup_srv_status.is_startup_serv_enabled = CLIENT_GetDefaultStartUpServEnableStatus();
        NVRAM_COPY((buff+*offset), &(nv_startup_srv_status.is_startup_serv_enabled), *offset, NVRAM_BYTE);
        break;

#ifdef FEATURE_HDSUPPORT
    case E_NV_PBIT_DC_VIDEO_MODE:
        video_mode = CLIENT_GetDefaultVideoMode();
        NVRAM_COPY(buff + *offset, &video_mode, *offset, NVRAM_BYTE);
        break;
#endif /* FEATURE_HDSUPPORT */

    case E_NV_PRIMETIME_SETTINGS:
        CLIENT_GetPrimeTimeDefaultConfiguration(&primetime_config);
        nv_primetime_settings.is_enabled = primetime_config.enable_state;
        NVRAM_COPY((buff+*offset), &(nv_primetime_settings.is_enabled), *offset, NVRAM_BYTE);
        break;
    case E_NV_EDID_CONFIG:
        InitializeEDIDConfig(buff,offset);
        break;
    case E_NV_PIP_SETTINGS:
        /* By default PIP Auto Launch shall be enabled. Client macro can be
                   added by project which needs a different behavior.*/
        nv_pip_settings.is_autolaunch_enabled = TRUE;
        NVRAM_COPY((buff+*offset), &(nv_pip_settings.is_autolaunch_enabled), *offset, NVRAM_BYTE);
        break;
    case E_NV_PARENTAL_SETTINGS:
        InitParentalSettings(buff, offset);
        break;
    case E_NV_SATCR_EXTENDED_SETTINGS:
        InitSatCRExtendedSettings(buff, offset);
        break;
    case E_NV_INSTALLATION_MODE:
        mode_installed.installation_mode = CLIENT_GetDefaultInstallationMode();
        NVRAM_COPY(buff + *offset, &(mode_installed.installation_mode), *offset, NVRAM_SHORT);
        break;

    case E_NV_LOW_BALANCE_INFO:
        InitLowBalanceInfo(buff, offset);
        break;
    case E_NV_ADULT_FILTERING_SETTINGS:
        InitAdultFilteringSetting(buff, offset);
        break;

    case E_NV_HOUSEHOLD_INFO:
        InitHouseHoldInfo(buff, offset);
        break;

    case E_NV_BLOCKED_SERVICE_CATEGORY:
        InitBlockedServiceCategoryList(buff, offset);
        break;

    case E_NV_IPC_SW_IMAGE_INFO:
        InitIpcSwImageInfoList(buff, offset);
        break;

    case E_NV_LOCAL_PVR_INFO:
        InitLocalPvrEnableStatusInfo(buff, offset);
        break;

    case E_NV_DAI_INFO:
        InitDAIInfo(buff, offset);
        break;

    case E_NV_OAUTH_INFO:
        InitOAuthInfo(buff, offset);
        break;

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
    case E_NV_QRCODE_URL_INFO:
        NVRAM_COPY((buff+*offset), &(nv_qrcode_url_info.url), *offset, (NVRAM_BYTE * EPGE_MAX_QRCODE_URL_LEN));
        break;
#endif

     case E_NV_ODU_REPROGRAM_INFO:
        InitODUReprogramInfo(buff, offset);
        break;

    case E_NV_RTN_INFO:
        InitRtnInfo(buff, offset);
        break;

    case E_NV_DCSS_LNB_INFO:
        InitDCSSSLNBInfo(buff, offset);
        break;

     case E_NV_ON_SCREEN_LANGUAGE:
        InitOnScreenLangEnable(buff, offset);
        break;

    case E_NV_PERIODIC_REBOOT_INFO:
        InitPeriodicRebootInfo(buff, offset);
        break;

    case E_NV_NOSIGNAL_DESC_DATA:
       InitNoSignalDescData(buff, offset);
       break;

    case E_NV_CHANNEL_SEG_INFO:
       InitChannelSegmentationInfo(buff, offset);
       break;

    case E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO:
        InitPAITTransponderListVersionInfo(buff, offset);
        break;

#ifdef FEATURE_HDMI_CEC_SUPPORT
    case E_NV_HDMI_CEC_SETTINGS:
       InitCECSettings(buff, offset);
       break;
#endif /* FEATURE_HDMI_CEC_SUPPORT */

    default:
        status = ERROR;
        break;
    }

    return status;
}

static void InitCustomServices(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    CUSTOM_SERVICE *custom_serv = NULL;

    custom_serv = (CUSTOM_SERVICE *)CLIENT_GetCustomService(client_index);
    if (custom_serv != NULL)
    {
        NVRAM_COPY((buff+*offset),&(custom_serv->purpose),*offset,NVRAM_BYTE);
        NVRAM_COPY((buff+*offset),&(custom_serv->id_type),*offset,NVRAM_BYTE);
        NVRAM_COPY((buff+*offset),&(custom_serv->service_identifier),*offset,NVRAM_SHORT);
    }
}

static void InitBoxPurchaseMode(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    UBYTE purchase_mode = 0;

    purchase_mode = CLIENT_GetBoxPurchaseMode();

    NVRAM_COPY((buff+*offset),&purchase_mode,*offset,NVRAM_BYTE);
}

static void InitODUReprogramInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    NV_ODU_REPROGRAM_INFO odu_repogram_info = {0};
    STORAGE_ODU_REPROGRAM_INFO storage_odu_reprogram_info = {0};

    status = STORAGECONFIG_GetODUReprogramInfo(&storage_odu_reprogram_info);
    if(status == OK)
    {
        odu_repogram_info.dcss_data_version = storage_odu_reprogram_info.dcss_data_version;
        odu_repogram_info.odu_vendor_type = storage_odu_reprogram_info.odu_vendor_type;
        odu_repogram_info.dcss_last_successful_stage_version = storage_odu_reprogram_info.dcss_last_successful_stage_version;
        NVRAM_COPY((buff+*offset), &(odu_repogram_info.dcss_data_version), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(odu_repogram_info.odu_vendor_type), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(odu_repogram_info.dcss_last_successful_stage_version), *offset, NVRAM_BYTE);
    }
}

#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
static void InitUnifiedContentIdentifier(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_UNIFIED_CONTENT_IDENTIFIER nv_content_id = {0};

    NVRAM_COPY((buff+*offset), &(nv_content_id.content_identifier), *offset, NVRAM_BYTE * EPGE_NV_MAX_LOCATOR_URI_LENGTH);
}
#endif

static void InitLNBConnectionConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    STORAGE_LNB_CONNECTION_CONFIG_INFO conn_info = {0};

    status = CLIENT_GetDefaultLNBConnectionConfig((void*)&conn_info);
    if (OK == status)
    {
        NVRAM_COPY((buff+*offset),&(conn_info.connection_type),*offset,NVRAM_BYTE);
        NVRAM_COPY((buff+*offset),&(conn_info.are_tuners_looped),*offset,NVRAM_BYTE);
    }
}

static void InitCustomOSDSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STORAGE_CUSTOM_OSD_SETTINGS custom_osd_settings = {{{0}}};

    custom_osd_settings.status = CLIENT_GetDefaultCustomOSDSettings(&custom_osd_settings.default_lang);
    if (custom_osd_settings.status == OK)
    {
        NVRAM_COPY((buff+*offset), (custom_osd_settings.default_lang.lang), *offset, (NVRAM_BYTE*3));
    }
}

#ifdef FEATURE_TIME_BASED_BLOCK
static void InitTimeBasedBlockConfig(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_TIME_BASED_BLOCKED_CONFIG time_based_block_config = {0};
    /*Currently index 0 is for service lock and 1 for master lock. In future this is can be made client configurable if needed by any project*/
    if(client_index == 0 && OK == STORAGECONFIG_TimeBasedBlockSetting(NV_TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,&time_based_block_config))
    {
        NVRAM_COPY((buff+*offset), &(time_based_block_config.enabled), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.block_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.recurrence_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.repeat_days), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.start_time), *offset, NVRAM_LONG);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.end_time), *offset, NVRAM_LONG);
    }

    if(client_index == 1 && OK == STORAGECONFIG_TimeBasedBlockSetting(NV_TIME_BASED_BLOCKED_MODE_MASTER_LOCK,&time_based_block_config))
    {
        NVRAM_COPY((buff+*offset), &(time_based_block_config.enabled), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.block_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.recurrence_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.repeat_days), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.start_time), *offset, NVRAM_LONG);
        NVRAM_COPY((buff+*offset), &(time_based_block_config.end_time), *offset, NVRAM_LONG);
    }
}
#endif

static void InitAppMenuBlockConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    APP_MENU_BLOCK_DEFAULT_CONFIG block_config = {0};
    NVRAM_APP_MENU_BLOCK_CONFIG nv_block_config = {0};

    status= CLIENT_GetApplicationMenuConfig(&block_config);

    if (OK == status)
    {
        /* copy only block state from client.h. */
        nv_block_config.block_state = block_config.block_state;
        NVRAM_COPY((buff + *offset), &(nv_block_config.block_state), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_block_config.block_menu_item_count), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_block_config.block_menu_item_id), *offset, NVRAM_LONG*(SAFE_ARRAY_SIZE(EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT)));
    }
}

static void InitActiveVideoOutputPorts(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    USHORT default_active_ports = 0;
    CLIENT_GetActiveOutputPortConfig(&default_active_ports);
    NVRAM_COPY((buff+*offset), &default_active_ports, *offset, NVRAM_SHORT);
}

static void InitCustomPlaybackControlSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    USHORT def_jump_offset_duration = 0;
    USHORT def_trickplay_banner_timeout = 0;

    def_jump_offset_duration = CLIENT_GetDefaultJumpOffsetDuration();
    def_trickplay_banner_timeout = CLIENT_GetDefaultTrickplayBannerTimeout();
    NVRAM_COPY((buff+*offset), &(def_jump_offset_duration), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(def_trickplay_banner_timeout), *offset, NVRAM_SHORT);
}

static void InitEntryPointsToDefaults(_in_ USHORT client_index,
                                      _in_out_ UBYTE *buff, _in_out_ USHORT *offset )
{

    UBYTE  *entry_point_name = NULL;
    NVRAM_ENTRY_POINT entry_point = {0, };
    DELIVERY_DESC   *delivery_desc = NULL ;

    STORAGECONFIG_GetDefTuningParams(client_index, &entry_point);
    delivery_desc = &(entry_point.tuning_data);
    delivery_desc->tag = CLIENT_EntryPointType();


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitEntryPointsToDefaults() ","delivery_desc.tag=[%d]", delivery_desc->tag));

    NVRAM_COPY((buff + *offset), &(delivery_desc->tag), *offset, NVRAM_BYTE);

    switch(delivery_desc->tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.frequency),        *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.symbol_rate),      *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.orbital_position), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.modulation),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.FEC_inner),        *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.west_east_flag),   *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.satellite.polarisation),     *offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.cable.frequency),   *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.cable.symbol_rate), *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.cable.modulation),  *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.cable.FEC_inner),   *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.cable.FEC_outer),   *offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.frequency),            *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.bandwidth),            *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.hierarchy_info),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.code_rate_lo),         *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.code_rate_hi),         *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.constellation),        *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.guard_interval),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.transmission_mode),    *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(delivery_desc->network.terrestrial.other_frequency_flag), *offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.frequency),                   *offset, NVRAM_LONG);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.plp_id),                         *offset, NVRAM_SHORT);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.bandwidth),                   *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.siso_miso),                    *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.guard_interval),             *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.transmission_mode),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(delivery_desc->network.t2_terrestrial.other_frequency_flag),   *offset, NVRAM_BYTE);
        break;

    default:
        break;
    }

    entry_point_name = entry_point.satellite_name;

    NVRAM_COPY((buff + *offset), entry_point_name, *offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));

}

static void InitNetworkConfigToDefaults( _in_ USHORT client_index,
                                        _in_out_ UBYTE* buff, _in_out_ USHORT *offset)
{

    UBYTE default_value = 0;
    NVRAM_NETWORK_CONFIG nv_network_config = {0};

    STORAGECONFIG_GetNetworkConfig(client_index, &nv_network_config);
    NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.tag), *offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitNetworkConfigToDefaults()"," client_network_info.tuning_data.tag=[%d]", nv_network_config.tuning_data.tag));

    switch (nv_network_config.tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.frequency),       *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.symbol_rate),     *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.orbital_position),*offset, NVRAM_SHORT);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.modulation),      *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.FEC_inner),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.west_east_flag),  *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.satellite.polarisation),    *offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.cable.frequency),   *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.cable.symbol_rate), *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.cable.modulation),  *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.cable.FEC_inner),   *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.cable.FEC_outer),   *offset, NVRAM_BYTE);

        /*
        * Since it's UNION data type, it will occupy maximum size of the data type. here the "SATELLITE_DELIVERY_TAG" has 14 bytes.
        * But the "CABLE_DELIVERY_TAG" has 11 bytes, we have to updates remaining 3 bytes for cable.
        */
        NVRAM_COPY((buff + *offset), &(default_value), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(default_value), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(default_value), *offset, NVRAM_BYTE);

        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.frequency),            *offset, NVRAM_LONG);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.bandwidth),            *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.hierarchy_info),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.code_rate_lo),         *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.code_rate_hi),         *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.constellation),        *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.guard_interval),       *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.transmission_mode),    *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(nv_network_config.tuning_data.network.terrestrial.other_frequency_flag), *offset, NVRAM_BYTE);

        /* Since the "TERRESTRIAL_DELIVERY_TAG" has occuped 12 bytes, we have to updates remaining 2 bytes */
        NVRAM_COPY((buff + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY((buff + *offset), &(default_value),    *offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.frequency),                    *offset, NVRAM_LONG);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.plp_id),                        *offset, NVRAM_SHORT);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.bandwidth),                     *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.siso_miso),                      *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.guard_interval),               *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.transmission_mode),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.other_frequency_flag),     *offset, NVRAM_BYTE);

        /* Since the "TERRESTRIAL2_DELIVERY" has occuped 11 bytes, we have to updates remaining 3 bytes */
        NVRAM_COPY ((buff + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((buff + *offset), &(default_value),    *offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
    NVRAM_COPY((buff + *offset),  &(nv_network_config.network_id), *offset, NVRAM_SHORT);
}

static void InitDolbyDigitalSettings( _in_ USHORT audioDeviceType,
                                     _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    UBYTE audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
    BOOLEAN isDolbyDecoderPresent = FALSE;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    DIGITAL_AUDIO_OUTPUT_FORMAT iec958Support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    DIGITAL_AUDIO_OUTPUT_FORMAT hdmiSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    OPMODE_SUPPORT opModeSwitching = OPMODE_SWITCHABLE_NONE;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitDolbyDigitalSettings()"," audioDeviceType=[%d]", audioDeviceType));

    status = NvUtil_GetDolbyDecoderSupport((STORAGE_DIGITAL_AUDIO_DEVICE)audioDeviceType,&isDolbyDecoderPresent, &audioDeviceSupport, &opModeSwitching);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitDolbyDigitalSettings()"," NvUtil_GetDolbyDecoderSupport status=[%d]", status));

    if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        iec958Support = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultIEC958OutputPref();
    }
    else if (audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        hdmiSupport = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultHDMIOutputPref();
    }


    if (OK == status)
    {
        if (!isDolbyDecoderPresent && audioDeviceSupport == DIGITAL_AUDIO_FORMAT_NO_SUPPORT)

        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_NEVER;

        }
        else
        {
            dolby_digital_settings.audioOutputPreference       = audioOutputPreference;
            dolby_digital_settings.dolbyDigitalEnableStatus    = CLIENT_GetDefaultDolbydigitalEnableStatus();
            dolby_digital_settings.dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();

            if (!isDolbyDecoderPresent || opModeSwitching == OPMODE_SWITCHABLE_NONE)
            {
                dolby_digital_settings.dolbyDigitalOperationalMode = OPMODE_SWITCHABLE_NONE;
            }
        }
    }

    NVRAM_COPY((buff+*offset), &(dolby_digital_settings.dolbyDigitalEnableStatus),    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(dolby_digital_settings.dolbyDigitalOperationalMode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(dolby_digital_settings.audioOutputPreference),       *offset, NVRAM_BYTE);
}


static void InitAudioControl( _in_ USHORT client_index, _in_out_ UBYTE *buff,
                             _in_out_ USHORT *offset)
{
    NVRAM_AUDIO_CONTROL nvram_audio_control = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitAudioControl()"," <input params> client_index=[%d]", client_index));
    switch (client_index)
    {
    case STORAGE_DIGITAL_AUDIO_DEVICE_IEC958:
        nvram_audio_control.audio_delay = CLIENT_GetIEC958AudioDelay();
        break;

    case STORAGE_DIGITAL_AUDIO_DEVICE_HDMI:
        nvram_audio_control.audio_delay = CLIENT_GetHDMIAudioDelay();
        break;

    default:
        break;
    }

    NVRAM_COPY((buff+*offset), &(nvram_audio_control.audio_delay), *offset, NVRAM_BYTE);

}

#ifdef FEATURE_IP_SUPPORT
static void InitOctServerInfo( _in_ USHORT oct_server_index, _in_out_ UBYTE* buff,
                              _in_out_ USHORT *offset)
{
    NVRAM_OCT_SERVER_INFO nvram_oct_server_info = {0};

    STORAGECONFIG_GetOCTServerInfo(oct_server_index, &nvram_oct_server_info);

    NVRAM_COPY((buff+*offset), &(nvram_oct_server_info.server_address),      *offset, NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH);
    NVRAM_COPY((buff+*offset), &(nvram_oct_server_info.port_number),         *offset, NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH);
    NVRAM_COPY((buff+*offset), &(nvram_oct_server_info.reserved_for_future), *offset, NVRAM_BYTE*2);

}
#endif

static void InitProfileServiceList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    BOOLEAN is_list_enabled = FALSE;
    PROFILE_PROPERTY_INFO *property_info = NULL;
    UBYTE num_elements  = 0;
    USHORT user_index = 0;
    USHORT channel_no = ILLEGAL_CHANNEL_NUMBER;
    USHORT ch_index = 0;
    USHORT property_index = 0;
    USHORT max_profle_srvcs = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

   CLIENT_GetUserPropertyList(&num_elements, (void**)&property_info);

        for (property_index = 0 ; property_index < num_elements; property_index++)
        {
            if(property_info[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
            {
                is_list_enabled = TRUE;
                break;
            }
        }

        if(is_list_enabled == TRUE)
        {
            for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS ; user_index++)
            {
                if(property_info[property_index].default_value[user_index] != 0)
                {
                    NVRAM_COPY(buff + *offset, &user_index, *offset, NVRAM_BYTE);
                    for(ch_index = 0; ch_index < max_profle_srvcs; ch_index++)
                    {
                        NVRAM_COPY(buff + *offset, &channel_no, *offset, NVRAM_SHORT);
                    }
                }
            }
        }

}

static void InitXTVGeneralSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_XTV_GENERAL_SETTINGS xtv_general = {0};

    /* Load all the default values as per client requirement in Engine NVRAM */
    xtv_general.disk_event_deletion_mode = CLIENT_GetDeletionMode();
    xtv_general.review_buffer_duration = CLIENT_GetReviewBufferDuration();
    xtv_general.start_guard_time = CLIENT_GetStartRecordGuardTime();
    xtv_general.end_guard_time = CLIENT_GetEndRecordGuardTime ();
    xtv_general.rb_start_time = CLIENT_GetRBStartTime();
    xtv_general.record_latency_duration = CLIENT_GetRecordAllowedLatency();
    xtv_general.transfer_threshold = CLIENT_GetContentTransferThreshold();

    NVRAM_COPY(buff + *offset, &(xtv_general.disk_event_deletion_mode), *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.review_buffer_duration),   *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.start_guard_time),         *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.end_guard_time),           *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.rb_start_time),            *offset, NVRAM_SHORT);
    NVRAM_COPY(buff + *offset, &(xtv_general.record_latency_duration),  *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.transfer_threshold),       *offset, NVRAM_BYTE);

}

static void InitEPGBuffer(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    UBYTE *client_buffer= NULL ;

    client_buffer = CLIENT_GetDefaultEpgBuffer();

    NVRAM_COPY((buff + *offset), &(client_buffer[client_index]), *offset, NVRAM_BYTE);
}

static void InitLNB(_in_ USHORT client_index , _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    UBYTE flag = 0;
    UBYTE diseqc_port_mapped =0 ;
    LNB_CONFIG_EX lnb_config = {0};
    NVRAM_NETWORK_CONFIG nv_network_config = {0};
    NVRAM_NETWORK_INFO nv_network_info = {0};

    STORAGECONFIG_GetLnbConfig(client_index, &lnb_config);
    STORAGECONFIG_GetNetworkConfig(client_index, &nv_network_config);
    STORAGECONFIG_GetNetworkInfo(client_index, &nv_network_info);

    flag = (lnb_config.polarisation_mode << NV_POLARISATION_BIT_POS) & NV_FPROP_POLARISATION_MASK;
    flag |= (nv_network_config.tuning_data.network.satellite.west_east_flag
        << NV_EAST_WEST_BIT_POS) & FLAG_EAST_WEST_MASK;
    if (lnb_config.invert)
    {
        flag |= NV_FLAG_INVERT_MASK;
    }

    diseqc_port_mapped = (UBYTE )nv_network_info.diseqc_mode;

    NVRAM_COPY((buff + *offset), &(flag),                           *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(diseqc_port_mapped),             *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(lnb_config.lnb_22khz_tone),      *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(lnb_config.lo1),                 *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(lnb_config.lo2),                 *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(lnb_config.sw_point),            *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_network_info.network_id),    *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(lnb_config.lnb_type),            *offset, (NVRAM_BYTE*EPGE_NV_LNB_CONFIG_SIZE));
}

static void InitNetworkInfo(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_NETWORK_INFO nv_network_info = {0};
    STORAGECONFIG_GetNetworkInfo(client_index, &nv_network_info);

    NVRAM_COPY((buff + *offset), &client_index,*offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_network_info.network_id),*offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_network_info.diseqc_mode),*offset, NVRAM_LONG);
}

static void InitOtherNwServices(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_OTHER_NETWORK_SERVICE_INFO nvram_other_nit_ser_info = {0,0,{0},{0},0,{0},0};

    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.network_info_index),           *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.desc.desc_frequency),          *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.desc.desc_symbol_rate),        *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.desc.desc_flags),              *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.serv_ref.service_id),          *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.serv_ref.transport_stream_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.serv_ref.original_network_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.serv_type),                    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.free_ca_mode),                 *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset),  &(nvram_other_nit_ser_info.serv_name),                    *offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
}

static void InitIpControl(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_IPCONFIG_CONTROL nv_ipconfig_control = {0};

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};
    STATUS status = ERROR;
    UBYTE nv_index = 0;
    BOOLEAN dev_type_new = FALSE;

    /*The STB can have either of NW preference ETHERNET or WIFI. The default values for the new adding record
      shall be taken for the other device type which is not currently selected preference type */

    status =  NVRAM_GetReturnPathConfiguration(&nvram_rpath_config);
    if(status == OK)
    {
        /*Identify the index which is not having the same device type which is already  in use. */
        while( nv_index < EPGE_NV_IP_CONFIG)
        {
            STORAGECONFIG_GetNvramIPConfigControl(&nv_ipconfig_control,nv_index);
            if(nvram_rpath_config.device_type != nv_ipconfig_control.device_type)
            {
                dev_type_new = TRUE;
                break;
            }
            nv_index++;
        }
    }
    if((status != OK) || (dev_type_new == FALSE))
     {
        STORAGECONFIG_GetNvramIPConfigControl(&nv_ipconfig_control,client_index);
     }
#else
    STORAGECONFIG_GetNvramIPConfigControl(&nv_ipconfig_control,client_index);
#endif


    NVRAM_COPY((buff + *offset), &(nv_ipconfig_control.source),     *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_ipconfig_control.version),    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), (nv_ipconfig_control.ip_address), *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY((buff + *offset), (nv_ipconfig_control.subnet),      *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY((buff + *offset), (nv_ipconfig_control.gateway),     *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY((buff + *offset), (nv_ipconfig_control.pri_dns),     *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY((buff + *offset), (nv_ipconfig_control.sec_dns),     *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
    NVRAM_COPY((buff + *offset), &(nv_ipconfig_control.device_type),     *offset, NVRAM_BYTE);
}

#ifdef FEATURE_AUTO_STANDBY
static void InitAutoStandby(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_settings = {0};
    STORAGECONFIG_GetAutoStandbySettings(&nvram_auto_standby_settings,E_NV_ALL_FIELD_MASK);
    NVRAM_COPY((buff+*offset), &(nvram_auto_standby_settings.auto_standby_mode),     *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_auto_standby_settings.operating_period_start_time),  *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nvram_auto_standby_settings.operating_period_end_time),    *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nvram_auto_standby_settings.auto_standby_inactivity_period),      *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nvram_auto_standby_settings.auto_standby_warning_period),       *offset, NVRAM_BYTE);
}
#endif

static void InitPPCConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PPCCONFIG_PARAMS nv_ppc_config_control = {0};
    STORAGECONFIG_GetNvramPPCConfigControl(&nv_ppc_config_control);

    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_target_set), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_resident_duration), *offset, PPC_DURATION);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_future_duration),   *offset, PPC_DURATION);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_download_duration), *offset, PPC_DURATION);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_resident_duration), *offset, PPC_DURATION);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_future_duration),   *offset, PPC_DURATION);
    NVRAM_COPY((buff + *offset), &(nv_ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_download_duration), *offset, PPC_DURATION);

}

static void InitCardSlotPPVData(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_CARD_SLOT_PPVDATA nvram_card_slot_data = {0,0,0,0,0,0};

    nvram_card_slot_data.purchase_date = NVRAM_ILLEGAL_LONG_VALUE;
    nvram_card_slot_data.expiration_date = NVRAM_ILLEGAL_LONG_VALUE;
    nvram_card_slot_data.viewed_flag = NVRAM_ILLEGAL_BYTE_VALUE;
    nvram_card_slot_data.reported_flag = NVRAM_ILLEGAL_BYTE_VALUE;
    nvram_card_slot_data.card_slot_ref = NVRAM_ILLEGAL_SLOT_NUMBER;

    NVRAM_COPY((buff+*offset), &(nvram_card_slot_data.purchase_date),  *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_card_slot_data.expiration_date),*offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_card_slot_data.viewed_flag),    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_card_slot_data.reported_flag),  *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_card_slot_data.card_slot_ref),  *offset, NVRAM_BYTE);
}

static void InitBookedPrgram(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_BOOKED_PROGRAM nv_booked_prgram = {0};

    nv_booked_prgram.booking_status                = NVRAM_ILLEGAL_BOOKING_STATUS;
    nv_booked_prgram.event_ref.event_id            = NVRAM_ILLEGAL_EVENT_ID;
    nv_booked_prgram.event_ref.service_id          = NVRAM_ILLEGAL_SERVICE_ID;
    nv_booked_prgram.event_ref.transport_stream_id = NVRAM_ILLEGAL_TRANSPORT_STREAM_ID;
    nv_booked_prgram.event_ref.original_network_id = NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID;
    nv_booked_prgram.pseudo_ch                     = NVRAM_ILLEGAL_PSEUDO_CHANNEL;
    nv_booked_prgram.content                       = NVRAM_ILLEGAL_CONTENT;
    nv_booked_prgram.rating                        = NVRAM_ILLEGAL_RATING;
    nv_booked_prgram.booking_flags                 = NVRAM_ILLEGAL_BOOKING_FLAG;
    nv_booked_prgram.start_date                    = NVRAM_ILLEGAL_START_DATE;
    nv_booked_prgram.start_time                    = NVRAM_ILLEGAL_START_TIME;
    nv_booked_prgram.duration                      = NVRAM_ILLEGAL_DURATION;
    nv_booked_prgram.ppv_slot                      = NVRAM_ILLEGAL_PPV_SLOT;
    nv_booked_prgram.currency_format_num           = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
    nv_booked_prgram.price_value                   = NVRAM_ILLEGAL_PRICE_VALUE;
    nv_booked_prgram.prog_handle                   = NVRAM_ILLEGAL_PROG_HANDLE;
    nv_booked_prgram.commited                      = (UBYTE)FALSE;

    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.booking_status),               *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.event_ref.event_id),           *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.event_ref.service_id),         *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.event_ref.transport_stream_id),*offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.event_ref.original_network_id), *offset, NVRAM_SHORT);

    NVRAM_COPY((buff + *offset),  &(nv_booked_prgram.pseudo_ch),      *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.content),         *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.rating),          *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.booking_flags),   *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.start_date),      *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.start_time),      *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.duration),        *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.ppv_slot),        *offset, NVRAM_BYTE);

    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.currency_format_num),*offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.price_value),        *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.prog_handle),        *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.commited),           *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.event_name),     *offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
    NVRAM_COPY((buff + *offset), &(nv_booked_prgram.extra_data),     *offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
}

static void InitCurrencyFormat(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_CURRENCY_FORMAT nv_currency_format = {0};
    STORAGECONFIG_CurrencyFormatInfoToDefault(&nv_currency_format);

    NVRAM_COPY((buff + *offset), &(nv_currency_format.decimal_places),  *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_currency_format.thousands_char),  *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_currency_format.decimal_char),    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_currency_format.pre_symbol),      *offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
    NVRAM_COPY((buff + *offset), &(nv_currency_format.post_symbol),     *offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
}

static void InitDuCfg(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_DU_CFG nvram_du_cfg = {0};

    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.curr_cfg_ver),           *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.new_cfg_ver),            *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.cfg_ver),            *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.girgit_action),      *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.update_mode),        *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.girgit_proj_id),     *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.girgit_proj_ver),    *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.start_date),         *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.end_date),           *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.tuning_mode),        *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.reserved_for_girgit),    *offset, (NVRAM_BYTE*10));
    NVRAM_COPY((buff+*offset), &(nvram_du_cfg.cfg.tuning_params),      *offset, NVRAM_DU_CFG_REF_SZ);
}

static void InitDuDiaganostic(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_DU_DIAGNOSTICS nvram_du_diagnostics = {0};

    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_cfg_ver),          *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_girgit_action),    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_update_mode),      *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_start_date),       *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_end_date),         *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_tuning_mode),      *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_du_diagnostics.curr_tuning_params),    *offset, NVRAM_DU_CFG_REF_SZ);
}

static void InitBookedProgramHistory(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_BOOKED_PROGRAM_HISTORY nv_booked_pgr_history = {0};

    nv_booked_pgr_history.price_value         = NVRAM_ILLEGAL_PRICE_VALUE;
    nv_booked_pgr_history.currency_format_num = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
    nv_booked_pgr_history.content_type        = NVRAM_ILLEGAL_CONTENT;
    nv_booked_pgr_history.program_id          = NVRAM_ILLEGAL_PROGRAM_ID;
    nv_booked_pgr_history.catalog_id          = NVRAM_ILLEGAL_CATALOG_ID;

    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.price_value),         *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.currency_format_num), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.content_type),        *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.program_id),          *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.catalog_id),          *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.ex_purchase_data),    *offset, (NVRAM_BYTE*EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE));
    NVRAM_COPY((buff+*offset), &(nv_booked_pgr_history.event_name),          *offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
}

static void InitSearchHistory(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SEARCH_HISTORY search_history = {0, };

    NVRAM_COPY((buff+*offset), &search_history.audio_language.lang, *offset, 3*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.subtitle_language.lang, *offset, 3*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.serv_ref.service_id, *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &search_history.serv_ref.transport_stream_id, *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &search_history.serv_ref.original_network_id, *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &search_history.criteria, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.source, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.search_field, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.start_time, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.end_time, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.catalogue_id, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.poster_media_classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.thumbnail_classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.start_year_of_release, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.end_year_of_release, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.sort_order, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.sort_type, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.offer_id, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.main_genre, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.sub_genre, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.min_parental_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.max_parental_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.max_star_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.min_star_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.content, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.is_collapse_enabled, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.is_subscription_entitlement_enabled, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(search_history.item_type_mask), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &search_history.audio_or_subtitle_language.lang, *offset, 3*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.result_element_type, *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.group_type, *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), search_history.spare_bytes, *offset, NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.searched_string[0],   *offset, EPGE_NV_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.country_of_production[0], *offset, EPGE_NV_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &search_history.broadcaster_name[0], *offset, EPGE_NV_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
}

static void InitGirgitEMM(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_GIRGIT_EMM nv_girgit_emm = {0};

    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.applied_update_version),               *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.pending_update_version),               *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm_version),                          *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.fail_count),                           *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.category),                             *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.girgit_action),                    *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.update_mode),                      *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.cfg_version),                      *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.project_type),        *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.project_id),          *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.project_ver),         *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.theme_id),            *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.resolution_modified), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.start_date),          *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.project_info.end_date),            *offset, NVRAM_LONG);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.girgit_locator.locate_mode),       *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_girgit_emm.emm.girgit_locator.tuning_params),     *offset, NVRAM_DU_CFG_REF_SZ);
}

static void InitSEConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STORAGE_SE_CONFIG se_config = {0};
    STORAGECONFIG_GetDefSeConfig(&se_config);
    if (se_config.status == OK)
    {
        NVRAM_COPY((buff +*offset), &(se_config.se_info.feature_active), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.min_recharge_amount), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.threshold_format), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.warning_threshold), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.critical_threshold), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.time_of_day), *offset, NVRAM_SHORT);
        NVRAM_COPY((buff+*offset), &(se_config.se_info.periodicity), *offset, NVRAM_SHORT);
    }
}

static void InitPrepaidServiceExpirationConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_prepaid_ser_expiration = {0};
    STORAGECONFIG_GetNvramPrepaidSvcExpInfo(&nv_prepaid_ser_expiration);

    NVRAM_COPY((buff +*offset), &(nv_prepaid_ser_expiration.start_date), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nv_prepaid_ser_expiration.threshold_days), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_prepaid_ser_expiration.timeout), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_prepaid_ser_expiration.periodicity), *offset, NVRAM_BYTE);

}

static void InitSatCR(_in_ USHORT client_index, _in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS              status                  = ERROR;
    USHORT              nv_index                = 0;
    USHORT              max_config              = MAX_USERBAND;
    SATCR_CONFIG_INFO   satcr_config_info      = {0};

    STORAGECONFIG_GetSatCrDeviceInfo(&satcr_config_info, client_index);

    if ((satcr_config_info.status == OK) && (satcr_config_info.no_of_devices != 0))
    {
        /* Initialisation of NVRAM SATCR structure will always happen with the 1st SATCR device */
        for (nv_index = 0; nv_index < max_config ; nv_index++)
        {
            NVRAM_COPY((buff+*offset), &(satcr_config_info.satcr_config.tuner_id[nv_index]), *offset, NVRAM_BYTE);
            NVRAM_COPY((buff+*offset), &(satcr_config_info.satcr_config.user_band[nv_index]), *offset, NVRAM_SHORT);
            NVRAM_COPY((buff+*offset), &(satcr_config_info.satcr_config.frequency[nv_index]), *offset, NVRAM_LONG);
        }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        NVRAM_COPY((buff+*offset), &(satcr_config_info.satcr_config.client_network_index), *offset, NVRAM_SHORT);
#endif
        status = OK;
    }
}

static void InitStorageDevice(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_STORAGE_DEVICE nv_storage_device = {0,0,0};

    if (CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
    {
        nv_storage_device.product_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device.vendor_id = NVRAM_ILLEGAL_LONG_VALUE;
        nv_storage_device.time= NVRAM_ILLEGAL_LONG_VALUE;

        NVRAM_COPY((buff+*offset), &(nv_storage_device.vendor_id),  *offset, NVRAM_LONG);
        NVRAM_COPY((buff+*offset), &(nv_storage_device.product_id), *offset, NVRAM_LONG);
        NVRAM_COPY((buff+*offset), &(nv_storage_device.time),       *offset, NVRAM_LONG);
    }
}

static void InitScrSaverSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SCREENSAVER_SETTINGS nv_scr_saver_settings = {0};

    STORAGECONFIG_GetScreenSaverSettings (&nv_scr_saver_settings);

    NVRAM_COPY((buff+*offset), &(nv_scr_saver_settings.is_enabled), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_scr_saver_settings.time_out), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_scr_saver_settings.screensaver_type), *offset, NVRAM_BYTE);
}

static void InitFrontEndType(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    STORAGECONFIG_GetDefFrontEndType (&nv_front_end_type);
    NVRAM_COPY((buff+*offset), &(nv_front_end_type.front_end_type), *offset, (NVRAM_LONG));
}

static void InitFrontEndConfiguration(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    USHORT total_frontends = 0;
    NVRAM_FRONTEND_CONFIGURATION nv_frontend_config = {0};
    STORAGE_FRONTEND_CONFIGURATION def_frontend_config = {{{0}}};
    ULONG max_frontend_config = EPGE_NV_FRONTEND_CONFIG_TYPE;

    STORAGECONFIG_GetFrontEndsConfiguration(&def_frontend_config);
    total_frontends = def_frontend_config.total_frontends;
    status = def_frontend_config.status;

    if (( OK == status ) && ( client_index < max_frontend_config ))
    {
            nv_frontend_config = def_frontend_config.nv_config[client_index];
            NVRAM_COPY((buff+*offset), &(nv_frontend_config.frontend_type), *offset, NVRAM_BYTE);
            NVRAM_COPY((buff+*offset), &(nv_frontend_config.num_active_tuners), *offset, NVRAM_BYTE);
            NVRAM_COPY((buff+*offset), &(nv_frontend_config.num_recordings), *offset, NVRAM_BYTE);
    }
}

static void InitNetworkConnectionPath(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_NETWORK_CONNECTION_PATH nv_nw_path = {0};
    STORAGE_NETWORK_CONNECTION_PATH storage_config[EPGE_NV_MAX_NETWORK_CONNECTION_PATH];
    ULONG max_nw = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT idx = 0;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    memset(storage_config, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)*EPGE_NV_MAX_NETWORK_CONNECTION_PATH));

    if ( client_index < max_nw )
    {
        STORAGECONFIG_GetNetworkConnectionPath(storage_config);

        /* Requirement to retain NVRAM_GENERAL_SETTINGS.satcr_mode value at 0th port So do a mapping from
                NVRAM_GENERAL_SETTINGS.satcr_mode to 0th network index of 0th port connection_type */
        {
            if((0 == client_index) && (OK == NVRAM_GetGeneralSettings(&general_settings)))
            {
                storage_config[0].port_info[0].connection_type = general_settings.satcr_mode ;
            }
        }

        for(idx = 0; idx < max_port; idx++)
        {
            nv_nw_path.connection_type[idx] = storage_config[client_index].port_info[idx].connection_type;
            NVRAM_COPY((buff+*offset), &(nv_nw_path.connection_type), *offset, NVRAM_BYTE);
        }
    }
}

static void InitBissConfig(_in_ USHORT client_index,_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_BISS_CONFIG nvram_biss_config = {0};

    STORAGECONFIG_GetBissConfig(client_index, &nvram_biss_config);

    NVRAM_COPY((buff + *offset), &(nvram_biss_config.service_id),          *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nvram_biss_config.transport_stream_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nvram_biss_config.original_network_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff + *offset), &(nvram_biss_config.biss_key_type),       *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nvram_biss_config.biss_word),           *offset, (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH));
}

static void InitEpgSrvListInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    EPG_SERVICE_LIST_INFO client_list_info = {0};
    NVRAM_EPG_SERVICE_LIST_INFO epg_srv_list_info = {0};

    STORAGECONFIG_GetNvramEPGServiceListInfo(&epg_srv_list_info);

    /*First Nibble is sort type*/
    epg_srv_list_info.sort_criteria = (client_list_info.sort_type) & 0x0F;
    /*Second nibble is sort order*/
    epg_srv_list_info.sort_criteria |= ((client_list_info.sort_order) << 4 ) & 0xF0;
    epg_srv_list_info.surf_mode = client_list_info.surf_mode;

    NVRAM_COPY((buff+*offset), &(epg_srv_list_info.sort_criteria), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(epg_srv_list_info.surf_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(epg_srv_list_info.reserved), *offset, NVRAM_BYTE *3 );
}

static void InitReturnPathConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};

    STORAGECONFIG_GetReturnPathConfiguration(&nvram_rpath_config);
    NVRAM_COPY((buff+*offset), &(nvram_rpath_config.device_type), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_rpath_config.port_index),  *offset, NVRAM_SHORT);
}

static void InitPsbSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PSB_SETTINGS psb_settings = {0};

    psb_settings.psb_enabled = (UBYTE)CLIENT_IsPassiveStandbyEnabled();
    psb_settings.active_to_passive_stdby_dur = CLIENT_GetActiveToPassiveStandbyDuration();

    NVRAM_COPY((buff + *offset), &(psb_settings.psb_enabled), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(psb_settings.active_to_passive_stdby_dur), *offset, (NVRAM_LONG));
    NVRAM_COPY((buff + *offset), &(psb_settings.reserved_for_future_1), *offset, (NVRAM_LONG));
    NVRAM_COPY((buff + *offset), &(psb_settings.reserved_for_future_2), *offset, (NVRAM_LONG));
    NVRAM_COPY((buff + *offset), &(psb_settings.reserved_for_future_3), *offset, (NVRAM_LONG));
}


static void InitPinControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STORAGE_NVRAM_PIN_CONTROL nvram_parental_config = {0};

    /* Get the default PIN CONTROL from client */
    CLIENT_GetDefaultPinControl(&(nvram_parental_config.nvram_pin_control.num_tries_left),
    &(nvram_parental_config.nvram_pin_control.num_time_left));
    NVRAM_COPY((buff+*offset), &(nvram_parental_config.nvram_pin_control.num_tries_left), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_parental_config.nvram_pin_control.num_time_left),  *offset, NVRAM_BYTE);
}

static void InitAutoFavSupressedGenre(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    UBYTE genre_index = 0;
    UBYTE Invalid_genre = 0xFF;
    UBYTE genre_count = 0;
    UBYTE max_fav_suppresssed_genre = (UBYTE)EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;

    NVRAM_COPY((buff+*offset), &genre_count, *offset, NVRAM_BYTE);
    for (genre_index = 0; genre_index < max_fav_suppresssed_genre; genre_index++)
    {
        NVRAM_COPY((buff+*offset), &Invalid_genre, *offset, NVRAM_BYTE);
    }
}

static void InitStorageDeveiceControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_STORAGE_DEVICE_CONTROL nv_storage_device_control = {0,0,{0}};

    STORAGECONFIG_GetStorageDeviceControl(&nv_storage_device_control);

    NVRAM_COPY((buff+*offset), &(nv_storage_device_control.validation_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_storage_device_control.reserved), *offset, (NVRAM_BYTE * 2));

}

static void InitSecondaryPinControl(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    USHORT counter = 0;
    USHORT max_entry = EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
    SEC_PIN_CONTROL_DATA sec_pin_control_data = {{0}};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitSecondaryPinControl",""));

    for (counter = 0; counter < max_entry; ++counter)
    {
        STORAGECONFIG_GetSecPinControl(counter, &sec_pin_control_data);
        if ( sec_pin_control_data.status[counter] == OK)
        {
            NVRAM_COPY((buff+*offset),&(sec_pin_control_data.nv_pin_info->pin_control_state), *offset, NVRAM_BYTE);
            NVRAM_COPY((buff+*offset),(sec_pin_control_data.nv_pin_info->password), *offset,(NVRAM_BYTE * NVRAM_MAX_PIN_LENGTH));
            NVRAM_COPY((buff+*offset),&(sec_pin_control_data.nv_pin_info->reset_emm_version), *offset,NVRAM_LONG);
        }
    }
}


static void InitializeEDIDConfig(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset)
{
    NVRAM_EDID_CONFIG  edid_settings = {0};

    STORAGECONFIG_GetNvramEDIDConfig(&edid_settings);

    NVRAM_COPY(newbuffer+ *offset, &(edid_settings.mode),*offset, NVRAM_BYTE);
}


static void InitializeScartSetting(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset)
{
    NVRAM_SCART_SETTINGS scart_settings = {0};

    STORAGECONFIG_GetNvramScartSettings(&scart_settings);

    NVRAM_COPY(newbuffer+ *offset, &(scart_settings.vcr_pin8_level),      *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset, &(scart_settings.tv_pin8_level),       *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset, &(scart_settings.vcr_video_format),    *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset, &(scart_settings.tv_video_format),     *offset, NVRAM_BYTE);
}

static void InitializeHDSetting(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset)
{
    NVRAM_HD_SETTINGS nvram_hd_settings = {0} ;

    STORAGECONFIG_GetHDSettings(&nvram_hd_settings,E_NV_ALL_FIELD_MASK);

    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.screen_horizontal_offset), *offset, NVRAM_SHORT);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.screen_vertical_offset),   *offset, NVRAM_SHORT);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.display_format),           *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.aspect_ratio),             *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.port_type),                *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.active_video_mode),        *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+ *offset,  &(nvram_hd_settings.pref_res),                 *offset, NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES);
}

static void InitUserMonitering(_in_out_ UBYTE *newbuffer, _in_out_ USHORT *offset)
{
    NVRAM_USER_MONITORING_DATA user_monitoring ={0};

    user_monitoring.last_tuned_scrambled_ch = ILLEGAL_CHANNEL_NUMBER;

    NVRAM_COPY(newbuffer+*offset,   &(user_monitoring.user_monitoring_state),   *offset, NVRAM_BYTE);
    NVRAM_COPY(newbuffer+*offset,   &(user_monitoring.time_duration),           *offset, NVRAM_SHORT);
    NVRAM_COPY(newbuffer+*offset,   &(user_monitoring.last_tuned_scrambled_ch), *offset, NVRAM_SHORT);
}

static void InitGeneralSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nv_general_settings = {0};
    ISO639 def_lang = {{0}};

    nv_general_settings.startup_entry_point_index = CLIENT_DefaultStartupEntryPointIndex () ;
    nv_general_settings.local_time_offset = CLIENT_DefaultLocalTimeOffsetMins ();
    nv_general_settings.banner_timeout = CLIENT_DefaultBannerTimeoutSecs ();
    nv_general_settings.booked_program_alert_time = CLIENT_DefaultBookedProgramAlertTime ();
    status = CLIENT_getDefaultBoxLang (&def_lang);
    if (status == OK)
    {
        memcpy((void*)&nv_general_settings.box_language, (void*)&def_lang, sizeof(ISO639));
    }
    nv_general_settings.auto_tune_option = CLIENT_DefaultAutoTuneOption ();
    nv_general_settings.no_subtitles_on_same_audio = CLIENT_DefaultNoSubtitlesOnSameAudioOption ();
    nv_general_settings.urgent_mail_on = CLIENT_DefaultUrgentMailOn ();
    nv_general_settings.region_id = CLIENT_DefaultRegionId ();
    nv_general_settings.broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
    nv_general_settings.remote_tv_enabled = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();
    nv_general_settings.num_of_lnb_config = (UBYTE)EPGE_DEFAULT_ACTIVE_NUM_OF_LNB;
    nv_general_settings.active_ir_unit = CLIENT_GetDefaultIRUnitProtocol();
    /* Set the PPV Password Setting Status to ON */
    CLIENT_getPPVPasswordStatus(&nv_general_settings.PPV_password_on);
    nv_general_settings.display_type = 0;
    nv_general_settings.display_type |= ((UBYTE) CLIENT_GetDefaultVideoDisplayMode() & DISPLAY_FORMAT_MASK);
    nv_general_settings.display_type |= ( CLIENT_DefaultAspectRatio() & 0x03) << ASPECT_RATIO_SHIFT;
    nv_general_settings.emm_based_bouquet_offset = CLIENT_EMMBasedBouquetOffset();
    nv_general_settings.top_of_search_history = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    nv_general_settings.audio_routing = CLIENT_GetDefaultAudioRouting();
    CLIENT_GetDefaultPinStatus(&nv_general_settings.pin_status);
    nv_general_settings.tv_type = CLIENT_GetDefaultTVType();
    nv_general_settings.satcr_mode = (CLIENT_GetDefaultLNBMode() & 0x0F);

    NVRAM_COPY((buff+*offset), &(nv_general_settings.startup_entry_point_index), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.local_time_offset), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.banner_timeout), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.booked_program_alert_time), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset),  (nv_general_settings.box_language.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), &(nv_general_settings.auto_tune_option), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.no_subtitles_on_same_audio), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.urgent_mail_on), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.region_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.broadcaster_network_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.PPV_password_on), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.current_currency_format_num), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.display_type), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.bouquet_id), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.satcr_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.num_of_lnb_config), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.active_ir_unit), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.remote_tv_enabled), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.ffs_list_start_index), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.emm_based_bouquet_offset), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.top_of_search_history), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.audio_routing), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.tv_type), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_general_settings.pin_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), (nv_general_settings.spare_bytes), *offset, NVRAM_NUM_SPARE_BYTES);
}

static void InitGeneralSettingsEx(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    NvUtil_InitGeneralSettingsEx(&general_settings_ex, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY((buff+*offset), &(general_settings_ex.subtitle_preference), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.subtitle_type_preference), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.pdl_playback_setting), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.frontpanel_config), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.user_settings_update_emm_id), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.master_lock_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.cloud_sync_flag), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.epg_transparency_level), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.home_screen_timeout), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(general_settings_ex.gen_purpose_flags), *offset, NVRAM_SHORT);
}

static void InitEpgPrefLangSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    UBYTE l_count = 0;
    UBYTE max_no_of_pref_lang = 0;
    UBYTE no_of_pref_lang = 0;
    NVRAM_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings = {0};

    max_no_of_pref_lang = sizeof(epg_pref_lang_settings.epg_pref_language)/sizeof(ISO639);
    no_of_pref_lang = max_no_of_pref_lang;

    status = CLIENT_GetDefaultEPGPrefLang(epg_pref_lang_settings.epg_pref_language, &no_of_pref_lang);
    if (status == OK)
    {
        if (max_no_of_pref_lang != no_of_pref_lang)
        {
            NVRAM_ERROR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitEpgPrefLangSettings()"," max_no_of_pref_lang=[%d] no_of_client_pref_lang[%d]", max_no_of_pref_lang, no_of_pref_lang));
        }
        for (l_count = 0; l_count < no_of_pref_lang; l_count++)
        {
            NVRAM_COPY((buff+*offset), (epg_pref_lang_settings.epg_pref_language[l_count].lang), *offset, (NVRAM_BYTE*3));
        }
    }
}

static void InitUpnpDeviceSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_UPNP_DEVICE_SETTINGS upnp_settings = {0};

    STORAGECONFIG_UpnpDeviceSettings(&upnp_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY(buffer+*offset, &(upnp_settings.enabled_services), *offset, NVRAM_LONG);
    NVRAM_COPY(buffer+*offset, &(upnp_settings.friendly_name), *offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}

static void InitBTAdapterDeviceSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_settings = {0};

    STORAGECONFIG_BTAdapterDeviceSettings(&bt_adapter_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY(buffer+*offset, &(bt_adapter_settings.auto_connect), *offset, NVRAM_BYTE);
    NVRAM_COPY(buffer+*offset, &(bt_adapter_settings.address), *offset, (NVRAM_BYTE * EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH));
    NVRAM_COPY(buffer+*offset, &(bt_adapter_settings.friendly_name), *offset,
        (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
}

static void InitRecommendationSettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_RECOMMENDATION_SETTINGS recommendation_settings = {0};

    STORAGECONFIG_RecommendationSettings(&recommendation_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY(buffer+*offset, &(recommendation_settings.enabled_status), *offset, NVRAM_BYTE);
}

static void InitEULASettings(_in_ USHORT eula_client_index, _in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_EULA_SETTINGS eula_settings = {0};

    STORAGECONFIG_EULASettings(eula_client_index, &eula_settings);

    NVRAM_COPY(buffer+*offset, &(eula_settings.eula_status), *offset, NVRAM_BYTE);
}

/*Initialize wifi Access point params to default values*/
static void  InitWifiAPConfigParams(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    STORAGECONFIG_WIFIAPSettings(&wifi_ap_config_params,E_NV_ALL_FIELD_MASK);

    NVRAM_COPY((buffer+*offset), &wifi_ap_config_params.ap_channel, *offset, NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_ap_config_params.ap_interface, *offset, NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_ap_config_params.ssid, *offset, EPGE_NV_MAX_WIFI_AP_SSID_SIZE *NVRAM_BYTE);
    NVRAM_COPY((buffer+*offset), &wifi_ap_config_params.pwd, *offset, EPGE_NV_MAX_WIFI_AP_PWD_SIZE *NVRAM_BYTE);
}

static void InitMOCASettings(_in_out_ UBYTE *buffer, _in_out_ USHORT *offset)
{
    NVRAM_MOCA_SETTINGS moca_settings = {0};

    STORAGECONFIG_MOCASettings(&moca_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY(buffer+*offset, &(moca_settings.bridging_status), *offset, NVRAM_BYTE);
    NVRAM_COPY(buffer+*offset, &(moca_settings.activation_status), *offset, NVRAM_BYTE);
}
static void InitNUANCESettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_NUANCE_SETTINGS nuance_settings = {0,{0},{0}};

    NVRAM_COPY(buff + *offset, &(nuance_settings.nuance_app_id), *offset, NVRAM_BYTE*EPGE_NV_MAX_NUANCE_APPID_SIZE);
    NVRAM_COPY(buff + *offset, &(nuance_settings.nuance_app_key), *offset, NVRAM_BYTE*EPGE_NV_MAX_NUANCE_APPKEY_SIZE);
}

static void InitializeServerURLInfo(_in_ USHORT client_index, _in_out_ UBYTE* buff, _in_out_ USHORT *offset)
{
    STATUS status = ERROR;
    USHORT config_size = 0;
    SERVER_URL_INFO *server_url_config = NULL;

    status = CLIENT_GetDefaultServerURLConfig((void**)&(server_url_config), &(config_size));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitializeServerURLInfo",
            "Total no of server URL informations [%d]",config_size));

    if ((status == OK) && (config_size <= EPGE_NV_MAX_SERVER_URL_INFO_COUNT))
    {
        NVRAM_COPY((buff+*offset), server_url_config[client_index].url, *offset, NVRAM_BYTE * EPGE_MAX_SERVER_URL_LEN);
        NVRAM_COPY((buff+*offset), &(server_url_config[client_index].port_number),  *offset, NVRAM_BYTE * 2);
        NVRAM_COPY((buff+*offset), &(server_url_config[client_index].address_type), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(server_url_config[client_index].ip_verson),    *offset, NVRAM_BYTE);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitializeServerURLInfo",
            "status [%d]",status));
}

static void InitSystemSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    STORAGECONFIG_SystemSettings(&nvram_system_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY((buff+*offset), &(nvram_system_settings.line_standard), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.video_standard), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_1.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_2.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_3.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_1.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_2.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_3.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.video_stop_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.channel_number), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.channel_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.volume_level), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.audio_preference), *offset, NVRAM_BYTE);
}

#ifdef FEATURE_EPG_ADS
static void InitEpgAdsConfig(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_EPG_ADS_CONFIG epg_ads_config = {0};

    epg_ads_config.acquisition_req = CLIENT_IsADAcquisitionRequiredOnBootUp();
    NVRAM_COPY((buff+*offset), &(epg_ads_config.acquisition_req), *offset, NVRAM_BYTE);
}
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
static void InitAccountBalanceInfoEx(_in_out_ UBYTE *data, _in_out_ USHORT *offset)
{

    NVRAM_ACCOUNT_BALANCE_INFO_EX nvram_balance_info = {0};

    memset(&nvram_balance_info, 0xFF, sizeof(NVRAM_ACCOUNT_BALANCE_INFO_EX));
    nvram_balance_info._inuse_and_checksum = 0;

    /* Fixed length*/
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit7), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT7_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit6), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT6_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit5), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT5_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit4), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT4_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit3), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT3_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit2), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT2_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit1), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT1_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte0bit0), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE0BIT0_SIZE);

    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit5), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT5_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit4), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT4_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit3), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT3_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit2), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT2_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit1), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT1_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit0), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT0_SIZE);
/* Variable Length*/
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit7), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT7_SIZE);
    NVRAM_COPY((data+*offset), (nvram_balance_info.byte1bit6), *offset, NVRAM_BYTE * EPGE_NV_AB_BYTE1BIT6_SIZE);
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
static void InitAccountBalanceInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_ACCOUNT_BALANCE_INFO nvram_balance_info = {0};

     memset(&nvram_balance_info, 0xFF, sizeof(NVRAM_ACCOUNT_BALANCE_INFO));
    nvram_balance_info._inuse_and_checksum = 0;

    NVRAM_COPY((buff+*offset), &(nvram_balance_info.balance_generation_date), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.daily_burn_rate), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.monthly_rent), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.next_recharge_date), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.original_balance), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.previous_recharge_amount), *offset, NVRAM_LONG);
    NVRAM_COPY((buff+*offset), &(nvram_balance_info.previous_recharge_date), *offset, NVRAM_LONG);
}
#endif /* FEATURE_ACCOUNT_BALANCE */

static void InitLowBalanceInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_LOW_BALANCE_INFO nvram_low_balance_info = {0};

    nvram_low_balance_info._inuse_and_checksum = 0;
    nvram_low_balance_info.threshold_type = 0;
    nvram_low_balance_info.bmail_read_status = TRUE;
    nvram_low_balance_info.subscription_exp_date= 0;
    NVRAM_COPY((buff+*offset), &(nvram_low_balance_info.bmail_read_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_low_balance_info.threshold_type), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_low_balance_info.subscription_exp_date), *offset, NVRAM_LONG);
}

static void InitBlockedServiceCategoryList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SERVICE_CATEGORY nv_srv_cat = {0};

    NVRAM_COPY((buff + *offset), &(nv_srv_cat.genre_list), *offset, NVRAM_BYTE*EPGE_NV_MAX_GENRE_INFO_LENGTH);
    NVRAM_COPY((buff + *offset), &(nv_srv_cat.genre_list_size), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_srv_cat.exclude), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff + *offset), &(nv_srv_cat.match_all), *offset, NVRAM_BYTE);
}

static void InitAdultFilteringSetting(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_ADULT_FILTER_SETTINGS nv_adult_filter_settings = {0};

    nv_adult_filter_settings.is_adult_filter_enabled= CLIENT_GetDefaultAdultFiteringSetting();
    NVRAM_COPY((buff+*offset), &(nv_adult_filter_settings.is_adult_filter_enabled), *offset, NVRAM_BYTE);
}

static void InitHouseHoldInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_HOUSEHOLD_INFO nv_hh_info = {0};

    NVRAM_COPY(buff+*offset, &(nv_hh_info.domain_id_len), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(nv_hh_info.domain_id), *offset, (NVRAM_BYTE * EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH));
    NVRAM_COPY(buff+*offset, &(nv_hh_info.household_id), *offset, (NVRAM_BYTE * EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH));
}

static void InitDAIInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_DAI_INFO dai_info = {0};
    NVRAM_COPY(buff+*offset, &(dai_info.PAM_length), *offset, NVRAM_SHORT);
    NVRAM_COPY(buff+*offset, &(dai_info.last_daily_cap_timeout_time), *offset, NVRAM_LONG);
    NVRAM_COPY(buff+*offset, &(dai_info.PAM), *offset, (NVRAM_BYTE * EPGE_NV_MAX_DAI_PAM_LENGTH));
}


static void InitIpcSwImageInfoList(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_IPC_SW_IMAGE_INFO ipc_image_info = {0};

    NVRAM_COPY(buff+*offset, &(ipc_image_info.manufacture_id), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(ipc_image_info.model_id), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(ipc_image_info.hardware_id), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(ipc_image_info.download_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(ipc_image_info.download_type), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(ipc_image_info.version), *offset, NVRAM_SHORT);
}

static void InitSDOSDSafeArea(_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SD_OSD_SAFE_AREA sd_osd_area = {0};

    sd_osd_area.x_co_ordinate = 0;
    sd_osd_area.y_co_ordinate = 0;

    if (CLIENT_DefaultLineStd() == dls_525_line)
    {
        sd_osd_area.width         = SD_NTSC_SCREEN_WIDTH;
        sd_osd_area.height        = SD_NTSC_SCREEN_HEIGHT;
    }
    else
    {
        sd_osd_area.width         = SD_PAL_SCREEN_WIDTH;
        sd_osd_area.height        = SD_PAL_SCREEN_HEIGHT;
    }
    NVRAM_COPY((buff+*offset), &(sd_osd_area.x_co_ordinate), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(sd_osd_area.y_co_ordinate), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(sd_osd_area.width), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(sd_osd_area.height), *offset, NVRAM_SHORT);
}

static void InitPPVConfiguration(_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PPV_CONFIGURATION ppv_config = {0};

    ppv_config.next_csb_reset_date = INVALID_CSB_RESET_DATE;
    NVRAM_COPY((buff+*offset), &(ppv_config.next_csb_reset_date), *offset, NVRAM_SHORT);
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
static void InitReminderAttributes(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};
    STORAGE_NVRAM_REMINDER_ATTRIBUTES storage_reminder_attributes = {0};

    CLIENT_GetDefaultReminderAttributes((void*)&storage_reminder_attributes);

    reminder_attributes.consider_conflict_interval = storage_reminder_attributes.consider_conflict_interval;
    reminder_attributes.conflict_interval = storage_reminder_attributes.conflict_interval;

    NVRAM_COPY((buff+*offset), &(reminder_attributes.consider_conflict_interval), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(reminder_attributes.conflict_interval), *offset, NVRAM_LONG);
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
static void InitMediaServerSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
        NVRAM_MEDIASERVER_SETTINGS mediaserver_settings = {0,UNKNOWN_SERVER,{0},{0},{0}};

        NVRAM_COPY(buff + *offset, &(mediaserver_settings.device_type), *offset, NVRAM_BYTE);
        NVRAM_COPY(buff + *offset, &(mediaserver_settings.device_udn), *offset, NVRAM_BYTE*EPGE_NV_MAX_UDN_SIZE);
        NVRAM_COPY(buff + *offset, &(mediaserver_settings.friendly_name), *offset, NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
        NVRAM_COPY(buff + *offset, &(mediaserver_settings.device_uuid), *offset, NVRAM_BYTE*EPGE_NV_MAX_UUID_SIZE);
}
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

static void InitParentalSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PARENTAL_SETTINGS nv_parental_settings = {0};

    nv_parental_settings.parental_rating = CLIENT_GetDefaultParentalRating();
    NVRAM_COPY((buff+*offset), &(nv_parental_settings.parental_rating), *offset, NVRAM_BYTE);
}

static void InitLocalPvrEnableStatusInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_LOCAL_PVR_INFO nv_local_pvr_info = {0};

    nv_local_pvr_info.is_local_PVR_enabled = CLIENT_GetLocalPVREnabledStatus();
    NVRAM_COPY((buff+*offset), &(nv_local_pvr_info.is_local_PVR_enabled), *offset, NVRAM_BYTE);
}

static void InitSatCRExtendedSettings(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = {0};

    nv_satcr_extended_settings.satcr_ub_config_set= CLIENT_GetDefaultSatCrUBConfigSet();
    NVRAM_COPY((buff+*offset), &(nv_satcr_extended_settings.satcr_ub_config_set), *offset, NVRAM_BYTE);
}

static void InitOAuthInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_OAUTH_INFO *oauth_info = NULL;

    oauth_info = (NVRAM_OAUTH_INFO *)APIMalloc(sizeof(NVRAM_OAUTH_INFO));
    if (NULL != oauth_info)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(oauth_info, sizeof(NVRAM_OAUTH_INFO), 0, sizeof(NVRAM_OAUTH_INFO));
#else
        memset(oauth_info, 0, sizeof(NVRAM_OAUTH_INFO));
#endif

        NVRAM_COPY(buff+*offset, &(oauth_info->access_token_validity), *offset, NVRAM_LONG);
        NVRAM_COPY(buff+*offset, &(oauth_info->client_id), *offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE));
        if (EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE > 1)
        {
            NVRAM_COPY(buff+*offset, &(oauth_info->access_token), *offset, (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE));
        }
        APIFree(oauth_info);
        oauth_info = NULL;
    }
}

static void InitRtnInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_RTN_INFO rtn_info = {0};

    NVRAM_COPY(buff+*offset, &(rtn_info.rtn), *offset, (NVRAM_BYTE * EPGE_NV_MAX_RTN_SIZE));
}

static void InitDCSSSLNBInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_DCSS_LNB_INFO dcss_info = {0};

    STORAGECONFIG_GetNonStdNITPID(&(dcss_info.nit_pid));
    NVRAM_COPY(buff+*offset, &(dcss_info.migration_id), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(dcss_info.nit_pid), *offset, NVRAM_SHORT);
}

static void InitNoSignalDescData(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_NOSIGNAL_DESC_DATA *nv_nosignal_desc_data = NULL;

    nv_nosignal_desc_data = (NVRAM_NOSIGNAL_DESC_DATA *)APIMalloc(sizeof(NVRAM_NOSIGNAL_DESC_DATA));
    if (NULL != nv_nosignal_desc_data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(nv_nosignal_desc_data, sizeof(NVRAM_NOSIGNAL_DESC_DATA), 0, sizeof(NVRAM_NOSIGNAL_DESC_DATA));
#else
        memset(nv_nosignal_desc_data, 0, sizeof(NVRAM_NOSIGNAL_DESC_DATA));
#endif
        /* Initialize with client default values */
        if (OK == CLIENT_GetDefaultNoSignalDescData(&(nv_nosignal_desc_data->desc_data_length),
                                                    nv_nosignal_desc_data->desc_data))
        {
            NVRAM_COPY(buff + *offset, &(nv_nosignal_desc_data->desc_data_length), *offset, NVRAM_BYTE);
            NVRAM_COPY(buff + *offset, &(nv_nosignal_desc_data->desc_data), *offset, NVRAM_BYTE*EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH);
        }
        APIFree(nv_nosignal_desc_data);
        nv_nosignal_desc_data = NULL;
    }
}

static void InitPeriodicRebootInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.feature_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.reboot_reason), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.last_mute_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.last_audio_output_level), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.last_tuned_channel), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(periodic_reboot_info.last_reboot_time), *offset, NVRAM_LONG);
}

static void InitChannelSegmentationInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_CHANNEL_SEGMENTATION_INFO nv_channel_seg_info = {0, 0, 0xFFFF, {0}};

    NVRAM_COPY((buff+*offset), &(nv_channel_seg_info.profiles_count), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nv_channel_seg_info.profile_version), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(nv_channel_seg_info.profile_ids_list), *offset, NVRAM_BYTE*EPGE_NV_MAX_CS_APPLICABLE_PROFILES);
}

static void InitPAITTransponderListVersionInfo(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO transponder_list_version_info = {0};

    NVRAM_COPY((buff+*offset), &(transponder_list_version_info.pait_version), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(transponder_list_version_info.app_major_version), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(transponder_list_version_info.app_minor_version), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(transponder_list_version_info.parse_status), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(transponder_list_version_info.last_updated_time), *offset, NVRAM_LONG);
}

static void SetActiveFlagByDefaultInWifiInformation(void)
{
    NVRAM_WIFI_INFO wifi_info = {0,};
    STATUS status = ERROR;
    USHORT wifi_info_index = 0;
    UBYTE mask = 1;

    if (NVRAM_IsItemAvailable(E_NV_WIFI_INFORMATION))
    {
        /* The active flag will be set with the 0 index if it is updated with
            wifi information If it is not then this will get set when 
            user connetcs to an accesspoint.*/
        status = NVRAM_GetWifiInformation(&wifi_info, wifi_info_index);
        if (OK == status)
        {
            wifi_info.status_flag |= (mask << 4);
            status = NVRAM_PutWifiInformation(&wifi_info, wifi_info_index);
            NVRAM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "SetActiveFlagByDefaultInWifiInformation:"," NVRAM_PutWifiInformation status = %d",
                status));
        }
    }
}

/* Generic Mapper Related Static Functions Start */
static void RunGenericMapper(_in_ USHORT cur_nv_map_id, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    BOOLEAN is_item_reset = FALSE;
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RunGenericMapper "," Current Generic Mapper Version [%d] ", cur_nv_map_id));
    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_1)
    {
        MapNVRAMOnsChecksum();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_1;
    }

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_2)
    {
        is_item_reset = IsNvramItemAlreadyReset(E_NV_GENERAL_SETTINGS, E_NV_GS_VIDEO_DISPLAY_MODE_FIELD_MASK, reset_items);
        /* If Item is already reset, then dont reset the item again. Else, reset it */
        if (FALSE == is_item_reset)
        {
            Map_display_type();
        }
        cur_nv_map_id = GENERIC_MAPPER_VALUE_2;
    }

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_3)
    {
        is_item_reset = IsNvramItemAlreadyReset(E_NV_FRONT_END_TYPE, E_NV_ALL_FIELD_MASK, reset_items);
        if (FALSE == is_item_reset)
        {
            MapFrontEndType();
        }
        cur_nv_map_id = GENERIC_MAPPER_VALUE_3;
    }

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_4)
    {
        is_item_reset = IsNvramItemAlreadyReset(E_NV_GENERAL_SETTINGS, E_NV_GS_ENTRY_POINT_FIELD_MASK, reset_items);
        if (FALSE == is_item_reset)
        {
            MapStartEntryPointIndex();
        }
        cur_nv_map_id = GENERIC_MAPPER_VALUE_4;
    }

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_5)
    {
        MapSystemSettings(reset_items);
        cur_nv_map_id = GENERIC_MAPPER_VALUE_5;
    }

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_6)
    {
        MapPPVHistory();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_6;
    }
#endif

#ifdef FEATURE_GLOBAL_SEARCH
    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_7)
    {
        MapGlobalSearchHistory();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_7;
    }
#endif
#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_8)
    {
        MapRegionInfo();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_8;
    }
#endif

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_9)
    {
        MapLnb22KHzInfo();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_9;
    }

#ifdef ALIGN_WITH_OVP
    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_10)
    {
        ResetXTVGeneralSettingsItem();
        UpdateBoxLanguageFromCustomOSDLanguage();
        EnableWifiByDefaultInWifiInformation();
        UpdateDolbyPreferenceInDolbySettings();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_10;
    }
#endif
    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_11)
    {
        SetActiveFlagByDefaultInWifiInformation();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_11;
    }

    if ((cur_nv_map_id & GENERIC_MAPPER_MASK) < GENERIC_MAPPER_VALUE_12)
    {
        updateSatcrDefaultConfiguration();
        updateNumRecInFrontEndConfig();
        cur_nv_map_id = GENERIC_MAPPER_VALUE_12;
    }
}

#ifdef FEATURE_GLOBAL_SEARCH
static void MapGlobalSearchHistory(void)
{
    NVRAM_SEARCH_HISTORY nv_search_history = {0};
    USHORT count = 0;
    STATUS status = ERROR;

    for (count = 0; count < EPGE_NV_MAX_SEARCH_HISTORY_INFO; count++)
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
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "MapGlobalSearchHistory"," History with Group info stored."));
            }
        }
    }
}
#endif

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
static void MapPPVHistory(void)
{
    NVRAM_BOOKED_PROGRAM_HISTORY booked = {0};
    DVB_EVENT_REF dvb_event_ref = {0};
    NVRAM_CARD_SLOT_PPVDATA   card_ppv_data   = {0};
    USHORT     slot_index     = 0;
    STATUS     status         = ERROR;

    for (slot_index = FIRST_NVRAM_PPV_SLOT; (slot_index - FIRST_NVRAM_PPV_SLOT) < EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY; slot_index++)
    {
        if ((NVRAM_GetCardPPVData(&card_ppv_data, (slot_index - FIRST_NVRAM_PPV_SLOT)) == OK) &&
            (NVRAM_GetPVRBookedProgramHistory(&booked, (slot_index - FIRST_NVRAM_PPV_SLOT))== OK))
        {
            if((booked.program_id != NVRAM_ILLEGAL_PROGRAM_ID)&&
                (booked.program_id  != INVALID_PROGRAM_ID) &&
                (card_ppv_data.purchase_date !=NVRAM_ILLEGAL_LONG_VALUE)&&
                (card_ppv_data.card_slot_ref != INVALID_NVRAM_SLOT_NUMBER))
                {
                    status = NVRAM_PutBookedProgramHistory(&booked,slot_index,&dvb_event_ref);
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"MapPPVHistory"," NVRAM_PutBookedProgramHistory status[%d]",status));
                }
        }
    }

}
#endif

/* Checks if the itemID is already reset before running the internal mapper*/
static BOOLEAN IsNvramItemAlreadyReset(_in_ E_NVRAM_ITEM_ID item_id, _in_ ULONG field_reset_mask, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    BOOLEAN is_item_reset = FALSE;

    if ((reset_items != NULL) && (item_id < E_NV_ALL_ITEM))
    {
        if (reset_items[item_id].field_reset_mask & field_reset_mask)
        {
            is_item_reset = TRUE;
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsNvramItemAlreadyReset:"," ItemID = %d, Field Reset Mask = 0x%x, is_item_reset = %d", item_id, field_reset_mask, is_item_reset));
    return is_item_reset;
}

static void Map_display_type(void)
{
    STATUS status = ERROR;
    TV_ASPECT_RATIOS tv_aspect_ratio=0;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = APIGetDisplayType(&tv_aspect_ratio);

    if (OK == status)
    {
        status = NVRAM_GetGeneralSettings(&general_settings);

        if (OK == status)
        {
            general_settings.display_type  &= DISPLAY_FORMAT_MASK;;
            /* tv_aspect_ratio & 0x03 , since aspect ratio  occupies 2 bits , we need to extract only 2 bits*/
            general_settings.display_type |= ((tv_aspect_ratio & 0x03) << ASPECT_RATIO_SHIFT);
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
    STATUS status = ERROR;
    ULONG nv_buffer_size = 0;
    NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer = NULL;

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
                if (OK == status)
                {
                    CheckAndWriteChecksum(nv_buffer);
                }

                API_MEM_FREE(&nv_buffer);
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"MapNVRAMOnsChecksum","Unable to allocate Memory"
                    " size [%d] ", nv_buffer_size));
            }
        }
    }
}

static void CheckAndWriteChecksum(NVRAM_OTHER_NETWORK_SERVICE_INFO *nv_buffer)
{
    UBYTE checksum = 0;
    BOOLEAN is_modified = FALSE;
    STATUS status = ERROR;
    USHORT max_nv_value = EPGE_NV_MAX_OTHER_NETWORK_SERVICES;
    ULONG nv_index = 0;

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
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CheckAndWriteChecksum "," NVRAM Checksum is updated - status[%d] ", status));
    }
}

static void MapStartEntryPointIndex(void)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = NVRAM_GetGeneralSettings(&general_settings);

    if (OK == status)
    {
        /* as reserved_byte has the actual value of entry point index update the value in startup_entry_point_index  */
        general_settings.startup_entry_point_index = general_settings.reserved_byte;
        /* update the general settings in NVRAM */
        status = NVRAM_PutGeneralSettings(&general_settings);
    }
}

/* ULive01291053:Mapper to swap header offset of E_NV_BOOKED_PROGRAM */
static STATUS MapBookedProgramHeader(void)
{
    STATUS status = ERROR;
    TABLE_INFO_T table_info = {0};
    UBYTE nv_buff[BOOKED_PROGRAM_HEADER_SIZE] = {0};
    TABLE_HEADER_T nv_hdr = {0};
    USHORT offset_size= 0;


    status = NVRAM_GetMaptableInfo(E_NV_BOOKED_PROGRAM, &table_info);
    if (status == OK && table_info.doffset)
    {
         memcpy(&nv_buff, f_nv_mapper_info->new_nvram_area + table_info.hoffset, BOOKED_PROGRAM_HEADER_SIZE);
         status = NvUtil_BufferToHeader(nv_buff, &nv_hdr);
         NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"MapBookedProgramHeader "," NvUtil_BufferToHeader status[%d]",status));
         if (status == OK)
         {
             /* To swap the offset of BOOKED_PROGRAM header:
              * Find the size of fisrt offset.
              * Copy the second offset by adding the fisrt offset and caluclated size of fisrt offset.*/
             offset_size = nv_hdr.dsize - nv_hdr.var_ele_offset[VARIABLE_ELEMENT_SECOND_INDEX];
             nv_hdr.var_ele_offset[VARIABLE_ELEMENT_SECOND_INDEX]  = nv_hdr.var_ele_offset[VARIABLE_ELEMENT_FIRST_INDEX]+ offset_size;
             NvUtil_HeaderToBuffer(nv_buff, &nv_hdr);
             NvUtil_WriteChecksumInBuffer(nv_buff, BOOKED_PROGRAM_HEADER_SIZE);
             memcpy(f_nv_mapper_info->new_nvram_area + table_info.hoffset, &nv_buff , BOOKED_PROGRAM_HEADER_SIZE);
         }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"MapBookedProgramHeader"," status[%d]", status));

    return status;
}

static void MapSystemSettings(_in_ NVRAM_RESET_SETTINGS *reset_items)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapSystemSettings", " "));

    /* Fill it up with the default settings.  Only if valid data is received from
       core overrite those values.  This is to handle corrupted core nvram
       scenario */
    STORAGECONFIG_SystemSettings(&nvram_system_settings, E_NV_ALL_FIELD_MASK);

    UpdateAudioPrefLang(&nvram_system_settings, reset_items);
    UpdateSubtitlePrefLang(&nvram_system_settings, reset_items);
    UpdateCompositeVideoOutput(&nvram_system_settings.channel_mode,
        &nvram_system_settings.channel_number, reset_items);
    UpdateAudioVolumeLevel(&nvram_system_settings.volume_level, reset_items);
    UpdateLineStandard(&nvram_system_settings.line_standard,
            &nvram_system_settings.video_standard, reset_items);
    /* Init the video stop mode */
    UpdateFreezeFrameMode(&nvram_system_settings.video_stop_mode, reset_items);
    UpdateAudioPreference(&nvram_system_settings.audio_preference, reset_items);

    status = NVRAM_PutSystemSettings(&nvram_system_settings);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapSystemSettings: ",
        "NVRAM_PutSystemSettings status[%d]", status));
}

/* Update the volume level */
static void UpdateAudioVolumeLevel(_out_ BYTE *volume_level, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    STATUS status = ERROR;
    BYTE percentage_level = 0;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BYTE left_level = 0;
    BYTE right_level = 0;
    BOOLEAN balance = FALSE;
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_VOLUME_LEVEL_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        status = APIGetDefaultVolume(&left_level, &right_level);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateAudioVolumeLevel: ",
            "APIGetDefaultVolume: status[%d] left[%d] right[%d]", status, left_level, right_level));

        status |= APIEnquireAudioLimits(&min_level, &max_level, &balance);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateAudioVolumeLevel: ",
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
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateAudioVolumeLevel: ",
        "volume_level[%d] status[%d]", *volume_level, status));
}

/* Update the line standard and video standard type */
static void UpdateLineStandard(_out_ UBYTE *line_standard, _out_ UBYTE *video_standard,
    _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    STATUS status = ERROR;
    DEF_LINE_STD def_standard = dls_525_line;
    BOOLEAN allowed_525 = FALSE;
    BOOLEAN allowed_625 = FALSE;
    VIDEO_STANDARDS video_standard_type = CS_PAL_BG;
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_VIDEO_STANDARD_TYPE_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        status = APIGetDefLineStandard(&def_standard);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateLineStandard: ",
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

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateLineStandard: ",
                "status[%d] video_standard_type[%d]", status, video_standard_type));

            if((status == OK) && (video_standard_type <= CS_SECAM_DK))
            {
                *video_standard = video_standard_type;
            }
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateLineStandard: ",
        "line_std[%d] video_std[%d] status[%d]", *line_standard, *video_standard, status));
}

static void UpdateAudioPrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    ISO639 lang = {{0}};
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_AUDIO_LANG_1_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        /* Update the audio preference language */
        if(OK == APIEnquireAudioPreferenceLanguage(PREF1_LANG, &lang))
        {
            nvram_system_settings->audio_language_1 = lang;
        }
    }

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_AUDIO_LANG_2_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        if(OK == APIEnquireAudioPreferenceLanguage(PREF2_LANG, &lang))
        {
            nvram_system_settings->audio_language_2 = lang;
        }
    }

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_AUDIO_LANG_3_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        if(OK == APIEnquireAudioPreferenceLanguage(PREF3_LANG, &lang))
        {
            nvram_system_settings->audio_language_3 = lang;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateAudioPrefLang: ",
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

static void UpdateSubtitlePrefLang(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings,
    _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    ISO639 lang = {{0}};
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_SUBT_LANG_1_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        /* Update the subtitle preference language */
        if(OK == APIEnquireSubtitlePreferenceLanguage(PREF1_LANG, &lang))
        {
            nvram_system_settings->subtitle_language_1 = lang;
        }
    }

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_SUBT_LANG_2_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        if(OK == APIEnquireSubtitlePreferenceLanguage(PREF2_LANG, &lang))
        {
            nvram_system_settings->subtitle_language_2 = lang;
        }
    }

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_PREFERRED_SUBT_LANG_3_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        if(OK == APIEnquireSubtitlePreferenceLanguage(PREF3_LANG, &lang))
        {
            nvram_system_settings->subtitle_language_3 = lang;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateSubtitlePrefLang: ",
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
    _out_ UBYTE *channel_number, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    CHANNEL_MODE ch_mode = EUR_UHF;
    UBYTE ch_number = 0;
    STATUS status = ERROR;
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_COMPOSITE_VIDEO_OUTPUT_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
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
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateCompositeVideoOutput: ",
        "APIGetCompositeVideoOutput: status[%d] mode[%d] channel_number[%d]",
        status, ch_mode, channel_number));
}

static void UpdateFreezeFrameMode(_out_ UBYTE *video_stop_mode, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    VIDEO_STOP_MODES stop_mode = FZ_DEFAULT;
    STATUS status = ERROR;
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_FREEZE_FRAME_MODE_FIELD_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        status = APIGetDefaultFreezeFrameMode(&stop_mode);
        if((status == OK) && (stop_mode >= FZ_FRAME) && (stop_mode <= FZ_DEFAULT))
        {
            *video_stop_mode = stop_mode;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateFreezeFrameMode: ",
        "APIGetDefaultFreezeFrameMode: status[%d] video_stop_mode[%d]",
        status, video_stop_mode));
}

static void UpdateAudioPreference(_out_ UBYTE *aud_preference, _in_ NVRAM_RESET_SETTINGS *reset_items)
{
    AUDIO_PREFERENCE audio_pref = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;
    STATUS status = ERROR;
    BOOLEAN is_item_reset = FALSE;

    is_item_reset = IsNvramItemAlreadyReset(E_NV_SYSTEM_SETTINGS,
        E_NV_CGS_AUDIO_PREFERENCE_MASK, reset_items);

    if(is_item_reset == FALSE)
    {
        status = APIGetAudioPreference(&audio_pref);
        if(status == OK)
        {
            *aud_preference = (UBYTE) audio_pref;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UpdateAudioPreference: ",
        "APIGetAudioPreference: status[%d] aud_preference[%d]",
        status, *aud_preference));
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


#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
/* This code is added only for the projects who has dynamic channel listing using card bouquet and bouquet is set by EPG*/
/* The reason for adding code is to fallback on deafult bouquet based on country selected during FTI,
/*    but currently application has not set counrty with Engine and only bouquet  has set
/*    hence to find out country we need to read bouquet set in NVRAM and
/* get the country mapping based on bouquet using client macro. With this changes application will set country with engine
        and hence new box will this image will not be any problem
*/
static STATUS GetCountryFromBouquetIdStoredInNvram(_out_ COUNTRY_CODE *country_code)
{
    NVRAM_GENERAL_SETTINGS nv_general_settings = {0};
    USHORT bouquet_id = 0;
    STATUS status = ERROR;

    if ((country_code) && (!CLIENT_IsOverrideCardRegionID()))
    {
        status = STORAGE_GetGeneralSettings(&nv_general_settings);
        if (status == OK)
        {
            bouquet_id = nv_general_settings.bouquet_id;
            if ((bouquet_id != 0) && (bouquet_id != CLIENT_GetDefaultCardBouquetID()))
            {
                status = CLIENT_GetCountryCodeFromBouquetID(bouquet_id, country_code);
            }
        }
    }
    return status;
}

static void MapRegionInfo(void)
{
        STATUS status = ERROR;
        NVRAM_REGION_INFO nvram_data = {0,0,{{0}}};
        COUNTRY_CODE country_code = {{0}};
        USHORT override_card_region_id = EPGE_NV_OVERRIDE_REGIONID_FROM_CARD ? TRUE : FALSE;

        if (override_card_region_id == TRUE)
        {
            status = GetCountryFromBouquetIdStoredInNvram(&country_code);
            if (status == OK)
            {
                nvram_data.region_id = INVALID_REGION_ID;
                nvram_data.country_code = country_code;
                status = NVRAM_PutRegionInfo(&nvram_data);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapRegionInfo:"," NVRAM_PutRegionInfo status = %d",status));
            }
        }
}
#endif

static void MapLnb22KHzInfo(void)
{
    NVRAM_LNB_CONFIG nv_lnb_config = {0};
    STATUS status = ERROR;
    USHORT nvram_index = 0;

    if (NVRAM_IsItemAvailable(E_NV_LNB_CONFIG))
    {
        for (nvram_index=0; nvram_index < EPGE_NV_MAX_NETWORK_INFO ; nvram_index++)
        {
            status = NVRAM_GetLNBConfig(&nv_lnb_config, nvram_index);
            if (status == OK)
            {
                nv_lnb_config.lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;
                status = NVRAM_PutLNBConfig(&nv_lnb_config, nvram_index);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"MapLnb22KHzInfo:"," NVRAM_PutLNBConfig status = %d",status));
            }
        }
    }
}

static USHORT SetCloudSyncFlag(void)
{
    NVRAM_GENERAL_SETTINGS nv_general_settings = {0};
    NVRAM_FAVORITE_CHANNEL *fav_chanl = NULL;
    NVRAM_BLOCKED_CHANNEL *blocked = NULL;
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};
    ISO639 def_lang = {{0}};
    STATUS status = ERROR;
    USHORT cloud_sync_flag = 0;
    USHORT index = 0;
    if (NVRAM_IsItemAvailable(E_NV_CUSTOM_OSD_SETTINGS))
    {
        status = NVRAM_GetCustomOSDSettings(&osd_settings);
    }
    else
    {
        status = NVRAM_GetGeneralSettings(&nv_general_settings);
        memcpy((void*)&osd_settings.lang, (void*)&nv_general_settings.box_language, sizeof(ISO639));
    }
    if (OK == status)
    {
        status = CLIENT_getDefaultBoxLang (&def_lang);
        if( OK == status && memcmp((void*)&osd_settings.lang, (void*)&def_lang, sizeof(ISO639)) )
        {
            cloud_sync_flag |= E_NV_GSEX_CS_UI_LANG_BIT_MASK;
        }

        fav_chanl = (NVRAM_FAVORITE_CHANNEL *)APIMalloc(sizeof(NVRAM_FAVORITE_CHANNEL) * EPGE_NV_MAX_FAV_SERVICES);
        if (NULL != fav_chanl)
        {
            status = NVRAM_GetFavoriteList(fav_chanl);
            if (OK == status)
            {
                for(index = 0; index < EPGE_NV_MAX_FAV_SERVICES; index++)
                {
                    if(fav_chanl[index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                    {
                        cloud_sync_flag |= E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK;
                        break;
                    }
                }
            }
            API_MEM_FREE(&fav_chanl);
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"SetCloudSyncFlag:","APIMalloc failed for Favorites"));
        }

        blocked = (NVRAM_BLOCKED_CHANNEL *)APIMalloc(sizeof(NVRAM_BLOCKED_CHANNEL) * EPGE_NV_MAX_BLOCKED_SERVICES);
        if (NULL != blocked)
        {
            status = NVRAM_GetBlockedChannelList(blocked);
            if (OK == status)
            {
                for(index = 0; index< EPGE_NV_MAX_BLOCKED_SERVICES; index++)
                {
                    if(blocked[index].pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
                    {
                        cloud_sync_flag |= E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK;
                        break;
                    }
                }
            }
            API_MEM_FREE(&blocked);
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"SetCloudSyncFlag:","APIMalloc failed for Blocked"));
        }
    }

    return cloud_sync_flag;
}

#ifdef ALIGN_WITH_OVP
/*As XTV settings are not exposed in UI, we need to reset to default from MW*/
static void ResetXTVGeneralSettingsItem(void)
{
    ULONG field_reset_mask = 0;

    if (NVRAM_IsItemAvailable(E_NV_XTV_GENERAL_SETTINGS))
    {
        field_reset_mask = E_NV_XTV_GS_RB_DURATION_FIELD_MASK | \
                            E_NV_XTV_GS_START_GUARD_TIME_FIELD_MASK | \
                            E_NV_XTV_GS_END_GUARD_TIME_FIELD_MASK | \
                            E_NV_XTV_GS_RB_START_TIME_FIELD_MASK | \
                            E_NV_XTV_GS_RECORD_LATENCY_DURATION_FIELD_MASK | \
                            E_NV_XTV_GS_RECORD_TRANSFER_THRESHOLD_FIELD_MASK | \
                            E_NV_XTV_GS_DISK_EVENT_DELETION_MODE_FIELD_MASK;

        NvReset_XtvSettings (field_reset_mask);
    }

}
static void UpdateBoxLanguageFromCustomOSDLanguage(void)
{
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};
    STATUS status = ERROR;

    /*Custom language is used from project, then need to take box language from here*/
    if (NVRAM_IsItemAvailable(E_NV_CUSTOM_OSD_SETTINGS))
    {
        if (OK == (status = NVRAM_GetCustomOSDSettings(&osd_settings)))
        {
            status = NVRAM_GetGeneralSettings (&general_settings);
            if (OK == status)
            {
                general_settings.box_language.lang[0] = osd_settings.lang.lang[0];
                general_settings.box_language.lang[1] = osd_settings.lang.lang[1];
                general_settings.box_language.lang[2] = osd_settings.lang.lang[2];

                status = NVRAM_PutGeneralSettings(&general_settings);
            }
        }
    }
}

static void UpdateDolbyPreferenceInDolbySettings(void)
{
    NVRAM_DOLBY_DIGITAL_SETTINGS spdif_dolby_info = {0,};
    NVRAM_DOLBY_DIGITAL_SETTINGS hdmi_dolby_info = {0,};
    STATUS status = ERROR;

    if (NVRAM_IsItemAvailable(E_NV_DOLBY_DIGITAL_SETTINGS))
    {
        status = NVRAM_GetDolbyDigitalSettings(&spdif_dolby_info,STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);

        /*In AstroEvo projects DD preference is selected based on the settings selection, So it may have
        DD_NOT_PREFERRED or DD_PREFERRED.*/
        if ((OK == status) && (spdif_dolby_info.dolbyDigitalEnableStatus==DD_NOT_PREFERRED) &&
            (spdif_dolby_info.audioOutputPreference==DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF))
        {
            spdif_dolby_info.dolbyDigitalEnableStatus = DD_PREFERRED;
            status = NVRAM_PutDolbyDigitalSettings(&spdif_dolby_info,STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "UpdateDolbyPreferenceInDolbySettings:","Updated spdif dolby settings with DD_PREFERRED IEC958Update_status=[%d]",status));
        }
        else if ((OK == status) && (spdif_dolby_info.dolbyDigitalEnableStatus==DD_PREFERRED) &&
            (spdif_dolby_info.audioOutputPreference==DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF))
        {
            spdif_dolby_info.dolbyDigitalEnableStatus = DD_NOT_PREFERRED;
            status = NVRAM_PutDolbyDigitalSettings(&spdif_dolby_info,STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "UpdateDolbyPreferenceInDolbySettings:","Updated spdif dolby settings with DD_NOT_PREFERRED IEC958Update_status=[%d]",status));
        }

        status = NVRAM_GetDolbyDigitalSettings(&hdmi_dolby_info,STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);

        /*AstroEvo Audio setting screen has single audio preference option. These value is set to two ports
        (HDMI and SPDIF) internally. But AstroIVP Audio setting screen has both ports preference option.
        So while migration, update HDMI audio type as same as SPDIF one. Refer CTR-3555 for more info. */
        if (OK == status)
        {
            hdmi_dolby_info.dolbyDigitalEnableStatus = spdif_dolby_info.dolbyDigitalEnableStatus;
            hdmi_dolby_info.audioOutputPreference = spdif_dolby_info.audioOutputPreference;
            status = NVRAM_PutDolbyDigitalSettings(&hdmi_dolby_info,STORAGE_DIGITAL_AUDIO_DEVICE_HDMI);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "UpdateDolbyPreferenceInDolbySettings:","Updated HDMI dolby settings as same as  spdif dolby settings HDMIUpdate_status=[%d]",status));
        }
    }
}

static void EnableWifiByDefaultInWifiInformation(void)
{
    NVRAM_WIFI_INFO wifi_info = {0,};
    STATUS status = ERROR;
    USHORT wifi_info_index = 0;

    if (NVRAM_IsItemAvailable(E_NV_WIFI_INFORMATION))
    {
        for (wifi_info_index = 0; wifi_info_index < EPGE_NV_WIFI_INFO_COUNT; wifi_info_index++)
        {
            status = NVRAM_GetWifiInformation(&wifi_info, wifi_info_index);
            if (OK == status)
            {
                wifi_info.status_flag |= (1 << 3);
                status = NVRAM_PutWifiInformation(&wifi_info, wifi_info_index);
                if (OK == status)
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "EnableWifiByDefaultInWifiInformation:"," NVRAM_PutWifiInformation index [%d] status = %d",
                        wifi_info_index, status));
                }
                else
                {
                    NVRAM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "EnableWifiByDefaultInWifiInformation:"," NVRAM_PutWifiInformation failed for index [%d] status = %d",
                        wifi_info_index, status));
                }
            }
        }
    }
}
#endif

/* Updates UserBandConfigList on to NVRAM In case of Dual SATCR and DCSS the configuration has to be
   update based on the default client config. */
static void updateSatcrDefaultConfiguration(void)
{
    STATUS              status                  = ERROR;
    USHORT              idx                     = 0;
    NVRAM_GENERAL_SETTINGS general_settings     = {0};
    SATCR_DEVICE_INFO   *satcr_info             = NULL;
    NVRAM_SATCR_CONFIG  satcr_config            = {0};
    USHORT              no_of_device            = 0;
    UBYTE               current_satcr_mode      = 0;
    USHORT              nv_index                = 0;
    USHORT              satcr_config_index      = 0;
    uint32_t            total_lnb_modes         = 0;
    uint32_t *live_tuner_reserved_lnb_modes     = NULL;

    do
    {
        /* This is applicable only when there are more than one SATCR device supported and
        previous software was with Single SATCR. */
        status = CLIENT_GetLiveTunerReservedLnbModes(&total_lnb_modes, &live_tuner_reserved_lnb_modes);
        if ((status == OK) && (live_tuner_reserved_lnb_modes != NULL))
        {
            /* Get the current Satcr mode set in the General settings. */
            if ((status = NVRAM_GetGeneralSettings(&general_settings)) == OK)
            {
                current_satcr_mode = general_settings.satcr_mode & 0x0F;
                current_satcr_mode += 1;/* LNB mode is set with one decremented */
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"updateSatcrDefaultConfiguration","Unable to get general settings"
                    " status [%d] ", status));
                break;
            }
            if ((current_satcr_mode == SATCR_DEVICE_1) ||
                (current_satcr_mode == SATCR_DEVICE_2))
            {
                /* Bein requirement is NVRAM-index 2 User Band entries should be set
                    based on the current mode set.*/
                nv_index = 1;
            }
            else if (current_satcr_mode == SUPER_SATCR_EN50607)
            {
                /* Bein requirement is if it is SUPER_SATCR_EN50607 (DCSS) nvindex 0 to be
                   updated with the default 24 band configuration from Client config.*/
                nv_index = 0;
            }
            else
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"updateSatcrDefaultConfiguration",
                        "No NVRAM mapper activity required"));
                break;
            }

            /* Order varies on project. Choose the order from client config */
            if (STORAGE_GetSATCRIndexbyDeviceId(current_satcr_mode, &satcr_config_index) != OK)
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"updateSatcrDefaultConfiguration","Unable to get Satcr Index based on Device ID"
                    " status [%d] ", status));
                break;
            }

            /* Get the default configuration, based on it UB data to be updated.*/
            status = CLIENT_GetSATCRDevicesInfo(&satcr_info, &no_of_device);
            if ((status == OK) && (satcr_info != NULL) && (no_of_device != 0))
            {
                for (idx = 0; idx < MAX_USERBAND; idx++)
                {
                    satcr_config.frequency[idx] =
                            (satcr_info + satcr_config_index)->user_band_freq[idx];
                    satcr_config.tuner_id[idx] =
                            (satcr_info + satcr_config_index)->freq_to_tuner_map[idx];
                    satcr_config.user_band[idx] = idx;
                }
                satcr_config.client_network_index = (satcr_info + satcr_config_index)->client_network_idx;
            }

            if (NVRAM_PutSATCRConfig(&satcr_config, nv_index) == OK)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"updateSatcrDefaultConfiguration",
                        "Reset of NVRAM items is successfull"));
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"updateSatcrDefaultConfiguration",
                    "NVRAM_PutSATCRConfig failed Unable to get general settings"));
            }
        }
    } while(FALSE);
}

/* Updates num_recordings on to NVRAM (NVRAM_FRONTEND_CONFIGURATION) for LNB mode SUPER_SATCR_EN50607 */
static void updateNumRecInFrontEndConfig(void)
{
    STATUS status = ERROR;
    uint32_t total_lnb_modes = 0;
    uint32_t *live_tuner_reserved_lnb_modes = NULL;
    UBYTE current_lnb_mode = 0;
    USHORT count = 0;
    USHORT idx = 0;
    USHORT num_frontend = 0;
    NVRAM_FRONTEND_CONFIGURATION nv_config = {0};
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    FRONTEND_CONFIGURATION *fe_client_config = NULL;

    do
    {
        /* Check whether the configuration of lnb modes for which live tuner are reserved is set*/
        status = CLIENT_GetLiveTunerReservedLnbModes(&total_lnb_modes, &live_tuner_reserved_lnb_modes);
        if ((status == OK) && (live_tuner_reserved_lnb_modes != NULL))
        {
            /* Get the current LNB mode set in the General settings. */
            if ((status = NVRAM_GetGeneralSettings(&general_settings)) == OK)
            {
                current_lnb_mode = general_settings.satcr_mode & 0x0F;
                current_lnb_mode += 1;/* LNB mode is set with one decremented */
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"updateNumRecInFrontEndConfig",
                    "Unable to get general settings status [%d] ", status));
                break;
            }

            if (current_lnb_mode == SUPER_SATCR_EN50607)
            {
                /* Bein requirement is if current lnb mode is SUPER_SATCR_EN50607 (DCSS) then to set
                   number of recording as 4.*/
                for (count = 0; count < EPGE_NV_FRONTEND_CONFIG_TYPE; count++)
                {
                    status = NVRAM_GetFrontEndConfiguration(count, &nv_config);
                    if ((status == OK) && (nv_config.frontend_type == SATELLITE_FRONTEND))
                    {
                        status = CLIENT_GetFrontEndsConfiguration(&fe_client_config, &num_frontend);
                        if ((status == OK) && (fe_client_config != NULL))
                        {
                            for (idx = 0; idx < num_frontend; idx++)
                            {
                                if (fe_client_config[idx].tuner_info.frontend_type == SATELLITE_FRONTEND)
                                {
                                    nv_config.num_recordings = fe_client_config[idx].num_recordings;
                                    break;
                                }
                            }
                            status = NVRAM_SetFrontEndConfiguration(count, &nv_config);
                            if (status == OK)
                            {
                                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"updateNumRecInFrontEndConfig",
                                    "NVRAM_SetFrontEndConfiguration is successfull to update num_recordings item"));
                            }
                            else
                            {
                                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"updateNumRecInFrontEndConfig",
                                    "NVRAM_SetFrontEndConfiguration is failed to update num_recordings item"));
                            }
                            break;
                        }
                    }
                }
            }
            else
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"updateNumRecInFrontEndConfig",
                        "No NVRAM mapper activity required"));
                break;
            }
        }
    } while(FALSE);
}


static void InitOnScreenLangEnable(_in_out_ UBYTE *buff, _in_out_ USHORT *offset)
{
    NVRAM_ON_SCREEN_LANG lang_enable = {0};

    STORAGECONFIG_GetOnScreenLangEnabled(&(lang_enable.on_screen_lang));
    NVRAM_COPY(buff+*offset, &(lang_enable.on_screen_lang), *offset, NVRAM_BYTE);
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
static void InitCECSettings(_in_out_ UBYTE *buff,
    _in_out_ USHORT *offset)
{
    NVRAM_HDMI_CEC_SETTINGS nv_cec = {0};

    STORAGECONFIG_GetHDMICECSettings(&nv_cec);
    NVRAM_COPY(buff+*offset, &(nv_cec.cec_enable), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff+*offset, &(nv_cec.cec_one_touch_play_enable),
        *offset, NVRAM_BYTE);
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */
/* Generic Mapper Related Static Functions End */

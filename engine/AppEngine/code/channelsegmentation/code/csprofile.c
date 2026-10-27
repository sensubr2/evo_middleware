/*********************************************************************************
*           Copyright (c) 2024       : NDS - News Digital Systems                *
*                                                                                *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                 *
**********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.          *
* without whose prior written permission its contents must not be published,     *
* adapted or reproduced in any form or disclosed or issued to any third party.   *
******************************************************************************   *
*                                                                                *
*  Project Name             :  AppEngine                                         *
*  Task/Module Name         :  Profile Parser for channel segmentation           *
*  File Name                :  csprofile.c                                       *
*  Author                   :  Basavantakumar                                    *
*  Originated               :                                                    *
*                                                                                *
*  Description              :   Parser interface for channel segmentation module *
*                                                                                *
**********************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
**********************************************************************************/
/* General Includes */

#include <time.h>
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "appevent.h"
#include "apigui.h"
#include "locator.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicontext.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "context.h"
#include "client_cfg.h"

/* Appengine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "csutil.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

/************ Enums definations ******************************/

typedef enum _CS_PROFILE_DATA_STATUS
{
    CS_PROFILE_DATA_STATUS_NOT_AVAILABLE,   /* bootup state, parsing failed state*/
    CS_PROFILE_DATA_STATUS_READY,           /* After valid data from NVRAM, on AP list creation with new data (new file or attribute update) */
    CS_PROFILE_DATA_STATUS_LAST
}CS_PROFILE_DATA_STATUS;

typedef enum _CS_PROFILE_UPDATE_STATUS
{
    CS_PROFILE_STATUS_NONE,                         /* default state on bootup when profile file not present */
    CS_PROFILE_STATUS_PARSING,                      /* this status will be set on start parsing the file from FFS */
    CS_PROFILE_STATUS_PARSING_FAILED,               /* On reaching this state, update profile DATA status as Not Available */
    CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED,      /* On populating all required attributes*/
    CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE, /* Smart card not present*/
    CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS,        /* Iterative Profile Applicability in Progress. During this state Generate Profile ID List will start fresh by cancelling the update progress */  
    CS_PROFILE_STATUS_AP_UPDATE_COMPLETE,           /* Iterative Profile Applicability in Completed. update profile DATA status as Available (it could be already in same state also) */ 
    CS_PROFILE_STATUS_LAST
}CS_PROFILE_UPDATE_STATUS;

typedef enum _PROFILE_HEADER_FIELD
{
    PROFILE_HEADER_FIELD_RECORD_TYPE,
    PROFILE_HEADER_FIELD_VERSION,
    PROFILE_HEADER_FIELD_CREATION_DATE,
    PROFILE_HEADER_FIELD_SCHEMA,
}PROFILE_HEADER_FIELD;

#define BYTE_SIZE                   (1)
#define SHORT_SIZE                  (2)
#define LONG_SIZE                   (4)
#define ZIP_CODE_SIZE               (6)
#define STB_PLATFORM_LEN            (4)

#define PROFILE_SCHEMA_VERSION      (0x01)
#define PROFILE_RCOERD_TYPE         (0xFA)

#define BOX_RESOLUTION_MASK         (0x03)
#define DUNNING_STATE_MASK          (0x0C)
#define BOX_DEACTIVATION_STATE_MASK (0x30)
#define BOX_TYPE_MASK               (0xC0)

#define ATTRIBUTE_HANDLE_WAIT_TIME          (30 * 60)       /* default 30 minutes */
#define POPULATE_AP_HANDLE_WAIT_TIME        (5)             /*default 5 sec */
#define COMPARE_MAX_PROFILE_PER_ITERATION   (5)

#define INVALID_PROFILE_VERSION     (0xFFFF)
#define COMBINE_IDS(identity) ((int)((identity.hardware_id << 8) | identity.manufacturer_id))

#define APPLICABLE_PROFILE(record_type, schema) \
           ((PROFILE_RCOERD_TYPE == record_type)  && (PROFILE_SCHEMA_VERSION == schema))

#define GET_BOX_RESOLUTION(value, mask) \
    (((value) & (mask)) == BOX_RESOLUTION_UNDEF ? BOX_RESOLUTION_UNDEF : \
     (((value) & (mask)) == BOX_RESOLUTION_SD ? BOX_RESOLUTION_SD : BOX_RESOLUTION_HD))

#define GET_DUNNING_STATE(value, mask) \
    (((value) & (mask)) == DUNNING_STATE_UNDEF ? DUNNING_STATE_UNDEF : \
     (((value) & (mask)) == DUNNING_STATE_INACTIVE ? DUNNING_STATE_INACTIVE : DUNNING_STATE_ACTIVE))

#define GET_SUBSCRIPTION_STATE(value, mask) (value & mask) == SUBSCRIPTION_STATE_UNDEF ? SUBSCRIPTION_STATE_UNDEF : \
    ((value & mask) == SUBSCRIPTION_STATE_ACTIVE ? SUBSCRIPTION_STATE_ACTIVE : SUBSCRIPTION_STATE_DEACTIVE)

#define GET_BOX_TYPE(value, mask) (value & mask) == BOX_TYPE_UNDEF ? BOX_TYPE_UNDEF : \
    ((value & mask) == BOX_TYPE_ZAPPER ? BOX_TYPE_ZAPPER : BOX_TYPE_PVR)

#define READ_2_BYTES(array, index) \
    ((unsigned int)(array[index + 1]) | \
    ((unsigned int)(array[index]) << 8))

#define SIGN_BIT(x) (((x) >> 15) & 0x1)

/********************* structures *****************************/
typedef struct _PROFILE_HEADER
{
    UBYTE record_type;
    USHORT version;
    UBYTE schema;
}PROFILE_HEADER;

typedef struct _CS_PROFILE_DATA
{
    USHORT profile_version;
    USHORT num_profiles;
    CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data;
}CS_PROFILE_DATA;

/**************************************************************/

/************ Global variables *******************************/
/* User data cache. This data is used to match the profile attributes applicablity to the user */
static CS_ATTRIBUTE_INFO f_attribute_info;

/* User Applicable profile ID cache. It is subset profile id's which match to the user data */
static CS_PROFILE_ID_LIST f_applicable_profile_ids; 

/* Parsed master copy of  'profile' binary data */
static CS_PROFILE_DATA f_master_profile_data; 

/* Applicable Profile Data available status */
static CS_PROFILE_DATA_STATUS f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;

static CS_PROFILE_UPDATE_STATUS f_profile_update_status = CS_PROFILE_STATUS_NONE;

/* On Attribute updates from VideoGuard, Timer to wait before processing updates */
static TIMEUTIL_TIMER f_vg_attribute_update_handler_timer = {0, NULL, NULL};

/* Timer to wait for Iterative handling of the Applicable Profile check */
static TIMEUTIL_TIMER f_iterative_wait_handle_timer = {0, NULL, NULL};

/* Data for profile applicablity itertive handling */
static UBYTE f_profile_id_counter = 0; 
static UBYTE f_ap_profile_id_counter = 0; 

/*Flag to generate applicable profiles on first time on acquisition of profile file*/
static BOOLEAN f_refresh_ap_list = TRUE;
static ULONG f_profile_binary_data_size = 0;

/***************************static function declarations ***********************/
static void PopulateApplicableProfiles(void);
static void ParseProfileHeader(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset,
    _out_ PROFILE_HEADER *header);
static STATUS ParseProfiletAttributes(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset,
    _out_ CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data);
static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *attribute, 
    _in_ CS_ATTRIBUTE_INFO *stb_attributes);
static void PopulateBoxResolution(_out_ UBYTE *box_resolution);
static void PoulateBoxType(_out_ UBYTE *box_type);
static STATUS PopulateSTBIdentity(_out_ USHORT *stb_identity);
static STATUS PopulateBoxDunningState(_out_ UBYTE *dunning_state);
static STATUS PopulateStbAttributeInfo(void);
static STATUS GetSubscriptionState(UBYTE *subscription_state);
static STATUS GetCAPersonalBitStatus(_in_ UBYTE region_block_index ,
    _in_ USHORT region_bit_location, _out_ BOOLEAN *bit_set);
static BOOLEAN MatchZipCode(const UBYTE *str, const UBYTE *pattern);
static BOOLEAN IsDuplicateProfileAttribute(_in_ UBYTE attribute_type,
    _in_ const CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data,
    _in_ UBYTE parsed_attribute_count);
static STATUS GetAreaAndRelativeBitFromAbsoluteBit(_in_ USHORT abs_num, 
    _out_ UBYTE *area, _out_ USHORT *rel_bit);
static BOOLEAN HandleOtherAttributeUpdate(void);
static void FreeProfileDataMem(void);
static void AttributeUpdateTimer(void);
static STATUS AttributeUpdateTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static void PopulateAPTimer(void);
static STATUS PopulateAPTimeoutProc(_in_ TIMEUTIL_TIMER *Timer);
static void StoreProfileInfo(void);
static void ParseProfileAndFetchSTBData(void);
static STATUS ParseProfileFile(_in_ UBYTE *profile_binary_data);

/***********************Interface implemenation ***************************/

/* Called from CSHandleMHCModuleAcquire() on profile.bin version update &
    card inserted */
void CSPROFILE_GenerateProfileIdList(void)
{
    USHORT prv_profile_version = 0xFFFF; /*Previous profile version*/

    EPGE_ENTRY_DBG(("CSPROFILE_GenerateProfileIdList"));
    EPGE_DBG(("CSPROFILE_GenerateProfileIdList f_profile_update_status = %d, f_cs_profile_data_status = %d",
        f_profile_update_status, f_cs_profile_data_status));
    PRINT_START_TIMESTAMP(__func__);

    /* Clear running timers */
    if (TIMEUTIL_IsTimerRunning(&f_iterative_wait_handle_timer))
    {
        TIMEUTIL_ClearTimer(&f_iterative_wait_handle_timer);
    }
    if (TIMEUTIL_IsTimerRunning(&f_vg_attribute_update_handler_timer))
    {
        TIMEUTIL_ClearTimer(&f_vg_attribute_update_handler_timer);
    }

    if (CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS == f_profile_update_status)
    {
        f_profile_id_counter = 0; f_ap_profile_id_counter = 0;
    }

    if (CS_PROFILE_DATA_STATUS_READY == f_cs_profile_data_status)
    {
        /* Copy old profile_version */
        prv_profile_version = f_master_profile_data.profile_version;
    }

    ParseProfileAndFetchSTBData();

    if (CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED == f_profile_update_status)
    {
        /* PopulateApplicableProfiles if nw profile version is different then old profile_version */
        EPGE_DBG(("CSPROFILE_GenerateProfileIdList: prv_profile_version = %d, new_profile_version = %d",
            prv_profile_version, f_master_profile_data.profile_version));
        /* Populate AP if it is different profile OR on first time acquisation of profile file
           to handle scenario where box rebooted before AP list refreshed on change in STB attribute */
        if ((f_master_profile_data.profile_version != prv_profile_version) ||
            (f_refresh_ap_list == TRUE))
        {
            PopulateApplicableProfiles();
            f_refresh_ap_list = FALSE;
        }
    }

    PRINT_END_TIMESTAMP(__func__);
    EPGE_DBG(("CSPROFILE_GenerateProfileIdList: Exit"));
    EPGE_EXIT_DBG(("CSPROFILE_GenerateProfileIdList"));
}

/* Called on Bootup (NIT & TDT Acquired). Will be called once only. */
void CSPROFILE_LoadApplicableProfileList(void)
{
    STATUS status = NOT_OK;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};

    EPGE_ENTRY_DBG(("CSPROFILE_LoadApplicableProfileList"));
    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);
    if (OK == status)
    {
        f_master_profile_data.profile_version = channel_seg_info.profile_version;
        f_applicable_profile_ids.num_profiles = channel_seg_info.profiles_count;
        memcpy_s(f_applicable_profile_ids.profile_ids, EPGE_NV_MAX_CS_APPLICABLE_PROFILES,
            channel_seg_info.profile_ids_list, channel_seg_info.profiles_count);
        if (f_master_profile_data.profile_version != INVALID_PROFILE_VERSION)
        {
            f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_READY;
        }
        EPGE_DBG(("CSPROFILE_LoadApplicableProfileList: num_profiles = %d",f_applicable_profile_ids.num_profiles));
    }
    EPGE_EXIT_DBG(("CSPROFILE_LoadApplicableProfileList"));
}

/* Called on STB attribute updates from other Modules (VG, caservicemapping) */
void CSPROFILE_HandleStbAttributeUpdate(_in_ CS_PROFILE_ATTRIBUTE changed_attribute)
{
    BOOLEAN update_flag = FALSE;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = {0};
    USHORT bouquet_id = 0;
    UBYTE card_status = CA_CARD_REMOVED;

    EPGE_ENTRY_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
    EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: changed_attribute = %d",changed_attribute));

    ENGAPIVideoguardGetCardStatus(&card_status);

    /* Handle updates only if f_applicable_profile_ids list is alreay generated, 
    Ignoring updates before CS_PROFILE_DATA_STATUS_READY as no issue as 
    CSPROFILE_GenerateProfileIdList gets the updated value while generating f_applicable_profile_ids */
    if ((CA_CARD_READY == card_status) && (CS_PROFILE_DATA_STATUS_READY == f_cs_profile_data_status) )
    {
        switch(changed_attribute)
        {
            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                if ((OK == ENGAPIVideoguardGetBouquetID(&bouquet_id)) &&
                    (bouquet_id != f_attribute_info.bouquet_id))
                {
                    f_attribute_info.bouquet_id = bouquet_id;
                    update_flag = TRUE;
                }
                break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                if (OK == ENGAPIVideoguardGetZipCode(zip_code))
                {
                    if(memcmp(zip_code, f_attribute_info.zip_code, MAX_ZIPCODE_STRING_LENGTH) != 0)
                    {
                        memcpy_s(f_attribute_info.zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH,
                                zip_code, (rsize_t)MAX_ZIPCODE_STRING_LENGTH);
                        update_flag = TRUE;
                    }
                }
                break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR: /*same case is applicable for any personal bit update*/
                update_flag = TRUE; /*Any personal bit change needs reparsing*/
                break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                update_flag = TRUE;
                break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE: /*Nothing to handle as this attribute will not change*/
                break;

            case CS_PROFILE_ATTRIBUTE_OTHER: /* handle only dunning and deactivated, remaining will not change */
                update_flag = HandleOtherAttributeUpdate();
                break;
            default:
                EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: unhandled type"));
        }

        EPGE_DBG(("CSPROFILE_HandleStbAttributeUpdate: update_flag = %d",update_flag));
        if(update_flag == TRUE)
        {
            /* Start timer to handle attribute updates to cover multipuple dates in single operation */
            AttributeUpdateTimer();
        }
    }
    EPGE_EXIT_DBG(("CSPROFILE_HandleStbAttributeUpdate"));
}

/* Called on Event AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT after VG attribute updates & wait time complete */
void CSPROFILE_HandleAttributeUpdate(void *payload)
{
    EPGE_ENTRY_DBG(("CSPROFILE_HandleAttributeUpdate"));

    EPGE_DBG(("CSPROFILE_HandleAttributeUpdate: f_cs_profile_data_status = %d",f_cs_profile_data_status));
        
    /* Consider repopulating applicable profiles only if it was already available.*/    
    if ((CS_PROFILE_DATA_STATUS_READY == f_cs_profile_data_status) &&
       ((CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED == f_profile_update_status) ||
       (CS_PROFILE_STATUS_AP_UPDATE_COMPLETE == f_profile_update_status)))
    {
        PopulateApplicableProfiles();
    }

    EPGE_EXIT_DBG(("CSPROFILE_HandleAttributeUpdate"));
}

STATUS CSPROFILE_GetApplicableProfiles(_out_ CS_PROFILE_ID_LIST *list)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("CSPROFILE_GetApplicableProfiles"));

    if (NULL == list)
    {
        EPGE_DBG(("CSPROFILE_GetApplicableProfiles: list is NULL"));
        return ERROR;
    }

    if(CS_PROFILE_DATA_STATUS_READY == f_cs_profile_data_status)
    {
        if (f_applicable_profile_ids.num_profiles <= EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
        {
            list->num_profiles = f_applicable_profile_ids.num_profiles;
            memcpy_s(list->profile_ids, sizeof(list->profile_ids),
                f_applicable_profile_ids.profile_ids, f_applicable_profile_ids.num_profiles);
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("CSPROFILE_GetApplicableProfiles: num_profiles exceeds buffer capacity [max=%d]", EPGE_NV_MAX_CS_APPLICABLE_PROFILES));
        }
    }
    EPGE_DBG(("CSPROFILE_GetApplicableProfiles: status = %d",status));
    EPGE_EXIT_DBG(("CSPROFILE_GetApplicableProfiles"));
    return status;
}

STATUS CSPROFILE_GetProfileFileInfo(_out_ USHORT *version,
    _out_ UBYTE *file_name)
{
    STATUS status = OK;
    UBYTE profile_file[] = PROFILE_BINARY_FILE;

    EPGE_ENTRY_DBG(("CSPROFILE_GetProfileFileInfo"));
    if ((NULL != version) && (NULL != file_name))
    {
        *version = 0xFFFF;
        EPGE_DBG(("CSPROFILE_GetProfileFileInfo: num_profiles = %d",f_applicable_profile_ids.num_profiles));
        if(f_cs_profile_data_status == CS_PROFILE_DATA_STATUS_READY) // AP data available
        {
            *version = f_master_profile_data.profile_version;
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, profile_file);
        }
        else if (f_master_profile_data.profile_version != INVALID_PROFILE_VERSION)
        {
            // AP data not available. If profile file available in FFS return file name. No version data 
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, profile_file);
        }
        else
        {
            strcpy_s(file_name, CS_MAX_FILE_NAME_SIZE, "NA");
        }
    }
    else
    {
        status = NOT_OK;
    }
    EPGE_DBG(("CSPROFILE_GetProfileFileInfo: status = %d, version = %d",status, (NULL != version) ? *version : 0xFFFF));
    EPGE_EXIT_DBG(("CSPROFILE_GetProfileFileInfo"));
    return status;
}

void CSPROFILE_HandleCardStatus(UBYTE card_status)
{
    EPGE_ENTRY_DBG(("CSPROFILE_HandleCardStatus"));

    if ( (CA_CARD_READY == card_status) && (CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == f_profile_update_status) )
    {
        CSPROFILE_GenerateProfileIdList();
    }

    EPGE_EXIT_DBG(("CSPROFILE_HandleCardStatus"));
}

/*********************** static function implementation *******************/
static void ParseProfileAndFetchSTBData(void)
{
    STATUS status = OK;
    UBYTE *profile_binary_data = NULL;
    ULONG  ffs_data_size = 0;

    do 
    {
        status = CSUTIL_GetProfileFileData(&profile_binary_data, &ffs_data_size);
        EPGE_DBG(("ParseProfileAndFetchSTBData: ffs_data_size = %d",ffs_data_size));
        if ((OK != status) || (ffs_data_size == 0) || (NULL == profile_binary_data))
        {
            EPGE_DBG(("ParseProfileAndFetchSTBData: profile data not available, status=%d data_size=%lu",status,ffs_data_size));
            f_profile_update_status = CS_PROFILE_STATUS_NONE;
            f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
            break;
        }
        f_profile_binary_data_size = ffs_data_size;

        f_profile_update_status = CS_PROFILE_STATUS_PARSING;

        /*TODO To avoid overflow crash, 
            ULONG binary_data_size = sizeof(profile_binary_data), pass this size to all functions
            and check offset < binary_data_size */

        status = ParseProfileFile(profile_binary_data);
        if (OK != status)
        {
             f_profile_update_status = CS_PROFILE_STATUS_PARSING_FAILED;
             /*If profile parsing fails, set data status as invalid. This is to handle the case, when box 
             is powered on it fetches the applicable profile data from NVRAM and FFS have new profile file 
             in previous power cycle but was not parsed then. OR in case of Clear card and FFS has profile file */
             f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
             break;
        }

        status = PopulateStbAttributeInfo();
        if (OK != status)
        {
            f_profile_update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE;
            break;
        }

        f_profile_update_status = CS_PROFILE_STATUS_STB_ATTRIBUTES_ACQUIRED;
    }while(FALSE);

    if (NULL != profile_binary_data)
    {
        /* Free the profile binary data loaded to RAM */    
        APPBASE_Free((void**)&profile_binary_data);
    }
    EPGE_DBG(("ParseProfileAndFetchSTBData: f_profile_update_status = %d",f_profile_update_status));
}

static STATUS ParseProfileFile(UBYTE *profile_binary_data)
{
    STATUS status = OK;
    ULONG offset = 0;
    USHORT profile_cnt = 0;
    PROFILE_HEADER header_data = {0};

    PRINT_START_TIMESTAMP(__func__);

    do {
        if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, 0, (ONE_BYTE + TWO_BYTES + FOUR_BYTES + ONE_BYTE + ONE_BYTE)))
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ParseProfileFile: invalid profile header size, received[%lu], required[%u]", f_profile_binary_data_size,
                (ONE_BYTE + TWO_BYTES + FOUR_BYTES + ONE_BYTE + ONE_BYTE)));
            f_profile_update_status = CS_PROFILE_STATUS_PARSING_FAILED;
            f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_NOT_AVAILABLE;
            break;
        }

        ParseProfileHeader(profile_binary_data, &offset, &header_data);
        EPGE_DBG(("ParseProfileFile record_type = 0x%x, schema = %d, version = %d",
        header_data.record_type, header_data.schema, header_data.version));
        /*Validate the binary file*/
        if (!APPLICABLE_PROFILE(header_data.record_type, header_data.schema))
        {
            status = NOT_OK;
            EPGE_DBG(("ParseProfileFile: invalid profile"));
            break;
        }
        /*Check if a profile was parsed previously and new profile version is different from previous one*/
        if (f_master_profile_data.num_profiles && (header_data.version == f_master_profile_data.profile_version))
        {
            status = NOT_OK;
            EPGE_DBG(("ParseProfileFile: Same version, not parsing "));
            break;
        }
        if (NULL != f_master_profile_data.profile_attribute_data)
        {
           FreeProfileDataMem(); /*Free previous data*/
        }
        memset_s(&f_master_profile_data, sizeof(CS_PROFILE_DATA), 0, sizeof(CS_PROFILE_DATA));
        f_master_profile_data.profile_version = header_data.version;
        if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, offset, ONE_BYTE))
        {
            status = NOT_OK;
            EPGE_ERROR_DBG(("ParseProfileFile: insufficient bytes for profile count at offset=%lu, size=%lu", offset, f_profile_binary_data_size));
            break;
        }
        f_master_profile_data.num_profiles = profile_binary_data[offset];
        offset++;

        EPGE_DBG(("ParseProfileFile: num_profiles = %d, offset = %d",
            f_master_profile_data.num_profiles,offset));
        if (0 == f_master_profile_data.num_profiles)
        {
            status = NOT_OK;
            break;
        }
        status = APPBASE_Malloc((f_master_profile_data.num_profiles * sizeof(CS_PROFILE_ATTRIBUTE_DATA)),
                        ((void **) &f_master_profile_data.profile_attribute_data));
        if (OK != status)
        {
            EPGE_DBG(("ParseProfileFile APPBASE_Malloc failed"));
            f_master_profile_data.num_profiles = 0; /*reset to avoid false version match on retry*/
            f_master_profile_data.profile_version = INVALID_PROFILE_VERSION; /*reset to avoid stale version on retry*/
            break;
        }
        for (profile_cnt = 0; ((profile_cnt < f_master_profile_data.num_profiles) && (OK == status)); profile_cnt++)
        {
            status = ParseProfiletAttributes(profile_binary_data, &offset,
                &f_master_profile_data.profile_attribute_data[profile_cnt]);
            if (OK != status)
            {
                f_master_profile_data.num_profiles = profile_cnt + 1; /*include failing entry so FreeProfileDataMem can release its partial sub-arrays*/
                FreeProfileDataMem();
                break;
            }
        }
        if (OK == status)
        {
            if (offset != f_profile_binary_data_size)
            {
                EPGE_ERROR_DBG(("ParseProfileFile: unexpected trailing profile data: offset = %lu, file_size = %lu, profile_count = %u",
                    offset, f_profile_binary_data_size, f_master_profile_data.num_profiles));
                status = NOT_OK;
                FreeProfileDataMem();
            }
            else
            {
                EPGE_DBG(("ParseProfileFile: profile file parsed successfully: offset = %lu, file_size = %lu, profile_count = %u",
                    offset, f_profile_binary_data_size, f_master_profile_data.num_profiles));
            }
        }
        if (OK != status)
        {
            EPGE_DBG(("ParseProfileFile parsing failed"));
            break;
        }
    }while(FALSE);

    PRINT_END_TIMESTAMP(__func__);
    return status;
}

static void PopulateApplicableProfiles(void)
{
    BOOLEAN applicable = FALSE;
    UBYTE items_per_iteration = COMPARE_MAX_PROFILE_PER_ITERATION;
    UBYTE loop_cnt = 0; //index rename

    EPGE_DBG(("PopulateApplicableProfiles: f_profile_update_status = %d",f_profile_update_status));
    EPGE_DBG(("PopulateApplicableProfiles: f_ap_profile_id_counter = %d, f_profile_id_counter = %d",
        f_ap_profile_id_counter,f_profile_id_counter));
    PRINT_START_TIMESTAMP(__func__);
    if (0 == f_profile_id_counter) /*memset to zero on first time only, subsequent iteration call should not reset it */
    {
        memset_s((void*)&f_applicable_profile_ids, sizeof(CS_PROFILE_ID_LIST), 0, sizeof(CS_PROFILE_ID_LIST));
        f_profile_update_status = CS_PROFILE_STATUS_AP_UPDATE_IN_PROGRESS;
    }

#ifdef CS_DBUG_PRINT
    if (0 == f_profile_id_counter)
    {
        UBYTE stb_platform[4] = {0};
        APPBASE_Itoa(f_attribute_info.stb_identity, stb_platform, 16);
        EPGE_DBG(("*****PopulateApplicableProfiles printing STB attributes***"));
        EPGE_DBG(("\t box_resolution = 0x%x, box_type = 0x%x",f_attribute_info.box_resolution,f_attribute_info.box_type));
        EPGE_DBG(("\t zip_code = %c%c%c%c%c%c%c",f_attribute_info.zip_code[0],f_attribute_info.zip_code[1],
            f_attribute_info.zip_code[2],f_attribute_info.zip_code[3],f_attribute_info.zip_code[4],f_attribute_info.zip_code[5]));
        EPGE_DBG(("\t zip_code = 0x%x",f_attribute_info.zip_code));
        EPGE_DBG(("\t bouquet_id = 0x%x",f_attribute_info.bouquet_id));
        EPGE_DBG(("\t stb_identity = 0x%x",stb_platform));
        EPGE_DBG(("\t dunning_state = 0x%x",f_attribute_info.dunning_state));
        EPGE_DBG(("\t subscription_state = 0x%x",f_attribute_info.subscription_state));
        EPGE_DBG(("*****PopulateApplicableProfiles printed STB attributes***"));
    }
#endif /*CS_DBUG_PRINT*/

    for (loop_cnt = f_profile_id_counter; 
         loop_cnt < f_profile_id_counter + items_per_iteration && loop_cnt < f_master_profile_data.num_profiles; 
         loop_cnt++)
    {
        applicable = CompareAttributes(&f_master_profile_data.profile_attribute_data[loop_cnt], &f_attribute_info);
        if (applicable && (f_ap_profile_id_counter < EPGE_NV_MAX_CS_APPLICABLE_PROFILES))
        {
            f_applicable_profile_ids.profile_ids[f_ap_profile_id_counter++] = f_master_profile_data.profile_attribute_data[loop_cnt].profile_id;
        }

        if (EPGE_NV_MAX_CS_APPLICABLE_PROFILES == f_ap_profile_id_counter)
        {
            break; /* Break further processing */
        }
    }
    /* Update profiles_cnt to move to next set of profiles used in next call */
    f_profile_id_counter += items_per_iteration;

    if (f_profile_id_counter < f_master_profile_data.num_profiles &&
        f_ap_profile_id_counter < EPGE_NV_MAX_CS_APPLICABLE_PROFILES)
    {
        PopulateAPTimer();
    }
    else
    {
        f_applicable_profile_ids.num_profiles = f_ap_profile_id_counter; // profile_cnt is the number of applicable ids
        f_cs_profile_data_status = CS_PROFILE_DATA_STATUS_READY;
        f_profile_update_status = CS_PROFILE_STATUS_AP_UPDATE_COMPLETE;
        StoreProfileInfo();
        CSCAMPAIGN_ParsePromoBlockAndPopulateData();
        EPGE_DBG(("PopulateApplicableProfiles completed: f_ap_profile_id_counter = %d",f_ap_profile_id_counter));
        f_profile_id_counter = 0; f_ap_profile_id_counter = 0;
    }

#ifdef CS_DBUG_PRINT
    if (f_profile_id_counter >= f_master_profile_data.num_profiles ||
        (EPGE_NV_MAX_CS_APPLICABLE_PROFILES == f_ap_profile_id_counter))
    {
        UBYTE cnt = 0;
        EPGE_DBG(("***********PopulateApplicableProfiles printing applicable profile IDs************"));
        for (cnt = 0; cnt < f_applicable_profile_ids.num_profiles; cnt++)
        {
            EPGE_DBG(("PopulateApplicableProfiles profile_id = %d",f_applicable_profile_ids.profile_ids[cnt]));
        }
        EPGE_DBG(("***********PopulateApplicableProfiles printed applicable profile IDs************"));
    }
#endif        
    PRINT_END_TIMESTAMP(__func__);

}

static BOOLEAN CompareAttributes(_in_ CS_PROFILE_ATTRIBUTE_DATA *attribute, _in_ CS_ATTRIBUTE_INFO *stb_attributes)
{
    STATUS status = OK;
    BOOLEAN matched = FALSE;
    BOOLEAN is_set = FALSE;
    BOOLEAN is_ca_service_id_authorized = FALSE;
    UBYTE attribute_cnt = 0;
    USHORT loop_cnt = 0;
    USHORT bit_cnt = 0;
    UBYTE region_block_index = CARD_PERSONAL_AREA_A;
    CS_PROFILE_ATTRIBUTE profile_attribute = CS_PROFILE_ATTRIBUTE_BOUQUET_ID;
    UBYTE stb_platform[STB_PLATFORM_LEN+1] = {0};
    USHORT slot = 0;
    UBYTE output_data[256] = {0}; /*This wil have data of SUBSCRIPTION_SLOT_DESCRIPTOR structure*/
    ULONG output_data_size = 0;
    ULONG ca_service_id = 0;
    BOOLEAN ca_service_id_found = FALSE;
    UBYTE sign = 0; /* 0 -> +ve and 1 -> -ve*/
    USHORT personal_bit = 0;
    UBYTE number_of_items = 0;
    UBYTE pb_list_cnt = 0; /*To keep track persoanl bit attribute compared*/
    UBYTE bit_number_cnt = 0; /*To keep track of number of bit_numbers compared*/
    BOOLEAN bit_number_and_matched = FALSE; /*It is used to control multiple (list)BitNumberAND comparision.
    if any one of BitNumberAND matches ignore next BitNumberAND attributes using this flag.*/

    if ((NULL != attribute) && (NULL != stb_attributes))
    {
        EPGE_DBG(("CompareAttributes num_attributes = %d",attribute->num_attributes));
        matched = TRUE;
        for (attribute_cnt = 0; (attribute_cnt < attribute->num_attributes) && (TRUE == matched); attribute_cnt++)
        {
            status = OK;
            profile_attribute = attribute->attributes[attribute_cnt];
            EPGE_DBG(("CompareAttributes : attribute_cnt = %d, profile_attribute = %d",attribute_cnt, profile_attribute));
            switch (profile_attribute)
            {
                case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
                    /* ignore as this is profile id */
                break;

                case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
                {
                    EPGE_DBG(("CompareAttributes num_bouquet_ids = %d",attribute->num_bouquet_ids));
                    if (attribute->num_bouquet_ids != 0)
                    {
                        if (NULL == attribute->bouquet_id)
                        {
                            matched = FALSE;
                            break;
                        }
                        for (loop_cnt = 0; loop_cnt < attribute->num_bouquet_ids; loop_cnt++)
                        {
                            if (attribute->bouquet_id[loop_cnt] == stb_attributes->bouquet_id)
                            {
                                break;
                            }
                        }
                        if (loop_cnt == attribute->num_bouquet_ids) /* no match */
                        {
                            matched = FALSE;
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_BOUQUET_ID matched = %d",matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
                {
                    EPGE_DBG(("CompareAttributes num_zip_codes = %d",attribute->num_zip_codes));
                    if (attribute->num_zip_codes != 0)
                    {
                        if (NULL == attribute->zip_code)
                        {
                            matched = FALSE;
                            break;
                        }
                        for (loop_cnt = 0; loop_cnt < attribute->num_zip_codes; loop_cnt++)
                        {
                            /*Ignore first two bytes of zip code, as we should not consider 
                              first two char which represents state like KA560061 */
                            if(TRUE == MatchZipCode(attribute->zip_code[loop_cnt], (UBYTE *)&stb_attributes->zip_code[2]))
                            {
                                break;
                            }
                        }
                        if (loop_cnt == attribute->num_zip_codes) // no match
                        {
                            matched = FALSE;
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_ZIP_CODE matched = %d",matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
                {
                    if (pb_list_cnt >= MAX_NUM_BIT_ATTRIBUTES)
                    {
                        EPGE_DBG(("CompareAttributes: CS_PROFILE_ATTRIBUTE_BITNUMBEROR pb_list_cnt=%d exceeds MAX_NUM_BIT_ATTRIBUTES", pb_list_cnt));
                        break;
                    }
                    number_of_items = attribute->personal_bit_data.pb_list_data[pb_list_cnt].number_of_items;
                    pb_list_cnt++;/*increament, so next iteration will have incremented value*/
                    bit_cnt = bit_number_cnt;
                    bit_number_cnt += number_of_items;
                    EPGE_DBG(("CompareAttributes: CS_PROFILE_ATTRIBUTE_BITNUMBEROR bit_cnt = %d, bit_number_cnt = %d",
                        bit_cnt,bit_number_cnt));
                    matched = FALSE; /*set to false, when any of the bit value matched mark as true and stop*/
                    for (;bit_cnt < bit_number_cnt; bit_cnt++)
                    {
                        sign = SIGN_BIT(attribute->personal_bit_data.bit_numbers[bit_cnt]);
                        status = GetAreaAndRelativeBitFromAbsoluteBit(attribute->personal_bit_data.bit_numbers[bit_cnt],
                            &region_block_index, &personal_bit);
                        if (OK == status)
                        {
                            status = GetCAPersonalBitStatus(region_block_index, personal_bit, &is_set);
                        }
                        if ((OK == status) &&
                            (((POSITIVE_SIGN == sign)  && (TRUE == is_set)) ||
                            ((NEGATIVE_SIGN == sign)  && (FALSE == is_set))))
                        {
                            matched = TRUE; //one of the bit value matched 
                            break;
                        }
                    }
                    EPGE_DBG(("CompareAttributes :personal bit profile_attribute = %d, matched = %d",profile_attribute,matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
                {
                    if (FALSE == bit_number_and_matched)
                    {
                        bit_number_and_matched = TRUE; /*make it as TRUE, if match fails making it as FALSE*/
                        if (pb_list_cnt >= MAX_NUM_BIT_ATTRIBUTES)
                        {
                            EPGE_DBG(("CompareAttributes: CS_PROFILE_ATTRIBUTE_BITNUMBERAND pb_list_cnt=%d exceeds MAX_NUM_BIT_ATTRIBUTES", pb_list_cnt));
                            break;
                        }
                        number_of_items = attribute->personal_bit_data.pb_list_data[pb_list_cnt].number_of_items;
                        pb_list_cnt++; /*increament, so next iteration will have incremented value*/
                        bit_cnt = bit_number_cnt;
                        bit_number_cnt += number_of_items;
                        EPGE_DBG(("CompareAttributes: CS_PROFILE_ATTRIBUTE_BITNUMBERAND bit_cnt = %d, bit_number_cnt = %d",
                            bit_cnt,bit_number_cnt));
                        for (;bit_cnt < bit_number_cnt; bit_cnt++)
                        {
                            sign = SIGN_BIT(attribute->personal_bit_data.bit_numbers[bit_cnt]);
                            status = GetAreaAndRelativeBitFromAbsoluteBit(attribute->personal_bit_data.bit_numbers[bit_cnt],
                                &region_block_index, &personal_bit);
                            if (OK == status)
                            {
                                status = GetCAPersonalBitStatus(region_block_index, personal_bit, &is_set);
                            }
                            if ((OK != status) || 
                                ((POSITIVE_SIGN == sign)  && (FALSE == is_set)) ||
                                ((NEGATIVE_SIGN == sign)  && (TRUE == is_set)))
                            {
                                /*This if case is to handle multiple(list) BitNumberAND attributes.
                                  In case of match failure for current case, set matched to FALSE, only 
                                  if all BitNumberAND done. Else matched will become FALSE and main for loop breaks
                                  without checking next BitNumberAND match */
                                /*is last attribute of the profile*/
                                if (attribute_cnt + 1 == attribute->num_attributes)
                                {
                                    matched = FALSE;
                                }
                                /* is sucssesive item is different attribute */
                                else if (attribute->attributes[attribute_cnt + 1] != CS_PROFILE_ATTRIBUTE_BITNUMBERAND)
                                {
                                    matched = FALSE;
                                }
                                bit_number_and_matched = FALSE;
                                break;
                            }
                        }
                    }
                    else 
                    {
                        /*Previous BitNumberAND was matched so no need to compare further BitNumberAND 
                        BitNumberAND � a double array of lists of absolute personal bits (0-1024), 
                        values within each list are AND-ed, while the lists themselves are OR-ed. */
                    }
                    EPGE_DBG(("CompareAttributes :personal bit profile_attribute = %d, matched = %d, bit_number_and_matched = %d",
                        profile_attribute,matched,bit_number_and_matched));
                    break;
                }

                case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
                {
                    /*Check if any one of the ca service id match the condition (authorized or not authorized) 
                    Ex: caServiceId : [20012,-20013] -> caServiceID 20012 is authorized OR caServiceID 20013 is not authorized*/
                    if (attribute->num_ca_service_Ids > 0)
                    {
                        if (NULL == attribute->ca_service_ids)
                        {
                            matched = FALSE;
                            break;
                        }
                        ca_service_id_found = FALSE;
                        EPGE_DBG(("CompareAttributes num_ca_service_Ids = %d",attribute->num_ca_service_Ids));
                        for (loop_cnt = 0; (loop_cnt < attribute->num_ca_service_Ids); loop_cnt++)
                        {
                            EPGE_DBG(("CompareAttributes ca_service_id[%d] = 0x%X",loop_cnt, attribute->ca_service_ids[loop_cnt].ca_service_id));
                            /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                            if (attribute->ca_service_ids[loop_cnt].ca_service_id < 4096)
                            {
                                is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                                    attribute->ca_service_ids[loop_cnt].ca_service_id);

                                EPGE_DBG(("CompareAttributes: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));

                                if ((TRUE == is_ca_service_id_authorized && POSITIVE_SIGN == attribute->ca_service_ids[loop_cnt].sign)
                                    || ((FALSE == is_ca_service_id_authorized && NEGATIVE_SIGN == attribute->ca_service_ids[loop_cnt].sign)))
                                {
                                    break; /*one of the condition matched, break*/
                                }
                            }
                            else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                            {
                                slot = 0; /*reset slot has it might have increased in previous execution*/
                                while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                                {
                                    status = ENGAPIVideoguardGetOPPVTable(slot, output_data, &output_data_size);

                                    /*Error or output_data_size zero: No data returned, stop reading.*/
                                    if ((status != OK) || (output_data_size == 0))
                                    {
                                        break;
                                    }

                                    /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                                    ca_service_id = READ_2_BYTES(output_data, 4);
                                    EPGE_DBG(("CompareAttributes: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                                    if (ca_service_id == 0)
                                    {
                                        EPGE_DBG(("CompareAttributes End of OPPV slot"));
                                        break; /*No ca service id returned, stop reading. End of OPPV slot*/
                                    }
                                    /*compare only uppser 2 bytes of ca_service_id with  attribute ca service id*/
                                    if (ca_service_id == attribute->ca_service_ids[loop_cnt].ca_service_id)
                                    {
                                        ca_service_id_found = TRUE;
                                        break;
                                    }
                                    slot++;
                                }
                                if ((TRUE == ca_service_id_found && POSITIVE_SIGN == attribute->ca_service_ids[loop_cnt].sign)
                                    || ((FALSE == ca_service_id_found && NEGATIVE_SIGN == attribute->ca_service_ids[loop_cnt].sign)))
                                {
                                    break; /*one of the condition matched, break out for loop*/
                                }
                            }
                        }
                        if (loop_cnt == attribute->num_ca_service_Ids) // no match
                        {
                            matched = FALSE;
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
                {
                    /*Check if all of the ca service id match the condition (authorized or not authorized) 
                    Ex: caServiceId : [20012,-20013] -> caServiceID 20012 is authorized AND caServiceID 20013 is not authorized*/
                    if (attribute->num_ca_service_Id_and > 0)
                    {
                        if (NULL == attribute->ca_service_id_and)
                        {
                            matched = FALSE;
                            break;
                        }
                        ca_service_id_found = FALSE;
                        EPGE_DBG(("CompareAttributes num_ca_service_Id_and = %d",attribute->num_ca_service_Id_and));
                        for (loop_cnt = 0; (loop_cnt < attribute->num_ca_service_Id_and); loop_cnt++)
                        {
                            EPGE_DBG(("CompareAttributes ca_service_id[%d] = 0x%X",loop_cnt, attribute->ca_service_id_and[loop_cnt].ca_service_id));
                            /* The First 4096 CA Service ID's (0-4095) are used for Linear channel Authorization */
                            if (attribute->ca_service_id_and[loop_cnt].ca_service_id < 4096)
                            {
                                is_ca_service_id_authorized = CASERVICEMAPPING_IsCAServiceIdAutorized(
                                    attribute->ca_service_id_and[loop_cnt].ca_service_id);
                                EPGE_DBG(("CompareAttributes: is_ca_service_id_authorized = %d",is_ca_service_id_authorized));
                                if ((FALSE == is_ca_service_id_authorized && POSITIVE_SIGN == attribute->ca_service_id_and[loop_cnt].sign)
                                    || ((TRUE == is_ca_service_id_authorized && NEGATIVE_SIGN == attribute->ca_service_id_and[loop_cnt].sign)))
                                {
                                    break; /*one of the condition not matched, break*/
                                }
                            }
                            else /* Any Ids above 4095 are OPPV slots and has to be retrieved using CaApi_ReadCardSlot*/
                            {
                                slot = 0; /*reset slot has it might have increased in previous execution*/
                                while(TRUE) /*ENGAPIVideoguardGetOPPVTable() returns one ca service ID on every call*/
                                {
                                    status = ENGAPIVideoguardGetOPPVTable(slot, output_data, &output_data_size);

                                    /*Error or output_data_size zero: No data returned, stop reading.*/
                                    if ((status != OK) || (output_data_size == 0))
                                    {
                                        break;
                                    }

                                    /*read byte from index 4 to index 5 to get 2 byte ca service id from output_data*/
                                    ca_service_id = READ_2_BYTES(output_data, 4);
                                    if (ca_service_id == 0)
                                    {
                                        EPGE_DBG(("CompareAttributes End of OPPV slot"));
                                        break; /*No ca service id returned, stop reading. End of OPPV slot*/
                                    }
                                    EPGE_DBG(("CompareAttributes: ENGAPIVideoguardGetOPPVTable ca_service_id = 0x%x",ca_service_id));
                                    /*compare only uppser 2 bytes of ca_service_id with  attribute ca service id*/
                                    if (ca_service_id == (ULONG)attribute->ca_service_id_and[loop_cnt].ca_service_id)
                                    {
                                        ca_service_id_found = TRUE;
                                        break;
                                    }
                                    slot++;
                                }
                                EPGE_DBG(("CompareAttributes:ca_service_id_found = %d",ca_service_id_found));
                                if ((FALSE == ca_service_id_found && POSITIVE_SIGN == attribute->ca_service_id_and[loop_cnt].sign)
                                    || ((TRUE == ca_service_id_found && NEGATIVE_SIGN == attribute->ca_service_id_and[loop_cnt].sign)))
                                {
                                    break; /*one of the condition not matched, break out for loop*/
                                }
                            }
                        }
                        if (loop_cnt < attribute->num_ca_service_Id_and) // no match
                        {
                            matched = FALSE;
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_CASERVICE_ID matched = %d",matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
                {
                    EPGE_DBG(("CompareAttributes num_platform_type = %d",attribute->num_platform_type));
                    if (attribute->num_platform_type > 0)
                    {
                        if (NULL == attribute->platform_type)
                        {
                            matched = FALSE;
                            break;
                        }
                        status = APPBASE_Itoa(stb_attributes->stb_identity, stb_platform, 16);
                        if (OK == status)
                        {
                            for (loop_cnt = 0; loop_cnt < attribute->num_platform_type; loop_cnt++)
                            {
                                if (0 == strncasecmp(attribute->platform_type[loop_cnt], stb_platform, STB_PLATFORM_LEN))
                                {
                                    break;
                                }
                            }
                        }
                        if(loop_cnt == attribute->num_platform_type)
                        {
                            matched = FALSE;
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE matched = %d",matched));
                }
                break;

                case CS_PROFILE_ATTRIBUTE_OTHER:
                {
                    if ((TRUE == matched) && (attribute->box_resolution != BOX_RESOLUTION_UNDEF))
                    {
                        if (attribute->box_resolution != stb_attributes->box_resolution)
                        {
                            matched = FALSE;
                            EPGE_DBG(("CompareAttributes box resolution not matched"));
                        }
                    }
                    if ((TRUE == matched) && (attribute->dunning_state != DUNNING_STATE_UNDEF))
                    {
                        if (attribute->dunning_state != stb_attributes->dunning_state)
                        {
                            matched = FALSE;
                            EPGE_DBG(("CompareAttributes dunning state not matched"));
                        }
                    }
                    if ((TRUE == matched) && (attribute->subscription_state != SUBSCRIPTION_STATE_UNDEF))
                    {
                        if (attribute->subscription_state != stb_attributes->subscription_state)
                        {
                            matched = FALSE;
                            EPGE_DBG(("CompareAttributes subscription state not matched"));
                        }
                    }
                    if ((TRUE == matched) && (attribute->box_profile != BOX_TYPE_UNDEF))
                    {
                        if (attribute->box_profile != stb_attributes->box_type)
                        {
                            matched = FALSE;
                            EPGE_DBG(("CompareAttributes boxtype not matched"));
                        }
                    }
                    EPGE_DBG(("CompareAttributes CS_PROFILE_ATTRIBUTE_OTHER matched = %d",matched));
                }
                break;

                default :
                    {
                        EPGE_DBG(("CompareAttributes: **ERROR** unhandled attribute"));
                        matched = FALSE;
                    }
                break;
            }
        }
    }
    EPGE_DBG(("CompareAttributes: return Applicable = %d",matched));
    return matched;
}

static void ParseProfileHeader(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset, 
        _out_ PROFILE_HEADER *header)
{
    PROFILE_HEADER_FIELD field = PROFILE_HEADER_FIELD_RECORD_TYPE;

    if ((NULL == profile_binary_data) || (NULL == offset) || (NULL == header))
    {
		EPGE_ERROR_DBG(("ParseProfiletAttributes:Either profile_binary_data/offset/header is NULL"));
        return;
    }

    for (;field <= PROFILE_HEADER_FIELD_SCHEMA; field++)
    {
        switch(field)
        {
            case PROFILE_HEADER_FIELD_RECORD_TYPE:
            {
                header->record_type = profile_binary_data[*offset];
                (*offset)++;
            }
            break;

            case PROFILE_HEADER_FIELD_VERSION:
            {
                APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[*offset], &header->version);
                *offset+=TWO_BYTES;
            }
            break;

            case PROFILE_HEADER_FIELD_CREATION_DATE:
            {
                /*creation data not required,skip*/
                *offset+=FOUR_BYTES;
            }
            break;

            case PROFILE_HEADER_FIELD_SCHEMA:
            {
                header->schema = profile_binary_data[*offset];
                (*offset)++;
            }
            break;
        }
    }
}

static STATUS ParseProfiletAttributes(_in_ const UBYTE *profile_binary_data, _in_out_ ULONG *offset, 
                                _out_ CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data)
{
    STATUS status = OK;
    UBYTE cnt = 0;
    UBYTE string_len = 0;
    UBYTE attributes_indx = 0;
    UBYTE num_attributes = 0;
    UBYTE item_cnt = 0;
    UBYTE other_attr = 0;
    ULONG local_offset = *offset;
    UBYTE attribute_type = CS_PROFILE_ATTRIBUTE_NONE;
    UBYTE num_item = 0;
    /*Using num_personal_bit_data to maintain number of personal bit data copied to personal_bit_data structure,
    as same structure is used to copy all personal bit data of attributes CS_PROFILE_ATTRIBUTE_BITNUMBERORAREARA to
    CS_PROFILE_ATTRIBUTE_BITNUMBERANDAREARD for single profile*/
    UBYTE num_personal_bit_data = 0;
    UBYTE bit_number_attribute_cnt = 0;

    if ((NULL == profile_binary_data) || (NULL == offset) || (NULL == profile_attribute_data))
    {
		EPGE_ERROR_DBG(("ParseProfiletAttributes:Either profile_binary_data/offset/ profile_attribute_data is NULL"));
        return NOT_OK;
    }
    if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, TWO_BYTES))
    {
        EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for attribute header at offset=%lu, size=%lu, required=%u",
            local_offset, f_profile_binary_data_size, TWO_BYTES));
        return NOT_OK;
    }
    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
    num_attributes = profile_binary_data[local_offset];
    local_offset++;
    profile_attribute_data->num_attributes = num_attributes;
    EPGE_DBG(("ParseProfiletAttributes: num_attributes = %d",num_attributes));

    profile_attribute_data->personal_bit_data.num_personal_bit = profile_binary_data[local_offset];
    local_offset++;
    if (profile_attribute_data->personal_bit_data.num_personal_bit > 0)
    {
        EPGE_DBG(("ParseProfiletAttributes: num_personal_bit = %d",profile_attribute_data->personal_bit_data.num_personal_bit));
        status = APPBASE_Malloc(profile_attribute_data->personal_bit_data.num_personal_bit * sizeof(USHORT),
            (void **)&profile_attribute_data->personal_bit_data.bit_numbers);
    }

    EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
    for (attributes_indx = 0; (attributes_indx < num_attributes) && (OK == status); attributes_indx++)
    {
        if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
        {
            EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for attribute tag at offset=%lu, size=%lu, required=%u",
                local_offset, f_profile_binary_data_size, ONE_BYTE));
            status = NOT_OK;
            break;
        }

        switch(profile_binary_data[local_offset++])
        {
            case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for profile id at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                profile_attribute_data->profile_id = profile_binary_data[local_offset];
                local_offset++;
                profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_PROFILE_ID;
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for bouquet count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                item_cnt = profile_binary_data[local_offset];
                profile_attribute_data->num_bouquet_ids = item_cnt;
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: num_bouquet_ids = %d",item_cnt));
                if (item_cnt > 0)
                {
                    status = APPBASE_Malloc((sizeof(USHORT) * item_cnt),  (void **)&profile_attribute_data->bouquet_id);
                    if (OK == status)
                    {
                        for (cnt =0; cnt < item_cnt; cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, TWO_BYTES))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for bouquet id at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, TWO_BYTES));
                                status = NOT_OK;
                                break;
                            }
                            APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[local_offset], (USHORT *)&profile_attribute_data->bouquet_id[cnt]);
                            EPGE_DBG(("ParseProfiletAttributes: cnt = %d, bouquet_id = 0x%x",cnt, profile_attribute_data->bouquet_id[cnt]));
                            local_offset+=TWO_BYTES;
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&profile_attribute_data->bouquet_id);
                        }
                    }
                    profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_BOUQUET_ID;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for zip code count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                item_cnt = profile_binary_data[local_offset];
                profile_attribute_data->num_zip_codes = item_cnt;
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: num_zip_codes = %d",item_cnt));
                if (item_cnt > 0)
                {
                    status = APPBASE_Malloc((item_cnt * MAX_ZIPCODE_LENGTH * sizeof(UBYTE)),(void **)&profile_attribute_data->zip_code);

                    if (OK == status)
                    {
                        for (cnt = 0; cnt < item_cnt; cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for zip string length at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, ONE_BYTE));
                                status = NOT_OK;
                                break;
                            }
                            string_len = profile_binary_data[local_offset];
                            if (string_len != MAX_ZIPCODE_LENGTH)
                            {
                                EPGE_DBG(("ParseProfiletAttributes: zip code len issue"));
                                status = NOT_OK;
                                break;
                            }
                            local_offset++; /*skip string_len, as zip code is of fixed size MAX_ZIPCODE_LENGTH*/
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, MAX_ZIPCODE_LENGTH))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for zip string payload at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, MAX_ZIPCODE_LENGTH));
                                status = NOT_OK;
                                break;
                            }
                            /* copy zip code string */
                            memcpy_s(profile_attribute_data->zip_code[cnt], MAX_ZIPCODE_LENGTH,
                                (const void *)&profile_binary_data[local_offset], MAX_ZIPCODE_LENGTH);
                            local_offset+=MAX_ZIPCODE_LENGTH;
                            EPGE_DBG(("ParseProfiletAttributes: zip_code = %c%c%c%c%c%c",
                                profile_attribute_data->zip_code[cnt][0], profile_attribute_data->zip_code[cnt][1],
                                profile_attribute_data->zip_code[cnt][2],profile_attribute_data->zip_code[cnt][3],
                                profile_attribute_data->zip_code[cnt][4], profile_attribute_data->zip_code[cnt][5]));
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&profile_attribute_data->zip_code);
                        }
                        profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_ZIP_CODE;
                    }
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for CA service count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes: CS_PROFILE_ATTRIBUTE_CASERVICE_ID start local_offset = %d",local_offset));
                item_cnt = profile_binary_data[local_offset];
                profile_attribute_data->num_ca_service_Ids= item_cnt;
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: num_ca_service_Ids = %d",item_cnt));

                if (item_cnt > 0)
                {
                    status = APPBASE_Malloc(item_cnt * sizeof(CA_SERVICE_DATA),
                        (void **)&profile_attribute_data->ca_service_ids);
                    if (OK == status)
                    {
                        for (cnt = 0; cnt < item_cnt; cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, (ONE_BYTE + TWO_BYTES)))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for CA service record at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, (ONE_BYTE + TWO_BYTES)));
                                status = NOT_OK;
                                break;
                            }
                            profile_attribute_data->ca_service_ids[cnt].sign = profile_binary_data[local_offset];
                            local_offset++;
                            APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[local_offset], &profile_attribute_data->ca_service_ids[cnt].ca_service_id);
                            EPGE_DBG(("ParseProfiletAttributes: sign = %d ca_service_id = 0x%x",
                                profile_attribute_data->ca_service_ids[cnt].sign,
                                profile_attribute_data->ca_service_ids[cnt].ca_service_id));
                            local_offset+=TWO_BYTES;
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&profile_attribute_data->ca_service_ids);
                        }
                    }
                    profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_CASERVICE_ID;
                }
                EPGE_DBG(("ParseProfiletAttributes: CS_PROFILE_ATTRIBUTE_CASERVICE_ID end local_offset = %d",local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for CA service AND count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND start local_offset = %d",local_offset));
                item_cnt = profile_binary_data[local_offset];
                profile_attribute_data->num_ca_service_Id_and= item_cnt;
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: num_ca_service_Id_and = %d",item_cnt));

                if (item_cnt > 0)
                {
                    status = APPBASE_Malloc(item_cnt * sizeof(CA_SERVICE_DATA),
                        (void **)&profile_attribute_data->ca_service_id_and);
                    if (OK == status)
                    {
                        for (cnt = 0; cnt < item_cnt; cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, (ONE_BYTE + TWO_BYTES)))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for CA service AND record at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, (ONE_BYTE + TWO_BYTES)));
                                status = NOT_OK;
                                break;
                            }
                            profile_attribute_data->ca_service_id_and[cnt].sign = profile_binary_data[local_offset];
                            local_offset++;
                            APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[local_offset], &profile_attribute_data->ca_service_id_and[cnt].ca_service_id);
                            EPGE_DBG(("ParseProfiletAttributes: sign = %d ca_service_id = 0x%x",
                                profile_attribute_data->ca_service_id_and[cnt].sign,
                                profile_attribute_data->ca_service_id_and[cnt].ca_service_id));
                            local_offset+=TWO_BYTES;
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&profile_attribute_data->ca_service_id_and);
                        }
                    }
                    profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND;
                }
                EPGE_DBG(("ParseProfiletAttributes: CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND end local_offset = %d",local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for platform type count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                item_cnt = profile_binary_data[local_offset];
                profile_attribute_data->num_platform_type = item_cnt;
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: num_platform_type = %d",item_cnt));
                if (item_cnt > 0)
                {
                    status = APPBASE_Malloc((item_cnt * MAX_PLATFORM_TYPE_LENGTH * sizeof(UBYTE)), 
                        (void **)&profile_attribute_data->platform_type);
                    if (OK == status)
                    {
                        for (cnt = 0; cnt < item_cnt; cnt++)
                        {
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for platform type string length at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, ONE_BYTE));
                                status = NOT_OK;
                                break;
                            }
                            string_len = profile_binary_data[local_offset];
                            local_offset++; 
                            if (string_len != MAX_PLATFORM_TYPE_LENGTH)
                            {
                                EPGE_DBG(("ParseProfiletAttributes: platform type len issue"));
                                status = NOT_OK;
                                break;
                            }
                            if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, MAX_PLATFORM_TYPE_LENGTH))
                            {
                                EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for platform type payload at offset=%lu, size=%lu, required=%u",
                                    local_offset, f_profile_binary_data_size, MAX_PLATFORM_TYPE_LENGTH));
                                status = NOT_OK;
                                break;
                            }
                            /* copy platform string */
                            memcpy_s(profile_attribute_data->platform_type[cnt], MAX_PLATFORM_TYPE_LENGTH,
                                (const void *)&profile_binary_data[local_offset], MAX_PLATFORM_TYPE_LENGTH);
                            local_offset+=MAX_PLATFORM_TYPE_LENGTH;
                            EPGE_DBG(("ParseProfiletAttributes: platform_type = %c%c%c%c",
                                profile_attribute_data->platform_type[cnt][0], profile_attribute_data->platform_type[cnt][1],
                                profile_attribute_data->platform_type[cnt][2],profile_attribute_data->platform_type[cnt][3]));
                        }
                        if (OK != status)
                        {
                            APPBASE_Free((void **)&profile_attribute_data->platform_type);
                        }
                    }
                    profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_OTHER:
            {
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for other attribute at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                other_attr = profile_binary_data[local_offset];
                EPGE_DBG(("ParseProfiletAttributes other_attr = 0x%x",other_attr));
                local_offset++;
                profile_attribute_data->box_resolution = GET_BOX_RESOLUTION(other_attr, BOX_RESOLUTION_MASK);
                EPGE_DBG(("ParseProfiletAttributes box_resolution = 0x%x",profile_attribute_data->box_resolution));
                profile_attribute_data->dunning_state = GET_DUNNING_STATE(other_attr, DUNNING_STATE_MASK);
                EPGE_DBG(("ParseProfiletAttributes dunning_state = 0x%x",profile_attribute_data->dunning_state));
                profile_attribute_data->subscription_state = GET_SUBSCRIPTION_STATE(other_attr, BOX_DEACTIVATION_STATE_MASK);
                EPGE_DBG(("ParseProfiletAttributes subscription_state = 0x%x",profile_attribute_data->subscription_state));
                profile_attribute_data->box_profile = GET_BOX_TYPE(other_attr, BOX_TYPE_MASK);
                EPGE_DBG(("ParseProfiletAttributes box_profile = 0x%x",profile_attribute_data->box_profile));
                profile_attribute_data->attributes[attributes_indx] = CS_PROFILE_ATTRIBUTE_OTHER;
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
            case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
            {
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
                attribute_type = profile_binary_data[local_offset - 1]; /* get attribute_type, local_offset was incread in switch */
                if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, ONE_BYTE))
                {
                    EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for bit-number attribute count at offset=%lu, size=%lu, required=%u",
                        local_offset, f_profile_binary_data_size, ONE_BYTE));
                    status = NOT_OK;
                    break;
                }
                if (NULL == profile_attribute_data->personal_bit_data.bit_numbers)
                {
                    EPGE_DBG(("ParseProfiletAttributes: bit_numbers is NULL, this should not happen binary data improper"));
                    status = NOT_OK;
                    break;
                }
                if (bit_number_attribute_cnt >= MAX_NUM_BIT_ATTRIBUTES)
                {
                    EPGE_DBG(("ParseProfiletAttributes: pb_list_data overflow, max = %d",
                        MAX_NUM_BIT_ATTRIBUTES));
                    status = NOT_OK;
                    break;
                }

                num_item = profile_binary_data[local_offset]; 
                local_offset++;
                EPGE_DBG(("ParseProfiletAttributes: attribute_type = %d, num_item = %d, num_personal_bit_data = %d",
                    attribute_type,num_item, num_personal_bit_data));
                if ((num_personal_bit_data + num_item) > profile_attribute_data->personal_bit_data.num_personal_bit)
                {
                    EPGE_DBG(("ParseProfiletAttributes personal bit overflow risk: attribute_type=%u num_item=%u cumulative=%u allocated=%u",
                        attribute_type, num_item, (UBYTE)(num_personal_bit_data + num_item),
                            profile_attribute_data->personal_bit_data.num_personal_bit));
                    status = NOT_OK;
                    break;
                }
                profile_attribute_data->personal_bit_data.pb_list_data[bit_number_attribute_cnt].attribute_type = attribute_type;
                profile_attribute_data->personal_bit_data.pb_list_data[bit_number_attribute_cnt].number_of_items = num_item;
                bit_number_attribute_cnt++;
                for(cnt = 0; cnt < num_item; cnt++,num_personal_bit_data++)
                {
                    if (FALSE == CSUTIL_HAS_BYTES(f_profile_binary_data_size, local_offset, TWO_BYTES))
                    {
                        EPGE_ERROR_DBG(("ParseProfiletAttributes: insufficient bytes for personal-bit value at offset=%lu, size=%lu, required=%u",
                            local_offset, f_profile_binary_data_size, TWO_BYTES));
                        status = NOT_OK;
                        break;
                    }
                    APPBASE_GetShortFromByteArray((UBYTE *)&profile_binary_data[local_offset], 
                        &profile_attribute_data->personal_bit_data.bit_numbers[num_personal_bit_data]);
                    local_offset+=TWO_BYTES;
                    EPGE_DBG(("ParseProfiletAttributes: personal_bit = 0x%x",
                        profile_attribute_data->personal_bit_data.bit_numbers[num_personal_bit_data]));
                }
                if (OK != status)
                {
                    break;
                }
                profile_attribute_data->attributes[attributes_indx] = attribute_type;
                EPGE_DBG(("ParseProfiletAttributes Line = %d local_offset = %d",__LINE__, local_offset));
            }
            break;

            default:
            {
                EPGE_DBG(("ParseProfiletAttributes: Invalid attribute, fail it"));
                status = NOT_OK;
            }
            break;
        }
    }

    *offset = local_offset; /*return back the offset to caller*/
    EPGE_DBG(("ParseProfiletAttributes: status = %d, *offset = %d",status,*offset));

    return status;
}

static STATUS PopulateStbAttributeInfo(void)
{
    STATUS status = NOT_OK;
    UBYTE card_status = CA_CARD_REMOVED;

    EPGE_DBG(("PopulateStbAttributeInfo "));

    ENGAPIVideoguardGetCardStatus(&card_status);
    if(CA_CARD_READY == card_status)
    {
        memset_s((void*)&f_attribute_info, sizeof(CS_ATTRIBUTE_INFO), 0, sizeof(CS_ATTRIBUTE_INFO));

        PopulateBoxResolution(&f_attribute_info.box_resolution);

        PoulateBoxType(&f_attribute_info.box_type);

        status = ENGAPIVideoguardGetZipCode(f_attribute_info.zip_code);

        status |= ENGAPIVideoguardGetBouquetID(&f_attribute_info.bouquet_id);

        status |= PopulateSTBIdentity(&f_attribute_info.stb_identity);

        status |= PopulateBoxDunningState(&f_attribute_info.dunning_state);

        status |= GetSubscriptionState(&f_attribute_info.subscription_state);
    }

    EPGE_DBG(("PopulateStbAttributeInfo f_profile_update_status = %d, status = %d",f_profile_update_status,status));
    return status;
}

static void PopulateBoxResolution(UBYTE *box_resolution)
{
#ifdef FEATURE_HDSUPPORT
    *box_resolution = BOX_RESOLUTION_HD;
#else
    *box_resolution = BOX_RESOLUTION_SD;
#endif /* FEATURE_HDSUPPORT */
    EPGE_DBG(("PopulateBoxResolution: *box_resolution = %d",*box_resolution));
}

static void PoulateBoxType(UBYTE *box_type)
{
/* EVOFOUTATASKY-2332-Adding additional condition FEATURE_USB_CAM to identify box as Zapper, since FEATURE_USB_CAM is
 * currently enabled only for Zappers. We will revisit this in future in case if FEATURE_USB_CAM is enabled in PVR
 * which already have the ChannelSegmentation feature */
#if (defined STB_ZAPPER || defined FEATURE_USB_CAM)
    *box_type = BOX_TYPE_ZAPPER;
#else
    *box_type = BOX_TYPE_PVR;
#endif /* STB_ZAPPER || FEATURE_USB_CAM*/
    EPGE_DBG(("PoulateBoxType: *box_type = %d",*box_type));
}

static STATUS PopulateSTBIdentity(USHORT *stb_identity)
{
    STATUS status = NOT_OK;
    STB_IDENTITY_EX identity_ex = {{0},0};

    status = APIEnquireSTBIdentityEx(&identity_ex);

    *stb_identity = COMBINE_IDS(identity_ex.identity);

    return status;
}

static STATUS PopulateBoxDunningState(UBYTE *dunning_state)
{
    STATUS status = NOT_OK;
    LOWBALNCE_THRESHOLD_TYPE threshold_type = THRESHOLD_TYPE_INVALID;

    status = VIDEOGUARD_GetLowBalanceType(&threshold_type);

    if (OK == status)
    {
        *dunning_state = DUNNING_STATE_INACTIVE;
        if ((THRESHOLD_TYPE_WARNING == threshold_type) || (THRESHOLD_TYPE_CRITICAL == threshold_type))
        {
            *dunning_state = DUNNING_STATE_ACTIVE; //dunning
        }
    }
    EPGE_DBG(("PopulateBoxDunningState: dunning_state = %d",*dunning_state));
    return status;
}

static STATUS GetSubscriptionState(UBYTE *subscription_state)
{
    STATUS status = NOT_OK;
    UBYTE card_authorised = CARD_NOT_AUTHORIZED;
    VIDEOGUARD_CA_STATUS ca_status = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
 
    status = VIDEOGUARD_GetCardAuthorisationStatus(&card_authorised);
    if (OK == status)
    {
        if (CARD_NOT_AUTHORIZED == card_authorised)
        {
            *subscription_state = SUBSCRIPTION_STATE_DEACTIVE;
        }
        else
        {
            *subscription_state = SUBSCRIPTION_STATE_ACTIVE;
        }
    }

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        status = ENGAPIVideoguardGetCAStatus(context_id, &ca_status);
        if (OK == status)
        {
            EPGE_DBG (("GetSubscriptionState new ca_status.msg_number [%d]",ca_status.msg_number));     
            if (APP_CA_MSG_CARD_NOT_AUTHORISED == ca_status.msg_number)
            {
                *subscription_state = SUBSCRIPTION_STATE_DEACTIVE;
            }
        }       
    }

    EPGE_DBG(("GetSubscriptionState *subscription_state = %d",*subscription_state));
    return status;
}

static STATUS GetCAPersonalBitStatus(_in_ UBYTE region_block_index ,
    _in_ USHORT region_bit_location, _out_ BOOLEAN *bit_set)
{
    STATUS status = NOT_OK;
    UBYTE byte = 0;
    UBYTE *region_data_block = NULL;
    // Calculate the byte index and the bit position within that byte
    UBYTE byte_index = region_bit_location / NO_BITS_IN_BYTE;
    UBYTE bit_position = region_bit_location % NO_BITS_IN_BYTE;

    status = VIDEOGUARD_GetCARegionData(region_block_index, &region_data_block);

    if ((OK == status) && (NULL != region_data_block))
    {
        // Get the byte from the region data block
        byte = region_data_block[byte_index];

        // Check if the specific bit is set
        *bit_set = (byte & (1 << bit_position))? TRUE : FALSE;
    }

    return status;
}

static BOOLEAN MatchZipCode(const UBYTE *str, const UBYTE *pattern)
{
    UBYTE cnt = 0;
    BOOLEAN wildcard_found = FALSE;
    BOOLEAN match_found = FALSE;
#ifdef SAFEC_LIB_SUPPORT
    int32_t memdiff = 0;
#endif /* SAFEC_LIB_SUPPORT */

    for (cnt = 0; cnt < MAX_ZIPCODE_LENGTH; cnt++)
    {
        if (str[cnt] == '*')
        {
            wildcard_found = TRUE;
            if (0 == memcmp(str, pattern, cnt)) // Match all characters upto the wildcard
            {
                match_found = TRUE;
            }
            break;
        }
    }

    if ((FALSE == wildcard_found) &&
#ifdef SAFEC_LIB_SUPPORT
            ((EOK == memcmp_s((const void *) str, (rsize_t) MAX_ZIPCODE_LENGTH,
             (const void *) pattern, (rsize_t) MAX_ZIPCODE_LENGTH, &memdiff)) && (memdiff == 0))
#else
            (0 == memcmp(str, pattern, MAX_ZIPCODE_LENGTH))
#endif /* SAFEC_LIB_SUPPORT */
        )
    {
        match_found = TRUE;
    }
    EPGE_DBG(("MatchZipCode: match_found = %d",match_found));
    return match_found;
}

static BOOLEAN IsDuplicateProfileAttribute(_in_ UBYTE attribute_type,
    _in_ const CS_PROFILE_ATTRIBUTE_DATA *profile_attribute_data,
    _in_ UBYTE parsed_attribute_count)
{
    UBYTE loop_cnt = 0;
    BOOLEAN reject_duplicate = FALSE;

    if (NULL == profile_attribute_data)
    {
        return FALSE;
    }

    switch (attribute_type)
    {
        case CS_PROFILE_ATTRIBUTE_PROFILE_ID:
        case CS_PROFILE_ATTRIBUTE_BOUQUET_ID:
        case CS_PROFILE_ATTRIBUTE_ZIP_CODE:
        case CS_PROFILE_ATTRIBUTE_CASERVICE_ID:
        case CS_PROFILE_ATTRIBUTE_CASERVICE_ID_AND:
        case CS_PROFILE_ATTRIBUTE_BITNUMBEROR:
        case CS_PROFILE_ATTRIBUTE_BITNUMBERAND:
        case CS_PROFILE_ATTRIBUTE_PLATFORM_TYPE:
            reject_duplicate = TRUE;
            break;

        default:
            break;
    }

    if (FALSE == reject_duplicate)
    {
        return FALSE;
    }

    for (loop_cnt = 0; loop_cnt < parsed_attribute_count; loop_cnt++)
    {
        if (profile_attribute_data->attributes[loop_cnt] == attribute_type)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static STATUS GetAreaAndRelativeBitFromAbsoluteBit(_in_ USHORT abs_num,
    _out_ UBYTE *area, _out_ USHORT *rel_bit)
{
    STATUS status = OK;
    USHORT masked_num = abs_num & 0x7FFF; // Mask the sign bit

    if ((NULL == area) || (NULL == rel_bit))
    {
        EPGE_ERROR_DBG(("GetAreaAndRelativeBitFromAbsoluteBit: Invalid input parameters"));
        return NOT_OK;
    }

    *area = CARD_PERSONAL_AREA_A;
    *rel_bit = 0;

    if (masked_num >= 144 && masked_num <= 255)
    {
        *area = CARD_PERSONAL_AREA_A;
        *rel_bit = masked_num;
    }
    else if (masked_num >= 256 && masked_num <= 511)
    {
        *area = CARD_PERSONAL_AREA_B;
        *rel_bit = masked_num - 256;
    }
    else if (masked_num >= 512 && masked_num <= 767)
    {
        *area = CARD_PERSONAL_AREA_C;
        *rel_bit = masked_num - 512;
    }
    else if (masked_num >= 768 && masked_num <= 1023)
    {
        *area = CARD_PERSONAL_AREA_D;
        *rel_bit = masked_num - 768;
    }
    else
    {
        status = NOT_OK;
    }

    EPGE_DBG(("GetAreaAndRelativeBitFromAbsoluteBit: masked_num = %d, rel_bit = %d area = %d, status = %d",
        masked_num, *rel_bit, *area, status));
    return status;
}

static BOOLEAN HandleOtherAttributeUpdate(void)
{
    BOOLEAN updated = FALSE;
    UBYTE subscription_state = SUBSCRIPTION_STATE_UNDEF;
    UBYTE dunning_state = DUNNING_STATE_UNDEF;

    if (OK == GetSubscriptionState(&subscription_state))
    {
        if (f_attribute_info.subscription_state != subscription_state )
        {
            f_attribute_info.subscription_state = subscription_state;
            updated = TRUE;
        }
    }
    if (OK == PopulateBoxDunningState(&dunning_state))
    {
        if (f_attribute_info.dunning_state != dunning_state)
        {
            f_attribute_info.dunning_state = dunning_state;
            updated = TRUE;
        }
    }

    return updated;
}

static void FreeProfileDataMem(void)
{
    USHORT profile_cnt = 0;

    EPGE_DBG(("FreeProfileDataMem: Freeing profile_attribute_data"));
    for (profile_cnt = 0; profile_cnt < f_master_profile_data.num_profiles; profile_cnt++)
    {
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].bouquet_id);
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].zip_code);
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].personal_bit_data.bit_numbers);
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].platform_type);
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].ca_service_ids);
        APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data[profile_cnt].ca_service_id_and);
    }
    APPBASE_Free((void **)&f_master_profile_data.profile_attribute_data);
    f_master_profile_data.num_profiles = 0;
}

static STATUS AttributeUpdateTimeoutProc(TIMEUTIL_TIMER *Timer)
{
    STATUS status = ERROR;
    ULONG payload = 0; /*Dummy payload*/

    EPGE_DBG(("AttributeUpdateTimeoutProc: Timer: %p", Timer));
    status = APISendSelfEvent(AP_EV_MISC_CHANNEL_SEGMENTATION_UPDATE_EVENT, (void *)&payload, sizeof(payload));
    EPGE_DBG(("AttributeUpdateTimeoutProc: return status: %u", status));
    return status;
}

static void AttributeUpdateTimer(void)
{
    STATUS status = OK;

    if (!TIMEUTIL_IsTimerRunning(&f_vg_attribute_update_handler_timer))
    {
        f_vg_attribute_update_handler_timer.delay = ATTRIBUTE_HANDLE_WAIT_TIME;
        f_vg_attribute_update_handler_timer.timer_proc = AttributeUpdateTimeoutProc;
        status = TIMEUTIL_SetTimer(&f_vg_attribute_update_handler_timer);
        EPGE_DBG(("AttributeUpdateTimer: TIMEUTIL_SetTimer status = %d",status));
    }
}

static STATUS PopulateAPTimeoutProc(_in_ TIMEUTIL_TIMER *Timer)
{
    EPGE_DBG(("PopulateAPTimeoutProc: Timer: %p", Timer));
    PopulateApplicableProfiles();
    return OK;
}

static void PopulateAPTimer(void)
{
    STATUS status = OK;

    f_iterative_wait_handle_timer.delay = POPULATE_AP_HANDLE_WAIT_TIME;
    f_iterative_wait_handle_timer.timer_proc = PopulateAPTimeoutProc;
    status = TIMEUTIL_SetTimer(&f_iterative_wait_handle_timer);
    EPGE_DBG(("PopulateAPTimer: status = %d",status));
}

static void StoreProfileInfo(void)
{
    STATUS status = NOT_OK;
    BOOLEAN update = TRUE;
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    UBYTE ap_count = 0;

    status = STORAGE_API_GetChannelSegmentationInfo(&channel_seg_info);

    if (OK == status)
    {
        if (channel_seg_info.profiles_count > 0)
        {
            update = FALSE;
            if (f_applicable_profile_ids.num_profiles != channel_seg_info.profiles_count)
            {
                update = TRUE; /*Update nvram if numner of applicabe profiles are different*/
            }
            else if (f_master_profile_data.profile_version != channel_seg_info.profile_version)
            {
                update = TRUE; /*Update nvram if numner of applicabe profiles version is different*/
            }
            else
            {
                for (ap_count = 0; ap_count < channel_seg_info.profiles_count; ap_count++)
                {
                    if (f_applicable_profile_ids.profile_ids[ap_count] != 
                        channel_seg_info.profile_ids_list[ap_count])
                    {
                        update = TRUE; /*AP Id changed*/
                        break;
                    }
                }
            }
        }
        if (TRUE == update)
        {
            channel_seg_info.profiles_count = f_applicable_profile_ids.num_profiles;
            channel_seg_info.profile_version = f_master_profile_data.profile_version;
            memcpy_s(channel_seg_info.profile_ids_list , sizeof(channel_seg_info.profile_ids_list),
                f_applicable_profile_ids.profile_ids, f_applicable_profile_ids.num_profiles);
            status = STORAGE_API_PutChannelSegmentationInfo(&channel_seg_info);
        }
    }
    EPGE_DBG(("StoreProfileInfo: update = %d, status = %d",update, status));
}



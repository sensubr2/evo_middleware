/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "string.h"

#include "systemconfig.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_ca_data.h"

#include "apitype.h"
#include "apicagen.h"
#include "apicaprv.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* CA service boundaries are cashed instead of calculating them over each time  */
typedef struct CACHED_CA_SERVICE_BOUNDARIES_
{
    uint32_t    min_service_id;
    uint32_t    max_service_id;
    uint32_t    min_block_idx;
    uint32_t    max_block_idx;
    bool        need_to_update;
}CACHED_CA_SERVICE_BOUNDARIES;

typedef struct  LDAI_SUBSCRIPTION_BIT_CONFIG_DATA_
{
    uint32_t startLocation;
    uint32_t length;
    uint32_t value;
}LDAI_SUBSCRIPTION_BIT_CONFIG_DATA;

typedef struct PROFILE_ATTRIBUTE_BITS_CONFIG_DATA_
{
    uint32_t startLocation;
    uint32_t length;
    uint32_t value;
}PROFILE_ATTRIBUTE_BITS_CONFIG_DATA;

typedef struct INACTIVITY_CAPPING_ENABLED_BIT_CONFIG_DATA_
{
    uint32_t startLocation;
    uint32_t length;
    uint32_t value;
}INACTIVITY_CAPPING_ENABLED_BIT_CONFIG_DATA;

typedef struct INACTIVITY_CAPPING_RULE_TYPE_BIT_CONFIG_DATA_
{
    uint32_t startLocation;
    uint32_t length;
    uint32_t value;
}INACTIVITY_CAPPING_RULE_TYPE_BIT_CONFIG_DATA;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

#define ATMLIB_CA_CONFIGURATION_SECTION_NAME            "ATMLIB_CA_CONFIGURATION"
#define DEFAULT_LDAI_SUBSCRIPTION_BIT_START_LOCATION    303U
#define DEFAULT_LDAI_SUBSCRIPTION_BIT_LENGTH            1U
#define DEFAULT_LDAI_SUBSCRIPTION_BIT_VALUE             1U
#define DEFAULT_PROFILE_ATTRIBUTE_BITS_START_LOCATION   144U
#define DEFAULT_PROFILE_ATTRIBUTE_BITS_LENGTH           5U
#define DEFAULT_PROFILE_ATTRIBUTE_BITS_VALUE            10U
#define DEFAULT_INACTIVITY_CAPPING_BIT_START_LOCATION          471U
#define DEFAULT_INACTIVITY_CAPPING_BIT_LENGTH                  1U
#define DEFAULT_INACTIVITY_CAPPING_BIT_VALUE                   1U
#define DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_START_LOCATION  470U
#define DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_LENGTH          1U
#define DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_VALUE           0U
#define DEFAULT_REGION_BITS_VALUE                       0U
#define MAX_CA_DATA_CALLBACKS                           2U
#define MAX_BLOCK_SIZE                                  32U
#define MAX_NUM_BITMAP_SLOTS                            16U

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CACHED_CA_SERVICE_BOUNDARIES         CaServiceBoundaries;
static ATMLIB_MPL_CA_DATA_CALLBACK          CaDataChangeNotifier[MAX_CA_DATA_CALLBACKS];
static uint8_t                              NumNotifiers;
static LDAI_SUBSCRIPTION_BIT_CONFIG_DATA    LDAISubscriptionBitData;
static PROFILE_ATTRIBUTE_BITS_CONFIG_DATA   ProfileAttributeBitsData;
static INACTIVITY_CAPPING_ENABLED_BIT_CONFIG_DATA      InactivityCappingEnabledBitData;
static INACTIVITY_CAPPING_RULE_TYPE_BIT_CONFIG_DATA    InactivityCappingRuleTypeBitData;

/*#Config used to confirm whether Smartcard access is required to read/get update on CA Data.
  #If value is TRUE  : Smartcard access Enabled. CA Callback will be registered with VGV
                       and bit values will be read from SC.
  #If value is FALSE : Smartcard access Disabled. LDAI and Profile attribute values will be read from config
                       and remaining bits will be set to 0*/
static bool     isSmartCardAccessEnabled;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS IsValidCaCache(uint32_t *pIsValid);
static uint8_t ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos);

static void SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE data_type);

static void ca_event_callback(CA_EVENT_INFO *event_info);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*****************************************************************************/
/***********************        API functions          ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Init)
    uint8_t             i;
    SYSTEM_STATUS       status;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS       tmpStatus;
    uint32_t            value;

    ATM_LOG_LOW_REPORT_0("start");

    CaServiceBoundaries.min_service_id = 0xffffffffU;
    CaServiceBoundaries.max_service_id = 0U;
    CaServiceBoundaries.min_block_idx = 0xffffffffU;
    CaServiceBoundaries.max_block_idx = 0U;
    CaServiceBoundaries.need_to_update = true;

    NumNotifiers = 0U;
    for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
    {
        CaDataChangeNotifier[i] = NULL;
    }

    /* read from config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

    status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                          "LDAI_SUBSCRIPTION_BIT_START_LOCATION",
                                          &LDAISubscriptionBitData.startLocation);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("failed to read LDAI_SUBSCRIPTION_BIT_START_LOCATION from config, using default");
        LDAISubscriptionBitData.startLocation = DEFAULT_LDAI_SUBSCRIPTION_BIT_START_LOCATION;
    }

    status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                          "LDAI_SUBSCRIPTION_BIT_LENGTH",
                                          &LDAISubscriptionBitData.length);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("failed to read LDAI_SUBSCRIPTION_BIT_LENGTH from config, using default");
        LDAISubscriptionBitData.length = DEFAULT_LDAI_SUBSCRIPTION_BIT_LENGTH;
    }

    status = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                          ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                          "ENABLE_SMARTCARD_ACCESS_TO_READ_BITS",
                                          &isSmartCardAccessEnabled);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("failed to read ENABLE_SMARTCARD_ACCESS_TO_READ_BITS from atmlib.cfg, using default");
        isSmartCardAccessEnabled = false;
    }

    /*If smartcard access is not enabled Read bit data from config file*/
    if(isSmartCardAccessEnabled == false)
    {
        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "LDAI_SUBSCRIPTION_BIT_VALUE",
                                              &LDAISubscriptionBitData.value);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read LDAI_SUBSCRIPTION_BIT_VALUE from config, using default");
            LDAISubscriptionBitData.value = DEFAULT_LDAI_SUBSCRIPTION_BIT_VALUE;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "PROFILE_ATTRIBUTE_BITS_START_LOCATION",
                                              &ProfileAttributeBitsData.startLocation);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read PROFILE_ATTRIBUTE_BITS_START_LOCATION from config, using default");
            ProfileAttributeBitsData.startLocation = DEFAULT_PROFILE_ATTRIBUTE_BITS_START_LOCATION;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "PROFILE_ATTRIBUTE_BITS_LENGTH",
                                              &ProfileAttributeBitsData.length);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read PROFILE_ATTRIBUTE_BITS_LENGTH from config, using default");
            ProfileAttributeBitsData.length = DEFAULT_PROFILE_ATTRIBUTE_BITS_LENGTH;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "PROFILE_ATTRIBUTE_BITS_VALUE",
                                              &ProfileAttributeBitsData.value);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read PROFILE_ATTRIBUTE_BITS_VALUE from config, using default");
            ProfileAttributeBitsData.value = DEFAULT_PROFILE_ATTRIBUTE_BITS_VALUE;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_ENABLED_SC_BIT_START_LOCATION",
                                              &InactivityCappingEnabledBitData.startLocation);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_ENABLED_SC_BIT_START_LOCATION from config, using default");
            InactivityCappingEnabledBitData.startLocation = DEFAULT_INACTIVITY_CAPPING_BIT_START_LOCATION;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_ENABLED_SC_BIT_LENGTH",
                                              &InactivityCappingEnabledBitData.length);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_ENABLED_SC_BIT_LENGTH from config, using default");
            InactivityCappingEnabledBitData.length = DEFAULT_INACTIVITY_CAPPING_BIT_LENGTH;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_ENABLED_SC_BIT_VALUE",
                                              &InactivityCappingEnabledBitData.value);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_ENABLED_SC_BIT_VALUE from config, using default");
            InactivityCappingEnabledBitData.value = DEFAULT_INACTIVITY_CAPPING_BIT_VALUE;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_RULE_SC_BIT_START_LOCATION",
                                              &InactivityCappingRuleTypeBitData.startLocation);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_RULE_SC_BIT_START_LOCATION from config, using default");
            InactivityCappingRuleTypeBitData.startLocation = DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_START_LOCATION;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_RULE_SC_BIT_LENGTH",
                                              &InactivityCappingRuleTypeBitData.length);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_RULE_SC_BIT_LENGTH from config, using default");
            InactivityCappingRuleTypeBitData.length = DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_LENGTH;
        }

        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              ATMLIB_CA_CONFIGURATION_SECTION_NAME,
                                              "INACTIVITY_CAPPING_RULE_SC_BIT_VALUE",
                                              &InactivityCappingRuleTypeBitData.value);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("failed to read INACTIVITY_CAPPING_RULE_SC_BIT_VALUE from config, using default");
            InactivityCappingRuleTypeBitData.value = DEFAULT_INACTIVITY_CAPPING_RULE_TYPE_BIT_VALUE;
        }
    }

    ATM_LOG_MIL_2("smartcard access %s in config, get CA data from %s",
                                                    (isSmartCardAccessEnabled?"Enabled":"Disabled"),
                                                    (isSmartCardAccessEnabled?"Smartcard":"Config"));

ATM_EXIT_POINT
    if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
    }

    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Term)
    ATM_LOG_LOW_REPORT_0("start");

    return ATM_STATUS_OK;
}


/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Register(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Register)

    ATM_LOG_LOW_REPORT_0("start");

    return (ATM_STATUS_OK);
}



/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Unregister(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Unregister)

    ATM_LOG_LOW_REPORT_0("start");

    return (ATM_STATUS_OK);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_RegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_RegisterCallback)
    SYSTEM_STATUS   status = ATM_STATUS_OK;
    uint32_t        isCaValid = FALSE;
    uint8_t         i;
    GCA_STATUS      ca_status = GCA_OK;

    ATM_LOG_LOW_REPORT_0("start");

    ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);

    /*If TRUE  : Register Callback with VGV
      If FALSE : No need to Register Callback with VGV,Trigger callback directly.
                 (Note: Bit values will be read from config when client is requested to get RegionBits value)*/
    if(isSmartCardAccessEnabled == true)
    {
        ATM_LOG_LOW_REPORT_0("Smartcard Access Enabled, Register callback with VGV");
        ATM_XERR_CHECK_RAISE(NumNotifiers < MAX_CA_DATA_CALLBACKS, status, ATM_STATUS_ERROR);

        if (NumNotifiers == 0U)
        {
            /* register for notifications over CA service and region groups */
            ca_status = APICaRegisterCallback(ca_event_callback);
            ATM_XERR_CHECK_RAISE_P(ca_status, GCA_OK, status, ATM_STATUS_ERROR);
        }

        status = IsValidCaCache(&isCaValid);
        /* do not abort here on status */

        ATM_LOG_LOW_REPORT_2("status=0x%x isCaValid=%d",status,isCaValid );
        for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
        {
            if ( CaDataChangeNotifier[i] == NULL )
            {
                NumNotifiers++;
                ATM_LOG_LOW_REPORT_1("NumNotifiers=%d",NumNotifiers);
                CaDataChangeNotifier[i] = callback;

                if ( (status == ATM_STATUS_OK) && (isCaValid == TRUE))
                {   /* notify the Client that the ca data is ready */
                    ATM_LOG_LOW_REPORT_0("notifying paired card is ready");
                    callback(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
                }
                break;
            }
        }

        ATM_XERR_CHECK_RAISE(i < MAX_CA_DATA_CALLBACKS, status, ATM_STATUS_OUT_OF_RESOURCES);
    }
    else
    {
        /*Smartcard access disabled in config.No need to Register Callback with VGV,Trigger callback directly.
          (Note: Bit values will be read from config when client is requested to get RegionBits value)*/
        ATM_LOG_LOW_REPORT_0("Smartcard Access Disabled in config, notifying CA Callback");
        callback(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
    }

ATM_EXIT_POINT
    return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_UnRegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_UnRegisterCallback)
    SYSTEM_STATUS   status = ATM_STATUS_OK;
    uint8_t         i;
    GCA_STATUS      ca_status = GCA_OK;

    ATM_LOG_LOW_REPORT_0("start");

    /*If TRUE  : UnRegister Callback with VGV
      If FALSE : No need to UnRegister Callback with VGV because
                 the callbacks are not registered earlier as smartcard access is disabled in config.*/
    if(isSmartCardAccessEnabled == true)
    {
        ATM_XERR_CHECK_RAISE(NumNotifiers > 0U, status, ATM_STATUS_ERROR);

        for (i = 0U; i < MAX_CA_DATA_CALLBACKS; i++)
        {
            if (CaDataChangeNotifier[i] == callback)
            {
                CaDataChangeNotifier[i] = NULL;
                NumNotifiers--;
                break;
            }
        }

        ATM_XERR_CHECK_RAISE((i < MAX_CA_DATA_CALLBACKS), status, ATM_STATUS_INVALID_PARAMS);

        /* if no registered client, unregister CA cache notifications */
        if (NumNotifiers == 0U)
        {
            ca_status = APICaUnRegisterCallback(ca_event_callback);
        }
    }
ATM_EXIT_POINT
    return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : ATM_STATUS_ERROR);

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCARegionBits(uint16_t start_location, uint8_t length, uint32_t *region_bits)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCARegionBits)
    SYSTEM_STATUS   status = ATM_STATUS_OK;
    uint32_t        blockIdx; /* [0..3] */
    uint32_t        startOffset;
    uint32_t        isValidCaData;
    uint8_t         bit;
    uint8_t         pos;
    uint8_t         bit_pos;
    uint8_t         i;
    uint8_t         singleBlock[MAX_BLOCK_SIZE];
    UBYTE num_of_region_blocks;
    UBYTE individual_block_lengths;
    GCA_STATUS gca_status;

    ATM_LOG_LOW_REPORT_2("start, start_location: %d, length: %d", start_location, length);

    /*If TRUE  : Read CA Region bit values from VGV.
      If FALSE : Read CA Region bit values from config, No need to go for VGV.*/
    if(isSmartCardAccessEnabled == true)
    {
        ATM_LOG_LOW_REPORT_0("Smartcard Access enabled, reading bits from SC");
        /*set to default 0 value and update it from SC*/
        *region_bits = DEFAULT_REGION_BITS_VALUE;

        /* check for valid CA cache - In case of non-paired card, do not read new CA data */
        status = IsValidCaCache(&isValidCaData);
        ATM_XERR_CHECK_RAISE_S( (status == ATM_STATUS_OK), status, ATM_STATUS_NOT_FOUND);
        ATM_XERR_CHECK_RAISE_S( isValidCaData == TRUE, status, ATM_STATUS_NON_PAIRED_CARD);

        /* requested bits are limited for ulong */
        ATM_XERR_CHECK_RAISE(length <= 32U, status, ATM_STATUS_INVALID_PARAMS);

        gca_status = APICaRegionGetProperties(&num_of_region_blocks, &individual_block_lengths);
        if(gca_status == GCA_OK)
        {
            ATM_XERR_CHECK_RAISE(individual_block_lengths <= MAX_BLOCK_SIZE, status, ATM_STATUS_ERROR);

            /* get block index of the first bit */
            blockIdx = ((uint32_t)start_location) / (8U*individual_block_lengths);

            gca_status = APICaRegionBlockRead(blockIdx,singleBlock);
            ATM_XERR_CHECK_RAISE_P(gca_status, GCA_OK, status, ATM_STATUS_ERROR);

            /* get the relevant bits from the retrieved block */
            startOffset = blockIdx * (8U * individual_block_lengths);
            pos = (uint8_t)((start_location - startOffset) / 8U);
            bit_pos = (uint8_t)((start_location - startOffset) % 8U);

            ATM_LOG_LOW_REPORT_2("get from byte %d, start bit %d", pos, bit_pos);

            for (i=0U; i<length; i++)
            {
                bit = ReadBit(singleBlock, &pos, &bit_pos);
                *region_bits = ((*region_bits) << 1) + bit;
            }
       }
       else
       {
            status = ATM_STATUS_ERROR;
            ATM_LOG_LOW_REPORT_1("reading from card failed due to error, gca_status=0x%x",gca_status);
       }
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Smartcard Access Disabled in config, reading bits from config");
        /*Read CA Region bit values from config as smartcard access is disabled in config*/
        if((start_location == LDAISubscriptionBitData.startLocation) && (length == LDAISubscriptionBitData.length))
        {
             /*Bit Location = 303, Length = 1 : Used to Enable or Disable LDAI.
               Note: 1U for Enable LDAI and 0U for Disable LDAI*/
            *region_bits = LDAISubscriptionBitData.value;
        }
        else if((start_location == ProfileAttributeBitsData.startLocation) && (length == ProfileAttributeBitsData.length))
        {
            /*Bit Location = 144, Length = 5 : Used for ADT/TPT profiles*/
            *region_bits = ProfileAttributeBitsData.value;
        }
        else if((start_location == InactivityCappingEnabledBitData.startLocation) && (length == InactivityCappingEnabledBitData.length))
        {
            /* Bit Location = 471, Length = 1 : Inactivity Capping - 0 for Enable / 1- for Disable */
            *region_bits = InactivityCappingEnabledBitData.value;
        }
        else if((start_location == InactivityCappingRuleTypeBitData.startLocation) && (length == InactivityCappingRuleTypeBitData.length))
        {
            /* Bit Location = 470, Length = 1 : Inactivity Capping - 0 for Primary / 1- for Secondary */
            *region_bits = InactivityCappingRuleTypeBitData.value;
        }
        else
        {
            /*For all other bits set 0 (default value)*/
            *region_bits = DEFAULT_REGION_BITS_VALUE;
        }
    }

ATM_EXIT_POINT
    ATM_LOG_MIL_4("[Bit Start Location:%d][Length:%d][region_bits value from %s:%d]", 
                                            start_location,
                                            length,
                                            (isSmartCardAccessEnabled?"SC":"atmlib config"),
                                            *region_bits);
    return (SYSTEM_STATUS_IS_OK(status)? ATM_STATUS_OK : status);
}

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(uint32_t *min_service_id, uint32_t *max_service_id)
{
    *min_service_id = CaServiceBoundaries.min_service_id;
    *max_service_id = CaServiceBoundaries.max_service_id;

    return (ATM_STATUS_OK);
}

SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetSubscriptionStatus(ATMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
    uint32_t        region_bits;
    SYSTEM_STATUS   status=ATM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ATMLIB_MPL_CA_DATA_GetSubscriptionStatus");

    if(peSubscriptionStatus == NULL)
    {
        status = ATM_STATUS_INVALID_PARAMS;
    }
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

    *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

    /*If TRUE  : Allow reading bits from smartcard.
      If FALSE : No need to read subscription bit from smartcard. Bit value will be read from config*/
    if(isSmartCardAccessEnabled == true)
    {
        /* update the cache if needed */
        status = ATMLIB_MPL_CA_DATA_GetCARegionBits(LDAISubscriptionBitData.startLocation,
                                                    LDAISubscriptionBitData.length,
                                                    &region_bits);
        if(status == ATM_STATUS_OK)
        {
            if( region_bits == 1U)
            {
                *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED;
                ATM_LOG_MIL_0("LDAI Subscription Enabled from smartcard");
            }
            else
            {
                *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_DISABLED;
                ATM_LOG_MIL_0("LDAI Subscription Disabled from smartcard");
            }
        }
        else
        {
            *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_DISABLED;
            ATM_LOG_MIL_1("LDAI Subscription Disabled, reading from card failed due to error, status=0x%x",status);
        }
    }
    else
    {
        /*Set Dynamic Status as E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED by default as
        Smartcard access is disabled in config and LDAI_SUBSCRIPTION_BIT_VALUE is set to 1(Enable LDAI)*/
        if( LDAISubscriptionBitData.value == 1U)
        {
            *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED;
            ATM_LOG_MIL_0("LDAI Subscription Enabled from atm Config");
        }
        else
        {
            *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_DISABLED;
            ATM_LOG_MIL_0("LDAI Subscription Disabled from atm Config");
        }
    }

ATM_EXIT_POINT
    /* also if there is an error in the work with VGV we do not want the ASM will fail 
    due to SC removal or any other problem with SC. So In the case of error just return 
    unknown subscription status and change the return status to OK */
    if((!SYSTEM_STATUS_IS_OK(status)) && (peSubscriptionStatus != NULL))
    {
        *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
        status = ATM_STATUS_OK;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_CheckExistsServiceId(uint32_t ca_service_id, bool *is_exists)
{
    SUBSCRIPTION_STATUS subscription_status = CA_INVALID_SUBSCRIPTION;
    SYSTEM_STATUS system_status = ATM_STATUS_OK;
    GCA_STATUS status = GCA_OK;
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_CheckExistsServiceId)
    ATM_LOG_LOW_REPORT_0("start");

    *is_exists = false;
    status = APICaGetCaServiceSubscriptionStatus(ca_service_id,&subscription_status);
    if(subscription_status == CA_VALID_SUBSCRIPTION)
    {
        *is_exists = true;
    }
    else
    {
        *is_exists = false;
    }
    if(status == GCA_OK)
    {
        system_status = ATM_STATUS_OK;
    }
    return(system_status);  
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable(bool *pIsValidCache)
{
    SYSTEM_STATUS   status;
    uint32_t        isValidCaData;
    DIAG_DECLARE_FUNCTION("ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable");

    /*If TRUE  : Allow reading cache from smartcard.
      If FALSE : No need to update cache from SC. Cache value will be set to true by default*/
    if(isSmartCardAccessEnabled == true)
    {
        status = IsValidCaCache(&isValidCaData);
        *pIsValidCache = (status == ATM_STATUS_OK) ? true: false;
        if (*pIsValidCache == true)
        {
            *pIsValidCache = (isValidCaData == TRUE) ? true: false;
        }
    }
    else
    {
        /*No need to update cache from SC. Set cache value to true to process profile attributes*/
        ATM_LOG_LOW_REPORT_0("Smartcard access is Disabled in config, set valid cache to true");
        *pIsValidCache = true;
    }
    return ATM_STATUS_OK;
}

/*****************************************************************************/
/***********************        Private functions      ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief Return a bit from a data buffer, and increment the position in the buffer.
    @param[in] data             The Data buffer
    @param[in, out] pos         Byte position in the data array
    @param[in, out] bit_pos     Bit position inside a certain byte
    @return The bit
*/
static uint8_t ReadBit(const uint8_t *data, uint8_t *pos, uint8_t *bit_pos)
/*---------------------------------------------------------------------------*/
{
    uint8_t bit;
    ATM_DEBUG_DEFINE_FUNC(ReadBit)

    bit = (uint8_t)((data[(*pos)] >> (*bit_pos)) & 0x01U);
    if (*bit_pos >= 7U)
    {
        *bit_pos = 0U;
        (*pos)++;
    }
    else
    {
        (*bit_pos)++;
    }

    return(bit);
}


/*---------------------------------------------------------------------------*/
/** @brief Check if the currect CA cache is of a valid card
    @param[out] pIsValid
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS IsValidCaCache(uint32_t *pIsValid)
/*---------------------------------------------------------------------------*/
{
    CA_EVENT_INFO_CARD_INFO card_info;

    ATM_DEBUG_DEFINE_FUNC(IsValidCaCache)
    GCA_STATUS  status;
    SYSTEM_STATUS system_status=ATM_STATUS_OK;

    *pIsValid = FALSE;

    status = APIGetCardInfo(&card_info);

    if((status == GCA_OK) && (card_info.card_paired == TRUE))
    {
        *pIsValid = TRUE;
    }
    else
    {
        *pIsValid = FALSE;
    }

    ATM_LOG_LOW_REPORT_2("is paired %d, return status 0x%x", *pIsValid, status);

    system_status = ( (status == GCA_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
    return system_status;
}


/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] data_type
    @return None
*/
static void SendClientsNotifications(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE data_type)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(SendClientsNotifications)
    uint8_t        i;

    ATM_LOG_LOW_REPORT_1("start, data_type = %d", data_type);
    for (i=0U; i<MAX_CA_DATA_CALLBACKS; i++)
    {
        if (CaDataChangeNotifier[i] != NULL)
        {
            CaDataChangeNotifier[i](data_type);
        }
    }
}

/*****************************************************************************/
/***********************        Callback functions     ***********************/
/*****************************************************************************/

static void ca_event_callback(CA_EVENT_INFO *event_info)
{
    UBYTE num_of_region_blocks;
    UBYTE individual_block_lengths;
    GCA_STATUS gca_status;

    ATM_DEBUG_DEFINE_FUNC(ca_event_callback)
    if(event_info != NULL)
    {
        switch(event_info->event)
        {
            case CA_EVENT_CARD_VIEWING_CONFIG:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_CARD_VIEWING_CONFIG");
                SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
                break;
            case CA_EVENT_CARD_CONFIG:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_CARD_CONFIG");
                break;
            case CA_EVENT_CARD_INFO:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_CARD_VIEWING_CONFIG");
                break;
            case CA_EVENT_PERSONAL_BIT_MODIFIED:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_PERSONAL_BIT_MODIFIED");
                gca_status = APICaRegionGetProperties(&num_of_region_blocks, &individual_block_lengths);
                if(gca_status == GCA_OK)
                {
                    /* if gca_status is NOT GCA_OK, it means that the notification is due to card removal.
                        In such case, don't notify the clients.
                        We should get CARD_STATUS event. which should be used to disable LDAI
                      */
                    SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED);
                }
                else
                {
                    ATM_LOG_LOW_REPORT_0("Ignoring CA_EVENT_PERSONAL_BIT_MODIFIED event");
                }
                break;
            case CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE");
                SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CA_SERVICE_ID_CHANGED);
                break;
            case CA_EVENT_EVENT_CARD_STATUS:
                ATM_LOG_LOW_REPORT_0("CA_EVENT_EVENT_CARD_STATUS");
                SendClientsNotifications(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED);
                break;
        }
    }
}



#include "db_mock_internal.h"

STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id)
{
    STATUS status = ERROR;

    *test_network_id = 0xD0D0;
    status  = OK;

    return status;
}

BOOLEAN CLIENT_IsSignedNITEnable(void)
{
    BOOLEAN ret = FALSE;

    return ret;
}

BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void)
{
    BOOLEAN ret = FALSE;

    return ret;
}

/******************************************************************************
 *  Function Name : CLIENT_GetBroadcasterNetworkIdList
 *  Description   : Get the broadcaster network id list.
 *                       Ex:- CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST {86, 85}.
 *
 *  Parameters    : _out_ USHORT **nw_ids, _out_ UBYTE *no_of_nw_ids
 *  Returns       : void.
******************************************************************************/
STATUS CLIENT_GetBroadcasterNetworkIdList(_out_ USHORT **nw_ids,
    _out_ UBYTE *no_of_nw_ids)
{

    STATUS status = ERROR;
#ifdef CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST
    /*The size of the network id list should be less than or equal to
       "MAX_NUM_NETWORK_IDS"(which is defined in core) */
    static USHORT client_nw_ids[] = CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST;

#elif defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID
    static USHORT client_nw_ids[] = { CLIENT_DEFAULT_BROADCASTER_NETWORK_ID };

#endif

#if (defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST || defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID)
    if ((no_of_nw_ids != NULL) && (nw_ids != NULL))
    {
        *no_of_nw_ids = NELEMENTS(client_nw_ids);
        *nw_ids = client_nw_ids;
        status = OK;
    }
#endif
    return status;
}

USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void)
{
    return (0xDEAD);
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    BOOLEAN ret_value = FALSE;

    return ret_value;
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    BOOLEAN ret_value = FALSE;

    return ret_value;
}

BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void)
{
    BOOLEAN ret_value = FALSE;

    return ret_value;
}

UBYTE CLIENT_GetGenreDescriptorTag(void)
{
    return (0xA9);
}

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void)
{
    ULONG ret = (0x01 |
                0x02 |
                0x04 |
                0x08 |
                0x10 |
                0x20 |
                0x40 |
                0x80 |
                0x100 |
                0x200);
    return ret;
}

BOOLEAN CLIENT_UseBouquetOffsetForIPMode (void)
{
    return (TRUE);
}

USHORT CLIENT_GetBouquetOffsetForHybrid (void)
{
    return (0);
}

/******************************************************************************
 *  Function Name : CLIENT_GetCommonServiceGenreValue
 *
 *  Description   :  Query the client specific common service genre values.
 *                   Note: By default, the value will be 0x01.
 *
 *  Parameters    : void
 *
 *  Returns       : ULONG
******************************************************************************/
ULONG CLIENT_GetCommonServiceGenreValue(void)
{
    ULONG genre_value = SERV_GENRE_TYPE_COMMON;
#ifdef CLIENT_COMMON_SERV_GENRE_VALUE
    genre_value = CLIENT_COMMON_SERV_GENRE_VALUE;
#endif
    return genre_value;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_EnableBlockOnPlayback
 *  Description   : returns TRUE if the customer wants a block OSD to be
 *                  displayed on playback, FALSE otherwise.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_EnableBlockOnPlayback(void)
    {
        BOOLEAN ret = FALSE;

        #ifdef CLIENT_ENABLE_BLOCK_ON_PLAYBACK
            ret = CLIENT_ENABLE_BLOCK_ON_PLAYBACK;
        #endif

        return ret;
    }

BOOLEAN CLIENT_GetAutoOverridePinAfterSetup(void)
{
    BOOLEAN ret = FALSE;

    #ifdef  CLIENT_AUTO_OVERRIDE_PIN_AFTER_SETUP
        ret = CLIENT_AUTO_OVERRIDE_PIN_AFTER_SETUP;
    #endif

    return ret;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsSecondaryPinUsedForBlockedChannels
 *  Description     : Function to know whether Secondary Pin is used for
 *                    Blocked Channels.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsSecondaryPinUsedForBlockedChannels(void)
{
    BOOLEAN is_secondary_pin_used = FALSE;

#ifdef  CLIENT_IS_SECONDARY_PIN_USED_FOR_BLOCKED_CHANNELS
        is_secondary_pin_used = CLIENT_IS_SECONDARY_PIN_USED_FOR_BLOCKED_CHANNELS;
#endif

    return is_secondary_pin_used;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_BlockedChannelOverrideTimeout
 *  Description   : returns the default blocked channel override time out value in secs
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : int
 *
 ******************************************************************************/
ULONG CLIENT_BlockedChannelOverrideTimeout (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    ULONG blocked_channel_override_timeout = 120;

    #ifdef CLIENT_BLOCKED_CHANNEL_OVERRIDE_TIMEOUT
        blocked_channel_override_timeout = CLIENT_BLOCKED_CHANNEL_OVERRIDE_TIMEOUT;
    #endif

    return blocked_channel_override_timeout;
}

STATUS CLIENT_GetClientNetworkInfo(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info)
{
    return OK;
}

STATUS CLIENT_GetClientNetworkConfigByIndex(_in_ USHORT client_index,
    _out_ CLIENT_NETWORK_CONFIG *client_network_config)
{
    return OK;
}

LONG CLIENT_GetOtherNetworkServicesStorage(void)
{
    OTHER_NETWORK_SERVICES_STORAGE_TYPE storage_type =
        OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE;

#ifdef OTHER_NETWORK_SERVICES_PERSISTENT_STORAGE

    switch (OTHER_NETWORK_SERVICES_PERSISTENT_STORAGE)
    {
    case ONS_IN_NVRAM:
        storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM;
        break;

    case ONS_IN_FLASH:
        storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH;
        break;

    default:
        storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE;
        break;
    }

#endif

    return storage_type;
}

STATUS CLIENT_GetSatelliteIDsByCountry(_in_out_ CLIENT_SATELLITE_IDS *sat_ids)
{
    return OK;
}

/******************************************************************************
 *  Function Name : CLIENT_GetStartFavouriteChannelNumber
 *  Description   : To get start favourite channel number.
 *  Parameters    : _out_ USHORT *fav_start_chan_num
 *  Changes       :
 *  Returns       : STATUS
******************************************************************************/
STATUS CLIENT_GetStartFavouriteChannelNumber (_out_ USHORT *fav_start_chan_num)
{
    STATUS status = ERROR;
#ifdef CLIENT_FAVOURITE_CHAN_NUM_RANGE
    if (NULL != fav_start_chan_num)
    {
        *fav_start_chan_num = (USHORT)CLIENT_FAVOURITE_CHAN_NUM_RANGE;
        status = OK;
    }
#endif
    return status;
}

STATUS CLIENT_GetClientNetworkInfoByIndex(_in_ USHORT client_index,
    _out_ CLIENT_NETWORK_INFO *info)
{
    return OK;
}

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    USHORT baseChannelNumber = 0;

#ifdef CLIENT_FTA_BASE_CHANNEL_NO
    baseChannelNumber = CLIENT_FTA_BASE_CHANNEL_NO;
#endif

    return baseChannelNumber;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsSIAcquisitionSupportedForOtherNetwork
 *  Description     : This function tells if SI (EIT-SCH / EIT-PF) is acquired
 *                    for stored Other Network Services.
 *
 *  Parameters      : None.
 *  Returns         : BOOLEAN: TURE, if SI is acquired.
 *                             FALSE, otherwise.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsSIAcquisitionSupportedForOtherNetwork(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK
    ret_value = CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK;
#endif
    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsAutoScanOnStartupEnabled
 *  Description   : returns whether Auto scan at boot time is enabled or not.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG priority
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsAutoScanOnStartupEnabled(void)
{
    BOOLEAN step_scaning = FALSE;

#ifdef CLIENT_AUTO_SCAN_STARTUP_SUPPORTED
    step_scaning = CLIENT_AUTO_SCAN_STARTUP_SUPPORTED;
#endif

    return step_scaning;
}

/*******************************************************************************
 * Function Name : CLIENT_GetOtherNetworkServicesPCNOrderingRange
 *
 * Description : Method returns PCN ordring range and type(for which PCN ordering range
 *                     has been defined). *
 *
 * Parameters : _in_ USHORT range_idx,
 *                    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
 *                    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type
 *
 * Returns : STATUS OK if client has provided requested ordering type's PCN range.
 ******************************************************************************/
STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(_in_ USHORT range_idx,
    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    STATUS status = ERROR;

#if (defined CLIENT_ONS_PCN_ORDERING_RANGE) && (defined CLIENT_ONS_PCN_ORDERING_TYPE)
    if (range_idx <
        sizeof(f_ons_client_pcn_range) / sizeof(ONS_CLIENT_PCN_ORDERING_RANGE))
    {
        *pcn_range = &f_ons_client_pcn_range[range_idx];
        *type = CLIENT_ONS_PCN_ORDERING_TYPE;
        status = OK;
    }
#elif defined CLIENT_ONS_PCN_ORDERING_RANGE
    if (range_idx <
        sizeof(f_ons_client_pcn_range) / sizeof(ONS_CLIENT_PCN_ORDERING_RANGE))
    {
        *pcn_range = &f_ons_client_pcn_range[range_idx];
        *type = ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE;
        status = OK;
    }
#endif

    return status;
}

USHORT CLIENT_GetFlashRecordWriteThreshold(void)
{
    USHORT threshold_value = 0;

#ifdef FLASH_RECORD_WRITE_THRESHOLD
    threshold_value = FLASH_RECORD_WRITE_THRESHOLD;
#endif

    return threshold_value;
}

STATUS CLIENT_GetLinkageDescriptorInfo(_out_ TABLE_TYPE *table_type, _out_ LINKAGE_REF *linkage_ref)
{
    STATUS status = ERROR;

    if (( table_type != NULL) && ( linkage_ref != NULL))
    {
        linkage_ref->bat_nit_id = 0;

#if defined (CLIENT_BAT_LINKAGE_TYPE)
        linkage_ref->linkage_type = (UBYTE)CLIENT_BAT_LINKAGE_TYPE;
        *table_type = BAT;
        status = OK;
#elif defined (CLIENT_NIT_LINKAGE_TYPE)
        linkage_ref->linkage_type = (UBYTE)CLIENT_NIT_LINKAGE_TYPE;
        *table_type = NIT;
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name: CLIENT_IsHomeNwNotAllowedInAutoScan
 *  Description : Returns home network services are allowed in other network search or not
 *
 *  Parameters  :
 *  Changes     :
 *  Returns     : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsHomeNwServiceNotAllowedInAutoScan(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_DISALLOW_HOME_NETWORK_SERVICES_IN_AUTOSCAN
    ret = CLIENT_DISALLOW_HOME_NETWORK_SERVICES_IN_AUTOSCAN;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_EntryPointType
 *  Description   : returns the delivery tag of the current entry point
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_EntryPointType(void)
{
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

#ifdef CLIENT_SATELLITE_BOX
    entry_point_type = SATELLITE_DELIVERY_TAG;

#elif defined CLIENT_CABLE_BOX
    entry_point_type = CABLE_DELIVERY_TAG;

#elif defined CLIENT_IP_BOX
    entry_point_type = IP_DELIVERY_TAG;

#elif defined CLIENT_TERRESTRIAL_BOX
#if defined (CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA) && defined(CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA)
    {
#error "Only one of the CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA or CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA should be defined"
    }
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA
    entry_point_type = TERRESTRIAL_DELIVERY_TAG;

#elif defined CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA
    entry_point_type = T2_TERRESTRIAL_DELIVERY_TAG;

#endif /* CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA */
#endif /* CLIENT_SATELLITE_BOX */

    return entry_point_type;
}

/*****************************************************************************
*
* Function Name :   CLIENT_GetONSFlashStorageContentTag
* Description   :   Get the content tag for the storage type flash which
*                   specifies the type of the information stored in flash for
*                   a stored other network service
*
* Parameters    :   None
*
* Returns       :   ONS_CONTENT_TAG - Content Tag
*
*****************************************************************************/
ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void)
{
    ONS_CONTENT_TAG content_tag = ONS_CONTENT_TAG_1;

#ifdef CLIENT_ONS_FLASH_STORAGE_CONTENT_TAG
    content_tag = CLIENT_ONS_FLASH_STORAGE_CONTENT_TAG;
#endif

    return content_tag;
}

/*******************************************************************************
  *
  *  Function Name : CLIENT_GetCountForServiceRemoval
  *  Description   : Returns the limit "n" for the service to be persisted in the service list if it is not
  *                  found in the 'm' consecutive scans/downloads.
  *
  *  Parameters    : none
  *
  *  Returns       : USHORT count
  *
  *******************************************************************************/
USHORT CLIENT_GetCountForServiceRemoval(void)
{
    USHORT count = 3; /* By default,if the service is not found "3" times in scan or servist list dwnld,
    then only remove the service from the service list */

#ifdef CLIENT_COUNT_FOR_SERVICE_REMOVAL
    count = CLIENT_COUNT_FOR_SERVICE_REMOVAL;
#endif

    return count;
}

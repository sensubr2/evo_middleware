/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm.h
 *  \brief Service Database Manager module.
 *
 *  Interfaces to the Service List Manager Module to cater companion device as well
 *  as Epg's requests.
 *  \author Franklin Suvi J
 *  \see dvbsim.h servicequery.h onsim.h onstore.h
 *
 */

#ifndef _SDBM_H_
#define _SDBM_H_

#include "service_common.h"
#include "sdbm_ex.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*! Possible Status codes can be returned from SDBM for client requests */
#define SDBM_STATUS_DB_BUSY (0x3)

/*! Maximum allowed string search. */
#define MAX_STRING_SEARCH                 1

/*! Max allowed length for the search string. */
#define MAX_STRING_NAME_LEN             255
/*! Maximum allowed client name length */
#define MAX_CLIENT_NAME_LENGTH 32

/*! Invalid client handle */
#define INVALID_SDBM_CLIENT_HANDLE (NULL)

/*! 7th bit is used to represent service available or not in serv_user_info
 *  of EPG_SERVICE_INFO structure.
 *  \note Do not change this MACRO or else check the logic again.
 */
#define BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO (7)

/*!  defines for service status */
#define SERV_EIT_TABLE1_LOADED              (0x01)
#define SERV_EIT_TABLE2_LOADED              (0x02)
#define SERV_EIT_ENABLED                    (0x04)
#define SERV_IN_NEW_BAT                     (0x08)

/*! Value of SDBM EIT REF event */
#define EVENT_SDBM_EITREF_UPDATED           (0x01)
/*! Value of SDBM EIT SCH event */
#define EVENT_SDBM_EITSCH_UPDATED           (0x02)
/*! Value of SDBM BAT UPDATE AVAILABLE event */
#define EVENT_SDBM_BAT_UPDATE_AVAILABLE     (0x03)
/*! Value of SDBM BAT UPDATED event */
#define EVENT_SDBM_BAT_UPDATED              (0x04)
/*! Value of SDBM SDT UPDATE AVAILABLE event */
#define EVENT_SDBM_SDT_UPDATE_AVAILABLE     (0x05)
/*! Value of SDBM SDT UPDATED event */
#define EVENT_SDBM_SDT_UPDATED              (0x06)
/*! Value of SDBM NIT SIGN FAILED event */
#define EVENT_SDBM_NIT_SUB_TABLE_SIGN_FAILED  (0x07)
/*! Value of SDBM NIT UPDATED event */
#define EVENT_SDBM_NIT_UPDATED              (0x08)
/*! Favourite List Update Event */
#define EVENT_SDBM_FAV_UPDATED              (0x09)
/*! Blocked List Update Event.  Blocked list update events does not propagate to
    EPG as this is not allowed to modify outside EPG. */
#define EVENT_SDBM_BLKD_UPDATED             (0x0A)
/*! Other Network service List Update Event */
#define EVENT_SDBM_ONS_UPDATED              (0x0B)
/*! Value of DBM_SVC_LIST_STATUS event */
#define EVENT_SDBM_SVC_LIST_STATUS          (0x0C)
/*! Skipped Service List Update Event */
#define EVENT_SDBM_SKCH_UPDATED             (0x0D)
/*! All Service description table(SDT) sub -tables collection Event */
#define EVENT_SDBM_ALL_SDT_COLLECTION_STATUS             (0x0E)
/*! Simulate BAt update on Skip Serv update through CARD bit*/
#define EVENT_SDBM_SIMULATE_BAT_UPDATE_WITH_SKIP_SERV      (0x0F)
/*! Skip channels by subscription status Update Event */
#define EVENT_SDBM_SKIP_CHANNEL_UPDATED      (0x10)

/*! Sdt acquasition Alaram timeout Event */
#define EVENT_SDBM_SDT_TIMEOUT      (0x11)

/*! Mask to reset user info - Blocked */
#define USER_INFO_BLOCKED_RESET_MASK 0xFFFE /*!< Bit 0 - Blocked info */

/*! Mask to reset user info - Favorite */
#define USER_INFO_FAV_RESET_MASK 0xFF81                  /* Bits 1 to 6 - Favorite info */

/*! Mask to reset user info - Service Availablity */
#define USER_INFO_SERVICE_AVAILABLE_RESET_MASK 0xFF7F /*!< Bit 7 - Service Availablity info */

/*! Mask to reset user info - Profile Service */
#define USER_INFO_PROFILE_SERVICE_RESET_MASK 0xE0FF       /* Bits 8 to 12 - Profile Service info */

/*! Mask to reset user info - Skipped Service */
#define USER_INFO_SKIPPED_RESET_MASK 0x81FFF       /* Bits 13 to 18 - Skipped Service info */

#define MAX_NETWORK_FILTER_ID     2
#define MAX_BROADCASTER_NETWORK_ID 2

/*! Mask values for ONS commit/copy operation which are exposed to application */
#define COMMIT_OPER_MARK_DELETED        (0x0001)
#define COMMIT_OPER_REMOVE_DUPLICATE    (0x0002)
#define COMMIT_OPER_DELETE_ALL          (0x0100) /* Internal Mask */

/*! Mask operation for calculation the number of delivery present the other
   network list -
   ALL - considers additional delivery also
   UNIQUE - does not include additional delivery
   */
#define MASK_DELIVERY_COUNT_ALL                     (0x01)
#define MASK_DELIVERY_COUNT_UNIQUE                  (0x02)

/* Other Network Service Module Specific Macros */
#define ONS_INVALID_SLOT_ID             (0xffff)

#define CLIENT_NIT_OTHER_NETWORK_ID     (0xFFF0)

/* Mask operation for adding delivery */
#define MASK_DELIVERY_ADDED_BY_MFN_TS_SCAN          (0x01)
#define MASK_DELIVERY_ADDED_BY_NEW_SERVICE          (0x02)

/* Mask operation for removing delivery */
#define MASK_REMOVE_DELIVERY_FOUND_IN_MFN_TS_SCAN   (0x01)
#define MASK_REMOVE_DELIVERY_FOUND_IN_SERVICE_SCAN  (0x02)

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif


/*******************************************************************************
 *                            Typedefs                                         *
 ******************************************************************************/
typedef USHORT SDBM_STATUS;

/*******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/


/*! Service Manager List types. */
typedef enum _SDBM_DB_TYPE
{
    SDBM_BATDB,  /*!< BAT database */
    SDBM_ONSDB,  /*!< SDBM module only maintains the stored ONS */
    SDBM_FAVDB,  /*!< Favourite database */
    SDBM_BLKDB,  /*!< Blocked database */
    SDBM_SKCHDB,   /*!< Skipped database */
}SDBM_DB_TYPE;

/*! \brief DVB Service filter mask.
 *  \b serv_type_mask of \b EPG_SERVICE_LIST_FILTER takes the combination of
 *  these values (OR'd).
 *  \note Taken from dvbsim.h
 */
typedef enum _USER_ID_SOURCE_MASK
{
   USER_ID_SOURCE_FAV_SERVICE_MASK          =   0x000001,
   USER_ID_SOURCE_PROFILE_SERVICE_MASK      =   0x000002
#ifdef FEATURE_SKIPPED_SERVICE
   , USER_ID_SOURCE_SKIPPED_SERVICE_MASK      =   0x000004
#endif /* FEATURE_SKIPPED_SERVICE */
} USER_ID_SOURCE_MASK;

/*!
 *  @brief - SDBM_COMMIT_PARAMS_ALL used for configuration updates
 */
typedef enum _SDBM_COMMIT_PARAMS
{
    SDBM_COMMIT_PARAMS_BOUQUET_ID  = 0,

	/* !!!All New commit configuration should be added
	   before SDBM_COMMIT_PARAMS_ALL!!! */
    SDBM_COMMIT_PARAMS_ALL = 0xFF
}SDBM_COMMIT_PARAMS;

/*!
 * Below Enum value should be mached with appengine module SI_TABLE_INDEX value
 */
typedef enum _SDBM_SI_TABLE_INDEX
{
    SDBM_SI_TABLE_INDEX_NIT = 0,
    SDBM_SI_TABLE_INDEX_BAT = 1,
    SDBM_SI_TABLE_INDEX_SDT = 2,
    SDBM_SI_TABLE_INDEX_SCH = 3,
    SDBM_SI_TABLE_INDEX_REF = 4,
    SDBM_SI_TABLE_ALL       = 5
} SDBM_SI_TABLE_INDEX;

/*!
 * @brief - SDBM_DB_STATE used for denoting the db accessible state
 * Currently it is used only for ONS DB
 */
typedef enum _SDBM_DB_STATE
{
    SDBM_DB_STATE_NONE              = 0,
    SDBM_DB_STATE_NOT_ACCESSIBLE    = 1,
    SDBM_DB_STATE_ACCESSIBLE        = 2
}SDBM_DB_STATE;

/*!
 * @brief - SDBM_ONS_ERROR, possible error codes when accessing ONS DB
 *
 *  \note Taken from onsim.h
 */
typedef enum _SDBM_ONS_ERROR
{
    SDBM_ONS_ERROR_FILTER_LIST_NOT_IN_USE  = 0x7F71,
    SDBM_ONS_ERROR_MAPPER_FAILURE          = 0x7F72,
    SDBM_ONS_ERROR_POWER_FAILURE           = 0x7F73,
    SDBM_ONS_ERROR_CACHE_MISMATCH          = 0x7F74,
    SDBM_ONS_ERROR_DATA_CORRUPTED          = 0x7F75,
    SDBM_ONS_ERROR_SERVICE_NOT_FOUND       = 0x7F76,
    SDBM_ONS_ERROR_CACHE_FULL              = 0x7F77,
    SDBM_ONS_ERROR_NO_FILTER_LIST          = 0x7F78,
    SDBM_ONS_ERROR_INVALID_INDEX           = 0x7F79,
    SDBM_ONS_ERROR_INVALID_DEL_MASK        = 0x7F7A
} SDBM_ONS_ERROR;

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
/*!
 * @brief - SDBM_SKIP_CH_UPDATE_REASON, possible reasons to update skip channels
 *
 */
typedef enum _SDBM_SKIP_CH_UPDATE_REASON
{
    SDBM_SKIP_CH_UPDATE_REASON_ALL_SDT,
    SDBM_SKIP_CH_UPDATE_REASON_BAT_UPDATE,
    SDBM_SKIP_CH_UPDATE_REASON_STANDBY,
    SDBM_SKIP_CH_UPDATE_REASON_CARD_BIT_CHANGE,
    SDBM_SKIP_CH_UPDATE_REASON_SUBSCRIPTION_DATA_CHANGE
} SDBM_SKIP_CH_UPDATE_REASON;
#endif
/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

/*! \brief Structure defined for maintaining/setting DB accessible state
 *
 * Currently it is used only in ONS DB contained
 */
typedef struct _SDBM_DB_INFO
{
    SDBM_DB_STATE state;
    SDBM_CLIENT_HANDLE handle;
}SDBM_DB_INFO;

/*! \brief Payload structure for favourite update */
typedef struct _PL_APP_FAV_DB_UPDATE
{
    ULONG dummy;
}PL_APP_FAV_DB_UPDATE;

/*! \brief Payload structure for skip channel update */
typedef struct _PL_APP_SKIP_CH_UPDATE
{
    ULONG dummy;
}PL_APP_SKIP_CH_UPDATE;

/*! \brief Payload structure for favourite update */
typedef struct _PL_APP_ONS_DB_UPDATE
{
    ULONG dummy;
}PL_APP_ONS_DB_UPDATE;

/*! \brief Structure that holds the filtered service list.
 *  While populating the list, the user of this service manager module should
 *  pass in the structure with allocated \b cache_index of size \b num_services.
 *  Service Manager module fills in the \b cache_index.
    */
typedef struct _FILTERED_LIST
{
    /*! Size of cache_index array during input and the maximum number of
        filtered services as output */
    USHORT num_services;
    USHORT *cache_index;  /*!< Pointer to the store the cache_index array */
}SDBM_FILTERED_LIST;

/*! SKIPPED Service information */
typedef struct _SKCH_SERVICE
{
    USHORT chanNum;
    UBYTE userID;
} SKCH_SERVICE;

/*List of events and associated payload are declared above
events association and payload are shown below

Events                        	    payload
--------------                	--------------
EVENT_SDBM_EITREF_UPDATED          PL_SDBM_EITREF
EVENT_SDBM_EITSCH_UPDATED          PL_SDBM_EITSCH
EVENT_SDBM_BAT_UPDATE_AVAILABLE    PL_SDBM_BAT
EVENT_SDBM_BAT_UPDATED             PL_SDBM_BAT
EVENT_SDBM_SDT_UPDATE_AVAILABLE    PL_SDBM_SDT
EVENT_SDBM_SDT_UPDATED             PL_SDBM_SDT
EVENT_SDBM_ONS_UPDATED             NONE
*/

/*! \brief Function pointer for the callback.
 *  \param event What event.
 *  \param payload Payload information.
*/
typedef void (*SDBM_CALLBACKFUNC)(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload);

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/*! \brief Function pointer for the callback from AppEngine to get the
 *  service CA status
 *  \param srv_locator LOCATOR
*/
typedef LONG (*SDBM_ServiceCAStatusCLBKFUNC)(LOCATOR *srv_locator);
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
typedef BOOLEAN (*SDBM_ServiceAsRCValidationCLBKFUNC)(SERVICE_REF *srv_ref);
#endif
/*! \brief Client Specifics.
 *  The clients of Service Database Manager has to register itself before
 *  availing the SDBMs functionalities.
    */
typedef struct _SDBM_CLIENT_PARAMS
{
    UBYTE name[MAX_CLIENT_NAME_LENGTH];
    SDBM_CALLBACKFUNC callback;
    ULONG task_id;  /*  The user need not fill in this field.  SDBM module will
                        take populate this field internally */
}SDBM_CLIENT_PARAMS;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Callback Registration
 *  \param[in] client_params Pointer to Client specific parameters.
 *  \param[out] handle Pointer to store the handle.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_RegisterClient (SDBM_CLIENT_PARAMS *client_params,
        SDBM_CLIENT_HANDLE *handle);

/*! \brief Callback De-Registration
 *  \param[in] handle Handle to the client.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_DeRegisterClient (SDBM_CLIENT_HANDLE handle);

/*! \brief Provides the maximum number of services in the list.
 *  \param[in] handle of the client.
 *  \param[in] db_type List Type.
 *  \return Number of services in the specified list at present.
 */
STATUS SDBM_API_GetNumOfServices (SDBM_CLIENT_HANDLE handle, USHORT *num_of_services,
    SDBM_DB_TYPE db_type);

/*! \brief Fills the service_info for the serv_loc provided.
 *  \Note Please use this API only if you can't get required information from
    no other API. It is recommended not to use this API. Instead, you can rely
    on EPG_SERVICE_INFO from SDBM_API_GetEPGServiceInfoFromServiceLocator()
 *  \param[out] service_info Pointer to store the service information.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \param[out] is_sdt_info_available Flag to know whether SDT info is available or not.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetDvbServiceInfoByLocator (DVB_SERVICE_INFO *service_info,
        LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type);


/*! \brief Fills the service_info for the index suppplied.
 *  \param[out] serv_info Pointer to store the service information.
 *  \param[in] db_index Index to the list.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetDvbServiceInfoByIndex (DVB_SERVICE_INFO *serv_info, USHORT db_index,
                                SDBM_DB_TYPE db_type);

/*! \brief Fills the Extended service_info for the serv_loc provided.
 *  \param[in] handle Handle of the client
 *  \param[out] service_info Pointer to store the extended service information.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetDVBServiceExtendedInfoByLocator (SDBM_CLIENT_HANDLE handle,
    EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type);

/*! \brief Fills the service_info of the service by channel number.
 *  \param[out] service_locator Pointer to store the service locator information.
 *  \param[in] chan_num Channel Number
 *  \param[in] find_nearest_serv Whether or not to look for nearest service.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetDvbServiceInfoByByActualChannelNumber (DVB_SERVICE_INFO *service_info,
        SERVICE_CHANNEL_NUM chan_num, BOOLEAN find_nearest_serv,
                                SDBM_DB_TYPE db_type);

/*! \brief Fills the service_locator of the service at the supplied index.
 *  \param[in] handle Handle of the client
 *  \param[out] service_locator Pointer to store the service locator information.
 *  \param[in] db_index Index to the list.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \param[in] handle of the client
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_GetLocatorByIndex (SDBM_CLIENT_HANDLE handle,
        LOCATOR *service_locator, USHORT db_index,
        SDBM_DB_TYPE db_type);

/*! \brief Fills the service_info for the index suppplied.
 *  \param[in] handle of the client
 *  \param[out] serv_info Pointer to store the service information.
 *  \param[in] db_index Index to the list.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_GetEPGServiceInfoByIndex (SDBM_CLIENT_HANDLE handle,
    EPG_SERVICE_INFO *serv_info, USHORT db_index, SDBM_DB_TYPE db_type);

/*! \brief Fills the serv_loc of the first broadcaster service of the supplied
 *  service type from the list mentioned.
 *  \param[in] handle of the client
 *  \param[out] serv_loc Pointer to store the service locator information.
 *  \param[in] svc_type service type.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetFirstBroadcasterNetworkService (SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type);

/*! \brief Turns off the acquisition of EIT Schedule info.
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_DisableAllEITScheduleInfo (SDBM_CLIENT_HANDLE handle,
    SDBM_DB_TYPE db_type);


/*! \brief Turns on the acquisition of EIT Schedule info.
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_EnableAllEITScheduleInfo (SDBM_CLIENT_HANDLE handle,
    SDBM_DB_TYPE db_type);


/*! \brief Turns off the acquisition of EIT Schedule info.
 *  \param[in] delivery_tag Specifies the delivery type information.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_DisableEITScheduleInfo (UBYTE delivery_tag, SDBM_DB_TYPE db_type);

/*! \brief Searches for the specified pseudo channel number in the list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval TRUE If found.
 *  \retval FALSE If not found.
 */
BOOLEAN SDBM_API_IsServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, SDBM_DB_TYPE db_type);

/*! \brief checks the valid service info available in given slot.
 *  \param[in] handle of the client
 *  \param[in] slot slot of db.
 *  \param[out] is_available Pointer to store the service availabilty.
 *  \param[in] db_type Specifies the list type (ONS).
 *  \retval OK On success.
 *  \retval error code On failure.
 */
STATUS SDBM_API_GetServiceAvailablityBySlot (SDBM_CLIENT_HANDLE handle,
    USHORT slot, BOOLEAN *is_available, SDBM_DB_TYPE db_type);

/*! \brief Searches for the specified pseudo channel number in the list and
 *  returns the index to the list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \param[out] ch_found Pointer to a boolean variable to store the search result, TRUE If found.
 *  \param[out] db_index Pointer to a variable to store the index.
 *  \param[in] find_nearest_serv Search criteria.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_CheckIfPseudoChIsInDb (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    BOOLEAN *ch_found, USHORT *db_index, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type);

/*! \brief Creates the filtered list.
 *  Memory to store the filtered list SHOULD be allocated by the caller and the
 *  pointer to be passed to this function.
 *  \param[in] handle of the client.
 *  \param[in,out] filtered_list Pointer to store the filtered list.
 *  \param[in] filter Pointer which holds the filtering information.
 *  \param[in] sort_criteria pointer which holds the criteria information.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_CreateFilteredList (SDBM_CLIENT_HANDLE handle,
    SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter,
    LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type);

/*! \brief Returns the nearest channel number.
 *  \param[in] handle of the client
 *  \param[in] chan_num Pseudo Channel Number.
 *  \param[out] bat_chan_num Nearest Pseudo Channel Number.
 *  \param[in,out] ch_found Pointer to store the result.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_FindNearestChannelNumber (SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num,
    BOOLEAN *ch_found, SDBM_DB_TYPE db_type);

/*! \brief Returns the slot index for given channel number.
 *  \param[in] handle of the client
 *  \param[in] pseudo_channel_num Pseudo Channel Number.
 *  \param[in] find_nearest_serv Search criteria.
 *  \param[out] slot Pointer to store the result.
 *  \param[in] db_type Specifies the list type (ONS).
 *  \retval OK On success.
 *  \retval ERROR/DB_BUSY On failure.
 */
STATUS SDBM_API_GetSlotIndexFromChannelNumber(SDBM_CLIENT_HANDLE handle,
    USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot,
    SDBM_DB_TYPE db_type);

/*! \brief Returns the pseudo chan number at given slot index.
 *  \param[in] handle of the client
 *  \param[in] slot slot of db list.
 *  \param[out] pseudo_chanel_num Pointer to store result.
 *  \param[in] db_type Specifies the list type (ONS).
 *  \retval OK On success.
 *  \retval ERROR/DB_BUSY On failure.
 */
STATUS SDBM_API_GetPseudoChannelNumberAtSlotIndex(SDBM_CLIENT_HANDLE handle,
    USHORT slot, USHORT *pseudo_chanel_num, SDBM_DB_TYPE db_type);

/*! \brief Creates the BAT Locator list.
 *  \warning Support for legacy platforms.
 *  \param[in] handle of the client
 *  \param[in,out] locator_list Pointer to store the list.
 *  \param[in] filter Pointer which holds the filtering information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_CreateLocatorList (SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_LIST *locator_list, DVB_SERVICE_FILTER *filter, SDBM_DB_TYPE db_type);

/*! \brief Clears the BAT service list.
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 */
STATUS SDBM_API_ResetDb (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);


/*! \brief This function checks whether the given service-ref is presented
 *   in the ServiceDB.
 *  \param[in] handle of the client
 *  \param[in]  service_loc Pointer to the service locator.
 *  \param[out] ch_found Pointer to a boolean variable to store the search result.
 *  \param[out] db_index Pointer to a variable to store the index.
 *  \param[in]  db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_IsServiceRefIsInDb (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc,
    BOOLEAN *ch_found, USHORT *srv_index, SDBM_DB_TYPE db_type);

/*! \brief Function returns the service status for given ServiceIndex
 *  \param[in] db_index Pointer to a variable to store the index.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \return Service status at the specified index.
 */
UBYTE   SDBM_API_GetServiceStatusByIndex (USHORT db_index, SDBM_DB_TYPE db_type);

/*! \brief this function returns ServiceInfo extn for given locator
 *  \param[in]  service_id Service Id.
 *  \param[out] contains service info extn
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_GetServiceInfoExtn (DVB_SERVICE_INFO_EXTN *service_info_extn,
        USHORT service_id, SDBM_DB_TYPE db_type);

/*! \brief Updates the service enable data for epg colouring.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  SDBM_API_UpdateServiceEnabledData (SDBM_DB_TYPE type);

/*! \brief This function should be called by Appengine when it is ready to update
 *  the underlying database.
 *  This is required to switch to the updated copy in the case of shadow memory
 *  concept.
 *  \param[in] handle of the client
 *  \param[in] table_id Contains table ID.
 *  \param[in] is_sync_required it used for batdb synchronisation
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_UpdateSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id,
    BOOLEAN is_sync_required);

/*! \brief Resets the User Info in the specified Database.
 *  \param[in] handle of the client
 *  \param[in] reset_bit_mask Reset Bit Mask.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 */
STATUS SDBM_API_ResetUserInfoInDb (SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask,
    SDBM_DB_TYPE db_type);

/*! \brief Updates the User Info in the specified Database.
 *  \param[in] handle of the client
 *  \param[in] user_mask Bit Mask to be updated.
 *  \param[in] db_index Index to the database.
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 */
STATUS SDBM_API_UpdateUserInfoInDb (SDBM_CLIENT_HANDLE handle,
    USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type);

/*! \brief This function is used to updates the SI table load status with
 *  SDBM module
 * \param[in] table_id SI Table types
 * \param[in] load_status To set the load status
 * \retval OK On success.
 * \retval ERROR On failure.
 */
STATUS SDBM_API_SetSITableLoadStatus (ULONG table_id, BOOLEAN load_status);

/*! \brief Updates the N/W search status that whether the scanning is started
 *  or not.
 * \param[in] is_search_started boolean argument to updates the n/w search status
 * \return void
 */
void SDBM_API_UpdateNetworkSearchStatus (BOOLEAN is_search_started);

/*! \brief Enable/disable the SI table processing
 *  \param[in] enable boolean argument to enable/disable the si table processing
 *  \return void
 */
void SDBM_API_EnableNewTableProcessing (BOOLEAN enable);

/*! \brief This function is used to get the NIT authorization status from
 *  sdbm task
 *  \param[out] nit_status Returns the object of the NIT authorization status
 *  \return void
 */
void SDBM_API_GetNITAuthorizationStatus (UNAUTHORIZE_NIT_TABLE_STATUS* nit_status);

/*! \brief This function is used to update the region data block
 *  \param[in] region_data_block UBYTE buffer used to update the block
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \retval ILLEGAL_FEATURE Feature not supported.
 */
STATUS SDBM_API_UpdateRegionDataBlock (UBYTE *region_data_block);

/*! \brief This function is used to retrieve the region data block info.
 *  \param[out] region_data_block UBYTE buffer used to store the info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \retval ILLEGAL_FEATURE Feature not supported.
 */
STATUS SDBM_API_GetRegionDataBuffer (UBYTE *region_data_block);

/*! \brief This function is used to initialise the sdbm config data
 *  \param[in] sdbm_commit_params Enum value of whose value to be modified.
 *  \param[in] value Value of the commit params.
 *  \return Status - returns OK if success otherwise ERROR.
 */
STATUS SDBM_API_SetConfigParams (SDBM_COMMIT_PARAMS sdbm_commit_params, void *value);

/*! \brief This function returns TRUE if the given eit filter params matches
 *  required serv info.
 *  \param[in] filter_eit_info eit filter type.
 *  \param[in] serv_info serv info flag.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_API_ProcessEITInfo (UBYTE filter_eit_info, SERV_INFO *serv_info);

/*! \brief This function returns TRUE if the given service type matches
 *  radio service type.
 *  \param[in] service_type Service Type.
 *  \param[in] is_first_radio_service Is it the first radio service.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_ProcessRadioGrouping (SERVICE_TYPE service_type,
        BOOLEAN *is_first_radio_service);

/*! \brief Returns if the provided channel number is within the range.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] start_ch_num Start Channel Number.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_API_ProcessStartChannelNumber (ULONG pseudo_ch, ULONG start_ch_num);

/*! \brief Returns if the provided channel number is within the range.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] end_ch_num End Channel Number.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_API_ProcessEndChannelNumber (ULONG pseudo_ch, ULONG end_ch_num);

/*! \brief Provides the conversion from delivery tag to delivery type.
 *  \param[in] delivery_tag Delivery Tag.
 *  \return Delivery Type.
 */
SERVICE_DELIVERY_TYPE SDBM_API_GetServiceDeliveryType (UBYTE delivery_tag);

/*! \brief Provides the Service Type Mask from Service Type.
 *  \param[in] service_type Service Type.
 *  \return Service Type Mask.
 */
ULONG SDBM_API_ServTypeMaskFromServType (SERVICE_TYPE service_type);

/*! \brief This function returns TRUE if the given service matches the passed
 *  filter params.
 *  \param[in] service_ref Service Reference.
 *  \param[in] service_type Service Type.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] filter Filtering params.
 *  \param[in] is_first_radio_service Is it the first radio service.
 *  \param[in] criteria pointer to hold the sort criteria information.
 *  \param[out]genre_order which contains the order of the service in a particular genre
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_API_ProcessService (SERVICE_REF *service_ref, SERVICE_TYPE service_type,
        SERVICE_CHANNEL_NUM pseudo_ch,EPG_SERVICE_LIST_FILTER *filter, BOOLEAN *is_first_radio_service,
		LIST_SORT_CRITERIA *criteria, USHORT *genre_order);

/*! \brief Retrieves the service list from the Favourite database.
 *  \param[in] handle of the client
 *  \param[out] list Pointer to the location where the list is to be stored.
 *  \param[in] user_id User Id.
 *  \param[in] filter Filter params.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetFavServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size);

/*! \brief Retrieves the service list from the Blocked database.
 *  \param[in] handle of the client
 *  \param[out] list Pointer to the location where the list is to be stored.
 *  This is an array of pseudo channel numbers of size EPGE_NV_MAX_BLOCKED_SERVICES.
 *  \param[in] filter Filter params.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetBlkdServiceList (SDBM_CLIENT_HANDLE handle, LONG *list,
    EPG_SERVICE_LIST_TYPE filter, USHORT size);

/*! \brief Stores the service list to the Favourite database.
 *  \param[in] handle of the client
 *  \param[in] list Pointer to the location from which the list is to be read.
 *  \param[in] user_id User Id.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_SetFavServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list, USHORT user_id, USHORT size);

/*! \brief Stores the service list to the Blocked database.
 *  \param[in] handle of the client
 *  \param[in] list Pointer to the location from which the list is to be read.
 *  This is an array of pseudo channel numbers of size EPGE_NV_MAX_BLOCKED_SERVICES.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_SetBlkdServiceList (SDBM_CLIENT_HANDLE handle, LONG *list, USHORT size);

/*! \brief Returns TRUE if the pasaed pseudo channel number is in the favourite list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number of the service.
 *  \param[in] user_id User Id of the favourite service.
 *  \retval TRUE If present.
 *  \retval FALSE If not present.
 */
BOOLEAN SDBM_API_IsFavService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    USHORT user_id);

/*! \brief Retrieves the user id of the first occurence of the pseudo channel number.
 *  \param[in] handle of the client
 *  \param[out] user_id User Id of the favourite service.
 *  \param[in] pseudo_ch Pseudo channel number of the service.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetUserIdOfFavChannel (SDBM_CLIENT_HANDLE handle, USHORT *user_id,
    USHORT pseudo_ch);

/*! \brief Retrieves the number of favourite services for the specified user.
 *  \param[in] handle of the client
 *  \param[out] num_fav_ch Pointer to store the number of favourite service count.
 *  \param[in] user_id User Id of the favourite service count to be retrieved.
 *  \param[in] filter_type Favourite service filter type.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetNumOfFavServicesByUser (SDBM_CLIENT_HANDLE handle, USHORT* num_fav_ch,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type);

/*! \brief Refreshes the specified database on BAT Update
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RefreshDbOnBatUpdate (SDBM_CLIENT_HANDLE handle,
    UBYTE version_number, SDBM_DB_TYPE db_type);


/*! \brief Refreshes the specified database on FTA Update
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RefreshDbOnFtaUpdate (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);

#ifdef FEATURE_SKIPPED_SERVICE
/*! \brief Refreshes the specified database on skipped channel Update
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BLK/FAV/SKIP).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RefreshDbOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);
#endif /* FEATURE_SKIPPED_SERVICE */

/*! \brief Refreshes the specified database on FTA Update.  This function
 *  leaves it to the user to commit the list or not.
 *  \param[in] handle of the client
 *  \param[out] list Output of the refreshed list of type NVRAM_FAVORITE_CHANNEL/NVRAM_BLOCKED_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES/EPGE_NV_MAX_BLOCKED_SERVICES respectively.
 *  \param[out] is_refreshed TRUE if the list is refreshed.
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle, void *list,
    BOOLEAN *is_refreshed, SDBM_DB_TYPE db_type);

/*! \brief Copies the favourite list from one user to another.
 *  \param[in] handle of the client
 *  \param[in] from_user_id From User Id.
 *  \param[in] to_user_id To User Id.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_CopyFavList (SDBM_CLIENT_HANDLE handle, USHORT from_user_id,
    USHORT to_user_id);

/*! \brief Converts all the BAT favourite services to ONS favourite services.
 *  This API is used to update the pseudo channel of Favorites from BAT format
 *  to ONS format (slot number + BASE_ONS_FAV_INDEX).
 *  This is used to Map the Favourites entry of Telecolombus Phase-1 to Phase-2
 *  \warning Please think twice before using this API.
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 */
STATUS SDBM_API_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);

/*! \brief Gets all the BAT services which are favourites.
 *  \param[out] fav_list Output list of size EPGE_NV_MAX_FAV_SERVICES divided by EPGE_NV_MAX_NUM_USERS.
 *  \param[out] size List size.
 *  \param[in] user_id User Id of the favourite entry.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetBatFavouriteEntries (USHORT *fav_list, USHORT *size, USHORT user_id);

/*! \brief Removes the user id from the favourite list.
 *  \param[in] handle of the client
 *  \param[in] user_id User Id of the favourite list.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RemoveFavouriteUser (SDBM_CLIENT_HANDLE handle, USHORT user_id);

/*! \brief Mapper function to retain all the old favourite list.
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBM_API_MapperRetainOldFavList (SDBM_CLIENT_HANDLE handle);

/*! \brief Retrieves users list of the service channel number.
 *  \param[in] handle of the client
 *  \param[out] user_list_cache Pointer to user list cache of size EPGE_NV_MAX_NUM_USERS.
 *  \param[out] list_size List size.
 *  \param[in] srv_ch_num Service Channel Number.
 *  \return OK/ERROR.
 */
STATUS SDBM_API_GetFavUserList (SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache,
    USHORT *list_size, SERVICE_CHANNEL_NUM srv_ch_num);

/*! \brief Retrieves the list of services from the database.
 *  \param[out] service_list Service list of type NVRAM_FAVORITE_CHANNEL/NVRAM_BLOCKED_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES/EPGE_NV_MAX_BLOCKED_SERVICES respectively.
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_RetrieveList (void *service_list, SDBM_DB_TYPE db_type);

/*! \brief Stores the list of services to the database.
 *  \param[in] handle of the client
 *  \param[in] service_list Service list of type NVRAM_FAVORITE_CHANNEL/NVRAM_BLOCKED_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES/EPGE_NV_MAX_BLOCKED_SERVICES respectively.
 *  For ONS commit the stored list maintained in SDBM itself, so that the
 *  service list parameter shall be NULL
 *  \param[in] db_type Specifies the list type (BLK/FAV/ONS).
 *  \return OK/ERROR.
 */
STATUS SDBM_API_CommitList (SDBM_CLIENT_HANDLE handle, void *service_list,
    SDBM_DB_TYPE db_type);

/*! \brief This function returns TRUE if the given service matches the passed
 *  filter params.
 *  \param[in] ULONG ca_type_mask.
 *  \param[in] UBYTE free_ca_mode.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBM_API_ProcessServiceCAType (ULONG ca_type_mask, UBYTE free_ca_mode);

/*! \brief This function is used to remove a service at the specified index from
 *  the specified Database (FAV/BLKDB).  Only Blocked service implementation is
 *  available now.
 *  \param[in] handle of the client
 *  \param[in] index Index to the database at which the service to be removed.
 *  \param[in] db_type Specifies the list type (BLK/FAV).
 */
STATUS SDBM_API_RemoveChannelAtIndex (SDBM_CLIENT_HANDLE handle, USHORT index,
    SDBM_DB_TYPE db_type);

/*! \Populates Delivery Descriptor Tag & Mask for all BAT services in BAT service data array . */
STATUS SDBM_API_PopulateServiceDeliveryDescriptorTag( SDBM_DB_TYPE db_type ) ;


/*! \brief This function initialize the DB cache with the actual DB from
 *  NVRAM/FLASH in bootup.
 *
 *  \param[in] handle of the client
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \return STATUS.
 */
STATUS SDBM_API_InitDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);

/*! \brief Runs the Flash mapper
 *  \return none.
 */
void SDBM_API_RunONSFlashMapper(void);

/*! \brief Registers other network NIT info to database for the given delivery
 * params.
 *
 *  \param[in] handle of the client
 *  \param[in] flush if TRUE flush previously registered section
 *  \param[in] *del_info_param List of delivery descriptors.
 *  If del_info_param passed as NULL, then On stored other network deliveries
 *  will be registered.
 *  \return STATUS.
 */
 STATUS SDBM_API_RegisterNITOthersInfo(SDBM_CLIENT_HANDLE handle, BOOLEAN flush,
    DELIVERY_INFO_PARAM *del_info_param);

/*! \brief Appends new service in DB, currently it is implemented only for ONS DB
 *
 *  \param[in] handle of the client
 *  \param[in] ser_info -which could be any type of data based on DB type
 *  \param[out] *new_svc_index - newly appended index
 *  \param[in] db_type  Specifies the list type (ONS).
 *
 *  \return STATUS.
 */
STATUS SDBM_API_AppendNewServiceInDB(SDBM_CLIENT_HANDLE handle, void*ser_info,
    USHORT *new_svc_index, SDBM_DB_TYPE db_type);

/*! \brief Updating service information in DB, currently it is implemented only
 * for ONS DB
 *
 *  \param[in] handle of the client
 *  \param[in] ser_info -which could be any type of data based on DB type
 *  \param[in] slot_num - db index
 *  \param[in] db_type  Specifies the list type (ONS).
 *
 *  \return STATUS.
 */
STATUS SDBM_API_UpdateServiceInDB(SDBM_CLIENT_HANDLE handle, void*ser_info,
    USHORT slot_num, SDBM_DB_TYPE db_type);

/*! \brief Status of whether given PCN belongs to ONS DB
 *
 *  \param[in] handle of the client
 *  \param[in] pcn the number which needs to check in DB
 *  \param[out] belongs_to_ons result of TRUE/FALSE
 *
 *  \return STATUS.
 */
STATUS SDBM_API_GetStatusOfPCNBelongsToONS(SDBM_CLIENT_HANDLE handle,
    SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons);

/*! \brief gives the last storage time of ONS DB
 *
 *  \param[in] handle of the client
 *  \param[out] time_in_sec which will holds the last modified time
 *
 *  \return STATUS.
 */
STATUS SDBM_API_GetONSLastStorageTime(SDBM_CLIENT_HANDLE handle,
    ULONG *time_in_sec);

/*! \brief Get the list index for the give slot
 *
 *  \param[in] handle of the client
 *  \param[in] slot_num slot number in db
 *  \param[out] list_index
 *
 *  \return STATUS.
 */
STATUS SDBM_API_GetONSListIndexOfSlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num,  USHORT *ret_list_index);

/*! \brief Revert changes back to persistence store
 *
 *  \param[in] handle of the client
 *  \param[in] db_type  Specifies the list type (ONS).
 *
 *  \return STATUS
 */
STATUS SDBM_API_RollbackDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type);

/*! \brief Removes the delivery list from ONS DB
 *
 *  \param[in] handle of the client
 *  \param[in] delivery_type
 *  \param[out] mask
 *
 *  \return STATUS
 */
STATUS SDBM_API_RemoveDeliveryListInONSDB(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type, ULONG mask);

/*! \brief Gets the delivery tag for corresponding delivery type
 *
 *  \param[in] delivery_tag of the client
 *  \param[out] del_type
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSStoredDeliveryType(UBYTE delivery_tag,
    DELIVERY_TYPE *del_type);

/*! \brief Gets informations of Other network service for given slot in DB
 *
 *  \param[in] handle of the client
 *  \param[in] slot slot number in db
 *  \param[out] epg_svc_info reference from caller to get Other network service
 *              information
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSInfoAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot,
    ONS_SERVICE_INFO *epg_svc_info);

/*! \brief Gets informations of Other network service based on locator
 *
 *  \param[in] handle of the client
 *  \param[in] loc locator for which information required
 *  \param[out] ons_svc_info refence from caller to get Other network service
 *              information
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSInfoFromLocator(SDBM_CLIENT_HANDLE handle, LOCATOR *loc,
    ONS_SERVICE_INFO *ons_svc_info);

/*! \brief To update the NIT/BAT version in DB if any changes in stream
 *
 *  \param[in] handle of the client
 *  \param[in] table_type could be BAT/NIT
 *  \param[in] version
 *
 *  \return STATUS
 */
STATUS SDBM_API_UpdateTableVersionInONSDB(SDBM_CLIENT_HANDLE handle,
    USHORT table_type, UBYTE version);

/*! \brief moves a service from one slot to another user preferred slot in the
 *         ONS DB cache
 *
 *  \param[in] handle of the client
 *  \param[in] cur_index the service index which needs to be moved
 *  \param[in] to_index to which index the service has to be moved
 *  \param[in] db_type  Specifies the list type (ONS)
 *  \param[in] is_moving_to_last_index Specifies whether to_index is last index in the filtered list
 *  \return STATUS
 */
STATUS SDBM_API_MoveService (SDBM_CLIENT_HANDLE client_handle, USHORT cur_index,
    USHORT to_index, SDBM_DB_TYPE db_type, BOOLEAN is_moving_to_last_index);

/*! \brief swaps two services ONS DB cache
 *
 *  \param[in] handle of the client
 *  \param[in] svc1_slot first service index
 *  \param[in] svc2_slot second service index
 *  \param[in] db_type  Specifies the list type (ONS)
 *
 *  \return STATUS
 */
STATUS SDBM_API_SwapServicesAt (SDBM_CLIENT_HANDLE client_handle,
    USHORT svc1_slot, USHORT svc2_slot, SDBM_DB_TYPE db_type);

/*! \brief Finds the service locator already is in ONS DB
 *
 *  \param[in] handle of the client
 *  \param[in] locator which needs to be compared in DB
 *  \param[out] slot stored slot index if it is there in DB
 *  \param[out] is_stored TRUE if it is stored else false
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetOtherNetworkServiceStoredStatus(SDBM_CLIENT_HANDLE client_handle,
    LOCATOR* locator, USHORT *slot, BOOLEAN *is_stored);

/*! \brief Compares given service genre in database
 *
 *  \param[in] handle of the client
 *  \param[in] service_genre_info which needs to be compared in DB
 *  \param[out] slot stored slot index if it is there in DB
 *  \param[out] is_matches TRUE if it is stored else false
 *
 *  \return STATUS
 */
STATUS SDBM_API_ProcessONSGenre(SDBM_CLIENT_HANDLE handle,
    DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *is_matches);

/*! \brief Get the list of delivery descriptor in FFS.
 *
 *  \param[in] handle of the client
 *  \param[inout] max_num_ts Maximum number of required TS/copied TS
 *  \param[in] delivery_tag for which delivery descriptor required
 *  \param[out] delivery_desc descriptor list filled from DB
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSDeliveryList(SDBM_CLIENT_HANDLE handle,
    USHORT *max_num_ts, DELIVERY_DESC *delivery_desc, UBYTE delivery_tag);

/*! \brief removes thes list of services based on mask.
 *
 *  \param[in] handle of the client
 *  \param[in] mask could be marked/all
 *
 *  \return STATUS
 */
STATUS SDBM_API_RemoveONSServiceListByMask(SDBM_CLIENT_HANDLE handle, USHORT mask);

/*! \brief finds the given delivery descriptor there in stored transponders
 *
 *  \param[in] handle of the client
 *  \param[in] tuning_data delivery desc which needs to compared
 *  \param[out] is_ts_stored TRUE if it is stored else FALSE
 *  \param[out] found_ts_id gives ts id if matches
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetTransportStreamStoredStatus(SDBM_CLIENT_HANDLE handle,
    DELIVERY_DESC *tuning_data,  BOOLEAN * is_ts_stored,
    USHORT *found_ts_id);

/*! \brief Updates information of existing service in DB
 *
 *  \param[in] handle of the client
 *  \param[in] slot db index
 *  \param[in] ons_info which needs to be updated
 *
 *  \return STATUS
 */
STATUS SDBM_API_UpdateExistingServicesInONS(SDBM_CLIENT_HANDLE handle,
    USHORT slot, ONS_SERVICE_INFO *ons_info);

/*! \brief If service is not found in rescanning which will be hidden in list but
 *        removed from list only if the service not found more than 3 times
 *
 *  \param[in] handle of the client
 *
 *  \return STATUS
 */
STATUS SDBM_API_CopyHideNotFoundServicesInONS(SDBM_CLIENT_HANDLE handle);


/*! \brief To get the total delivery desc list in DB
 *
 *  \param[in] handle of the client
 *  \param[in] count_mask MASK_DELIVERY_COUNT_ALL/MASK_DELIVERY_COUNT_UNIQUE
 *  \param[out] tot_delivery_count
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetTotalDeliveryCountFromONS(SDBM_CLIENT_HANDLE handle,
    ULONG count_mask, USHORT *tot_delivery_count);

/*! \brief Simple interator function used to iterate through all the
 *         delivery descriptors in the list - Iterator should be
 *         initiated based on the delivery type - if delivery type is
 *         DELIVERY_TYPE_ALL, then iterator will iterate through list
 *         of all delivery types
 *
 *  \param[in] handle of the client
 *  \param[in] delivery_type delivery type to iterate
 *
 *  \return STATUS
 */
STATUS SDBM_API_ONSDeliveryIteratorInit(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE delivery_type);

/*! \brief Fetches the next element in th list
 *
 *  \param[in] handle of the client
 *  \param[out] ts_id Transport stream id of the delivey descriptor
 *  \param[out] network_id Netowork id of the delivey descriptor
 *  \param[out] desc Delivery Descriptor in EPG format
 *
 *  \return STATUS
 */
STATUS SDBM_API_ONSDeliveryIteratorNext(SDBM_CLIENT_HANDLE handle,
    USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc);

/*! \brief Gives Service Name based on slot in the list
 *
 *  \param[in] handle of the client
 *  \param[in] slot_index index in the list
 *  \param[out] service_name buffer to fill service name
 *  \param[inout] size buffer size as in, actual service name as out
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetServiceNameBySlot(SDBM_CLIENT_HANDLE handle,
    USHORT slot_index, UBYTE *service_name, USHORT *size);

/*! \brief returns a number which indicates that how many services of input
*   delivery type can be stored.
 *
 *  \param[in] del_type
 *
 *  \return max_stored_ons
 */
USHORT SDBM_API_GetMaxStoredONSByDeliveryType(ULONG del_type);

/*! \brief Process the delivery type based on the delivery_type_mask filter
 *
 *  \param[in] handle of the client
 *  \param[in] delivery_type_mask
 *  \param[out] slot_num service index in the list for which
 *  \param[out] is_match gives the result as TRUE if matches
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSDeliveryTypeMatchingStatus(SDBM_CLIENT_HANDLE handle,
    ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match);

/*! \brief Gets the ONS service delivery type
 *
 *  \param[in] handle of the client
 *  \param[in] slot_index index in the list
 *  \param[out] delivery_type reference to get the delivery type
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetONSServiceDeliveryType(SDBM_CLIENT_HANDLE handle,
    USHORT slot_num, DELIVERY_TYPE *delivery_type);

/*! \brief Checks stored services reached to maximum limit for given delivery type
 *
 *  \param[in] handle of the client
 *  \param[in] del_type any of DELIVERY_TYPE
 *  \param[out] is_limit_exceeds TRUE if client config maximum limit reached
 *
 *  \return STATUS
 */
STATUS SDBM_API_CheckONSMaxStoredLimitExceeds(SDBM_CLIENT_HANDLE handle,
    DELIVERY_TYPE del_type, BOOLEAN *is_limit_exceeds);

/*! \brief Gets the service reference list for the given filter
 *
 *  \param[in] filter service filter
 *  \param[out] srv_ref service reference array
 *  \param[out] num_of_services number of services
 *  \param[in] type SDBM DB type
 */
STATUS SDBM_API_GetServiceRefList(EPG_SERVICE_LIST_FILTER *filter,
     SERVICE_REF *srv_ref, ULONG *num_of_services, SDBM_DB_TYPE type);

/*! \brief This function is used to set the BAT flush info on changing the number of FE's.
 *
 *  \param[in] flush_info: TRUE if flush required on next BAT update. FALSE if not.
 *
 *  \return void
 */
void SDBM_API_SetBATFlushInfo(BOOLEAN flush_info);

/*! \brief Function returns the start index and end_index when FEATURE_HYBRID_SERVICE_LIST
 *   is defined.
 *
 *  \param[in/out] start_index
 *  \param[in/out] end_index
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetStartAndEndIndex(USHORT *start_index, USHORT *end_index);

#ifdef FEATURE_SKIPPED_SERVICE
/*! \brief Returns TRUE if the pasaed pseudo channel number is in the skipped list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number of the service.
 *  \param[in] user_id User Id of the skipped service.
 *  \retval TRUE If present.
 *  \retval FALSE If not present.
 */
BOOLEAN SDBM_API_IsSkippedService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch,
    USHORT user_id);
#endif /* FEATURE_SKIPPED_SERVICE */

/*! \brief to get the epg service info by locator. This API internally fetches
 *   the ServiceInfo from NIT/BAT based on cacheType of the locator &
 *   client value of 'CLIENT_IsBATServicesSubsetOfOtherNetwork'
 *
 *  \param[in] handle of the client
 *  \param[in] serv_loc
 *  \param[out] serv_info
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetEPGServiceInfoFromServiceLocator(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info);

/*! \brief to get the required SI table load status. Presently, only NIT & BAT
 *   load status are currently set in sdbm cache.
 *   Load status of Other tables needs to be set properly in SDBM cache so that,
 *   we can use this API for accessing load status satus of other tables(SDT/SCH/REF)
 *
 *  \param[in] table_id
 *  \param[out] load_status
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetSITableLoadStatus (ULONG table_id, BOOLEAN *load_status);

/*! \brief to get the number of services for a given front end type
 *
 *  \param[in] front_end_type
 *  \param[out] *num_services
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetNumServices(FRONTEND_TYPE front_end_type,
    USHORT *num_services);

/*! \brief to determine the delivery type associated with a given service ref
 * This function will be used only for HYBRID services. 
 * For ex, for a hybrid service having SAT and IP instances, when a signal loss is notified to EPG, 
 * EPG checks for the delivery type mask, if the service happens to be a hybrid service, then it 
 * queries for the delivery type of the current xconnection that is which instance of the hybrid
 * service, based on which NCNA or SCNA pop-up will be shown.
 *  \param[in] *service_ref
  *  \param[in] db_type
 *  \param[out] *delivery_type
 *
 *  \return STATUS
 */
STATUS SDBM_API_GetAssociatedDeliveryType( SERVICE_REF *service_ref,
    UBYTE *delivery_type, SDBM_DB_TYPE db_type);

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
/*! \brief To Update the Skip Channel Region Block in the cache
 *
 *  \param[in] region_data_block
 *  \param[in] is_check_for_updation_required : Directly Update / Check for changes wrto old data and then update
 *
 *  \return STATUS
 */
STATUS SDBM_API_UpdateSkipChannelRegionBlock(_in_ UBYTE *region_data_block, _in_ BOOLEAN is_check_for_updation_required);
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/*! \brief To Register for the Service(functionality) to provide the channel CA status info to SDBM
 *
 *  \param[in] clbk
 *
 *  \return STATUS
 */
 
STATUS SDBM_API_RegisterServiceCAStatusCallback(SDBM_ServiceCAStatusCLBKFUNC clbk);
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
STATUS SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON reason);
/*! \brief Registers a function with SDBM to validate if a service is an RC
 *
 *  \param[in] SDBM_ServiceAsRCValidationCLBKFUNC
 *
 *  \return STATUS
 */
STATUS SDBM_API_RegisterOWRRCValidationcallback(SDBM_ServiceAsRCValidationCLBKFUNC clbk);
#endif

/*! \brief Fills the service_locator of the service by service_id.
 *  \param[out] service_locator Pointer to store the service locator information.
 *  \param[in] service_id Channel Number
 *  \param[in] db_type Specifies the list type (BAT/ONS/BLK/FAV).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBM_API_GetLocatorByDVBServiceId   (_in_ USHORT service_id,
        _in_ SDBM_DB_TYPE db_type, _out_ LOCATOR *service_locator);

#endif /* _SDBM_H_ */

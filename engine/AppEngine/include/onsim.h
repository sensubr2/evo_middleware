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
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  OnSim.h                                             *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.13  $$Author:   satisha  $$Date:   Jun 14 2007 19:32:28  $ *
*                                                                             *
******************************************************************************/

#ifndef _ONSIM_H_
#define _ONSIM_H_

#include "service_common.h"
#include "networksearch.h"

#define ADD_CHANEL_INVALID_NVRAM_SLOT				(0xFF)

#define ADD_CHANEL_MODULATION_VALUE					(1)
#define ADD_CHANEL_ORBITAL_POSITION_VALUE			(0)
#define ADD_CHANEL_WEST_EAST_FLAG_VALUE				(0)

#define NETWORK_PARAM_INVALID                       (0xffff)

#define ONS_ISDBT_CONVERSION_FACTOR_DIV         (100000)
#define ONS_ISDBT_CONVERSION_FACTOR_MUL         (7)

#define DEFAULT_NIT_OTHER_TS_ID          (0xFFFF)

typedef enum _SCAN_TYPE
{
    SCAN_TYPE_SERVICE = 0,
    SCAN_TYPE_EIT = 1
} SCAN_TYPE;

typedef enum
    _OTHER_NETWORK_SERVICES_LIST_TYPE
    {
        OTHER_NETWORK_SERVICES_LIST_TYPE_SEARCH = 0,
        OTHER_NETWORK_SERVICES_LIST_TYPE_STORED = 1
    } OTHER_NETWORK_SERVICES_LIST_TYPE;

typedef  enum
	_OTHER_NETWORK_SERVICE_USER_LIST_TYPE
	{
		OTHER_NETWORK_SERVICE_USER_LIST_TYPE_MANUAL	= 0,
		OTHER_NETWORK_SERVICE_USER_LIST_TYPE_AUTO	= 1
	} OTHER_NETWORK_SERVICE_USER_LIST_TYPE;

typedef  enum _ONS_USER_LIST_SUB_TYPE
{
    ONS_USER_LIST_SUB_TYPE_NONE  = 0,
    ONS_USER_LIST_SUB_TYPE_VALID = 1,
    ONS_USER_LIST_SUB_TYPE_ALL   = 2
} ONS_USER_LIST_SUB_TYPE;

/* */
typedef struct
    _ONS_SERVICE_LIST_ENTRY
    {
        USHORT  service_id      ;
        UBYTE   service_type    ;
    } ONS_SERVICE_LIST_ENTRY;

/* Filtered List for Stored service list */
typedef struct _FILTERED_ONS_STORED_LIST
{
    UBYTE                                   in_use;
    UBYTE                                   list_id;
    USHORT                                  num_services;
    USHORT                                  mark_cache_index[EPGE_MAX_OTHER_NETWORK_SERVICES_STORED];
    EPG_SERVICE_LIST_FILTER                 epg_service_filter;

} FILTERED_ONS_STORED_LIST;

/* Filtered List for Scanned service list */
typedef struct _FILTERED_ONS_SEARCH_LIST
{
    UBYTE                                   in_use;
    USHORT                                  num_services;
    OTHER_NETWORK_SERVICE_USER_LIST_TYPE    user_list_type;
    USHORT                                  mark_cache_index[EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED];
    DVB_SERVICE_FILTER                      dvb_service_filter;

} FILTERED_ONS_SEARCH_LIST;

/* Channel list used to store the scanned service info */
typedef struct _SCAN_CHANNEL_LIST
{
    DVB_CHANNEL_INFO    dvb_info;
    USHORT              pseudo_channel_no;
    USHORT              desc_index;     /* Index in the delivery list */
    UBYTE               xtv_record_replay_info;
    UBYTE               num_of_genres;
    UBYTE               service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
} SCAN_CHANNEL_LIST;

/* Delivery list used to store the scanned delivery info */
typedef struct _SCAN_DELIVERY_LIST
{
    DELIVERY_DESC_INFO  desc_info;
    USHORT              usage_count;    /* No of services found for delivery */
    BOOLEAN             is_added;       /* Is added to stored cache - only for MFN */

} SCAN_DELIVERY_LIST;

/* Scanned Info container which has all info related to network scan */
typedef struct _SCAN_INFO
{
    USHORT                   desc_count;
    USHORT                   ch_count;
    SCAN_DELIVERY_LIST       desc_list[EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED];
    SCAN_CHANNEL_LIST        ch_list[EPGE_MAX_OTHER_NETWORK_SERVICES_SCANNED];
    FILTERED_ONS_SEARCH_LIST filter_list[EPGE_MAX_ONS_SEARCH_SERVICE_LISTS_SUPPORTED];
    /* If type_tag is NETWORK_DVB_EX perform lcn sorting during post processing */
    UBYTE                    type_tag;
} SCAN_INFO;

typedef struct _CLIENT_SATELLITE_IDS
{
    COUNTRY_CODE country;
    USHORT satellite_ids[SAFE_ARRAY_SIZE(EPGE_NV_MAX_LNB_CONFIG)];
}CLIENT_SATELLITE_IDS;

/******************************************************************************
* Function Name :   ENGAPIOnSimGetServiceAtIndex
* Description   :   Get service locator at givent index in the give filtered
*                   list
*
* Parameters    :   IN : index_stored - Filtered service index
*                   IN : list_type - Type of the list (Stored or Search list)
*                   IN : svc_filter - Filter used for the list
*                   IN : user_list_type - List Type (Auto or Manual list)
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetServiceAtIndex (_in_ USHORT index_stored,
                _in_ USHORT list_type, _in_ DVB_SERVICE_FILTER *svc_filter,
                _in_ USHORT user_list_type, _out_ LOCATOR *locator);

/******************************************************************************
* Function Name :   ENGAPIOnSimCreateServiceListCache
* Description   :   Create the service list cache for the given filter and
*                   get the size of the list created
*
* Parameters    :   IN : list_type - Type of the list (Stored or Search list)
*                   IN : svc_filter - Filter used for the list
*                   IN : user_list_type - List Type (Auto or Manual list)
*                   OUT: list_size - Size of the created list
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimCreateServiceListCache(_in_ USHORT list_type,
                _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type,
                _out_ ULONG *list_size);

/******************************************************************************
* Function Name :   ENGAPIOnSimDestroyServiceListCache
* Description   :   Destroy the service list cache for the given filter
*
* Parameters    :   IN : list_type - Type of the list (Stored or Search list)
*                   IN : svc_filter - Filter used for the list
*                   IN : user_list_type - List Type (Auto or Manual list)
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimDestroyServiceListCache(_in_ USHORT list_type,
                _in_ DVB_SERVICE_FILTER *srv_filter, _in_ USHORT user_list_type);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetServiceType
* Description   :   Get the service type for the given locator
*
* Parameters    :   IN : serv_loc - Service Locator
*                   OUT: service_type - Service Type
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetServiceType(_in_ LOCATOR *serv_loc,
                _out_ SERVICE_TYPE *service_type);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetServiceInfo
* Description   :   Get the service info for the given locator
*
* Parameters    :   IN : serv_loc - Service Locator
*                   OUT: service_info - Service Info in DVB format
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetServiceInfo(_in_ LOCATOR *serv_loc,
                _out_ DVB_SERVICE_INFO *service_info);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetServiceName
* Description   :   Get the service name for the given locator
*
* Parameters    :   IN : serv_loc - Service Locator
*                   OUT: serv_name - Service name
*                   INOUT: size - Size of the name
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
                _in_out_ USHORT *size);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetClientNetworkInfo
* Description   :   Get the network info for the given nw id from client def
*
* Parameters    :   IN : netowrk_id -Network Id
*                   OUT: data - Client Network Info Data
 *
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetClientNetworkInfo(_in_ USHORT netowrk_id,
                _out_ CLIENT_NETWORK_INFO *data);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetClientNetworkConfigByIndex
* Description   :   Get the network config for the given index from client def
*
* Parameters    :   IN : onsim_index - Network List index
*                   OUT: net_config -  Network Config Data
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetClientNetworkConfigByIndex(_in_ USHORT onsim_index,
    _out_ NETWORK_CONFIG *net_config);

/******************************************************************************
* Function Name : ENGAPIOnSimGetClientNetworkConfigByCountry
* Description : Get the network config info from client based on input param country.
*
* Parameters : _in_ COUNTRY_CODE country
*              _in_ USHORT onsim_index
*              _out_ NETWORK_CONFIG *net_config
*
* Returns : STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetClientNetworkConfigByCountry(
    _in_ COUNTRY_CODE country, _in_ USHORT onsim_index, _out_ NETWORK_CONFIG *net_config);

/******************************************************************************
* Function Name :   ENGAPIOnSimChangeNetworkDomain
* Description   :   Change network domain (fta, home or none), for each domain
*                   change there are set of procedures which will be executed
*                   from here
*
* Parameters    :   IN : domain_type - Domain (fta, home or none)
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimChangeNetworkDomain (_in_ PRESENT_NETWORK_DOMAIN domain_type);

/******************************************************************************
* Function Name :   ENGAPIONSIMUpdateNITRegisterFromNetworkId
* Description   :   Update the NIT other registration based on the NIT update
*
* Parameters    :   IN : network_id - New Nw Id received
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIONSIMUpdateNITRegisterFromNetworkId(_in_ USHORT network_id);

/******************************************************************************
* Function Name :   ENGAPIOnSimCommitOtherNetworkServiceListAll
* Description   :   Commit all the changes corresponds to all service
*                   list based on given filter
*
* Parameters    :   IN : dvb_service_filter - Service Filter
*                   IN : list_type -  List type (Stored or Search)
*                   IN : user_list_type - List Type (Auto or manual)
*                   IN : List_size - Size of the list
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimCommitOtherNetworkServiceListAll(
                _in_ DVB_SERVICE_FILTER *dvb_service_filter,
                _in_ OTHER_NETWORK_SERVICES_LIST_TYPE list_type,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ USHORT list_size);

/******************************************************************************
* Function Name :   ENGAPIOnSimSetOtherNetworkServiceAtIndex
* Description   :   Set the given service locator at the given index
*
* Parameters    :   IN : loc - Service locator
*                   IN : svc_index - Index in the filtered list to set the service
*                   IN : user_list_type - List Type (Auto or manual)
*                   IN : svc_filter - Service Filter
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimSetOtherNetworkServiceAtIndex(_in_ LOCATOR* loc,
                _in_ USHORT svc_index,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter);

/******************************************************************************
* Function Name :   ENGAPIOnSimCommitOtherNetworkServiceList
* Description   :   Commit the changes done in the stored list to the persistent
*                   storage and refresh favorite and blocked channel list
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimCommitOtherNetworkServiceList(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimRemoveServiceAtIndex
* Description   :   Remove the service at the given index
*
* Parameters    :   IN : svc_index - Index in the filtered list to set the service
*                   IN : user_list_type - List Type (Auto or Manual)
*                   IN : svc_filter - Service Filter
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimRemoveServiceAtIndex(_in_ USHORT svc_index,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter);

/******************************************************************************
* Function Name :   ENGAPIOnSimIsOtherNetworkServiceStored
* Description   :   Checks whether the give service locator is stored already
*                   if stored gives the slot number of the service
*
* Parameters    :   IN : locator - Service Locator
*                   IN : service_type - Service Type
*                   OUT: slot - Slot at which the give service is stored
*
* Returns       :   BOOLEAN - TRUE if already stored
******************************************************************************/
BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored(_in_ LOCATOR* locator,
                _in_ SERVICE_TYPE service_type, _out_ USHORT* slot);

/******************************************************************************
* Function Name :   ENGAPIOnSimFindServiceInList
* Description   :   Find the given service locator in the give filtered list,
*                   if found return the list index
*
* Parameters    :   IN : locator - Service Locator
*                   IN : user_list_type - List Type (Auto or Manual)
*                   IN : svc_filter - Service Filter
*                   OUT: list_index - Index at which the give service is stored
*
* Returns       :   BOOLEAN - TRUE if already stored
******************************************************************************/
BOOLEAN ENGAPIOnSimFindServiceInList(_in_ LOCATOR* locator,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter, _out_ USHORT* list_index);

/******************************************************************************
* Function Name :   ENGAPIOnSimRemoveAllServices
* Description   :   Remove all services present in the filtered list
*
* Parameters    :   IN : user_list_type - List Type (Auto or Manual)
*                   IN : svc_filter - Service Filter
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimRemoveAllServices(
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter);

/******************************************************************************
* Function Name :   ENGAPIOnSimResetOtherNetworkServices
* Description   :   Reset all the stored other network services
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimResetOtherNetworkServices(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimMoveServiceAtIndex
* Description   :   Move a given service to the give index
*
* Parameters    :   IN : svc_index - Service index to move
*                   IN : to_index - Index to which the service has to be moved
*                   IN : user_list_type - List Type (Auto or Manual)
*                   IN : svc_filter - Service Filter
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimMoveServiceAtIndex(_in_ USHORT svc_index, _in_ USHORT to_index,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter);

/******************************************************************************
* Function Name :   ENGAPIOnSimSwapServicesAt
* Description   :   Swap the give two services indexes
*
* Parameters    :   IN : index1 - Service index 1
*                   IN : index2 - Service index 2
*                   IN : user_list_type - List Type (Auto or Manual)
*                   IN : svc_filter - Service Filter
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimSwapServicesAt(_in_ USHORT index1, _in_ USHORT index2,
                _in_ OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type,
                _in_ DVB_SERVICE_FILTER* svc_filter);

/******************************************************************************
* Function Name :   ENGAPIOnSimEnableAllEITSchedule
* Description   :   Enable EIT schedule for all stored sevices
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimEnableAllEITSchedule(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimDisableAllEITSchedule
* Description   :   Disable EIT schedule for all stored sevices
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimDisableAllEITSchedule(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimRollback
* Description   :   Roll back the stored list, all the modification on the list
*                   which are not persisted will be lost
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimRollback(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetExtendedServiceInfo
* Description   :   Get Extended service info
*
* Parameters    :   IN : serv_loc - Service locator
*                   OUT: ext_service_info - Extended Service info
*
* Returns       :   STATUS
******************************************************************************/
STATUS ENGAPIOnSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

/*********************************************************************/
/* Function			: ENGAPIOnSimEnableAllEITSchedule		 		 */
/*                                                                   */
/* Description      : Function can be used to enable EIT schedule of */
/*					  stored services.								 */
/*																	 */
/* Returns			: STATUS     OK      if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters       :												 */
/*********************************************************************/
STATUS ENGAPIOnSimEnableAllEITSchedule(void);

/*********************************************************************/
/* Function			: ENGAPIOnSimDisableAllEITSchedule		 		 */
/*                                                                   */
/* Description      : Function can be used to disable EIT schedule of*/
/*					  stored services.								 */
/*																	 */
/* Returns			: STATUS     OK      if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters       :												 */
/*********************************************************************/
STATUS ENGAPIOnSimDisableAllEITSchedule(void);

/******************************************************************************
* Function Name :   ENGAPIOnSimGetLastServiceScanTime
* Description   :   Provides last service scanned time.
*
* Parameters    :   _out_ scan_time
*
* Returns       :   Returns "OK" if scanned time available, "ERROR" otherwise.
******************************************************************************/
STATUS ENGAPIOnSimGetLastServiceScanTime(_out_ ULONG *scan_time);

/******************************************************************************
* Function Name : ENGAPIOnSimRegisterOtherNetworkNIT
* Description   : Registers other network NIT info  to database for the given
*                 delivery params.
*
* Parameters    : IN DELIVERY_INFO_PARAM *del_info_param - List of delivery descriptors.
*                 [Note]: If del_info_param passed as NULL, then On stored other network
*                         deliveries will be registered.
* Returns       : STATUS- OK on succes, ERROR on failure
******************************************************************************/
STATUS ENGAPIOnSimRegisterOtherNetworkNIT(_in_ DELIVERY_INFO_PARAM *del_info_param);

/******************************************************************************
* Function Name :   ONSIM_InitGlobals
* Description   :   Initialize all the global vairables of the module
*
* Parameters    :   None
*
* Returns       :   void
******************************************************************************/
void ONSIM_InitGlobals(void);

/******************************************************************************
* Function Name :   ONSIM_SearchInit
* Description   :   Intialize other netwok search
*
* Parameters    :   IN : network_search_param - Search parameters
*                   IN : network_info - Network info to be searched
*                   IN : flush - Is the existing search cache it no be flushed
*                   IN : tag_to_scan - Whether it is terrestrial scan or terrestrial 2 scan
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_SearchInit(_in_  NETWORK_SEARCH_PARAM  *network_search_param,
    _in_ NETWORK_INFO *network_info, _in_ BOOLEAN flush, _in_ UBYTE tag_to_scan);

/******************************************************************************
* Function Name :   ONSIM_HandleNewSearchTSFound
* Description   :   New TS found Notifcation
*
* Parameters    :   IN : new_ts_info - New TS info
*                   IN : scan_type - Network search Type
*                   OUT: tuning_data - Updated delivery after check stored list
*                        presence of delivery (to use same ts and nw id)
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_HandleNewSearchTSFound(_in_ PL_SEARCH_MODE_TS_FOUND *new_ts_info,
    _in_ NETWORK_SEARCH_PARAM *search_param);

/******************************************************************************
* Function Name :   ONSIM_HandleNewChannelFound
* Description   :   New Channel found Notifcation
*
* Parameters    :   IN : payload - New channel info
*                   IN : locator - Service Locator
*                   IN : delivery_desc - Delivery descriptor of found service
*                   IN : search_param - Network Search Param
*                   OUT: search_notify - Shall notify application
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_HandleNewChannelFound(_in_ CHANNEL_INFO_EX *payload,
    _in_ NETWORK_SEARCH_PARAM *search_param, _out_ SCAN_RESULT *result);

/******************************************************************************
* Function Name :   ONSIM_DoNITPostProcessing
* Description   :   Remove scanned services which are not part of NIT of homeTS
*
* Parameters    :   void
*
* Returns       :   void
******************************************************************************/
void ONSIM_DoNITPostProcessing(void);

/******************************************************************************
* Function Name :   ONSIM_GetSlotIndexFromChannelNumber
* Description   :   Get the slot index from the given chanel number
*
* Parameters    :   IN : pseudo_channel_num - Channel number
*
* Returns       :   USHORT - slot
******************************************************************************/
USHORT ONSIM_GetSlotIndexFromChannelNumber(_in_ USHORT pseudo_channel_num, _in_ BOOLEAN find_nearest_serv);

/******************************************************************************
* Function Name :   ONSIM_GetPseudoChannelNumberAtSlotIndex
* Description   :   Get the pseudo channel number for the give slot
*
* Parameters    :   IN : slot_num - Slot number
*
* Returns       :   USHORT - Pseudo channel number
******************************************************************************/
USHORT ONSIM_GetPseudoChannelNumberAtSlotIndex(_in_ USHORT slot_num);

/******************************************************************************
* Function Name :   ONSIM_GetListIndexOfSlot
* Description   :   Get the list index for the give slot
*
* Parameters    :   IN : slot_num - Slot number
*
* Returns       :   USHORT - List index
******************************************************************************/
USHORT ONSIM_GetListIndexOfSlot(_in_ USHORT slot_num);

/*********************************************************************/
/* Function			: ONSIM_HandleNewSearchTSFoundEx		 		 */
/*                                                                   */
/* Description      : Function can be used to add the new TS to ONS  */
/*					  list during scanning, will be called once		 */
/*					  EV_NETWORK_SEARCH_MODE_TS_FOUND_EX event		 */
/*                    received from core                             */
/*																	 */
/* Returns			: STATUS     OK      if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters       : _in_ PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info	 */
/*********************************************************************/
STATUS ONSIM_HandleNewSearchTSFoundEx(_in_ PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info,
    _in_ NETWORK_SEARCH_PARAM *search_param);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/******************************************************************************
* Function Name :   ONSIM_FindNearestChannelNumber
* Description   :   To get nearest match if input channel number not found in
*                  ons service list
*
*  Parameters       _in_ SERVICE_CHANNEL_NUM chan_num
*                   _out_ SERVICE_CHANNEL_NUM *ons_chan_num
*                   _out_ BOOLEAN *ch_found
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_FindNearestChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
            _out_ SERVICE_CHANNEL_NUM *ons_chan_num, _out_ BOOLEAN *ch_found);

/*********************************************************************/
/* Function: ONSIM_GetFilteredOtherNetworkStoredServiceList			 */
/*                                                                   */
/* Description          : Function to get the filtered stored ONS 	 */
/*						  List according to passed filter			 */
/*									 								 */
/*                                                                   */
/* Returns				: STATUS     OK   if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_ EPG_SERVICE_LIST_FILTER *serv_filter  */
/*					_out_ FILTERED_ONS_STORED_LIST			 */
/*										**filtered_ons_list          */
/*																	 */
/*********************************************************************/
STATUS ONSIM_GetFilteredOtherNetworkStoredServiceList(
                _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
                _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list);

/*********************************************************************/
/* Function: ONSIM_GetFilteredOtherNetworkSearchServiceList			 */
/*                                                                   */
/* Description          : Function to get the filtered search ONS	 */
/*						  List according to passed filter			 */
/*									 								 */
/*                                                                   */
/* Returns				: STATUS     OK   if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           :  _in_ EPG_SERVICE_LIST_FILTER *serv_filter */
/*						 _out_ FILTERED_ONS_SEARCH_LIST */
/*							**filtered_search_list					 */
/*********************************************************************/
STATUS ONSIM_GetFilteredOtherNetworkSearchServiceList(
                _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
                _out_ FILTERED_ONS_SEARCH_LIST **filtered_search_list);

/*********************************************************************/
/* Function: ONSIM_GetServiceLocatorAtIndex			 				 */
/*                                                                   */
/* Description          : Function Get Service Locator At given Index*/
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK  if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           :	_in_ USHORT slot						 */
/*							_out_ LOCATOR *service_locator			 */
/*							_in_ ULONG list_cat						 */
/*																	 */
/*********************************************************************/
STATUS
	ONSIM_GetServiceLocatorAtIndex(_in_ USHORT slot,
									_out_ LOCATOR *service_locator, _in_ ULONG list_cat);

/*********************************************************************/
/* Function: ONSIM_AddServiceAtIndex			 					 */
/*                                                                   */
/* Description          : Function Add Service At Index				 */
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK   if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           :	_in_ LOCATOR *loc						 */
/*							_in_ USHORT service_index				 */
/*					_in_ FILTERED_ONS_STORED_LIST *filterd_list*/
/*																	 */
/*********************************************************************/
STATUS ONSIM_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                _in_ FILTERED_ONS_STORED_LIST *filterd_list);

/*********************************************************************/
/* Function: ONSIM_RemoveServiceAtIndex			 					 */
/*                                                                   */
/* Description          : Function remove the service At given Index */
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK  if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _out_ EPG_SERVICE_INFO *serv_info			 */
/*				         _in_ USHORT service_index					 */
/*					_in_ FILTERED_ONS_STORED_LIST *filterd_list*/
/*																	 */
/*********************************************************************/
STATUS ONSIM_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info,
                _in_ USHORT service_index,
                _in_ FILTERED_ONS_STORED_LIST *filterd_list);

/*********************************************************************/
/* Function: ONSIM_RemoveServices                                    */
/*                                                                   */
/* Description: Function either to Remove All Service or only marked */
/*              services                                             */
/*                                                                   */
/* Returns: STATUS OK if successfull otherwise returns ERROR         */
/*                                                                   */
/* Parameters: _in_ FILTERED_ONS_STORED_LIST *filterd_list           */
/*             _in_ UBYTE remove_type                                */
/*             _out_ USHORT *num_removed_services                    */
/*                                                                   */
/*********************************************************************/
STATUS  ONSIM_RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services);

/*********************************************************************/
/* Function: ONSIM_MoveService										 */
/*                                                                   */
/* Description: TO swap the two services							 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_ONS_STORED_LIST *filterd_list	 */
/*				_in_ USHORT from_index								 */
/*				_in_ USHORT to_index								 */
/*********************************************************************/
STATUS ONSIM_MoveService(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
                _in_ USHORT from_index, _in_ USHORT to_index);

/*********************************************************************/
/* Function: ONSIM_SwapService										 */
/*                                                                   */
/* Description: TO swap the two services							 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_ONS_STORED_LIST *filterd_list	 */
/*				_in_ USHORT index1									 */
/*				_in_ USHORT index2									 */
/*********************************************************************/
STATUS ONSIM_SwapService(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
                _in_ USHORT index1, _in_ USHORT index2);

/*********************************************************************/
/* Function: ONSIM_InitialiseBlockedInfoInOnsChannelInfo			 */
/*                                                                   */
/* Description          : Function to Initialise Blocked Info		 */
/*						  In BAT List	 							 */
/*                                                                   */
/* Returns				:											 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ BOOLEAN flush						 */
/*				      	  TRUE: if block Service List			     */
/*						  Updates so it will reset favourite info	 */
/*						  in ONS_CHANNEL_INFO Table before re		 */
/*						  populate the Block Information.		     */
/*						  FALSE:On Other network commit call		 */
/*																	 */
/*																	 */
/*********************************************************************/
void ONSIM_InitialiseBlockedInfoInOnsChannelInfo(_in_ BOOLEAN flush);

/*********************************************************************/
/* Function: ONSIM_InitialiseFavouriteInfoInOnsChannelInfo			 */
/*                                                                   */
/* Description          : Function to Initialise Favourite Info		 */
/*						  In BAT List	 							 */
/*                                                                   */
/* Returns				:											 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ BOOLEAN flush						 */
/*				      	  TRUE: if Favourite Service List			 */
/*						  Updates so it will reset favourite info	 */
/*						  in ONS_CHANNEL_INFO Table before re		 */
/*						  populate the Favourite Information.		 */
/*						  FALSE:on Other network commit call		 */
/*																	 */
/*																	 */
/*********************************************************************/
void ONSIM_InitialiseFavouriteInfoInOnsChannelInfo(_in_ BOOLEAN flush);

/*********************************************************************/
/* Function: ONSIM_ResetUserInfo                                     */
/*                                                                   */
/* Description          : Function to reset User Info in ONS List    */
/*                                                                   */
/* Returns              :                                            */
/*                                                                   */
/*                                                                   */
/* Parameters           : _in_ reset_bit_mask                        */
/*                        USER_INFO_BLOCKED_RESET_MASK               */
/*                              to reset blocked info OR             */
/*                        USER_INFO_FAV_RESET_MASK                   */
/*                              to reset fav info OR                 */
/*                        USER_INFO_PROFILE_SERVICE_RESET_MASK       */
/*                              to reset profile service info        */
/*********************************************************************/
void ONSIM_ResetUserInfo(_in_ USHORT reset_bit_mask);

/*********************************************************************/
/* Function: ONSIM_UpdateUserInfo                                    */
/*                                                                   */
/* Description          : Function to update User Info in ONS List   */
/*                                                                   */
/* Returns              :                                            */
/*                                                                   */
/*                                                                   */
/* Parameters           : _in_ USHORT ons_slot_index                 */
/*                        _in_ USHORT user_mask                      */
/*********************************************************************/
void ONSIM_UpdateUserInfo(_in_ USHORT ons_slot_index, _in_ USHORT user_mask);

/*********************************************************************/
/* Function: ONSIM_ProcessService									 */
/*                                                                   */
/* Description: Function to process the Other Network service		 */
/*				Filtering for the List based on channel number       */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:  _in_ SERVICE_REF service_ref,			             */
/*				_in_ SERVICE_TYPE service_type		                 */
/*				_in_ SERVICE_CHANNEL_NUM pseudo_ch	                 */
/*				_in_ EPG_SERVICE_LIST_FILTER *filter				 */
/*              _in_ SERV_INFO *serv_info                            */
/*********************************************************************/
 BOOLEAN
    ONSIM_ProcessService( _in_ SERVICE_REF service_ref,
                          _in_ SERVICE_TYPE service_type,
    					  _in_ SERVICE_CHANNEL_NUM pseudo_ch,
    					  _in_ EPG_SERVICE_LIST_FILTER *filter,
                            _in_ SERV_INFO *serv_info);

/*********************************************************************/
/* Function: ONSIM_ProcessServiceBasedOnSlot                         */
/*                                                                   */
/* Description: Function to process the Other Network service		 */
/*				Filtering for the List based on service index        */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :   if success                               */
/*                      :                                            */
/* Parameters:      _in_ EPG_SERVICE_LIST_FILTER *filter             */
/*                  _in_ USHORT serv_index                           */
/*********************************************************************/
BOOLEAN
    ONSIM_ProcessServiceBasedOnSlot( _in_ EPG_SERVICE_LIST_FILTER *filter,
                            _in_ USHORT serv_index);

/*************************************************************************/
/* Function: ONSIM_CommitSearchedList                                    */
/*                                                                       */
/* Description: Saves updated Other Network Services list to the         */
/*    persistent store. It expects all the scaned services as input.     */
/*    Based on the second parameter it will decide what operation to     */
/*    perform before commit.                                             */
/* Operation - COMMIT_OPER_MARK_DELETED: will mark not found service as  */
/*    deleted in the stored service list.                                */
/* Operation - COMMIT_OPER_REMOVE_DUPLICATE: will check whether service  */
/*    is already stored. If already stored, it will not be added again.  */
/*                                                                       */
/* Returns:                                                              */
/*   STATUS     OK      :   if success                                   */
/*                                                                       */
/* Parameters: _in_ Operation Mask COMMIT_OPER_MARK_DELETED              */
/*                                 COMMIT_OPER_REMOVE_DUPLICATE          */
/*************************************************************************/
STATUS ONSIM_CommitSearchedList(_in_ ULONG oper_mask);

/******************************************************************************
* Function Name : ONSIM_GetNewFilteredOtherNetworkServiceList
* Description   : Function to get the free available static network list
*
* Parameters    : OUT FILTERED_ONS_STORED_LIST filtered_ons_list :
*                       pointer to the filtered list
*
* Returns       : STATUS
******************************************************************************/
STATUS   ONSIM_GetNewFilteredOtherNetworkServiceList(_out_  FILTERED_ONS_STORED_LIST **filtered_ons_list);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/*********************************************************************/
/* Function: ONSIM_GetEPGServiceInfoAtIndex			 				 */
/*                                                                   */
/* Description          : Function Get EPGService Info At given Index*/
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK  if success full otherwise	 */
/*						  returns ERROR								 */
/*																	 */
/* Parameters           :	_in_ USHORT serv_index			         */
/*							_out_ EPG_SERVICE_INFO *serv_info		 */
/*							_in_ ULONG list_cat						 */
/*********************************************************************/
STATUS ONSIM_GetEPGServiceInfoAtIndex(_in_ USHORT serv_index,
                _out_ EPG_SERVICE_INFO *serv_info, _in_ ULONG list_cat);

/******************************************************************************
* Function Name : ONSIM_IsHiddenChannel
* Description   : Function to check whether given pseudo channel number
*                 is hidden
*
* Parameters    : IN SERVICE_CHANNEL_NUM pseudo channel number
*
* Returns       : BOOLEAN : is channel hidden
******************************************************************************/
BOOLEAN  ONSIM_IsHiddenChannel(_in_ SERVICE_CHANNEL_NUM pseudo_ch_number);


/*************************************************************************/
/* Function: ONSIM_CheckIfServiceLocatorIsInTable						 */
/*                                                                   	 */
/* Description          : Function to  check whether this service is in  */
/*						  table or not and to get the Index of that      */
/*						  service.	 									 */
/*                                                                 		 */
/* Returns				:STATUS											 */
/*						  												 */
/*																		 */
/* Parameters           : __in_ LOCATOR* locator						 */
/*					_out_ BOOLEAN *serv_found							 */
/*					_out_ USHORT *serv_index							 */
/*																		 */
/*																		 */
/*************************************************************************/
STATUS ONSIM_CheckIfServiceLocatorIsInTable(_in_ LOCATOR* locator,
    _out_ BOOLEAN *serv_found, _out_ USHORT *serv_index);

/*************************************************************************/
/* Function: ONSIM_IsServiceAvailable                                    */
/*                                                                       */
/* Description: To check whether service is available in the stored list */
/*                                                                       */
/* Returns: BOOLEAN - TRUE if available else FALSE                       */
/*                                                                       */
/* Parameters: _in_ USHORT slot number                                   */
/*************************************************************************/
BOOLEAN ONSIM_IsServiceAvailable(_in_ USHORT slot);

/****************************************************************************/
/* Function: ONSIM_UpdateOtherNetworkServiceChannelNumberWithBouquetChannel */
/*                                                                          */
/* Description: Updates the logical chennal number as per BAT table.        */
/*                                                                          */
/* Parameters: IN : locator - Service Locator                               */
/*             IN : pseudo_channel_number - Logical Chennal Number          */
/*                                                                          */
/* Returns: OK, if the inputs are valid, ERROR otherwise.                   */
/****************************************************************************/
STATUS ONSIM_UpdateOtherNetworkServiceChannelNumberWithBouquetChannel(_in_ LOCATOR *loc,
    _in_ SERVICE_CHANNEL_NUM pseudo_channel_number);

/*********************************************************************/
/* Function     : ONSIM_ReOrderScannedServicesAccordingToNIT         */
/*                                                                   */
/* Description  : Function to Sort the Scanned services according    */
/*                 to pseudo channel number.                         */
/*                                                                   */
/* Returns      : void                                               */
/*                                                                   */
/* Parameters   : void                                               */
/*                                                                   */
/*********************************************************************/
void ONSIM_ReOrderScannedServicesAccordingToNIT(void);

/*********************************************************************/
/* Function		: ONSIM_ReOrderOtherNetworkServicesAccordingToBAT	 */
/*                                                                   */
/* Description  : Function to Initialise the ONS service's			 */
/*				  pseudo channel number.							 */
/*																	 */
/* Returns		: OK, if the inputs are valid, ERROR 				 */
/*				  otherwise.										 */
/*																	 */
/* Parameters   : void												 */
/*																	 */
/*********************************************************************/
STATUS ONSIM_ReOrderOtherNetworkServicesAccordingToBAT(void);


/*********************************************************************/
/* Function		: ONSIM_GetFirstBroadcasterNetworkService			 */
/*                                                                   */
/* Description  : Function which will provide the first				 */
/*						  broadcaster network service				 */
/*																	 */
/* Returns		: OK, if the inputs are valid, ERROR 				 */
/*				  otherwise.										 */
/*																	 */
/* Parameters   : void												 */
/*																	 */
/*********************************************************************/
STATUS ONSIM_GetFirstBroadcasterNetworkService(_out_ LOCATOR *serv_loc,
                _in_ SERVICE_TYPE svc_type);

/*********************************************************************/
/* Function     : ONSIM_IsPCNBelongsToOtherNetworkServices           */
/*                                                                   */
/* Description  : Function to check a perticular PCN is belongs to   */
/*                other network service or not.                      */
/*                                                                   */
/* Returns      : TRUE, if the PCN belongs to ONS, FALSE             */
/*                otherwise.                                         */
/*                                                                   */
/* Parameters   : _in_ SERVICE_CHANNEL_NUM pcn                       */
/*                                                                   */
/*********************************************************************/
BOOLEAN ONSIM_IsPCNBelongsToOtherNetworkServices(_in_ SERVICE_CHANNEL_NUM pcn);

/******************************************************************************
* Function Name :   ONSIM_Init
* Description   :   Initialize the other network service module
*
* Parameters    :   None
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_Init(void);

/******************************************************************************
* Function Name :   ONSIM_IsOtherNetworkServicesSupported
* Description   :   This function return true if the BAT services are included
*                   in stored other network services or third party services
*                   are enabled .Otherwise returns false
*
* Parameters    :   None
*
* Returns       :   BOOLEAN
******************************************************************************/
BOOLEAN
    ONSIM_IsOtherNetworkServicesSupported(void);

/******************************************************************************
* Function Name :   ONSIM_GetOtherNetworkServiceLastStorageTime
* Description   :   Get the time at which the other nw info has been scanned
*                   and stored to persistent store (used only if storage if FFS)
*
* Parameters    :   OUT: time_in_sec - Time in seconds
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_GetOtherNetworkServiceLastStorageTime(_out_ ULONG *time_in_sec);

/******************************************************************************
* Function Name :   ONSIM_HandleSearchStop
* Description   :   Handles search stop notification while scanning
*
* Parameters    :   IN : search_param - Network Search Parameters
*                   IN : is_user_stopped - Specifies whether the search is
*                        completed or aborted by user
*
* Returns       :   STATUS - if not OK, Error in writing the cache
******************************************************************************/
STATUS ONSIM_HandleSearchStop(_in_ NETWORK_SEARCH_PARAM *search_param,
    _in_ BOOLEAN is_user_stopped);

/******************************************************************************
* Function Name :   ONSIM_GetScannedServiceContainer
* Description   :   Get the scanned service info container
*
* Parameters    :   None
*
* Returns       :   SCAN_INFO* - scanned service & delivery info container
******************************************************************************/
SCAN_INFO* ONSIM_GetScannedServiceContainer(void);

/******************************************************************************
* Function Name :   ONSIM_NewBatReceived
* Description   :   Process New BAT table update in ONSIM module (check if
*                   duplicate service present only for terrestrial)
*
* Parameters    :   None
*
* Returns       :   STATUS - if not OK, Error in processing BAT
******************************************************************************/
STATUS ONSIM_NewBatReceived(void);

#ifdef FEATURE_TERRESTRIAL_MFN_SUPPORT
/******************************************************************************
* Function Name :   ONSIM_IsNitVerChangedForMFN
* Description   :   Check if NIT table version changed after last MFN scan
*
* Parameters    :   None
*
* Returns       :   BOOLEAN - TRUE if change in version
******************************************************************************/
BOOLEAN ONSIM_IsNitVerChangedForMFN(void);

/******************************************************************************
* Function Name :   ONSIM_HandleMFNAlternateFreqLocked
* Description   :   Handle MFN Alternate Frequency Locked notification
*
* Parameters    :   IN : event   - Event recieved from the core
*                   IN : payload - Payload of the event
*
* Returns       :   Void
******************************************************************************/
void ONSIM_HandleMFNAlternateFreqLocked(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
* Function Name :   ONSIM_GetNITActualDeliveryCount
* Description   :   This function will return the no of deliveries of type
*                   "delivery_tag" present in the NIT
*
* Parameters    :   IN  : delivery_tag
*                   OUT : no_of_ter_deliveries_in_nit  No of deliveries
* Returns       :   void
******************************************************************************/
    void ONSIM_GetNITActualDeliveryCount(_in_ UBYTE delivery_tag,
        _in_out_ NETWORK_SEARCH_PARAM *network_search_param);
#endif /* FEATURE_TERRESTRIAL_MFN_SUPPORT */
/******************************************************************************
* Function Name : ONSIM_GetDeliveryList
* Description   : Get the list of delivery descriptor in FFS.
*
* Parameters    : IN: UBYTE delivery_tag delivery_type for which delivery
*                   descriptor required
*                 INOUT_: USHORT * - Maximum number of required TS/copied TS
*                 OUT: DELIVERY_DESC*
*
* Returns       :   STATUS
******************************************************************************/
STATUS ONSIM_GetDeliveryList(_in_ UBYTE delivery_tag, _in_out_ USHORT *max_num,
    _out_ DELIVERY_DESC *delivery_desc);

/******************************************************************************
* Function Name : ONSIM_PostManualTuneHandler
* Description   : Performs Post ManualTune Operation.
*                 For Example: NIT-O Registration
*                              Enable SI to acquire EIT
* Parameters    : IN ULONG event: Event this handler called for
*                 IN void *payload: Payload of the event.
*
* Returns       : STATUS
******************************************************************************/
STATUS ONSIM_PostManualTuneHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
* Function Name : ONSIM_IsHomeSatelliteNetwork
* Description   : Checks if the given network id belogs to home network or not
*
* Parameters    : IN USHORT network_id: Network Id
*
* Returns       : BOOLEAN - TRUE if belongs to home network else FALSE
******************************************************************************/
BOOLEAN ONSIM_IsHomeSatelliteNetwork(_in_ USHORT network_id);

#ifdef FEATURE_TERRESTRIAL_SUPPORT
/******************************************************************************
* Function Name : ONSIM_BuildTerrestrialDeliveryList
* Description   : Builds the terrestrial delivery descriptor list (usd for step scan), from the
*					terrestrial network information passed
*
* Parameters    : IN TERRESTRIAL_NETWORK_INFO *ter_nw_info, containing the range of frequences to be scanned
*                 IN UBYTE tag_to_scan - Whether it is terrestrial scan or terrestrial 2 scan
*				 OUT NETWORK_SEARCH_PARAM *search_param, the list of delivery descriptors will be filled
*
* Returns       : STAUS- OK on succes, ERROR on failure
******************************************************************************/
STATUS ONSIM_BuildTerrestrialDeliveryList(_in_ TERRESTRIAL_NETWORK_INFO* ter_nw_info,
                                            _out_ NETWORK_SEARCH_PARAM *search_param,
                                            _in_ UBYTE tag_to_scan);

/******************************************************************************
* Function Name : ONSIM_BuildIsdbTerrestrialDeliveryList
* Description   : Builds the terrestrial delivery descriptor list (usd for step scan), from the
*                 terrestrial network information passed
*
* Parameters    : IN ISDB_TERRESTRIAL_NETWORK_INFO *isdb_ter_nw_info, containing the range of frequences to be scanned
*                 OUT NETWORK_SEARCH_PARAM *search_param, the list of delivery descriptors will be filled
*
* Returns       : STAUS- OK on succes, ERROR on failure
******************************************************************************/
STATUS ONSIM_BuildIsdbTerrestrialDeliveryList(_in_ ISDB_TERRESTRIAL_NETWORK_INFO* isdb_ter_nw_info,
                                            _out_ NETWORK_SEARCH_PARAM *search_param);
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/******************************************************************************
* Function Name : ONSIM_CopyServices
* Description   : Copy either all services or marked services only to stored list
*
* Parameters    : _in_ FILTERED_ONS_STORED_LIST *filterd_list, containing the cache index
*                 _in_ USHORT oper_mask, operation mask like COPY_ALL, COPY_MARKED_ONLY, etc
*
* Returns       : USHORT num_copied_services
******************************************************************************/
USHORT ONSIM_CopyServices(_in_ FILTERED_ONS_SEARCH_LIST *filterd_ons_search_list,
    _in_ USHORT oper_mask);
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/******************************************************************************
* Function Name : ONSIM_GetMaxStoredONSByDeliveryType
* Description : Method returns a number which indicates that how many services of input
*                    delivery type can be stored.
*
* Parameters    : _in_ ULONG del_type
*
* Returns       : USHORT max_stored_ons
******************************************************************************/
USHORT ONSIM_GetMaxStoredONSByDeliveryType(_in_ ULONG del_type);

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
/******************************************************************************
* Function Name : ONSIM_BuildATSCTerrestrialDeliveryList
* Description : Method to construct the ATSC delivery list with the given
*               network information..
*
* Parameters    : _in_ ATSC_TERRESTRIAL_NETWORK_INFO* atsc_ter_nw_info
*                 _in_ NETWORK_SEARCH_PARAM *search_param
*
* Returns       : STATUS
******************************************************************************/
STATUS ONSIM_BuildATSCTerrestrialDeliveryList(_in_ ATSC_TERRESTRIAL_NETWORK_INFO* atsc_ter_nw_info,
                                            _out_ NETWORK_SEARCH_PARAM *search_param);
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

/******************************************************************************
* Function Name : ENGAPIOnSimGetOtherNetworkServiceInfo
* Description   : gets the other network service info for given locator
*
* Parameters    : IN USHORT channel_num
*                 OUT ONS_SERVICE_INFO *ons_info
*
* Returns       : STATUS OK on succes, ERROR on failure
******************************************************************************/
STATUS ENGAPIOnSimGetOtherNetworkServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ ONS_SERVICE_INFO *ons_info);

#ifndef ENABLE_EMD_SUPPORT
/******************************************************************************
* Function Name : ONSIM_CreateFilteredList
* Description   : Creates filtered service list from sdbm component
*
* Parameters    : IN SDBM_FILTERED_LIST *filtered_list, containing the list of
*                   cache indexs
*                 IN EPG_SERVICE_LIST_FILTER filter, filter params
*                 OUT LIST_SORT_CRITERIA sort_criteria, sorting options
*
* Returns       : STATUS OK on succes, ERROR on failure
******************************************************************************/
STATUS ONSIM_CreateFilteredList(SDBM_FILTERED_LIST *filtered_list,
    EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA * sort_criteria);
#endif

/******************************************************************************
* Function Name :   ONSIM_GetServiceInfo
* Description   :   Get Service Info for the given locator
*
* Parameters    :   IN : loc - Locator
*                   IN : ons_info - ONS Service info to fill the details
*
* Returns       :   STATUS - if not OK, Error fetching the service info
******************************************************************************/
STATUS ONSIM_GetServiceInfo(_in_ LOCATOR *loc, _out_ ONS_SERVICE_INFO *ons_info);

/******************************************************************************
* Function Name : ONSIM_GetStoredServiceNameBySlot
* Description   : Retrieves the stored service name from ONS DB cache in SDBM
*
* Parameters    : IN USHORT slot_index
*                 OUT UBYTE *service_name, buffer to copy service name
*                 IN_OUT  USHORT *size, buffer size as input and number bytes
*                   copied into buffer as output
*
* Returns       : STATUS OK on succes, ERROR on failure
******************************************************************************/
STATUS ONSIM_GetStoredServiceNameBySlot(_in_ USHORT slot_index,
    _out_ UBYTE *service_name, _in_out_  USHORT *size);

/******************************************************************************
* Function Name : ONSIM_GetServiceWithChannelNumber
* Description   : Gets the service info for given channel number
*
* Parameters    : _in_ USHORT channel_num
*                 _out_ ONS_SERVICE_INFO *ons_info
*                 _in_ BOOLEAN find_nearest_serv
*
* Returns       : STATUS OK on succes, ERROR on failure
******************************************************************************/
STATUS ONSIM_GetServiceWithChannelNumber(_in_ USHORT channel_num,
    _out_ ONS_SERVICE_INFO *ons_info, _in_ BOOLEAN find_nearest_serv);

/******************************************************************************
* Function Name : ONSIM_GetNumberOfStoredServices
* Description   : Gets the number of stored services
*
* Parameters    :
*
* Returns       : USHORT number of services
******************************************************************************/
USHORT ONSIM_GetNumberOfStoredServices(void);


/******************************************************************************
* Function Name :   ONSIM_IsOtherNetworkServiceStored
* Description   :   Checks whether the give service locator is stored already
*                   if stored gives the slot number of the service
*
* Parameters    :   IN : locator - Service Locator
*                   OUT: slot - Slot at which the give service is stored
*
* Returns       :   BOOLEAN - TRUE if already stored
******************************************************************************/
BOOLEAN ONSIM_IsOtherNetworkServiceStored(_in_ LOCATOR* locator,
    _out_ USHORT *slot);
#endif /* _ONSIM_H_ */


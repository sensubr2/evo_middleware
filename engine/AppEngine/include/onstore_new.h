/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Other Network Service Module                        *
*  File Name           :  ONSTORE_new.h                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Other Network Service        *
*                      :  Service cache maintanence and persistent storage    *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _ONSTORE_NEW_H_
#define _ONSTORE_NEW_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*************************************Enums************************************/

/*************************************Structures*******************************/

/***************External API declarations**************************************/

/*******************************************************************************
* Function Name :   ONSTORE_InitGlobals
* Description   :   Initialises the Other Network Stored filtered list Global
*                   variable
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void ONSTORE_InitGlobals(void);

/*******************************************************************************
* Function Name :   ONSTORE_RunFlashMapper
* Description   :   Routes to SDBM component to run flash mapper
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void ONSTORE_RunFlashMapper(void);

/*******************************************************************************
* Function Name :   ONSTORE_GetNewFilteredOtherNetworkServiceList
* Description   :   returns the filtered stored ons free service list cache pointer
*
* Parameters    :   OUT : **filtered_ons_list - pointer to hold service list base
*
* Returns       :   STATUS - OK if success, else ERROR
*******************************************************************************/
STATUS ONSTORE_GetNewFilteredOtherNetworkServiceList(
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list);

/*******************************************************************************
* Function Name :   ONSTORE_GetFilteredOtherNetworkStoredServiceList
* Description   :   returns the filtered stored ons service list cache pointer
*                   by populating the cache index list for the given filter
*
* Parameters    :   IN : serv_filter - filter params for populating list
*                   OUT : **filtered_ons_list - pointer to hold service list base
*
* Returns       :   STATUS - OK if success, else ERROR
*******************************************************************************/
STATUS ONSTORE_GetFilteredOtherNetworkStoredServiceList(
    _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list);

/*******************************************************************************
* Function Name :   ONSTORE_RemoveServices
* Description   :   invalidating the service info in SDBM ONS DB cache
*
* Parameters    :   IN : filterd_list - the services from which filtered list
*                       needs to be removed
*                   IN : remove_type - could be the values of enum REMOVE_TYPE
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services);

/*******************************************************************************
* Function Name :   ONSTORE_ResetOtherNetworkServices
* Description   :   resets the SDBM ONS DB cache
*
* Parameters    :   void
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_ResetOtherNetworkServices(void);

/*******************************************************************************
* Function Name :   ONSTORE_RemoveServiceByFilter
* Description   :   removes service from filtered list and updates in the
*                   SDBM ONS DB cache
*
* Parameters    :   IN : svc_index - service index from from filtered list
*                   IN : svc_filter - epg filter to findout the filtered list
*
* Returns       :   STATUS - OK if success, else ERROR
*******************************************************************************/
STATUS ONSTORE_RemoveServiceByFilter( _in_ USHORT svc_index,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter);

/*******************************************************************************
* Function Name :   ONSTORE_MoveServiceByFilter
* Description   :   moves a service from one slot to slot in the
*                   SDBM ONS DB cache
*
* Parameters    :   IN : epg_filter - epg filter to findout the filtered list
*                   IN : svc_index - service index from from filtered list
*                   IN : to_index - index to where service needs to be moved
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_MoveServiceByFilter(_in_ EPG_SERVICE_LIST_FILTER *epg_filter,
    _in_ USHORT svc_index, _in_ USHORT to_index);

/*******************************************************************************
* Function Name :   ONSTORE_MoveServiceByIndex
* Description   :   moves a service from one slot to slot in the
*                   SDBM ONS DB cache
*
* Parameters    :   IN : filter_list_index
*                   IN : svc_index - service index from from filtered list
*                   IN : to_index - index to where service needs to be moved
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_MoveServiceByIndex(_in_ UBYTE filter_list_index,
    _in_ USHORT svc_index, _in_ USHORT to_index);

/*******************************************************************************
* Function Name :   ONSTORE_SwapServicesByFilter
* Description   :   swaps two services in the SDBM ONS DB cache
*
* Parameters    :   IN : epg_filter - epg filter to findout the filtered list
*                   IN : index1 - service index from from filtered list
*                   IN : index2 - service index from from filtered list
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_SwapServicesByFilter(_in_ EPG_SERVICE_LIST_FILTER *epg_filter,
    _in_ USHORT index1, _in_ USHORT index2);

/*******************************************************************************
* Function Name :   ONSTORE_SwapServicesInFilterList
* Description   :   swaps two services in the SDBM ONS DB cache
*
* Parameters    :   IN : filter_list_index
*                   IN : svc1_index - service index from from filtered list
*                   IN : svc2_index - service index from from filtered list
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_SwapServicesInFilterList(_in_ USHORT svc1_index,
    _in_ USHORT svc2_index, _in_ UBYTE filter_list_index);

/*******************************************************************************
* Function Name :   ONSTORE_FindServiceInList
* Description   :   Finds whether service in the stored filtered list
*
* Parameters    :   IN : * locator - reference to the service locator
*                   IN : svc1_index - service index from from filtered list
*                   IN : svc2_index - service index from from filtered list
*
* Returns       :   STATUS - TRUE if available, else FALSE
*******************************************************************************/
BOOLEAN ONSTORE_FindServiceInList(_in_ LOCATOR* locator,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter, _out_ USHORT* list_index);

/*******************************************************************************
* Function Name :   ONSTORE_RemoveAllServices
* Description   :   Removes all the services from filtered list and updates the
*                   same in SDBM ONS DB cache
*
* Parameters    :   IN : epg_filter -epg filter to findout the filtered list
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_RemoveAllServices(_in_ EPG_SERVICE_LIST_FILTER *epg_filter);

/*******************************************************************************
* Function Name :   ONSTORE_CommitDB
* Description   :   Updating the ONS cache to persistent store
*
* Parameters    :   void
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_CommitDB(void);

void ONSTORE_RefreshAllFilterLists(void);

/*******************************************************************************
* Function Name :   ONSTORE_RemoveServiceAtIndex
* Description   :   Removes the service from filtered list and ONS DB cache
*
* Parameters    :   IN : service_index - index of service from filtered list
*                   IN : filterd_list
*                   IN : serv_info
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_RemoveServiceAtIndex(_in_ USHORT service_index,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list, _out_ EPG_SERVICE_INFO *serv_info);

/*******************************************************************************
* Function Name :   ONSTORE_AddServiceAtIndex
* Description   :   Adds service in ONS DB cache
*
* Parameters    :   IN : loc
*                   IN : service_index
*                   IN : filterd_list
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list, _out_ ONS_SERVICE_INFO *epg_svc_info);

/*******************************************************************************
* Function Name :   ONSTORE_AddServiceAtFilteredList
* Description   :   Updating the ONS cache to persistent store
*
* Parameters    :   IN :
*
* Returns       :   STATUS - OK if success,SDBM_STATUS_BUSY if DB in unaccessible
*                   state else ERROR
*******************************************************************************/
STATUS ONSTORE_AddServiceAtFilteredList(_in_ LOCATOR* loc, _in_ USHORT svc_index,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter, _out_ ONS_SERVICE_INFO *epg_svc_info);

STATUS ONSTORE_GetSlotFromFilterList(_in_ USHORT filt_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *svc_filter, _out_ USHORT *serv_index);

STATUS ONSTORE_CreateStoredServiceList(_in_ EPG_SERVICE_LIST_FILTER* svc_filter,
    _out_ ULONG* list_size);

STATUS ONSTORE_DestroyStoredServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ USHORT user_list_type);

BOOLEAN ONSTORE_IsValidServiceRef(_in_ SERVICE_REF* serv_ref);

#endif /* _ONSTORE_NEW_H_*/


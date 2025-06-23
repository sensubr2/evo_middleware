/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_batdb.h
 *  \brief BAT Database module.
 *
 *  \author Franklin Suvi J
 *  \see dvbsim.h servicequery.h
 *
 *  $$Author: Franklin Suvi J $
 */

#ifndef _SDBMBATDB_H_
#define _SDBMBATDB_H_

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Initialises the global variables */
void SDBMBATDB_InitGlobals (void);

/*! \brief Creates the filtered BAT list.
 *  Memory to store the filtered list SHOULD be allocated by the caller and the
 *  pointer to be passed to this function.
 *  \param[in,out] filtered_list Pointer to store the filtered list.
 *  \param[in] filter Pointer which holds the filtering information.
 *  \param[in] criteria pointer which holds sorting information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_CreateFilteredList (SDBM_FILTERED_LIST *filtered_list,
        EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *criteria);

/*! \brief Fills the service_info for the index suppplied.
 *  \param[out] serv_info Pointer to store the service information.
 *  \param[in] index Index to the list.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetEPGServiceInfoByIndex (EPG_SERVICE_INFO *serv_info,
        USHORT serv_index);

/*! \brief Initialises the blocked info in BAT database.
 *  \param[in] flush To flush or not to flush.
 *  \return void
 */
void SDBMBATDB_InitialiseBlockedInfoInDb (BOOLEAN flush);

/*! \brief Initialises the favourite info in BAT database.
 *  \param[in] flush To flush or not to flush.
 *  \return void
 */
void SDBMBATDB_InitialiseFavouriteInfoInDb (BOOLEAN flush);

#ifdef FEATURE_SKIPPED_SERVICE
/*! \brief Initialises the skipped service info in BAT database.
 *  \param[in] flush To flush or not to flush.
 *  \return void
 */
void SDBMBATDB_InitialiseSkippedInfoInDb (BOOLEAN flush);
#endif /* FEATURE_SKIPPED_SERVICE */

/*! \brief Resets the User Info in the bat Database.
 *  \param[in] reset_bit_mask Reset Bit Mask.
 *  \return void
 */
void SDBMBATDB_ResetUserInfo (ULONG reset_bit_mask);

/*! \brief Updates the User Info in the bat Database.
 *  \param[in] user_mask Bit Mask to be updated.
 *  \param[in] db_index Index to the database.
 *  \return void
 */
void SDBMBATDB_UpdateUserInfo (USHORT user_mask, USHORT bat_index);

/*! \brief Returns the nearest channel number.
 *  \param[in] chan_num Pseudo Channel Number.
 *  \param[out] bat_chan_num Nearest Pseudo Channel Number.
 *  \param[in,out] ch_found Pointer to store the result.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_FindNearestChannelNumber (
    SERVICE_CHANNEL_NUM chan_num,
    SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found);

/*! \brief Returns the Service Status by index.
 *  \param[in] serv_index Index to the list.
 *  \retval Service status at the specified index.
 */
UBYTE SDBMBATDB_GetServiceStatusByIndex (USHORT serv_index);

/*! \brief Provides the maximum number of services in the list.
 *  \return Number of services in the specified list at present.
 */
USHORT SDBMBATDB_GetNumOfServices (void);

STATUS SDBMBATDB_PopulateServiceDeliveryDescriptorTag( void );

/*! \brief Populates the service locator by index from the specified list type.
 *  Memory to store the service locator SHOULD be allocated by the caller and
 *  the pointer to be passed to this function.
 *  \param[out] service_locator Pointer to store the service locator.
 *  \param[in] index Offset within the list whose service locator to be retrieved.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetServiceLocatorByIndex (LOCATOR *service_locator, USHORT slot);

/*! \brief Searches for the specified pseudo channel number in the list and
 *  returns the index to the list.
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \param[out] ch_found Pointer to a boolean variable to store the search result.
 *  \param[out] bat_index Pointer to a variable to store the index.
 *  \param[in] find_nearest_serv Search criteria.
 *  \retval TRUE If found.
 *  \retval FALSE If not found.
 */
STATUS SDBMBATDB_CheckIfPseudoChIsInDb (USHORT pseudo_ch,
                                        BOOLEAN *ch_found,
                                        USHORT *bat_index,
                                        BOOLEAN find_nearest_serv);

/*! \brief Fills the service_info for the index suppplied.
 *  \param[out] serv_info Pointer to store the service information.
 *  \param[in] srv_index Index to the list.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetDvbServiceInfoByIndex (DVB_SERVICE_INFO *serv_info,
                                           USHORT srv_index);

/*! \brief Fills the Extended service_info for the serv_loc provided.
 *  \param[out] service_info Pointer to store the extended service information.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetDVBServiceExtendedInfoByLocator (
        EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc);

/*! \brief Turns off the acquisition of EIT Schedule info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_DisableAllEITScheduleInfo (void);

/*! \brief Turns on the acquisition of EIT Schedule info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_EnableAllEITScheduleInfo (void);

/*! \brief Turns off the acquisition of EIT Schedule info.
 *  \param[in] delivery_tag Specifies the delivery type information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_DisableEITScheduleInfo (UBYTE delivery_tag);

#ifdef FEATURE_HYBRID_SERVICE_LIST

/*! \brief Function returns the start index and end_index of service database
 *  \param[in/out] start_index
 *  \param[in/out] end_index
 *  \retval OK on success
 *  \retval ERROR on failure
 */
STATUS SDBMBATDB_GetStartAndEndIndex(USHORT *start_index, USHORT *end_index);

#endif /* FEATURE_HYBRID_SERVICE_LIST */

/*! \brief Searches for the specified pseudo channel number in the list.
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \retval TRUE If found.
 *  \retval FALSE If not found.
 */
BOOLEAN SDBMBATDB_IsServiceAvailable (USHORT pseudo_ch);

/*! \brief Fills the serv_loc of the first broadcaster service of the supplied
 *  service type from the list mentioned.
 *  \param[out] serv_loc Pointer to store the service locator information.
 *  \param[in] svc_type service type.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetFirstBroadcasterNetworkService (LOCATOR *serv_loc,
        SERVICE_TYPE svc_type);

/*! \brief Finds if the passed service reference belongs to BAT database.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \param[out] ch_found Pointer to store the the service found information.
 *  \param[out] srv_index Pointer to store the service index.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_IsServiceRefIsInDb (LOCATOR *serv_loc, BOOLEAN *ch_found,
        USHORT *srv_index);

/*! \brief This function checks whether the given service-ref is presented
 *   in the ServiceDB.
 *  \param[in]  service_loc Pointer to the service locator.
 *  \param[out] ch_found Pointer to a boolean variable to store the search result.
 *  \param[out] srv_index Pointer to a variable to store the index.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_CreateLocatorList (SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *locator_list,
        DVB_SERVICE_FILTER *filter);

/*! \brief Fills the service_info of the service by channel number.
 *  \param[out] service_locator Pointer to store the service locator information.
 *  \param[in] chan_num Channel Number
 *  \param[in] find_nearest_serv Whether or not to look for nearest service.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetDvbServiceInfoByByActualChannelNumber (
    DVB_SERVICE_INFO *service_info, SERVICE_CHANNEL_NUM chan_num,
    BOOLEAN find_nearest_serv);

/*! \brief Clears the BAT service list.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ClearServices (void);

/*! \brief Process EIT Ref Table arrival.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessEitRef (LOCATOR *serv_loc);

/*! \brief Process EIT Sch Table arrival.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \param[in] num_sch_days Schedule info for the number of days.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessEitSch (LOCATOR *serv_loc, EIT_SCHED_DAYS num_sch_days);

/*! \brief Fills the service_info for the serv_loc provided.
 *  \param[out] service_info Pointer to store the service information.
 *  \param[in] serv_loc Pointer to the service locator.
 *..\param[out] is_sdt_info_available Flag to know whether SDT info is available or not.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetDvbServiceInfoByLocator (DVB_SERVICE_INFO *serv_info,
        LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available);


/*! \brief Fills the Extended service_info for the serv_loc provided.
 *  \param[out] service_info Pointer to store the extended service information.
 *  \param[in] serv_loc Pointer to the service locator.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetDVBServiceExtendedInfoByLocator (
    EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc);

/*! \brief Searches for the specified pseudo channel number in the list.
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \retval TRUE If found.
 *  \retval FALSE If not found.
 */
BOOLEAN SDBMBATDB_IsServiceAvailable (USHORT pseudo_ch);

/*! \brief Gets the NIT authorization status
 *  \param[out] nit_status Pointer to store the nit authorization status.
 *  \return void
 */
void SDBMBATDB_GetNITAuthorizationStatus (UNAUTHORIZE_NIT_TABLE_STATUS* nit_status);

/*! \brief Process NIT Sign Failed event.
 *  \param[in] payload Pointer.
 *  \param[out] app_nit_payload Pointer to store the NIT payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessNITSignFailed (void *payload,
                                       PL_APP_NEW_NIT_SUB_TABLE *app_nit_payload,
                                       BOOLEAN *notify);

/*! \brief Process BAT arrival event.
 *  \param[in] payload Pointer.
 *  \param[out] app_bat_payload Pointer to store the BAT payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessNewBAT (void* payload,
                                PL_APP_NEW_BAT_SUB_TABLE *app_bat_payload,
                                BOOLEAN *notify);

/*! \brief Process NIT arrival event.
 *  \param[in] payload Pointer.
 *  \param[out] app_nit_payload Pointer to store the NIT payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessNewNIT (void *payload,
                                PL_APP_NEW_NIT_SUB_TABLE *app_nit_payload,
                                BOOLEAN *notify);

/*! \brief Process SDT arrival event.
 *  \param[in] payload Pointer.
 *  \param[out] app_sdt_payload Pointer to store the SDT payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */

STATUS SDBMBATDB_ProcessNewSDT (void* payload,
                                PL_APP_NEW_SDT_SUB_TABLE *app_sdt_payload,
                                BOOLEAN *notify);

/*! \brief Process EIT REF arrival event.
 *  \param[in] payload Pointer.
 *  \param[out] app_eitref_payload Pointer to store the EIT REF payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessNewEITREF (void* payload,
                                   PL_APP_NEW_EIT_REF_SUB_TABLE *app_eitref_payload,
                                   BOOLEAN *notify);

/*! \brief Process EIT SCH arrival event.
 *  \param[in] payload Pointer.
 *  \param[out] app_eitsch_payload Pointer to store the EIT SCH payload.
 *  \param[out] notify Pointer to store the notification information.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_ProcessNewEITSCH (void* payload,
                                   PL_APP_NEW_EIT_SCH_SUB_TABLE *app_eitsch_payload,
                                   BOOLEAN *notify);

/*! \brief This function should be called by Appengine when it is ready to update
 *  the underlying database.
 *  This is required to switch to the updated copy in the case of shadow memory
 *  concept.
 *  \param[in] handle of the client
 *  \param[in] table_id Contains table ID.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_SyncSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id,
    BOOLEAN is_sync_required);

#ifdef FEATURE_EPG_COLOURING

/*! \brief Updates the Service enabled data for the epg colouring.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_UpdateServiceEnabledData(void);

/*! \brief Retrieves the Service Info Extension for the service id.
 *  \param[out] service_info_extn Service Info Extension.
 *  \param[in] service_id Service Id.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS SDBMBATDB_GetServiceInfoExtn (DVB_SERVICE_INFO_EXTN *service_info_extn,
        USHORT service_id);

#endif /* FEATURE_EPG_COLOURING */

/*! \brief This function returns TRUE if the given service matches the passed
 *  filter params.
 *  \param[in] service_ref Service Reference.
 *  \param[in] service_type Service Type.
 *  \param[in] pseudo_ch Pseudo Channel Number.
 *  \param[in] filter Filtering params.
 *  \param[in] is_first_radio_service Is it the first radio service.
 *  \param[in] criteria pointer which holds sorting information.
 *  \param[out]genre_order pointer which gets the order of services based on genre.
 *  \return TRUE/FALSE.
 */
BOOLEAN SDBMBATDB_ProcessService (SERVICE_REF *service_ref,
                                  SERVICE_TYPE service_type,
                                  SERVICE_CHANNEL_NUM pseudo_ch,
                                  EPG_SERVICE_LIST_FILTER *filter,
                                  BOOLEAN *is_first_radio_service,
                                  LIST_SORT_CRITERIA *criteria,
                                  USHORT *genre_order);

/*! \brief This function is uaed to check SI BAT table is received on bootup
 *  \param[in] void
 *  \retval TRUE If Received.FALSE If not.
 */
BOOLEAN SDBMBATDB_IsBatReceivedOnBootup(void);

/*! \brief This function is used to get service reference list for the given filter
 *  \param[in] filter epg service filter
 *  \param[out] srv_ref service reference
 *  \param[in_out]num_of_services number services
 *  \retval OK on Success and ERROR .
 */
STATUS SDBMBATDB_GetServiceRefList(EPG_SERVICE_LIST_FILTER *filter,
                                   SERVICE_REF *srv_ref,
                                   ULONG *num_of_services);


/*! \brief This function is used to set the BAT flush info on changing the number of FE's.
 *   \param[in] TRUE if flush required on next BAT update. FALSE if not.
 *   \retval: void.
 */
void SDBMBATDB_SetBATFlushInfo(BOOLEAN is_flush);

/*! \brief This function is used to get service info by locator
 *  \param[in] *serv_loc
 *  \param[out] *serv_info
 *  \retval TRUE If Received.FALSE If not.
 */
STATUS SDBMBATDB_GetEPGServiceInfoFromServiceLocator(SDBM_CLIENT_HANDLE handle,
    LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info);

/*! \brief This function is used to get number of services for a given front end type
 *  \param[in] front_end_type
 *  \param[out] *num_services
 *  \retval OK on Success and ERROR on failure.
 */
STATUS SDBMBATDB_GetNumServices(FRONTEND_TYPE front_end_type,
    USHORT *num_services);

/*! \brief This function is used to know whether the shadow memory is in progress or not 
 *  \retval TRUE on if in use and FLASE otherwise
 */
BOOLEAN SDBMBATDB_IsBATHandlingInProgress(void);

/*! \brief This function is used to determine the delivery type associated with a given service ref
 *  \param[in] *service_ref
 *  \param[out] *delivery_type
 *  \retval OK on Success and ERROR on failure.
 */
STATUS SDBMBATDB_GetAssociatedDeliveryType(SERVICE_REF *service_ref, UBYTE *delivery_type);

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
/*! \brief This function is used to determine if the service is marked skipped by the broadcaster or not
 *  \param[in] *service_ref
 *  \param[out] *is_skipped
 *  \retval OK on Success and ERROR on failure.
 */
STATUS SDBMBATDB_IsSeviceSkipped(_in_ SERVICE_REF *serv_ref, _out_ BOOLEAN *is_skipped);

/*! \brief This function is used to update Skip Channel List. i.e, it removes the Channels from BAT that are
 *  marked skipped in SDT by the broadcaster.
 */
 void SDBMBATDB_UpdateSkipChannelList(void);

/*! \brief This function triggers BAT update on Skip Channel modifications.
 *  \param[in] *payload with bouquet id
 */
void SDBMBATDB_TriggerBATUpdate(void* payload);
#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void SDBMBATDB_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON reason);
#endif

void SDBMBATDB_HandleSkipChannelUpdate (BOOLEAN is_notify);

/*! \brief This function is used to get service locator for the given service id.
 *  \service id should be unique across the services.
 *  \param[in] service_id
 *  \param[out] service_locator
 *  \retval OK on Success and ERROR .
 */
STATUS SDBMBATDB_GetLocatorByDVBServiceId (_in_ USHORT service_id,
        _out_ LOCATOR *service_locator);

#endif /* _SDBMBATDB_H_ */


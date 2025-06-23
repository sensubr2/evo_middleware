/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_favdb.h
 *  \brief this module is resposible for Favourites.
 *
 *  \author Franklin Suvi J
 *
 *  $$Author: Franklin Suvi J $
 */

#ifndef _SDBMFAVDB_H_
#define _SDBMFAVDB_H_

/*! \brief Resets the Favourite service list.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_ResetDb (void);

/*! \brief Retrieves the service list from the Favourite database.
 *  \param[in] handle of the client
 *  \param[out] list Pointer to the location where the list is to be stored.
 *  \param[in] user_id User Id.
 *  \param[in] filter Filter params.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_GetServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size);

/*! \brief Stores the service list to the Favourite database.
 *  \param[in] handle of the client
 *  \param[in] list Pointer to the location from which the list is to be read.
 *  \param[in] user_id User Id.
 *  \param[in] length Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_SetServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array, USHORT user_id,
        USHORT length);

/*! \brief Returns TRUE if the pasaed pseudo channel number is in the favourite list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number of the service.
 *  \param[in] user_id User Id of the favourite service.
 *  \retval TRUE If present.
 *  \retval FALSE If not present.
 */
BOOLEAN SDBMFAVDB_IsFavService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id);

/*! \brief Retrieves the user id of the first occurence of the pseudo channel number.
 *  \param[in] handle of the client
 *  \param[out] user_id User Id of the favourite service.
 *  \param[in] pseudo_ch Pseudo channel number of the service.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_GetUserIdByPcn (SDBM_CLIENT_HANDLE handle, USHORT *user_id,
    USHORT pseudo_ch);

/*! \brief Retrieves the number of favourite services for the specified user.
 *  \param[in] handle of the client
 *  \param[out] num_fav_ch Pointer to store the number of favourite service count.
 *  \param[in] user_id User Id of the favourite service count to be retrieved.
 *  \param[in] filter_type Favourite service filter type.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_GetNumOfServicesByUser (SDBM_CLIENT_HANDLE handle, USHORT* num_fav_ch,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type);

/*! \brief Refreshes the specified database on FTA Update.  This function
 *  leaves it to the user to commit the list or not.
 *  \param[out] list Output of the refreshed list of type NVRAM_FAVORITE_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES respectively.
 *  \param[in] handle of the client
 *  \param[out] is_refreshed TRUE if the list is refreshed.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *list, BOOLEAN *is_refreshed);

#ifdef FEATURE_SKIPPED_SERVICE
/*! \brief Refreshes the FAV database on Skipped Update
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RefreshOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle);
#endif /* FEATURE_SKIPPED_SERVICE */

/*! \brief Refreshes the FAV database on BAT Update
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle);

/*! \brief Refreshes the FAV database on FTA Update
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle);

/*! \brief Copies the favourite list from one user to another.
 *  \param[in] handle of the client
 *  \param[in] from_user_id From User Id.
 *  \param[in] to_user_id To User Id.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_CopyList (SDBM_CLIENT_HANDLE handle, USHORT from_user_id, USHORT to_user_id);

/*! \brief Converts all the BAT favourite services to ONS favourite services.
 *  This API is used to update the pseudo channel of Favorites from BAT format
 *  to ONS format (slot number + BASE_ONS_FAV_INDEX).
 *  This is used to Map the Favourites entry of Telecolombus Phase-1 to Phase-2
 *  \warning Please think twice before using this API.
 *  \param[in] handle of the client
 */
STATUS SDBMFAVDB_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle);

/*! \brief Gets all the BAT services which are favourites.
 *  \param[out] fav_list Output list of size EPGE_NV_MAX_FAV_SERVICES divided by EPGE_NV_MAX_NUM_USERS.
 *  \param[out] size List size.
 *  \param[in] user_id User Id of the favourite entry.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_GetBatEntries (USHORT *fav_list, USHORT *size, USHORT user_id);

/*! \brief Removes the user id from the favourite list.
 *  \param[in] user_id User Id of the favourite entry.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RemoveUser (USHORT user_id);

#ifdef FEATURE_FFS

/*! \brief Mapper function to retain all the old favourite list.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_MapperRetainOldServiceList (void);

#endif /* FEATURE_FFS */

/*! \brief Retrieves users list of the service channel number.
 *  \param[in] handle of the client
 *  \param[out] user_list_cache Pointer to user list cache of size EPGE_NV_MAX_NUM_USERS.
 *  \param[out] list_size List size.
 *  \param[in] srv_ch_num Service Channel Number.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_GetUserList (SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache, USHORT *list_size,
        SERVICE_CHANNEL_NUM srv_ch_num);

/*! \brief Stores the list of services to the favourite database.
 *  \param[in] handle of the client
 *  \param[in] service_list Service list of type NVRAM_FAVORITE_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES respectively.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_CommitList (SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *fav_list);

/*! \brief Retrieves the list of services from the favourite database.
 *  \param[out] service_list Service list of type NVRAM_FAVORITE_CHANNEL
 *  of size EPGE_NV_MAX_FAV_SERVICES respectively.
 *  \return OK/ERROR.
 */
STATUS SDBMFAVDB_RetrieveList (NVRAM_FAVORITE_CHANNEL *fav_list);

STATUS SDBMFAVDB_RebuildONSFavListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *fav_list, BOOLEAN *is_rebuilt);

#endif /* _SDBMFAVDB_H_ */


#ifndef _SDBMBLKDB_H_
#define _SDBMBLKDB_H_


/*******************************************************************************
 *                               Typedefs                                      *
 ******************************************************************************/


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Resets the Favourite service list.
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_ResetDb (void);

/*! \brief Retrieves the service list from the Blocked database.
 *  \param[out] list Pointer to the location where the list is to be stored.
 *  This is an array of pseudo channel numbers of size EPGE_NV_MAX_BLOCKED_SERVICES.
 *  \param[in] handle of the client
 *  \param[in] filter Filter params.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_GetServiceList (SDBM_CLIENT_HANDLE handle, LONG *list,
    EPG_SERVICE_LIST_TYPE filter, USHORT size);

/*! \brief Stores the service list to the Blocked database.
 *  \param[in] handle of the client
 *  \param[in] list Pointer to the location from which the list is to be read.
 *  \param[in] size Maximum data which is to be retrieved.
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_SetServiceList (SDBM_CLIENT_HANDLE handle, LONG *list, USHORT size);

/*! \brief Searches for the specified pseudo channel number in the list.
 *  \param[in] handle of the client
 *  \param[in] pseudo_ch Pseudo channel number.
 *  \retval TRUE If found.
 *  \retval FALSE If not found.
 */
BOOLEAN SDBMBLKDB_IsServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch);

/*! \brief Provides the maximum number of services in the list.
 *  \param[in] handle of the client
 *  \return Number of services in the specified list at present.
 */
USHORT SDBMBLKDB_GetNumOfServices (SDBM_CLIENT_HANDLE handle);

/*! \brief Refreshes the blocked database on FTA Update.  This function
 *  leaves it to the user to commit the list or not.
 *  \param[in] handle of the client
 *  \param[out] list Output of the refreshed list.
 *  \param[out] is_refreshed TRUE if the list is refreshed.
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *list, BOOLEAN *is_refreshed);

/*! \brief Refreshes the blocked database on BAT Update
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle);

/*! \brief Refreshes the blocked database on FTA Update
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle);

/*! \brief Converts all the BAT blocked services to ONS blocked services.
 *  This API is used to update the pseudo channel of blocked from BAT format
 *  to ONS format (slot number + BASE_ONS_FAV_INDEX).
 *  This is used to Map the blocked entry of Telecolombus Phase-1 to Phase-2
 *  \warning Please think twice before using this API.
 *  \param[in] handle of the client
 */
STATUS SDBMBLKDB_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle);

/*! \brief Stores the list of services to the blocked database.
 *  \param[in] service_list Service list of type NVRAM_BLOCKED_CHANNEL
 *  of size EPGE_NV_MAX_BLOCKED_SERVICES respectively.
 *  \param[in] handle of the client
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_CommitList (SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *blkd_list);

/*! \brief Retrieves the list of services from the blocked database.
 *  \param[out] service_list Service list of type NVRAM_BLOCKED_CHANNEL
 *  of size EPGE_NV_MAX_BLOCKED_SERVICES respectively.
 *  \return OK/ERROR.
 */
STATUS SDBMBLKDB_RetrieveList (NVRAM_BLOCKED_CHANNEL *blkd_list);

/*! \brief This function is used to remove a service at the specified index from
 *  the blocked Database.
 *  \param[in] index Index to the blocked database at which the service to be removed.
 */
STATUS SDBMBLKDB_RemoveChannelAtIndex (USHORT blocked_index);

STATUS SDBMBLKDB_RebuildONSBlockedListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *blocked_list, BOOLEAN *is_rebuilt);

#ifdef FEATURE_SKIPPED_SERVICE
/*! \brief This function is used to Refresh On Skipped Service Update
 *   from the blocked Database.
 *  \param[in] handle of the client
 */
STATUS SDBMBLKDB_RefreshOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle);
#endif /* FEATURE_SKIPPED_SERVICE */

#endif /* _SDBMBLKDB_H_ */


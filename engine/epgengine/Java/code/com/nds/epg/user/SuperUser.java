/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  SuperUser.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.user;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.BlockedServiceCategoryList;
import com.nds.epg.system.TimeBasedBlockConfig;

/**
 * The <code>SuperUser</code> interface provides information on the one and
 * only available super user. The Super User holds both a favourite service list
 * as well as the blocked service list. Only the super user will have the
 * privilege of setting a service as blocked. The first user in the user list is
 * set as the super user.
 */
public interface SuperUser extends User {

	/**
	 * <p>
	 * Gets the list of services that are set as blocked by the user, based on
	 * the filter criteria. NOTE: 1) If the filter used is LIST_BLOCKED, then
	 * the list that is returned contains only services that are set as blocked.
	 * 2) If the filter used is LIST_ALL, then the list returned contains the
	 * entire list available for the user including the empty slots (if any).
	 * </p>
	 *
	 * For example, if a user has 5 slots to set the services as blocked and if
	 * the 1st, 3rd and 4th slot are set then the list returned is as follows
	 * based on the filter: 1) The filter LIST_BLOCKED would return a list of 3
	 * elements without any empty slots in between. 2) The filter LIST_ALL would
	 * return a list of 5 elements with the 2nd and 5th slot empty. It should be
	 * noted that the application should not use any indexing to add or remove
	 * the services from the list, when a filter of LIST_ALL is used.
	 *
	 * A new instance of blocked service list is created only under the
	 * following conditions : a) If the list is being retrieved for the first
	 * time , or 2) The list is being retrieved again with a different filter.
	 * In all other cases, only one instance of blocked service list is created
	 * and maintained.
	 *
	 * @param filter
	 *            Filtering mechanism used to retrieve the list. see
	 *            com.nds.epg.user.BlockedServiceListFilter for more description
	 *            on the usage of the filter.
	 * @return BlockedServiceList A List iterator that holds the list of Blocked
	 *         Services
	 * @throws PersistentStoreException
	 *             If the list retrieval failed
	 */
	public BlockedServiceList getBlockedServiceList(
			BlockedServiceListFilter filter) throws PersistentStoreException,
			InvalidParameterException;

	/**
	 * Sets the list of services that are blocked by the super user. Note: This
	 * method only stores the object in the local cache. The application has to
	 * call commit to store the changes permanently in the persistent store.
	 *
	 * @param blockedServiceList
	 *            reference of the blockesServiceList which has to be set into
	 *            persistent store
	 * @throws InvalidParameterException
	 *             if the argument blockedServiceList contains invalid value or
	 *             is NULL
	 */
	public void setBlockedServiceList(ServiceList blockedServiceList)
			throws InvalidParameterException;

	/**
	 * Gets the list of service categories that are set as bloked by the user
	 * 
	 * @param None
	 * 
	 * @return BlockedServiceCategoryList A List iterator that holds the list of Blocked
	 *         Service categories
	 * @throws PersistentStoreException
	 *             If the list retrieval failed
	 */
	public BlockedServiceCategoryList getBlockedServiceCategoryList() 
			throws PersistentStoreException;

	/**
	 * Sets the list of service categories that are blocked by the super user. Note: This
	 * method only stores the object in the local cache. The application has to
	 * call commit to store the changes permanently in the persistent store.
	 * 
	 * @param BlockedServiceCategoryList
	 * @throws InvalidParameterException
	 */	
	public void setBlockedServiceCategoryList(BlockedServiceCategoryList blockedServiceCategoryList)
			throws InvalidParameterException;
	
	/**
	 * Gets the all users favourite services list.
	 * 
	 * @param filter
	 *            Filtering mechanism used to retrieve the list. see
	 *            com.nds.epg.user.FavouriteServiceListFilter for more
	 *            description on the usage of the filter.
	 * @return ServiceList object which contains a list of favourite services
	 * 
	 * @throws PersistentStoreException
	 *             if the operation failed
	 * @throws InvalidParameterException
	 *             if the filter is invalid
	 */
	public ServiceList getAllFavouriteServiceList(
			FavouriteServiceListFilter filter) throws PersistentStoreException,
			InvalidParameterException;

    /**
     * Method to fetch Time based service block Configuration from NvRam
     * 
     * @return {@link TimeBasedBlockConfig} object
     * 
     * @throws PersistentStoreException
     *             if NVRAM read fails. 
     *   
     * @throws FeatureNotSupportedException
     *             if Feature is not enable for the project
     */
    public TimeBasedBlockConfig getTimeBasedServiceBlockConfig() throws PersistentStoreException;

    /**
     * Method to sets the Time based service block to NvRam. The Time based
     * configuration is used for blocking the audio video on a given time
     * duration for the serivces blocked by either by blocked services or blocked service
     * categories
     * 
     * @param {@link TimeBasedBlockConfig} object
     * 
     * @throws InvalidParameterException
     *             if the block mode is not service lock
     *
     * @throws IllegalArgumentException
     *             if input parameter is null.
     *   
     * @throws FeatureNotSupportedException
     *             if Feature is not enable for the project  
     */
    public void setTimeBasedServiceBlockConfig(
            TimeBasedBlockConfig servicBlockConfig)
            throws InvalidParameterException;

}

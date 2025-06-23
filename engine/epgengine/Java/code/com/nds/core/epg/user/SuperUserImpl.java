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
 *  Task/Module Name    :  com.nds.core.epg.user
 *  File Name           :  SuperUserImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.user;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.BlockedServiceList;
import com.nds.epg.user.BlockedServiceListFilter;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.BlockedServiceCategoryList;
import com.nds.core.epg.user.BlockedServiceCategoryListImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.TimeBasedBlockConfig;

/**
 * This interface is used to iterate through the favourite users list. The Id of
 * the Favourite user is filled in automatically. The application will have to
 * only set the name for the Favourite User.
 * 
 */
public class SuperUserImpl extends UserImpl implements SuperUser {

	public static final int SUPER_USER = 0;

	private static final int COMMIT_NONE_MASK = 0x0000;
	
	private static final int COMMIT_BLOCKED_SERVICES_MASK = 0x0001;
	
	private static final int COMMIT_BLOCKED_SERVICE_CATEGORY_MASK = 0x0002;

	private static final int COMMIT_TIME_BASED_SERVICE_BLOCK_CONFIG_MASK = 0x0004;	

	private BlockedServiceList blockedServiceList;

	private BlockedServiceCategoryList blockedServiceCategoryList;

	private TimeBasedBlockConfig timeBasedServiceBlockConfig;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Empty Constructor that creates a user with ID = 0
	 */
	public SuperUserImpl() {
		commitMask = COMMIT_NONE_MASK;	
		blockedServiceList = null;
		blockedServiceCategoryList = null;
		this.userID = SUPER_USER;
	//[FEATURE_TIME_BASED_BLOCK_START]//		
		timeBasedServiceBlockConfig = null;
	//[FEATURE_TIME_BASED_BLOCK_END]//	
	}

	/**
	 * <p>
	 * Gets the list of services that are set as bloked by the user, based on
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
	 * A new instance of blocked service list is created under the
	 * following conditions : 
	 *
	 * 1) If the list is being retrieved for the Every time . 
	 * 2) The list is being retireved again with same filter or different filter.	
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
			final BlockedServiceListFilter filter) throws PersistentStoreException,
			InvalidParameterException {

		if (filter == null) {
			throw new InvalidParameterException(0, "Null filter Object");
		}

		/*
		*   New instance of blocked service is being created for Every time 
		*   to retrieve the updated blocked service list from FFS or NVRAM 
		*/	
		blockedServiceList = (BlockedServiceList) new BlockedServiceListImpl(filter);
		return blockedServiceList;
	}

	/**
	 * Sets the list of services that are blocked by the super user. Note: This
	 * method only stores the object in the local cache. The application has to
	 * call commit to store the changes permanently in the persistent store.
	 * 
	 * @param blockedServiceList
	 * @throws InvalidParameterException
	 */
	public void setBlockedServiceList(final ServiceList blockedServiceList)
			throws InvalidParameterException {

		if (blockedServiceList == null) {
			throw new InvalidParameterException(0,
					"Null blocked service list object");
		}
		this.blockedServiceList = (BlockedServiceList) blockedServiceList;
		commitMask |= COMMIT_BLOCKED_SERVICES_MASK;
	}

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
			throws PersistentStoreException {

		blockedServiceCategoryList = (BlockedServiceCategoryList) new BlockedServiceCategoryListImpl();
		return blockedServiceCategoryList;

	}

	/**
	 * Sets the list of service categories that are blocked by the super user. Note: This
	 * method only stores the object in the local cache. The application has to
	 * call commit to store the changes permanently in the persistent store.
	 * 
	 * @param BlockedServiceCategoryList
	 * @throws InvalidParameterException
	 */	
	public void setBlockedServiceCategoryList(BlockedServiceCategoryList blockedServiceCategoryList)
			throws InvalidParameterException {

		if (blockedServiceCategoryList == null) {
			throw new InvalidParameterException(0,
					"Null blocked service category list object");
		}
		this.blockedServiceCategoryList = (BlockedServiceCategoryList)blockedServiceCategoryList;
		commitMask |= COMMIT_BLOCKED_SERVICE_CATEGORY_MASK;			
	}

	/**
	 * Saves the changes made to the <code>BlockedServiceList</code> in the
	 * Persistent storage.
	 * 
	 * @param blockedServiceList
	 *            List iterator that holds the list of Blocked Services
	 * @throws PersistentStoreException
	 *             If the commit operation failed
	 */
	public void commit() throws PersistentStoreException {

		super.commit();

		/*
		 * If there are no services set as blocked, the default list should be
		 * stored. This is because, if the user simply sets the name without
		 * setting any blocked services, the engine should allow him to commit
		 */

		// Call the persistent store method for the same
			((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
					.setBlockedServiceList(this.blockedServiceList);

		if((commitMask & COMMIT_BLOCKED_SERVICE_CATEGORY_MASK) == COMMIT_BLOCKED_SERVICE_CATEGORY_MASK) {	
			((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
					.setBlockedServiceCategoryList(this.blockedServiceCategoryList);			 
		}
		
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if((commitMask & COMMIT_TIME_BASED_SERVICE_BLOCK_CONFIG_MASK) == COMMIT_TIME_BASED_SERVICE_BLOCK_CONFIG_MASK) {	
			((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
					.setTimeBasedServiceBlockConfig(this.timeBasedServiceBlockConfig);			 
		}
		//[FEATURE_TIME_BASED_BLOCK_END]//

		commitMask = COMMIT_NONE_MASK;				
	}

	public int getCommitMask() {
		return commitMask;
	}

 	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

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
			final FavouriteServiceListFilter filter) throws  PersistentStoreException,
			InvalidParameterException {

		this.userID = UserManager.ALL_USER;
		
		favServiceList = (FavouriteServiceList) super.getFavouriteServiceList(filter);
		((FavouriteServiceListImpl)favServiceList).setUserID(this.userID);
		
		return favServiceList;
	}

	public ServiceList getFavouriteServiceList(final FavouriteServiceListFilter filter)
			throws PersistentStoreException, InvalidParameterException {
		
		this.userID = SUPER_USER;
		
		favServiceList = (FavouriteServiceList) super.getFavouriteServiceList(filter);
		((FavouriteServiceListImpl)favServiceList).setUserID(this.userID);
		
		return favServiceList;
	}
	
	public TimeBasedBlockConfig getTimeBasedServiceBlockConfig() throws PersistentStoreException {
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return ((PersistentStoreManagerImpl) PersistentStoreManagerImpl.getInstance())
						.getTimeBasedServiceBlockConfig();						
		} else
		//[FEATURE_TIME_BASED_BLOCK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TIME_BASED_BLOCK);
		}
	}

	public void setTimeBasedServiceBlockConfig(
			final TimeBasedBlockConfig servicBlockConfig) throws InvalidParameterException{
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (servicBlockConfig == null) {
				throw new IllegalArgumentException();
			}
			
			if(servicBlockConfig.getBlockMode() != servicBlockConfig.BLOCK_MODE_SERVICE_LOCK)
			{
				throw new InvalidParameterException(0,"invalid mode");
			}

			this.timeBasedServiceBlockConfig = servicBlockConfig;

			commitMask |= COMMIT_TIME_BASED_SERVICE_BLOCK_CONFIG_MASK;
		} else
		//[FEATURE_TIME_BASED_BLOCK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TIME_BASED_BLOCK);
		}
	}
}

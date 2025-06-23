/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.user										*
 *  File Name           :  User.java              								*
 *  Author              :  Ramaraj Bijur		                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Diseqc module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.6  $$Author:   ajaym  $$Date:   Apr 27 2007 18:58:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.user;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * The <code>User</code> provides an interface to operate on the users,
 * retrieved from the user list. Every user has its own favourite service list.
 * Only the SuperUser holds both the favourite service list and the blocked
 * service list. Only the super user will have the privilege of setting a
 * service as blocked, All the users can however enquire to check if a service
 * is blocked or not.
 */
public interface User {

	/**
	 * It will be used in the User service list creation API (e.g.
	 * OtherNetworkServiceList and FavouriteServiceLsit).Manual mode will
	 * contains all the slots allocated for service in the persistence storage.
	 */
	public static int USER_SERVICE_LIST_TYPE_MANUAL = 0;

	/**
	 * It will be used in the User service list creation API( e.g.
	 * OtherNetworkServiceList and FavouriteServiceLsit). Auto mode will
	 * contains only the slots which has valid service in the persistence
	 * storage.
	 */
	public static int USER_SERVICE_LIST_TYPE_AUTO = 1;

	/**
	 * Gets the identifier of the user
	 * 
	 * @return integer identifying the user
	 */
	public int getID();

	/**
	 * Gets the name of the user
	 * 
	 * @return name as String
	 */
	public String getName();

	/**
	 * Changes the name of the user by setting it to the given String. Note:
	 * This method only stores the object in the local cache. The application
	 * has to call commit to store the changes permanently in the persistent
	 * store.
	 * 
	 * @param userName
	 *            the name of the user to be set
	 * @throws InvalidParameterException
	 *             for a null or invalid favourite user name
	 */
	public void setName(String userName) throws InvalidParameterException;

	/**
	 * Resets the user name to default, which is defined in client(CLIENT_FAV_USER_NAMES).
	 * Note: This method only stores the object in the local cache. The application
	 * has to call commit{@link #commit()} to store the changes permanently in the persistent
	 * store.
	 */
	public void resetName();

	/**
	 * <p>
	 * Gets the list of services that are set as favourite by the user, based on
	 * the filter criteria. NOTE: If the filter used is LIST_FAVOURITES, then
	 * the list that is returned contains only services that are set as
	 * favourite. If the filter used is LIST_ALL, then the list returned
	 * contains the entire list available for the user including the empty slots
	 * (if any).
	 * </p>
	 * 
	 * For example, if a user has 5 slots to set the services as favourite and
	 * if the 1st, 3rd and 4th slot are set then the list returned is as follows
	 * based on the filter: 1) The filter LIST_FAVOURITES would return a list of
	 * 3 elements without any empty slots in between. 2) The filter LIST_ALL
	 * would return a list of 5 elements with the 2nd and 5th slot empty. It
	 * should be noted that the application should not use any indexing to add
	 * or remove the services from the list, when a filter of LIST_ALL is used.
	 * 
	 * A new instance of favourite service list is created only under the
	 * following conditions : a) If the list is being retrieved for the first
	 * time , or 2) The list is being retrieved again with a different filter.
	 * In all other cases, only one instance of favourite service list is
	 * created and maintained.
	 * 
	 * @param filter
	 *            Filtering mechanism used to retrieve the list. see
	 *            com.nds.epg.user.FavouriteServiceListFilter for more
	 *            description on the usage of the filter.
	 * @return ServiceList object which contains a list of favourite services
	 * @throws PersistentStoreException
	 *             if the operation failed
	 */
	public ServiceList getFavouriteServiceList(FavouriteServiceListFilter filter)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Sets the given favourite service list as favourite.
	 * 
	 * NOTE: 1) This is stored only in the local cache and the commit method
	 * needs to be called to save changes permanently. 2) If the favourite
	 * service list to be set was retrieved using the LIST_FAVOURITES filter,
	 * then the commit would override the existing indexing and replace it with
	 * the given favourite service list.
	 * 
	 * @param favServiceList
	 * @throws InvalidParameterException
	 *             thrown for an invalid favourite service list
	 * @throws InvalidFilterException
	 *             thrown for invalid filter type passed in serviceList
	 *             information.
	 */
	public void setFavouriteServiceList(ServiceList favServiceList)
			throws InvalidParameterException, InvalidFilterException;

	/**
	 * Method to get the <code>WishList</code> associated with this
	 * <code>User</code> using which user can add/remove the contents from
	 * <code>WishList</code>.
	 * 
	 * <p>
	 * <b>NOTE:</b> On getting the <code>WishList</code> object, contents can be
	 * newly added or removed from the <code>WishList</code> And this
	 * <code>WishList</code> has to be set with current <code>User</code>.
	 * </p>
	 * 
	 * @return the {@link WishList}.
	 * @throws WishListException
	 *             If unable to get the {@link WishList}
	 * @throws FeatureNotSupportedException
	 *             If FEATURE_WISHLIST is not enabled
	 */
	public WishList getWishList() throws WishListException;

	/**
	 * <p>
	 * <B>NOTE:</B> Functionality is not yet support. It will throw
	 * FeatureNotSupportedException.
	 * </p>
	 * Method to associate the <code>WishList</code> with the current
	 * <code>User</code>.
	 * 
	 * <p>
	 * <b>NOTE:</b> This method will only associate the provided
	 * <code>WishList</code> with the current <code>User</code> but the list
	 * will be persisted only when {@link #commit()} method is called
	 * explicitly.
	 * </p>
	 * 
	 * @param wishList
	 *            the {@link WishList} that need to be associated with the
	 *            <code>User</code>
	 * @throws IllegalArgumentException
	 *             if input provided is null. if size of
	 *             <code>WishList<code> is greater than max size
	 *             configured for WishList.
	 * @throws WishListException
	 *             if size of <code>WishList<code> is greater than max size
	 *             configured for WishList.
	 * @throws FeatureNotSupportedException
	 *             If FEATURE_WISHLIST is not enabled
	 */
	public void setWishList(WishList wishList) throws IllegalArgumentException,
			WishListException;

	/**
	 * Allows a favourite user to copy the favourite service list from another
	 * favourite user.
	 * 
	 * @param userID
	 *            The id of the favourite user
	 * @throws InvalidParameterException
	 *             thrown for an invalid fav user id, or when the source and
	 *             destination users are the same
	 * @throws PersistentStoreException
	 *             thrown when the favourite service list can not be retrieved
	 */
	public void copyFrom(int userID) throws InvalidParameterException,
			PersistentStoreException;

	/**
	 * Saves the information related to the given user onto the persistent
	 * store. This includes the associated favourite or blocked service list in
	 * addition to the user related attributes. NOTE: If the favourite service
	 * list to be saved was retrieved using the LIST_FAVOURITES filter, then the
	 * commit would override the existing indexing and replace it with the given
	 * favourite service list. This method is also used to persist the
	 * <code>WishList</code> associated with the current <code>User</code>
	 *
	 * @throws InvalidParameterException
	 *             if the service list passed is invalid
	 * @throws PersistentStoreException
	 *             if the operation failed
	 */
	public void commit() throws InvalidParameterException,
			PersistentStoreException;

	/**
	 * Method returns the list of OtherNetworkServices stored from
	 * PersistentStore
	 * 
	 * @param filter
	 * @return OtherNetworkServicesList
	 */
	public abstract ServiceList getOtherNetworkServicesList(
			int userServiceListType, DVBServiceFilter filter)
			throws InvalidServiceFilterException, PersistentStoreException;

	/**
	 * Method Saves the Other Network Services list to the persistent store
	 * 
	 * @param OtherNetworkServicesList
	 * 
	 * @throws PersistentStoreException
	 * @throws InvalidParameterException
	 */
	public abstract void commitOtherNetworkServicesList(
			ServiceList otherNetworkServiceList)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Method Restores the Other Network Services to a last committed state. All
	 * the modifcations done on the list after the last successful commit are
	 * reverted.
	 * 
	 * @throws PersistentStoreException
	 * 
	 */
	public void rollbackOtherNetworkServicesList()
			throws PersistentStoreException;

	/**
	 * Method gets the SurfMode value from the persistent store This surfMode is
	 * used to determine the zapping behavior
	 * 
	 * @return -surfMode, possible return values are below
	 * @see UserProfileInfo#SURF_MODE_ALL
	 * @see UserProfileInfo#SURF_MODE_FAVOUTIRE
	 */
	public int getSurfMode();

	/**
	 * Method sets the SurfMode value into the persistent store
	 * 
	 * @param -surfMode, possible surfMode values are below
	 * @see UserProfileInfo#SURF_MODE_ALL
	 * @see UserProfileInfo#SURF_MODE_FAVOUTIRE
	 * 
	 * @throws IllegalArgumentException
	 *             if the surfMode value is invalid.
	 */
	public void setSurfMode(int surfMode);

	/**
	 * Method gets the user-id mask by mapping between user-id and userIdmask
	 * 
	 * @returns -user-idMask gets the values of
	 *          com.nds.epg.si.service.DVBService
	 * @see com.nds.epg.si.service.DVBService
	 */
	public int getIDMask();

	/**
	 * Method gets the Parental Rating value for User
	 * 
	 * @return parentalRating
	 * 
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 */
	public int getParentalRating() throws OperationNotSupportedException;

	/**
	 * Method sets the Parental Rating for User.
	 * 
	 * NOTE: 1) This is stored only in the local cache and the commit method
	 * needs to be called to save changes permanently.
	 * 
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 * 
	 * @throws IllegalArgumentException
	 *             if information object is null.
	 */
	public void setParentalRating(int parentalRating)
			throws OperationNotSupportedException, IllegalArgumentException;

	/**
	 * Method gets the Viewing Time Information for User.
	 * 
	 * @param parentalRating
	 * 
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 */
	public ViewingTimeInformation getViewingTimeInformation()
			throws OperationNotSupportedException;

	/**
	 * Method sets the Viewing Time Information for User.
	 * 
	 * NOTE: 1) This is stored only in the local cache and the commit method
	 * needs to be called to save changes permanently.
	 * 
	 * @param information
	 *            Viewing Time Information.
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 * 
	 * @throws NullPointerException
	 *             if information object is null.
	 */
	public void setViewingTimeInformation(ViewingTimeInformation information)
			throws OperationNotSupportedException, NullPointerException;
}

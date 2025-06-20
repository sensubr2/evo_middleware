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
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  UserManager.java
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

import java.util.NoSuchElementException;
import com.nds.core.epg.user.UserManagerImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;

//[FEATURE_DUPM_SUPPORT_START]//
import com.nds.epg.user.upm.UserProfileProvider;
//[FEATURE_DUPM_SUPPORT_END]//

/**
 * The <code>UserManager</code> is a singleton class that allows the
 * application to manage a set of users. The users can be retrieved using the
 * User List Iterator.
 * <p>
 *
 * <b>Max number of Favourite users is to be defined by the application.</b>
 */
public abstract class UserManager {

    /**
     * this is the super user ID when it is holding a list of all favourite
     * services falling under every group
     */
    public static final int ALL_USER = 0xfd;

    /**
     * Favorite Service List Refresh Mode -  Refresh on BAT update
     */
    public static final byte FAVOURITE_LIST_REFRESH_ON_BAT_UPDATE = 0;

     /**
     * Favorite Service List Refresh Mode -  Refresh on Other Network Serive List update.
     */
    public static final byte FAVOURITE_LIST_REFRESH_ON_FTA_UPDATE = 1;

    /**
     * Service List Refresh Mode - Refresh Favorite and Profile Service List on BAT update
     */
    public static final byte LIST_REFRESH_ON_BAT_UPDATE = 0;

     /**
     * Service List Refresh Mode - Refresh Favorite and Profile Service List on FTA update
     */
    public static final byte LIST_REFRESH_ON_FTA_UPDATE = 1;

     /**
     * Service List Refresh Mode - Refresh Favorite Service List on PROFILE Service List update
     */
    public static final byte LIST_REFRESH_ON_PROFILE_SERVICE_UPDATE = 2;

    /**
     * Service List Refresh Mode for skipped service update
     */
    public static final byte LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE=3;
	
    /**
     * Used to hold single instance of this object
     */
    private static UserManager _Instance;

    /**
     * Empty constructor made private for singleton class
     */
    protected UserManager() {
    	/* Default constructor */
    }

    /**
     * This class is a singleton, so do not allow access to constructor but do
     * offer a getInstance method
     *
     * @return A reference to an object of the implementation class
     */
    public static UserManager getInstance() {

    	if (_Instance == null)
    		_Instance = new UserManagerImpl();

    	return (_Instance);
    }

    /**
     * Used to determine if the service is set as a favourite service by the
     * given user.
     *
     * @param userID
     *            the user identifier in the user list, against which to test
     *            existence of the service.
     * @param dvbService
     *            the DVB Service to be checked
     * @return true if the channel is a member of the specified favourite list
     *         otherwise false
     * @throws InvalidParameterException
     *             if either the favouriteListID or the channelNo is invalid
     */
    public abstract boolean isFavouriteChannel(int userID, Service dvbService)
    		throws InvalidParameterException;

    /**
     * Get the userID of the favourite service
     *
     * @param dvbService
     *            the DVB Service to be checked
     * @return user identifier in the user list, against which existence of the
     *         service is checked.
     * @throws InvalidParameterException
     *             if the service is invalid
     * @throws NoSuchElementException
     *             if the service is not found in favourite service list.
     */
    public abstract int getUserOfFavouriteChannel(Service dvbService)
    		throws InvalidParameterException, NoSuchElementException;

    /**
     * Get the userIDs of those who have set the channel as their favourite
     *
     * @param dvbService
     *            the DVB Service to be searched
     * @return list of users of who has set the channel as their favourite
     *				channel
     * @throws InvalidParameterException
     *             if the service is invalid
     * @throws NoSuchElementException
     *             if the service is not found in favourite service list.
     * @throws PersistentStoreException
     				if the data couldnt be retrieved from NVRAM.
     */
    public abstract UserList getUsersOfFavouriteChannel(Service dvbService)
    		throws InvalidParameterException, NoSuchElementException,
    		PersistentStoreException;

    /**
     * Get a reference to an iterator object that can be used to iterate through
     * the available list of users.
     *
     * @return the UserList object
     */
    public abstract UserList getUserList() throws PersistentStoreException;

    /**
     * Gets the user who is currently set as active among the several users in
     * the user list. This means that all operations pertaining to the user can
     * be performed on this user. NOTE: By default the super user would be the
     * active user.
     *
     * @return User Object
     */
    public abstract User getActiveUser() throws PersistentStoreException;

    /**
     * Sets one of the several users in user list as active . By default the
     * super user would be the active user. NOTE: This method saves the user as
     * active in the persistent store as well.
     *
     * @param userObject
     *            SuperUser Object
     * @throws InvalidParameterException
     */
    public abstract void setActiveUser(User userObject)
    		throws InvalidParameterException, PersistentStoreException;

    /**
     * Gets the super user from the user list. NOTE: The Blocked services
     * feature is available only for the super user and not any other user.
     * Hence, the application should get the super user and the blocked services
     * feature should be operated only through this super user.
     *
     * @return SuperUser Object
     */
    public abstract SuperUser getSuperUser() throws PersistentStoreException;

    /**
     * Checks if the given service is set as blocked by the super user or not. A
     * check is made in the <code>BlockedServiceList</code>
     *
     * @param service
     *            Service to check if its blocked or not
     * @return true if the service is blocked, false if the service is not
     *         blocked
     * @throws InvalidParameterException
     *             If the service passed is invalid
     */
    public abstract boolean isServiceBlocked(Service service)
    		throws InvalidParameterException;

    /**
     * Checks if the given OtherNetworkService is stored in persistent store or
     * not.
     *
     * @param service
     *            OtherNetworkService to check if its stored or not
     * @return true if the service is stored, else false
     * @throws InvalidParameterException
     *             If the service passed is invalid
     */
    public abstract boolean isOtherNetworkServiceStored(Service service)
    		throws InvalidParameterException;

    /**
     * Refresh the favourite service list for the given refresh mode.
     *
     * @param refreshMode
     *            Type of the favorite list refresh mode
     *              FAVOURITE_LIST_REFRESH_ON_BAT_UPDATE or
     *              FAVOURITE_LIST_REFRESH_ON_FTA_UPDATE
     *
     * @throws InvalidParameterException
     *             If the refresh Mode is invalid
     * @throws PersistentStoreException
     *             If the favorite service list cannot be refreshed
     *              on the pesistent store
     */
    public abstract void refreshFavouriteServiceList(byte refreshMode)
            throws InvalidParameterException, PersistentStoreException;

	/**
	 * Method to add Viewing Time listener.
	 *
	 * @throws NullPointerException
	 *             if listener object is null.
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 */
	public abstract void addViewingTimeListener(ViewingTimeListener listener)
			throws OperationNotSupportedException, NullPointerException;

	/**
	 * Method to remove Viewing Time listener.
	 *
	 * @throws NullPointerException
	 *             if listener object is null.
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 */
	public abstract void removeViewingTimeListener(ViewingTimeListener listener)
			throws OperationNotSupportedException, NullPointerException;

	/**
	 * Method to check whether viewing allowed or not for active user.
	 *
	 * @return viewing time status.
	 * @see com.nds.epg.user.ViewingTimeStatusEvent#VIEWING_ALLOWED
	 * @see com.nds.epg.user.ViewingTimeStatusEvent#VIEWING_BLOCKED
	 *
	 * @throws OperationNotSupportedException
	 *             if Memory configuration is not defined for project.
	 *
	 */
	public abstract int getViewingTimeStatus()
			throws OperationNotSupportedException;

    /**
     * Refresh the service list for given refresh mode and given source type that has to be refreshed.
     *
     * @param refreshMode
     *            Type of the favorite list refresh mode
     *              LIST_REFRESH_ON_BAT_UPDATE or
     *              LIST_REFRESH_ON_FTA_UPDATE or
     *              LIST_REFRESH_ON_PROFILE_SERVICE_UPDATE or
     *              LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE
     *
     * @param sourceType
     *            Type of the source
     *              FAVOURITE or
     *              PROFILE_SERVICE
     *				BLOCK
     * Note: Blocked service refresh will be supported only for 
     * skipped service update for super user only.
     *
     * @throws IllegalArgumentException
     *             If the refresh Mode or source type is invalid
     * @throws PersistentStoreException
     *             If the service list cannot be refreshed
     *              on the persistent store
     */
    public abstract void refreshServiceList(byte refreshMode, int sourceType)
            throws IllegalArgumentException, PersistentStoreException;

	/**
	 * Method to get the {@link WishListItem} object. The input
	 * <code>locator</code> contains the content and instance id's encapsulated,
	 * which has to be set in <code>WishListItem</code>.
	 * 
	 * <p>
	 * <b>NOTE:</b> On calling this method with <code> Locator </code>, the
	 * <code>WishListItem</code> object will be created with the given Locator
	 * and returned. The <code>WishListItem</code> created is passed as an input
	 * object to {@link WishList#add(Object)} or
	 * {@link WishList#add(int, Object)} or {@link WishList#remove(Object)}
	 * </p>
	 * 
	 * @param locator
	 *            <code> Locator </code> from which content identifiers can be
	 *            extracted.
	 * 
	 * @return WishListItem object
	 * 
	 * @throws IllegalArgumentException
	 *             if Locator is empty.
	 * @throws FeatureNotSupportedException
	 *             If FEATURE_WISHLIST is not enabled
	 */
	public abstract WishListItem createWishListItem(Locator locator)
			throws IllegalArgumentException, InvalidLocatorException;

	//[FEATURE_DUPM_SUPPORT_START]//
	/**
	 * Method to get the <code>UserProfileProvider</code> object which is a
	 * singleton.
	 * 
	 * <p>
	 * <code>UserProfileProvider</code> is a singleton class which manage user
	 * profile request on server.
	 * </p>
	 * 
	 * @return the instance of <code>UserProfileProvider</code>.
	 */
	public abstract UserProfileProvider getUserProfileProvider();
	//[FEATURE_DUPM_SUPPORT_END]//
}

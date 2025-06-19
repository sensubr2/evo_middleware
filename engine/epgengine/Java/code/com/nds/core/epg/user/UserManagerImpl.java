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
 *  Task/Module Name    :  com.nds.core.epg.si.favourites
 *  File Name           :  FavouritesManagerImpl.java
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

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;

//[FEATURE_DUPM_SUPPORT_START]//
import com.nds.core.epg.user.upm.UserProfileProviderImpl;
//[FEATURE_DUPM_SUPPORT_END]//

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.ViewingTimeListener;
import com.nds.epg.user.ViewingTimeStatusEvent;
import com.nds.epg.user.WishListException;
import com.nds.epg.user.WishListItem;
//[FEATURE_DUPM_SUPPORT_START]//
import com.nds.epg.user.upm.UserProfileProvider;
//[FEATURE_DUPM_SUPPORT_END]//

/**
 * The <code>FavouritesManagerImpl</code> manages the Favourites by
 * controlling the additions of services and the users to the favourite service
 * list and the favourite user list respectively. The favourite service list is
 * operated on via the favourite users list.
 *
 */
public class UserManagerImpl extends UserManager {

	public static final int ILLEGAL_USER = 0xfe;

	private ViewingTimeInfoHandler viewingTimeInfoHandler = null;

//[FEATURE_DUPM_SUPPORT_START]//
	private UserProfileProviderImpl provider = null;
//[FEATURE_DUPM_SUPPORT_END]//

	/**
	 * Sets one of the several users in user list as active .
	 * This method saves the user as active in the persistent store .
	 *
	 * @param userObject
	 *            SuperUser Object
	 * @throws InvalidParameterException
	 */
	public void setActiveUser(final User activeUser)
			throws InvalidParameterException, PersistentStoreException {

		if (activeUser == null) {
			throw new InvalidParameterException(0, "Null User Object");
		}

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setActiveUser(activeUser.getID());

	}

	/**
	 * Gets the user who is currently set as active among the several users in
	 * the service list. This means that all operations pertaining to the user
	 * can be performed on this user.
	 *
	 * @return User Object
	 */
    public User getActiveUser() throws PersistentStoreException {
        return ((PersistentStoreManagerImpl) PersistentStoreManager
            .getInstance()).getActiveUser();
	}

	/**
	 * Gets the super user from the user list. NOTE: The Blocked services
	 * feature is available only for the super user and not any other user.
	 * Hence, the application should get the super user and the blocked services
	 * feature should be operated only through this super user.
	 *
	 * @return SuperUser Object
	 */
	public SuperUser getSuperUser() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getSuperUser();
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
	public boolean isFavouriteChannel(final int favouriteUserID, final Service dvbService)
			throws InvalidParameterException {
		if (favouriteUserID < 0) {
			throw new InvalidParameterException(0, "Invalid favourite User");
		}

		if (dvbService == null) {
			throw new InvalidParameterException(0, "Null Service object");
		}

		final int channelNum = ((DVBServiceImpl) dvbService)
				.getServiceChannelNumber();

		return natIsFavouriteChannel(favouriteUserID, channelNum);
	}

	public int getUserOfFavouriteChannel(final Service dvbService)
			throws InvalidParameterException, NoSuchElementException {

		int userID = ILLEGAL_USER;

		if (dvbService == null) {
			throw new InvalidParameterException(0, "Null Service object");
		}

		final int channelNum = ((DVBServiceImpl) dvbService).getServiceChannelNumber();

		userID = natGetUserIdOfFavCh(channelNum);

		if (userID == ILLEGAL_USER) {
			throw new NoSuchElementException("service is not found in favourite service list");
		}

		return userID;
	}

	/**
	 * @see UserManager for more information
	 */
	public UserList getUsersOfFavouriteChannel(final Service dvbService)
			throws InvalidParameterException, NoSuchElementException, PersistentStoreException
			 {
			 int channelNum;

		if (dvbService == null) {
			throw new InvalidParameterException(0, "Null Service object");
		}
		channelNum = ((DVBServiceImpl) dvbService).getServiceChannelNumber();

		return new UserListImpl(channelNum);
	}

	/**
	 * Get a reference to an iterator object that can be used to iterate through
	 * the available list of users.
	 *
	 * @return the UserList object
	 */
	public UserList getUserList() throws PersistentStoreException {
		return new UserListImpl();
	}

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
	public boolean isServiceBlocked(final Service service)
			throws InvalidParameterException {

		if (service == null) {
			throw new InvalidParameterException(0, "Null service object");
		}

		final int channelNum = ((DVBServiceImpl) service).getServiceChannelNumber();

		return natIsBlocked(channelNum);
	}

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
	public boolean isOtherNetworkServiceStored(final Service service)
			throws InvalidParameterException {

		if (service == null) {
			throw new InvalidParameterException(0, "Null Service Object");
		}

		return natIsOtherNetworkServiceAdded((DVBServiceLocatorImpl) service
				.getServiceLocator(), service.getServiceType());
	}

	/**
	 * Refresh the favourite service list for the given refresh mode
	 *
	 * @param refreshMode
	 *            Type of the favorite list refresh mode
	 *              (FAVOURITE_LIST_REFRESH_ON_BAT_UPDATE)
	 *
	 * @throws InvalidParameterException
	 *             If the refresh Mode is invalid
	 * @throws PersistentStoreException
	 *             If the favorite service list cannot be refreshed on the
	 *             pesistent store
	 */
	public void refreshFavouriteServiceList(final byte refreshMode)
			throws InvalidParameterException, PersistentStoreException {
		if (refreshMode != FAVOURITE_LIST_REFRESH_ON_BAT_UPDATE &&
			refreshMode != FAVOURITE_LIST_REFRESH_ON_FTA_UPDATE) {
			throw new InvalidParameterException(0,
					"Invalid Favourite Service List Refresh Mode");
		}

		if (natRefreshServiceList(refreshMode, DVBServiceFilter.FAVOURITE) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.OPERATION_FAILED,
					"Unable to refersh the favourite service list in persistent store");
		}
	}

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
     *              PROFILE_SERVICE or
     *              BLOCK
     * Note: Blocked service refresh will be supported only for 
     * skipped service update for super user only.
     * @throws InvalidParameterException
     *             If the refresh Mode or source type is invalid
     * @throws PersistentStoreException
     *             If the service list cannot be refreshed
     *              on the pesistent store
     */
    public void refreshServiceList(final byte refreshMode, final int sourceType)
            throws IllegalArgumentException, PersistentStoreException {

        if ((refreshMode < LIST_REFRESH_ON_BAT_UPDATE) ||
            (refreshMode > LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE) ||
            (sourceType  < DVBServiceFilter.BLOCK) ||
            (sourceType  > DVBServiceFilter.PROFILE_SERVICE)) {
            throw new IllegalArgumentException();
        }

        if (natRefreshServiceList(refreshMode, sourceType) != JNI.OK) {
            throw new PersistentStoreException(
                    PersistentStoreException.OPERATION_FAILED,
                    "Unable to refersh the service list in persistent store");
        }
    }

	private class ViewingTimeInfoHandler {

		private Vector notifyViewingTimeInfoList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;


		public void notifyViewingTimeStatus(final int status) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < notifyViewingTimeInfoList.size(); i++) {
				final ViewingTimeStatusEvent event = new ViewingTimeStatusEventImpl(
						status);
				// Notification to EPG that service list has been updated.
				if (((AbstractListener) (notifyViewingTimeInfoList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((ViewingTimeListener) ((AbstractListener) (notifyViewingTimeInfoList
							.elementAt(i))).getListener()))
							.notifyViewingTimeStatus(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifyViewingTimeInfoList);
				if (notifyViewingTimeInfoList.size() == 0) {
					natSetViewingTimeStatusCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public ViewingTimeInfoHandler() {
			notifyViewingTimeInfoList = new Vector(0, 5);
		}
		public void addViewingTimeListener(final ViewingTimeListener listener)
				throws OperationNotSupportedException, NullPointerException {
			AbstractListener abstractListenerObj = null;

			if (notifyViewingTimeInfoList.size() == 0) {
				natSetViewingTimeStatusCallback(this);
			}
			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyViewingTimeInfoList, listener))) {
				notifyViewingTimeInfoList.addElement(abstractListenerObj);
			}

		}

		public void removeViewingTimeListener(final ViewingTimeListener listener)
				throws OperationNotSupportedException, NullPointerException {
			if (notifyViewingTimeInfoList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(notifyViewingTimeInfoList,
								listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifyViewingTimeInfoList
								.removeElement(abstractListenerObj);
					}
				}

				if (notifyViewingTimeInfoList.size() == 0) {
					natSetViewingTimeStatusCallback(null);
				}
			}
		}
	}

	public void addViewingTimeListener(final ViewingTimeListener listener) {
		if (listener == null) {
			throw new NullPointerException();
		}
		if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_VIEWING_TIME_INFO_MASK) == false) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
		}
		if (viewingTimeInfoHandler == null) {
			viewingTimeInfoHandler = new ViewingTimeInfoHandler();
		}
		viewingTimeInfoHandler.addViewingTimeListener(listener);
	}

	/*
	 * Method will remove the Service List Update listener.
	 */
	public void removeViewingTimeListener(final ViewingTimeListener listener) {
		if (listener == null) {
			throw new NullPointerException();
		}
		if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_VIEWING_TIME_INFO_MASK) == false) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
		}
		if (viewingTimeInfoHandler != null) {
			viewingTimeInfoHandler.removeViewingTimeListener(listener);
		}
	}
	public int getViewingTimeStatus() throws OperationNotSupportedException {
		if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_VIEWING_TIME_INFO_MASK) == false) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
		}
		return natGetViewingTimeStatus();
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.user.UserManager#createWishListItem(com.nds.epg.appbase.Locator)
	 */
	public WishListItem createWishListItem(final Locator locator) throws IllegalArgumentException,
		InvalidLocatorException {
		//[FEATURE_WISHLIST_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (locator == null) {
				throw new IllegalArgumentException();
			}

			switch (locator.getType()) {
				case Locator.LOCATOR_TYPE_DVB_EVENT:
				case Locator.LOCATOR_TYPE_DVB_REF_EVENT:
				case Locator.LOCATOR_TYPE_DVB_TS_EVENT:
				case Locator.LOCATOR_TYPE_XTV_EVENT:
				case Locator.LOCATOR_TYPE_IP_EVENT:
				case Locator.LOCATOR_TYPE_HND_OBJECT:
				case Locator.LOCATOR_TYPE_GROUP_CONTENT:
					return new WishListItemImpl(locator);
					//no break
				default:
					throw new InvalidLocatorException(0, "Invalid Locator Type.");
			}
		}
		else
		//[FEATURE_WISHLIST_END]//
		{
			throw new FeatureNotSupportedException(
				FeatureNotSupportedException.FEATURE_WISHLIST);
		}
	}

//[FEATURE_WISHLIST_START]//
	protected static void throwWishListException(final int retVal)
			throws WishListException {
		switch (retVal) {
		case JNI.OK:
			break;
		case WishListException.FAILED:
		default:
			throw new WishListException(WishListException.FAILED);
		}
	}
//[FEATURE_WISHLIST_END]//

	//[FEATURE_DUPM_SUPPORT_START]//
	public UserProfileProvider getUserProfileProvider() {
		if (this.provider == null) {
			this.provider = new UserProfileProviderImpl();
		}
		return this.provider;
	}
	//[FEATURE_DUPM_SUPPORT_END]//

	/* Native methods */

	private static native boolean natIsFavouriteChannel(int favouriteUserID,
			int channelNumber);

	private static native boolean natIsBlocked(int channelNum);

	private static native int natGetUserIdOfFavCh(int channelNum);

	private static native boolean natIsOtherNetworkServiceAdded(
			DVBServiceLocatorImpl serviceLocatorImpl, int serviceType);


	private static native void natSetViewingTimeStatusCallback(
			ViewingTimeInfoHandler viewingTimeInfoHandler);

	private static native int natGetViewingTimeStatus();

	/**
	 * Native method to Refresh the serivce list
	 *
	 * @param refreshMode -
	 *            Refresh Mode
	 *            sourceType
	 */
	private static native int natRefreshServiceList(
			byte refreshMode, int sourceType);
}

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
 *  File Name           :  OtherNetworkServicesListImpl.java              		*
 *  Author              :  Ramaraj Bijur		                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various User Service			*
 *  					    	        										*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   baskara  $$Date:   Jul 02 2007 14:33:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.user;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.OtherNetworkServiceList;
import com.nds.epg.user.User;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.UserProfileInfo;
import com.nds.epg.user.ViewingTimeInformation;
import com.nds.epg.user.WishList;
import com.nds.epg.user.WishListException;
import com.nds.epg.si.service.DVBService;

/**
 * This interface is used to iterate through the favourite users list. The Id of
 * the Favourite user is filled in automatically. The application will have to
 * only set the name for the Favourite User.
 *
 */
public class UserImpl implements User {

    /*Bit 0 MASK Constant for default */
    private static final int COMMIT_NONE_MASK = 0x0000;

    /*Bit 1 MASK Constant for commit Favourite list */
    private static final int COMMIT_USER_FAV_MASK = 0x0001;

    /*Bit 2 MASK Constant for commit User data */
    private static final int COMMIT_USER_DATA_MASK = 0x0002;

    /*Bit 3 MASK Constant for commit user property surfmode */
    private static final int COMMIT_PROFILE_SURF_MODE_MASK = 0x0004;

    /* Bit 4 MASK Constant for commit user property parental rating */
    private static final int COMMIT_PROFILE_PARENTAL_RATING_MASK = 0X008;

    /* Bit 5 MASK Constant for commit user property viewing time info */
    public static final int COMMIT_PROFILE_VIEWING_TIME_INFO_MASK = 0X010;

//[FEATURE_WISHLIST_START]//
    /* Bit 6 MASK Constant for commit Wish List */
    public static final int COMMIT_USER_WISHLIST_MASK = 0x020;
//[FEATURE_WISHLIST_END]//

    /*Bit 7 MASK Constant for commit reset the User data */
    private static final int COMMIT_USER_DATA_RESET_MASK = 0x040;

    /**
    * Constant value for userid 0
    */
    private static final int USER_ID_0 = 0;

    /**
    * Constant value for userid 1
    */
    private static final int USER_ID_1 = 1;

    /**
    * Constant value for userid 2
    */
    private static final int USER_ID_2 = 2;

    /**
    * Constant value for userid 3
    */
    private static final int USER_ID_3 = 3;

    /**
    * Constant value for userid 4
    */
    private static final int USER_ID_4 = 4;

	/**
	 * Wish list Item arrays
	 */
	protected Object[] wishList;

	/**
	 * Name of the favourite user list
	 */
	protected String userName;

	/**
	 * Favourite service list retrieved
	 */
	protected FavouriteServiceList favServiceList;

	/**
	 * Viewing Time Information retrieved
	 */
	protected ViewingTimeInformation viewingTimeInfo;

	/**
	 * ID of the favourite user list
	 */
	protected int userID;

	/**
	 * SurfMode of the user list
	 */
	protected int surfMode;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * ParentalRating of the user list
	 */
	protected int parentalRating;

	/**
	 *
	 *
	 */
	public UserImpl() {
		userName = new String();
		favServiceList = null;
		viewingTimeInfo = new ViewingTimeInformationImpl();
		surfMode = UserProfileInfo.SURF_MODE_ALL;
		commitMask = COMMIT_NONE_MASK;
		this.userID = JNI.ERROR;
		this.wishList = null;
	}

	/**
	 *
	 * @param userID
	 */
	public UserImpl(final int userID) {
		userName = new String();
		favServiceList = null;
		viewingTimeInfo = new ViewingTimeInformationImpl();
		surfMode = UserProfileInfo.SURF_MODE_ALL;
		commitMask = COMMIT_NONE_MASK;
		this.userID = userID;
		this.wishList = null;
	}

	public int getID() {
		return userID;
	}

	public void setID(final int userID) {
		 this.userID = userID;
	}

	public String getName() {
		return this.userName;
	}

	public void setName(final String userName) throws InvalidParameterException {
		if (userName == null) {
			throw new InvalidParameterException(0, "Invalid Favourite Name");
		}
		this.userName = userName;
		commitMask |= COMMIT_USER_DATA_MASK;
	}

	public void resetName() {
		commitMask |= COMMIT_USER_DATA_RESET_MASK;
	}

	public ServiceList getFavouriteServiceList(final FavouriteServiceListFilter filter)
			throws PersistentStoreException, InvalidParameterException {

		if (filter == null) {
			throw new InvalidParameterException(0, "Null filter Object");
		}

		// If list is beign created first time OR a different filter object is
		// used to retrieve the list, then create a new instance of the list
			favServiceList = (FavouriteServiceList) new FavouriteServiceListImpl(
					this.userID, filter);
		return favServiceList;
	}

	public void setFavouriteServiceList(final ServiceList favServiceList)
			throws InvalidParameterException, InvalidFilterException {

		if (favServiceList == null) {
			throw new InvalidParameterException(0, "Null service list object");
		}
		if (((FavouriteServiceListFilterImpl) ((FavouriteServiceListImpl) favServiceList)
				.getFilter()).getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE) {

			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					"Incorrect usage of filterType");
		}
		this.favServiceList = (FavouriteServiceList) favServiceList;
		commitMask |= COMMIT_USER_FAV_MASK;
	}

	public WishList getWishList() throws WishListException {
		//[FEATURE_WISHLIST_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new WishListImpl(this.userID);
		} else
		//[FEATURE_WISHLIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_WISHLIST);
		}
	}

	public void setWishList(final WishList wishList) throws IllegalArgumentException {
		//[FEATURE_WISHLIST_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (wishList == null) {
				throw new IllegalArgumentException();
			}

			this.wishList = ((WishListImpl) wishList).getWishListObjectArray();
			commitMask |= COMMIT_USER_WISHLIST_MASK;
		} else
		//[FEATURE_WISHLIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_WISHLIST);
		}
	}

	public void copyFrom(final int userID) throws InvalidParameterException,
			PersistentStoreException {

		// Is favourite user ID. the upper range of the favourite user id is
		// checked in the native layer
		if (userID == UserManager.ALL_USER) {
			throw new InvalidParameterException(0,
					"cannot copy from super user with all favourite service list");
		}
		if ((userID < 0) || (this.getID() == userID)) {
			throw new InvalidParameterException(0, "Invalid favourite user id");
		}

		// Get from PersistentStore the service list
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.cloneUser(userID, this);
	}

	public void commit() throws PersistentStoreException {

		//[FEATURE_WISHLIST_START]//
		// If the commit mask set is for WishList, then set the Wish List for
		// user.
		if ((commitMask & COMMIT_USER_WISHLIST_MASK) == COMMIT_USER_WISHLIST_MASK) {
			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.setWishList(this.wishList);
		}
		if (commitMask != (commitMask & COMMIT_USER_WISHLIST_MASK))
		//[FEATURE_WISHLIST_END]//
		{
			/*
			 * If there are no services set as favourite, the default list
			 * should be stored. This is because, if the user simply sets the
			 * name without setting any favourite services, the engine should
			 * still allow him to commit.
			 */
			// Set the favourites for the given user
			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.setUser(this, favServiceList);
		}
		commitMask = COMMIT_NONE_MASK;
		this.wishList = null;
	}

	public ServiceList getOtherNetworkServicesList(final int userServiceListType,
			final DVBServiceFilter filter) throws InvalidServiceFilterException {
		final OtherNetworkServicesListImpl onsList = new OtherNetworkServicesListImpl(
				OtherNetworkServiceList.STORE_LIST_TYPE, filter,
				userServiceListType);
		return onsList;
	}

	public void commitOtherNetworkServicesList(
			final ServiceList otherNetworkServiceList)
			throws PersistentStoreException, InvalidParameterException {

		if(otherNetworkServiceList == null) {
			throw new InvalidParameterException(0,
					"Invalid otherNetworkServiceList to set");
		}

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setOtherNetworkServiceList((OtherNetworkServiceList) otherNetworkServiceList);
	}

	public void rollbackOtherNetworkServicesList()
		throws PersistentStoreException 	{

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
			.rollbackOtherNetworkServiceList ();

	}
    public int getSurfMode(){

        return this.surfMode;
    }

    public void setSurfMode(final int surfMode){

        if ((surfMode < UserProfileInfo.SURF_MODE_ALL)
                || (surfMode > UserProfileInfo.SURF_MODE_FAVOUTIRE)) {
            throw new IllegalArgumentException("Invalid surfMode ");
        }
        this.surfMode = surfMode;
        commitMask |= COMMIT_PROFILE_SURF_MODE_MASK;
    }

    public int getIDMask(){

        int userMaskID = DVBService.USER_ID_1;

        switch(this.userID){

        case USER_ID_0:
            userMaskID = DVBService.USER_ID_1;
            break;

        case USER_ID_1:
            userMaskID = DVBService.USER_ID_2;
            break;

        case USER_ID_2:
            userMaskID = DVBService.USER_ID_3;
            break;

        case USER_ID_3:
            userMaskID = DVBService.USER_ID_4;
            break;

        case USER_ID_4:
            userMaskID = DVBService.USER_ID_5;
            break;

        default:
            break;

        }
        return userMaskID;
    }

    public int getParentalRating() throws OperationNotSupportedException {
        if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
                .isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_PARENTAL_RATING_MASK) == false) {
            throw new OperationNotSupportedException(
                    OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
        }
        return this.parentalRating;
    }
    public void setParentalRating(final int parentalRating)
            throws OperationNotSupportedException, IllegalArgumentException {
        if ((parentalRating < 0)
                || (parentalRating > ClientProfile.getInstance()
                        .getClientMaxParentalRating())) {
            throw new IllegalArgumentException();
        }
        if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
                .isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_PARENTAL_RATING_MASK) == false) {
            throw new OperationNotSupportedException(
                    OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
        }
        this.parentalRating = parentalRating;
        commitMask |= COMMIT_PROFILE_PARENTAL_RATING_MASK;
    }
    public ViewingTimeInformation getViewingTimeInformation()
            throws OperationNotSupportedException {
        if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
                .isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_VIEWING_TIME_INFO_MASK) == false) {
            throw new OperationNotSupportedException(
                    OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
        }
        return this.viewingTimeInfo;
    }
    public void setViewingTimeInformation(final ViewingTimeInformation information)
            throws OperationNotSupportedException, NullPointerException {
        if (information == null) {
            throw new NullPointerException();
        }
        if (((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
                .isValidUserProfileProperty(UserImpl.COMMIT_PROFILE_VIEWING_TIME_INFO_MASK) == false) {
            throw new OperationNotSupportedException(
                    OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_PROFILE);
        }
        this.viewingTimeInfo = information;
        commitMask |= COMMIT_PROFILE_VIEWING_TIME_INFO_MASK;
    }
}

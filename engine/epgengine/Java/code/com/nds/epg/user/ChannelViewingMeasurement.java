/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.user                                     *
 *  File Name           :  ChannelViewingMeasurement.java                       *
 *  Author              :  Vijay P                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to provide Auto Favourite Services, using  *
 *                         Statistics Engine.                                   *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:     $$Author:            $$Date:                                 *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.user;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_AUTO_FAVOURITES_START]//
import com.nds.core.epg.user.ChannelViewingMeasurementImpl;
//[FEATURE_AUTO_FAVOURITES_END]//
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <CODE>ChannelViewingMeasurement</CODE> is singleton class, which provides
 * user list of most viewed channels. Statistic Engine component which runs in
 * background, measures the user's TV viewing experience. And also while
 * Statistics Engine is running, user can specify what all services/genres have to be
 * suppressed from being measured.
 */
public abstract class ChannelViewingMeasurement {

	/**
	 * Object of this class reference.
	 */
	private static ChannelViewingMeasurement _Instance = null;

	/* Constant used for Feature Diversity implementation. */
	public static final boolean featureEnabled = true;

	/**
	 * Method to get the single instance of this class.
	 * 
	 * @return ChannelViewingMeasurement
	 *            single object of ChannelViewingMeasurement
	 */
	public static ChannelViewingMeasurement getInstance() {
//[FEATURE_AUTO_FAVOURITES_START]//
		if(featureEnabled) {
			if (_Instance == null) {
				_Instance = new ChannelViewingMeasurementImpl();
			}
			return _Instance;
		} else 
//[FEATURE_AUTO_FAVOURITES_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_AUTO_FAVOURITES);
		}
	}

	/**
	 * Method to trigger Statistics Engine to enable/disable the channel viewing
	 * measurement. Once disabled previous stored information cann't be
	 * retrieved. New data will be added only after enabeling.
	 * 
	 * @param enable
	 *            true to enable the measuring, false otherwise.
	 */
	public abstract void enable(boolean enable) throws PersistentStoreException;

	/**
	 * Method to get the enabled status.
	 * 
	 * @return boolean
	 *          true if enabled, false otherwise.
	 */
	public abstract boolean isEnabled();

	/**
	 * Method provides option to the user to include one or more services into
	 * Statistics Engine's suppression list, so that these channel will not be
	 * measured for privacy reason.
	 * 
	 * @param autoFavSuppressedServices
	 *            Suppression list as servicelocator array
	 * @throws PersistentStoreException
	 *            thrown if either Service Suppression List could not be set to Statistics Engine or
	 *            it couldn't be written in to NVRAM.
	 * @throws IllegalArgumentException
	 *			  thrown if autoFavSuppressedServices is null.
	 */
	public abstract void setServiceSuppressionList(ServiceLocator[] autoFavSuppressedServices) 
							throws PersistentStoreException, IllegalArgumentException;

	/**
	 * Method to retrieve service suppression list set to Statistics Engine.
	 * 
	 * @return ServiceLocator[]
	 *            Auto Favorite Service Suppression list.
	 * @throws PersistentStoreException
	 *            thrown if Service Suppression List could not be retrieved from NVRAM.
	 */
	public abstract ServiceLocator[] getServiceSuppressionList() 
							throws PersistentStoreException;

	/**
	 * Method provides option to the user to include one or more service genre
	 * into Statistics Engine's suppression list, so that channels of these genre 
	 * will not be measured for privacy reason.
	 * 
	 * @param autoFavSuppressedGenres
	 *            Genre Suppression list as ServiceCategory object.
	 * @throws PersistentStoreException
	 *            thrown if either Genre Suppression List could not be set to Statistics Engine or
	 *            it couldn't be written in to NVRAM.
	 * @throws IllegalArgumentException
	 *			  thrown if autoFavSuppressedGenres is null.
	 */
	public abstract void setGenreSuppressionList(ServiceCategory autoFavSuppressedGenres) 
							throws PersistentStoreException, IllegalArgumentException;

	/**
	 * Method to retrieve genre suppression list set to Statistics Engine.
	 * 
	 * @return ServiceCategory
	 *            Auto Favorite Genre Suppression list.
	 * @throws PersistentStoreException
	 *            thrown if Genre Suppression List could not be retrieved from NVRAM.
	 */
	public abstract ServiceCategory getGenreSuppressionList() 
							throws PersistentStoreException;

}

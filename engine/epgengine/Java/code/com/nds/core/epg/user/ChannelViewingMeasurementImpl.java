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
 *  Task/Module Name    :  com.nds.core.epg.user                                *
 *  File Name           :  ChannelViewingMeasurementImpl.java                   *
 *  Author              :  VijayP                                               *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to provide services related to Auto        *
 *                         Favourite Services, using Statistics Engine.         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:     $$Author:            $$Date:                                 *
 *                                                                              *
 ********************************************************************************/

//[FEATURE_AUTO_FAVOURITES_START]//
package com.nds.core.epg.user;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.ChannelViewingMeasurement;

public class ChannelViewingMeasurementImpl extends ChannelViewingMeasurement {

	/**
	 * Boolean member to indicate enable/disable status of channel viewing
	 * measurement.
	 */
	private boolean isEnabled;

	/**
	 * Maximum size of suppressed service list.
	 */
	private static final int MAX_SUPPRESSED_SERVICE_LIST_SIZE = natGetMaxSuppressedSvcListSize();

	/* Constant used for Feature Diversity implementation. */
	public static final boolean featureEnabled = true;

	/**
	 * Default constructor 
	 */
	public ChannelViewingMeasurementImpl() {
		this.isEnabled = natIsAutoFavouritesEnabled();
	}

	public void enable(final boolean enable)  throws PersistentStoreException {
		if(natEnableAutoFavourites(enable) == JNI.ERROR) {
			throw new PersistentStoreException(PersistentStoreException.OPERATION_FAILED);
		}

		this.isEnabled = enable;
	}

	/**
	 * Method to get the enabled status.
	 */
	public boolean isEnabled() {
		return this.isEnabled;
	}

	/**
	 * Method to set service suppression list to Statistics Engine.
	 */
	public void setServiceSuppressionList(final ServiceLocator[] autoFavSuppressedServices) 
							throws PersistentStoreException, IllegalArgumentException {
		if((autoFavSuppressedServices == null) || 
			(autoFavSuppressedServices.length > MAX_SUPPRESSED_SERVICE_LIST_SIZE)) {
			throw new IllegalArgumentException();
		}
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setAutoFavServiceSuppressionList(autoFavSuppressedServices);
	}

	/**
	 * Method to retrieve service suppression list set to Statistics Engine.
	 */
	public ServiceLocator[] getServiceSuppressionList() 
							throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getAutoFavServiceSuppressionList();
	}

	/**
	 * Method to set genre suppression list to Statistics Engine.
	 */
	public void setGenreSuppressionList(final ServiceCategory autoFavSuppressedGenres) 
							throws PersistentStoreException, IllegalArgumentException {
		if(autoFavSuppressedGenres == null) {
			throw new IllegalArgumentException();
		}
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setAutoFavGenreSuppressionList(autoFavSuppressedGenres);
	}

	/**
	 * Method to retrieve genre suppression list set to Statistics Engine.
	 */
	public ServiceCategory getGenreSuppressionList() 
							throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getAutoFavGenreSuppressionList();
	}

/* Native Functions */

	private static native int natEnableAutoFavourites(boolean enable);

	private static native boolean natIsAutoFavouritesEnabled();

	private static native int natGetMaxSuppressedSvcListSize();
}
//[FEATURE_AUTO_FAVOURITES_END]//
/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  UpdateManager.java                   				*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.core.epg.resourcepool.ResourcePool;
import com.nds.core.FeatureNotSupportedException;


/**
 * The UpdateManager is responsible for managing the girgit related features
 * This includes dynamic updates,Themes,ODU and handling resolution,language
 * change on girgit resources.Notifications are provided on arrival of new
 * updates and for the changes in the Girgit resourcepool status.
 */

public abstract class UpdateManager {

	/*Status Categories*/
	/**
	 * status fail.
	 */
	public static final int STATUS_FAILURE			= -1;

	/**
	 *status success.
	 */
	public static final int STATUS_SUCCUESS 		= 0;

	/**
	 *status pending.
	 */
	public static final int STATUS_PENDING 			= 1;

	/**
	 *status partial.
	 *signifies partial fetch of data requested
	 *returned when theme catalog is partially fetched
	 */
	public static final int STATUS_PARTIAL 			= 2;

	/**
	 * instance of the GirgitManager.
	 */
	private static UpdateManager _Instance = null;

	public static final boolean featureEnabled = true;

	/**
	 * Method returns Singleton UpdateManager handle for the application.
	 *
	 * @return an Instance of the UpdateManager.
	 */
	public static UpdateManager getInstance() {
		//[FEATURE_GIRGIT_MANAGER_START]//
		if (featureEnabled) {
			if (_Instance == null) {
				_Instance = new UpdateManagerImpl();
			}
			return _Instance;
		} else
		//[FEATURE_GIRGIT_MANAGER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_GIRGIT_MANAGER);
		}
	}

	/**
	 * This method registers a listener with the UpdateManager for Girgit
	 * update notifications.Application will get notifications on arrival
	 * of update [DU / Theme Update].
	 *
	 * @param listener
	 *            GirgitUpdateListener object.
	 *
	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null
	 */
	public abstract void addGirgitUpdateListener(GirgitUpdateListener listener) throws IllegalArgumentException;

	/**
	 * This method registers a listener with the UpdateManager for Girgit resourcepool
	 * status.GirgitResourcePoolStatusListener gives notifications when there is any change
	 * in the resource pool status(RP_READY <--> RP_NOT_READY).Resourcepool should be accessed
	 * only after receiving the status as RP_READY else the behavior is unpredictable.
	 *
	 * @param listener
	 *            GirgitActivityStatusListener object.
	 *
	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null
	 */
	public abstract void addGirgitResourcePoolStatusListener(GirgitResourcePoolStatusListener listener) throws IllegalArgumentException;

	/**
	 * Deregister the listener for GirgitUpdateListener.
	 *
	 * @param listener
	 *            GirgitUpdateListener object.
	 *
 	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null
	 */
	public abstract void removeGirgitUpdateListener(GirgitUpdateListener listener) throws IllegalArgumentException;

	/**
	 * Deregister the listener for GirgitActivityStatusListener.
	 *
	 * @param listener
	 *            GirgitActivityStatusListener object.
	 *
	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null
	 */
	public abstract void removeGirgitResourcePoolStatusListener(GirgitResourcePoolStatusListener listener) throws IllegalArgumentException;

	/**
	 * To get the Active ResourcePool Object.
	 *
	 * @return ResourcePool
	 *			Active ResourcePool Object.
	 *
	 * @throws GirgitException
	 *		RESOURCEPOOL_NOT_READY - thrown if handling Girgit updates is not yet complete. ResourcePool is not ready now.
	 *					Once ResourcePool is ready, notification will be sent via GirgitResourcePoolStatusListener
	 *
	 */
	public abstract ResourcePool getGirgitResourcePool() throws GirgitException;

}


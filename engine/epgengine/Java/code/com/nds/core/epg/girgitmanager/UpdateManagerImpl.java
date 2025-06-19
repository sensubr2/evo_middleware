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
 *  File Name           :  UpdateManagerImpl.java                  				*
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

//[FEATURE_GIRGIT_MANAGER_START]//
package com.nds.core.epg.girgitmanager;

import java.util.Vector;
import com.nds.core.epg.resourcepool.ResourcePool;
import com.nds.epg.appbase.JNI;

/**
 * The UpdateManager is responsible for managing the girgit related features
 * This includes dynamic updates,Themes,ODU and handling resolution,language
 * change on girgit resources.Notifications are provided on arrival of new
 * updates and for the changes in the Girgit resourcepool status.
 */

public class UpdateManagerImpl extends UpdateManager {

	/**
	 * Handler to Girgit Update Listener
	 */
	private GirgitUpdateHandler girgitUpdateHandler = null;

	/**
	 * Handler to Girgit Activity Status Listener
	 */
	private GirgitResourcePoolStatusHandler girgitResourcePoolStatusHandler = null;


	public void addGirgitResourcePoolStatusListener(final GirgitResourcePoolStatusListener listener) throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("");
		}

		if (girgitResourcePoolStatusHandler == null) {
			girgitResourcePoolStatusHandler = new GirgitResourcePoolStatusHandler();
		}

		girgitResourcePoolStatusHandler.addListener(listener);

	}

	public void removeGirgitResourcePoolStatusListener(final GirgitResourcePoolStatusListener listener) throws IllegalArgumentException{

		if (listener == null) {
			throw new IllegalArgumentException("");
		}

		if (girgitResourcePoolStatusHandler != null) {
			girgitResourcePoolStatusHandler.removeListener(listener);
		}
	}

	public void addGirgitUpdateListener(final GirgitUpdateListener listener) throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("");
		}

		if (girgitUpdateHandler == null) {
			girgitUpdateHandler = new GirgitUpdateHandler();
		}

		girgitUpdateHandler.addListener(listener);

	}

	public void removeGirgitUpdateListener(final GirgitUpdateListener listener) throws IllegalArgumentException{

		if (listener == null) {
			throw new IllegalArgumentException("");
		}

		if (girgitUpdateHandler != null) {
			girgitUpdateHandler.removeListener(listener);
		}
	}

	/*********************************************************/
	/* Girgit ResourcePool Status Handler */
	/*********************************************************/
	private class GirgitResourcePoolStatusHandler {

		/**
		 *
		 */
		private Vector notifyGirgitRPStatusListenerList = null;

		/**
		 *
		 */
		public void girgitRPStatusEvent(final byte resourcePoolStatus) {

			final ResourcePool resourcePool = new ResourcePool();
			natGetGirgitResourcePool(resourcePool);

			for (int i = 0; i < notifyGirgitRPStatusListenerList.size(); i++) {
				((GirgitResourcePoolStatusListener) notifyGirgitRPStatusListenerList
						.elementAt(i)).notifyResourcePoolStatus(resourcePool,resourcePoolStatus);
			}
		}

		/**
		 * Constructor that constructs GirgitActivityStatus Handler object
		 */
		public GirgitResourcePoolStatusHandler() {
			notifyGirgitRPStatusListenerList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for handling GirgitActivityStatus events.
		 */
		public void addListener(final GirgitResourcePoolStatusListener listener) {

			if (notifyGirgitRPStatusListenerList.size() == 0) {
				natSetGirgitResourcePoolStatusCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyGirgitRPStatusListenerList.contains(listener)) {
				notifyGirgitRPStatusListenerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling GirgitActivityStatus events
		 *
		 */
		public void removeListener(final GirgitResourcePoolStatusListener listener) {

			if (notifyGirgitRPStatusListenerList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyGirgitRPStatusListenerList.contains(listener)) {
					notifyGirgitRPStatusListenerList.removeElement(listener);
				}

				if (notifyGirgitRPStatusListenerList.size() == 0) {
					natSetGirgitResourcePoolStatusCallback(null);
				}
			}
		}
	}

	/*********************************************************/
	/* Girgit Update Handler */
	/*********************************************************/
	private class GirgitUpdateHandler {

		/**
		 *
		 */
		private Vector notifyGirgitUpdateListenerList = null;

		/**
		 *
		 */
		public void girgitUpdateEvent(final int updateHandle) {

			try {
				final UpdateInfo updateInfo = new UpdateInfo(updateHandle);

				for (int i = 0; i < notifyGirgitUpdateListenerList.size(); i++) {
					((GirgitUpdateListener) notifyGirgitUpdateListenerList
							.elementAt(i)).notifyUpdate(updateInfo);
				}
			} catch (GirgitException e) {}
		}

		/**
		 * Constructor that constructs GirgitUpdateHandler object
		 */
		public GirgitUpdateHandler() {
			notifyGirgitUpdateListenerList = new Vector(0,5);
		}

		/**
		 * Method to register the listener for handling GirgitUpdate events.
		 */
		public void addListener(final GirgitUpdateListener listener) {

			if (notifyGirgitUpdateListenerList.size() == 0) {
				natSetGirgitUpdateCallback(this);
			}

			// add listener object to the list of listeners registered
			if (!notifyGirgitUpdateListenerList.contains(listener)) {
				notifyGirgitUpdateListenerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for handling GirgitUpdate events
		 *
		 */
		public void removeListener(final GirgitUpdateListener listener) {

			if (notifyGirgitUpdateListenerList.size() > 0) {

				// remove listener object from the list of listeners registered
				if (notifyGirgitUpdateListenerList.contains(listener)) {
					notifyGirgitUpdateListenerList.removeElement(listener);
				}

				if (notifyGirgitUpdateListenerList.size() == 0) {
					natSetGirgitUpdateCallback(null);
				}
			}
		}
	}

	public ResourcePool getGirgitResourcePool() throws GirgitException {

		final ResourcePool resPool = new ResourcePool();

		final int status = natGetGirgitResourcePool(resPool);

		if(status == JNI.ERROR)
		{
			throw new GirgitException(GirgitException.RESOURCEPOOL_BUSY);
		}
		else if(status == JNI.PARAM_ERROR)
		{
			throw new GirgitException(GirgitException.RESOURCEPOOL_NOT_AVAILABLE);
		}

		return resPool;
	}

	 private static native void natSetGirgitResourcePoolStatusCallback(
					GirgitResourcePoolStatusHandler girgitResourcePoolStatusHandler);

	 private static native void natSetGirgitUpdateCallback(
					GirgitUpdateHandler girgitUpdateHandler);

	 private static native int natGetGirgitResourcePool(ResourcePool resourcePool);

}
//[FEATURE_GIRGIT_MANAGER_END]//


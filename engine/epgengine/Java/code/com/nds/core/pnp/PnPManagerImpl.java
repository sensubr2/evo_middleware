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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  Proj.com.nds.core.PnP                  				*
 *  File Name           :  PnPManagerImpl.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device implementation class of PnPManager.Java                    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.pnp;

import java.util.Vector;

class PnPManagerImpl extends PnPManager {

	private PnPEventHandler pnpHandler = null;
	private PnPStorageDeviceEventHandler pnpStorageDeviceHandler = null;

	private class PnPEventHandler {

		/**
		 * Vector for PNP update event listener.
		 */
		private Vector notifyPnpUpdateEventListenerList = null;

		/* call back method for the native layer */
		public void event(int actionType, int deviceNum) {

			final PnPDevice pnpDeviceInfo = new PnPDeviceImpl();

			natGetPnpDeviceInfo(deviceNum, pnpDeviceInfo);

			final PnPDeviceStatusimpl pnpdevicestatus = new PnPDeviceStatusimpl(
					actionType, pnpDeviceInfo);

			for (int i = 0; i < notifyPnpUpdateEventListenerList.size(); i++) {
				((PnPDeviceConnectionListener) notifyPnpUpdateEventListenerList
						.elementAt(i))
						.pnpDeviceStatusChanged((PnPDeviceStatus) pnpdevicestatus);
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public PnPEventHandler() {
			notifyPnpUpdateEventListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyRegistered(
				PnPDeviceConnectionListener PnpListener) {
			boolean alreadyRegisterd = false;
			PnPDeviceConnectionListener listener = null;

			for (int i = 0; i < notifyPnpUpdateEventListenerList.size(); i++) {
				listener = (PnPDeviceConnectionListener) (notifyPnpUpdateEventListenerList
						.elementAt(i));

				if (PnpListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling PNP update event.
		 */
		public void addPnPEventListener(PnPDeviceConnectionListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyPnpUpdateEventListenerList.size() == 0) {
					natSetPnpCallback(pnpHandler);
				}
				notifyPnpUpdateEventListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling PNP event .
		 */
		public void removePnPEventListener(PnPDeviceConnectionListener listener) {
			if (notifyPnpUpdateEventListenerList.size() > 0) {
				notifyPnpUpdateEventListenerList.removeElement(listener);
				if (notifyPnpUpdateEventListenerList.size() == 0) {
					natSetPnpCallback(null);
				}
			}
		}
	}

	private class PnPStorageDeviceEventHandler {

		/**
		 * Vector for PNP update StorageDevice event listener.
		 */
		private Vector notifyPnpUpdateStorageDeviceEventListenerList = null;

		/* call back method for the native layer */
		public void event(int actionType, PnPDevice pnpDeviceInfo) {

			final PnPDeviceStatusimpl pnpdeviceInfo = new PnPDeviceStatusimpl(
					actionType, pnpDeviceInfo);

			for (int i = 0; i < notifyPnpUpdateStorageDeviceEventListenerList
					.size(); i++) {
				((PnPStorageDeviceListener) notifyPnpUpdateStorageDeviceEventListenerList
						.elementAt(i))
						.pnpStorageDeviceStatusChanged((PnPStorageDeviceStatus) pnpdeviceInfo);
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public PnPStorageDeviceEventHandler() {
			notifyPnpUpdateStorageDeviceEventListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyRegistered(
				PnPStorageDeviceListener PnPStorageDeviceListener) {
			boolean alreadyRegisterd = false;
			PnPStorageDeviceListener listener = null;

			for (int i = 0; i < notifyPnpUpdateStorageDeviceEventListenerList
					.size(); i++) {
				listener = (PnPStorageDeviceListener) (notifyPnpUpdateStorageDeviceEventListenerList
						.elementAt(i));

				if (PnPStorageDeviceListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling PNP update event.
		 */
		public void addPnPStorageDeviceEventListener(
				PnPStorageDeviceListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyPnpUpdateStorageDeviceEventListenerList.size() == 0) {
					natSetPnpCallback(pnpHandler);
				}
				notifyPnpUpdateStorageDeviceEventListenerList
						.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling PNP event .
		 */
		public void removePnPStorageDeviceEventListener(
				PnPStorageDeviceListener listener) {
			if (notifyPnpUpdateStorageDeviceEventListenerList.size() > 0) {
				notifyPnpUpdateStorageDeviceEventListenerList
						.removeElement(listener);
				if (notifyPnpUpdateStorageDeviceEventListenerList.size() == 0) {
					natSetPnpCallback(null);
				}
			}
		}
	}

	/*
	 * PNP Manager Constructor
	 */

	protected PnPManagerImpl() {
		pnpHandler = new PnPEventHandler();
		pnpStorageDeviceHandler = new PnPStorageDeviceEventHandler();
	}

	/**
	 * Register to listen for PNP event status notification .this listener will
	 * notify the arrival of PNP Event to application. <br>
	 * 
	 * @param listener
	 *            Object of PnPDeviceConnectionListener -
	 *            {@link com.nds.core.PnP.PnPDeviceConnectionListener}
	 */
	public void addPnPDeviceConnectionListener(
			PnPDeviceConnectionListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		pnpHandler.addPnPEventListener(listener);
	}

	/**
	 * De-Register the listener for PNP event status
	 * 
	 * @param listener
	 *            Object of PnPDeviceConnectionListener -
	 *            {@link com.nds.core.PnP.PnPDeviceConnectionListener}
	 */
	public void removePnPDeviceConnectionListener(
			PnPDeviceConnectionListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		pnpHandler.removePnPEventListener(listener);

	}

	/**
	 * Register to listen for PNP StorageDevice event status notification .this
	 * listener will notify the arrival of PNP StorageDevice Event to
	 * application. <br>
	 * 
	 * @param listener
	 *            Object of PnPStorageDeviceListener -
	 *            {@link com.nds.core.PnP.PnPStorageDeviceListener}
	 */
	public void addPnPStorageDeviceListener(PnPStorageDeviceListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		pnpStorageDeviceHandler.addPnPStorageDeviceEventListener(listener);
	}

	/**
	 * De-Register the listener for PNP StorageDevice event status
	 * 
	 * @param listener
	 *            Object of PnPStorageDeviceListener -
	 *            {@link com.nds.core.PnP.PnPStorageDeviceListener}
	 */
	public void removePnPStorageDeviceListener(PnPStorageDeviceListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		pnpStorageDeviceHandler.removePnPStorageDeviceEventListener(listener);

	}

	/**
	 * This gets the list of Pnp Device Information. If no element present it
	 * throughs NoSuchElementException.
	 * 
	 * @param listener
	 *            Object of PnPDevice - {@link com.nds.core.PnP.PnPDevice}
	 */

	public PnPDeviceList getPnPDeviceList() {
		return new PnPDeviceListimpl();
	}

	private static native void natSetPnpCallback(PnPEventHandler handler);

	private static native int natGetPnpDeviceInfo(int devNumber,
			PnPDevice pnpDeviceInfo);

}

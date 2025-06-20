/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNABrowseHandler.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   VijayP  $$Date:   $
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import java.util.Enumeration;
import java.util.Hashtable;

/**
 * The DLNABrowseHandler is a singleton class that is the central point for
 * controlling the functionality for browsing the media content in a DLNA
 * device.
 *
 * Application can browse for available content on a device in Home Network
 * using device browser which can be obtained by
 * {@link #getDeviceBrowser(DeviceBrowserSettings)}.
 */

public class DLNABrowseHandler {

	/* List of device browsers currently being used. */
	private Hashtable deviceBrowsersMap = null;

	/* Handler for Browse request status events. */
	private BrowseRequestStatusHandler browseRequestStatusHandler = null;

	/* Handler for playlist query response event. */
	private PlayListQueryResponseHandler playListQueryResponseHandler = null;

	/**
	 * Default constructor of the DLNABrowseHandler class.
	 */
	protected DLNABrowseHandler() {
		this.deviceBrowsersMap = new Hashtable();
		this.browseRequestStatusHandler = new BrowseRequestStatusHandler();
		this.playListQueryResponseHandler = new PlayListQueryResponseHandler();

	}

	/**
	 * Method to get a Device Browser to browse the selected DLNA device for
	 * media content.
	 *
	 * @param browserSettings
	 *            {@link DeviceBrowserSettings} contains the settings for the
	 *            Device browser, like Accept Language and Sort criteria.
	 *
	 * @return DLNADeviceBrowser Instance of DLNADeviceBrowser.
	 * @throws DLNAException
	 *             If it fails to create a Device Browser.
	 * @throws IllegalArgumentException
	 *             If given browserSettings object or DLNADevice set in it is null.
	 */
	public DLNADeviceBrowser getDeviceBrowser(
			DeviceBrowserSettings browserSettings) throws DLNAException,
			IllegalArgumentException {
		if (browserSettings == null) {
			throw new IllegalArgumentException();
		}

		if (browserSettings.getDLNADevice() == null) {
			throw new IllegalArgumentException();
		}
		DLNADeviceBrowser browser = null;
		final int deviceID = browserSettings.getDLNADevice().getDeviceID();
		/*
		 * Check if there already exists a device browser for the device
		 * requested for.
		 */
		browser = findDeviceBrowser(browserSettings.getDLNADevice());
		if (browser == null) {
			browser = new DLNADeviceBrowser(deviceID);
			final int browserHandle = browser.open(browserSettings);

			if (deviceBrowsersMap.isEmpty()){
				browseRequestStatusHandler.registerBrowseRequestListener();
				playListQueryResponseHandler
						.registerPlayListQueryResponseHandler();
		         }
         	deviceBrowsersMap.put(new Integer(browserHandle), browser);
		}

		return browser;
	}

	/**
	 * Method to close the device browser created for the given DLNA device.
	 * {@link DLNADevice} can be taken from the settings with which the device
	 * browser is created. {@link DeviceBrowserSettings#getDLNADevice()} gives
	 * the device for which browser is created.
	 *
	 * @param dlnaDevice
	 *            DLNA device whose browser shall be removed.
	 */
	public void removeDeviceBrowser(DLNADevice dlnaDevice)
			throws IllegalArgumentException {
		if (dlnaDevice == null) {
			throw new IllegalArgumentException();
		}

		final DLNADeviceBrowser browser = findDeviceBrowser(dlnaDevice);

		if (browser != null) {
			// Remove Browser from the list.
			deviceBrowsersMap.remove(new Integer(browser.getBrowserHandle()));
			// Close the browser.
			browser.close();
		}

		if (deviceBrowsersMap.isEmpty()){
			browseRequestStatusHandler.deregisterBrowseRequestListener();
			playListQueryResponseHandler.deRegisterPlayListQueryResponseHandler();
                }
	}

	private DLNADeviceBrowser findDeviceBrowser(DLNADevice dlnaDevice) {
		final Enumeration browsersList = deviceBrowsersMap.elements();
		DLNADeviceBrowser browser = null;
		boolean found = false;
		while (browsersList.hasMoreElements()) {
			browser = (DLNADeviceBrowser) browsersList.nextElement();
			if (browser.getDeviceID() == dlnaDevice.getDeviceID()) {
				found = true;
				break;
			}
		}

		if (!found) {
			browser = null;
		}
		return browser;
	}

	/**
	 * This is a private internal class to handle the Browse Response events.
	 */
	private class BrowseRequestStatusHandler {
		public void dispatchBrowseResponse(int browserHandle,
				int responseSlotIndex) {
			final DLNADeviceBrowser browser = (DLNADeviceBrowser) deviceBrowsersMap
					.get(new Integer(browserHandle));
			if (browser != null)
				browser.notifyBrowseResponse(responseSlotIndex);
		}

		protected BrowseRequestStatusHandler() {
			/* Nothing has to be done. */
		}

		public void registerBrowseRequestListener() {
			natSetBrowseStatusHandler(this);
		}

		public void deregisterBrowseRequestListener() {
			natSetBrowseStatusHandler(null);
		}
	}

        /*internal class to handle playlist query response*/
	private class PlayListQueryResponseHandler {

		public void dispatchPlayListQueryResponse(int browseSessionHandle,
				int queryStatus, int totalCount, int objectIndex) {

			final DLNADeviceBrowser browser = (DLNADeviceBrowser) deviceBrowsersMap
					.get(new Integer(browseSessionHandle));
			if (browser != null) {
				browser.notifyPlayListQueryResponse(queryStatus, totalCount, objectIndex);
			}
		}

		protected PlayListQueryResponseHandler() {
			/* Default Constructor */
		}

		private void registerPlayListQueryResponseHandler() {
			natSetPlayListQueryListener(this);
		}

		private void deRegisterPlayListQueryResponseHandler() {
			natSetPlayListQueryListener(null);
	}

	}

	/* Native methods. */
	private static native void natSetBrowseStatusHandler(
			BrowseRequestStatusHandler handler);

	private static native void natSetPlayListQueryListener(
			PlayListQueryResponseHandler handler);
}
//[FEATURE_MEDIA_EXTENDER_END]//
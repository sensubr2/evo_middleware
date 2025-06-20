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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNADeviceBrowser.java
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

import java.util.Hashtable;

/**
 * The DLNADeviceBrowser handles the browse operations on DLNA devices.
 *
 * Application can browse for available content on a device in Home Network
 * using {@link #browseRequest(BrowseRequestParams, BrowseResponseListener)}.
 */

public class DLNADeviceBrowser {
	/**
	 * Hashtable to store the browse requests.
	 */
	private Hashtable browseRequestTable = null;

	private DLNAPlayListQueryListener playListQueryListener;
	/**
	 * Browser settings.
	 */
	private DeviceBrowserSettings browserSettings;

	/**
	 * Handle for this Device Browser.
	 */
	private int browserHandle;

	/**
	 * Device ID of the device being browsed.
	 */
	private int deviceID;

	/**
	 * Default constructor.
	 */
	protected DLNADeviceBrowser() {
		// For restricting creation of object outside this package.
	}

	protected DLNADeviceBrowser(int deviceID) {
		this.browseRequestTable = new Hashtable();
		this.browserSettings = null;
		this.browserHandle = 0;
		this.deviceID = deviceID;
	}

	/**
	 * Get the current settings of the Device Browser.
	 *
	 * @return DeviceBrowserSettings Current settings of the Device Browser.
	 * 'null' will returned, if the settings are not set previously with this
	 * Device Browser.
	 */
	public DeviceBrowserSettings getBrowserSettings() {
		return this.browserSettings;
	}

	/**
	 * Set the settings of the Device Browser. This method can be used to modify
	 * the browser settings whenever required.
	 *
	 * @param browserSettings
	 *            Device Browser Settings
	 * @throws DLNAException
	 *             if Browser settings could not be applied.
	 * @throws IllegalArgumentException
	 *             browserSettings object set is null.
	 */
	public void setBrowserSettings(DeviceBrowserSettings browserSettings)
			throws DLNAException, IllegalArgumentException {
		if (browserSettings == null) {
			throw new IllegalArgumentException();
		}

		if (natSetBrowserSettings(browserSettings) != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.BROWSER_SETTINGS_FAILED);
		}
		this.browserSettings = browserSettings;
	}

	/**
	 * Method that is used to browse the Item/Containers existing corresponding
	 * to the BrowseRequestParams object. The item can be an image, video, audio
	 * etc. container can not be played/ viewed. Container will contain items
	 * which can be played/viewed by user.
	 *
	 * Response of this request would be notified to Application through
	 * {@link BrowseResponseListener} passed along with this browse request.
	 * There will be a single resposne per each request, containing the results
	 * packed in {@link BrowseResponseEvent}. Browse request status can be
	 * knwon using {@link BrowseResponseEvent#getRequestStatus()}.
	 *
	 * @param BrowseRequestParams
	 *            Parameters with which Browse request is made. This includes
	 *            details of Container which is browsed, range and number of
	 *            items requested.
	 * @throws DLNAException
	 *             If the request couldn't be processed.
	 * @throws IllegalArgumentException
	 *             If the parameters passed is null.
	 */
	public int browseRequest(BrowseRequestParams browseRequestParam,
			BrowseResponseListener listener) throws DLNAException,
			IllegalArgumentException {
		int requestHandle = DLNAConstants.INVALID_HANDLE;

		if ((browseRequestParam == null) || (listener == null)) {
			throw new IllegalArgumentException();
		}

		requestHandle = natBrowseRequest(browseRequestParam);

		if (requestHandle == DLNAConstants.INVALID_HANDLE) {
			throw new DLNAException(DLNAException.BROWSE_REQUEST_FAILED);
		}

		browseRequestTable.put(new Integer(requestHandle), listener);
		return requestHandle;
	}

	protected void notifyBrowseResponse(int slotIndex) {
		BrowseResponseEvent browseResponseEvent = null;

		try {
			browseResponseEvent = new BrowseResponseEvent(slotIndex);
		} catch (DLNAException e) {
			e.printStackTrace();
		}

		if (browseResponseEvent != null) {
			final BrowseResponseListener responseListener = (BrowseResponseListener) browseRequestTable
				.get(new Integer(browseResponseEvent.getRequestHandle()));
			if (responseListener != null)
			responseListener.browseResponseReceived(browseResponseEvent);
		}
	}

	/**
	 * Method that returns Locator for Root HND Object, with which
	 * browsing shall be started.
	 *
	 * @return HNDObjectLocator Root object's locator.
	 * @throws DLNAException
	 *             If the browser is not ready.
	 */
	public HNDObjectLocator getRootHNDObjectLocator() throws DLNAException {
		int ret = DLNAConstants.ERROR;
		final HNDObjectLocator hndObjLoc = new HNDObjectLocator();

		ret = natGetRootHNDObject(hndObjLoc);

		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.BROWSER_NOT_READY);
		}
		return hndObjLoc;
	}

	/**
	 * @param browserSettings
	 *            DLNA Device, for which browser is created.
	 * @throws DLNAException
	 *             If the browser can't be opened with the given settings.
	 * @throws IllegalArgumentException
	 *             If the given Settings object is null.
	 * @return int Handle of the browse session created for the requested
	 *         device.
	 */
	protected int open(DeviceBrowserSettings browserSettings)
			throws DLNAException, IllegalArgumentException {
		if (browserSettings == null) {
			throw new IllegalArgumentException();
		}
		this.browserSettings = browserSettings;
		if (natCreateDeviceBrowser(browserSettings) != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.BROWSER_CREATION_FAILED);
		}
		return this.browserHandle;
	}

	/**
	 * Method to close current browse session.
	 *
	 */
	protected void close() {
		natDestroyDeviceBrowser();
	}

	protected int getDeviceID() {
		return this.deviceID;
	}

	protected int getBrowserHandle() {
		return this.browserHandle;
	}

	protected void notifyPlayListQueryResponse(int queryStatus, int totalCount, int objectIndex) {
		final DLNAPlayListQueryResponse response = new DLNAPlayListQueryResponse(queryStatus, totalCount, objectIndex);
		this.playListQueryListener.queryResponseReceived(response);
	}


	/**
	 * <p>
	 * Method to get the playlist data such as total number of items in playlist
	 * and position of the item in that playlist(item through which the playlist
	 * was formed with other filter parameters such as object type, object
	 * name.)
	 * </p>
	 *
	 * @param browseRequestParam
	 *            {@link BrowseRequestParams} parameters required to form the
	 *            playlist such as container being browsed.
	 *
	 * @param object
	 *            {@link HNDObject} Object, for which the position is required
	 *            in the playlist
	 *
	 * @param listener
	 *            {@link DLNAPlayListQueryListener}
	 *            NOTE:Currently simultaneous playlist queries for same session is not supported as there is no usecase.
	 *            Hence application shall wait for the response for a query on a session before making another playlist query for same session.
	 *
	 * @throws DLNAException
	 *             DLNA_PLAY_LIST_QUERY_FAILED If query for playlist data fails
	 * @throws IllegalArgumentException
	 *             If any of input parameter object is null
	 *
	 */
	public void queryPlayListData(BrowseRequestParams browseRequestParam,
			HNDObject object, DLNAPlayListQueryListener listener)
			throws DLNAException, IllegalArgumentException {

		if ((browseRequestParam == null) || (object == null)
				|| (listener == null)) {
			throw new IllegalArgumentException();
		}

		if (natQueryPlayListData(browseRequestParam, object) != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.DLNA_PLAY_LIST_QUERY_FAILED);
		}

		this.playListQueryListener = listener;
	}

	/* Native methods. */
	private native int natBrowseRequest(BrowseRequestParams browseRequestInfo);

	private native int natCreateDeviceBrowser(
			DeviceBrowserSettings browserSettings);

	private native int natDestroyDeviceBrowser();

	private native int natSetBrowserSettings(
			DeviceBrowserSettings browserSettings);

	private static native int natGetRootHNDObject(HNDObjectLocator hndObjLoc);

	private native int natQueryPlayListData(BrowseRequestParams browseRequestParam, HNDObject object);

}
//[FEATURE_MEDIA_EXTENDER_END]//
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
 *  Task/Module Name    :  com.nds.core.dlna									*
 *  File Name           :  DLNAManagerImpl.java                     			*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  	Manager class to deal with DLNA module. This 		*
 *  						provides DLNADeviceHandler and BrowseHandler		*
 *  						objects for device discovery and browsing.			*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import java.util.Hashtable;

public class DLNAManagerImpl extends DLNAManager {

	/*
	 * Instance of the DLNABrowseHandler.
	 */
	private DLNABrowseHandler browseHandler = null;

	/*
	 * Hashtable to maintain the device handlers created by Application. This is
	 * to avoid creation of multiple Device Handlers for same device type,
	 * thereby ensuring a unique discovery session creation for each device
	 * type.
	 */
	private Hashtable deviceHandlerMap = null;

	private DLNAServer dlnaServer = null;

	/**
	 * Default constructor of the DLNA Manager Implementation class.
	 */
	protected DLNAManagerImpl() {
		deviceHandlerMap = new Hashtable();
	}

	/**
	 * Method that returns an instance of DLNADeviceHandler.
	 */
	public DLNADeviceHandler getDLNADeviceHandler(int discoverDeviceType)
			throws IllegalArgumentException {
		DLNADeviceHandler dlnaDeviceHandler = null;

		if (discoverDeviceType < DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS
				|| discoverDeviceType > DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_ALL) {
			throw new IllegalArgumentException("Invalid device type");
		}
		if (deviceHandlerMap.containsKey(new Integer(discoverDeviceType))) {
			dlnaDeviceHandler = (DLNADeviceHandler) deviceHandlerMap
					.get(new Integer(discoverDeviceType));
		} else {
			dlnaDeviceHandler = new DLNADeviceHandler(discoverDeviceType);
			deviceHandlerMap.put(new Integer(discoverDeviceType),
					dlnaDeviceHandler);
		}

		return dlnaDeviceHandler;
	}

	/**
	 * Method that returns an instance of DLNADeviceHandler.
	 */
	public DLNADeviceHandler createDLNADeviceHandler(
			final DLNADeviceDiscoveryFilter deviceFilter) {
		DLNADeviceHandler dlnaDeviceHandler = null;

		if (deviceFilter == null) {
			throw new IllegalArgumentException();
		}
		if (deviceHandlerMap.containsKey(deviceFilter)) {
			dlnaDeviceHandler = (DLNADeviceHandler) deviceHandlerMap
					.get(deviceFilter);
		} else {
			dlnaDeviceHandler = new DLNADeviceHandler(deviceFilter);
			deviceHandlerMap.put(deviceFilter, dlnaDeviceHandler);
		}
		return dlnaDeviceHandler;
	}

	/**
	 * Method to remove the DLNA Device Handler, created for the given DLNA
	 * Device type.
	 */
	public void removeDLNADeviceHandler(int discoverDeviceType)
			throws IllegalArgumentException {
		if (discoverDeviceType < DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS
				|| discoverDeviceType > DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_ALL) {
			throw new IllegalArgumentException("Invalid device type");
		}
		deviceHandlerMap.remove(new Integer(discoverDeviceType));
	}

	/**
	 * Method to remove the DLNA Device Handler, created for the given
	 * {@link DLNADeviceHandler }
	 */
	public void destroyDLNADeviceHandler(
			final DLNADeviceHandler dlnaDeviceHandler) {
		if (dlnaDeviceHandler == null) {
			throw new IllegalArgumentException();
		}
		final DLNADeviceDiscoveryFilter deviceFilter = new DLNADeviceDiscoveryFilter();
		deviceFilter.setDeviceType(dlnaDeviceHandler.getSupportedDeviceType());
		deviceFilter
				.setFilterType(dlnaDeviceHandler.getDeviceDiscoveryFilter());

		deviceHandlerMap.remove(deviceFilter);
	}

	/**
	 * Method that returns an instance of DLNABrowseHandler.
	 */
	public DLNABrowseHandler getDLNABrowseHandler() {
		if (browseHandler == null) {
			browseHandler = new DLNABrowseHandler();
		}
		return browseHandler;
	}

	public void configureDLNASettings(DLNASettings settings)
			throws DLNAException, IllegalArgumentException {

		if ((settings == null) || (settings.getCommitMask() == 0)) {
			throw new IllegalArgumentException();
		}

		if (natconfigureDLNASettings(settings) != DLNAConstants.OK) {
			throw new DLNAException(
					DLNAException.DLNA_CONFIGURE_SETTINGS_FAILED);
		}

		settings.clearCommitMask();
	}

	/**
	 * Method to get DLNAServer object for MRDVR functionality
	 */
	public DLNAServer getDLNAServer() {

		if (dlnaServer == null) {
			dlnaServer = new DLNAServer();
		}

		return dlnaServer;
	}

	public DLNADevice getDLNADevice(String udn) throws DLNAException {
		if ((udn == null) || (udn.length() == 0)) {
			throw new IllegalArgumentException();
		}

		DLNADevice device = new DLNADevice();
		if (natGetDeviceInfoFromUDN(udn, device) != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.DLNA_DEVICE_NOT_AVAILABLE);
		}

		return device;
	}

	private static native int natconfigureDLNASettings(DLNASettings settings);

	private static native int natGetDeviceInfoFromUDN(String udn, DLNADevice device);
}
//[FEATURE_MEDIA_EXTENDER_END]//

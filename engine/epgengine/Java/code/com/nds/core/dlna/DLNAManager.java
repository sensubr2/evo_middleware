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
 *  File Name           :  DLNAManager.java                     				*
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

/**
 * <br>
 * The <code> DLNAManager </code> is a Singleton class that is the central point
 * for controlling the DLNA functionality. <br>
 * <p>
 * DLNA is Digital Network Living Alliances, it is responsible for integration
 * of the consumer’s digital devices and content anywhere and at any time. <br>
 * Content from various Home Network Devices (HND) can be accessed from STB
 * using DLNA module.
 * </p>
 * 
 * <p>
 * 1. This Manager class handles Initialization & termination of DLNA module. <br>
 * 2. This provides instances of <code>DLNADeviceHandler</code> and
 * <code>BrowseHandler</code> classes which handle Device Discovery and Browsing
 * activities. <br>
 * 3. <code>DLNADeviceHandler</code> is used to start / stop device discovery
 * process and to retrieve the list of devices found in Home Network. <br>
 * 4. <code>BrowseHandler</code> handles the creations of browser instances for
 * individual DLNA devices (DMS). Contents of a Home Network Device can be
 * browsed using <code>DLNADeviceBrowser</code> and retrieve the browse results.
 * </p>
 */
public abstract class DLNAManager {

	/*
	 * Private static instance of the DLNA manager.
	 */
	private static DLNAManager _Instance = null;

	/**
	 * Method returns Singleton DLNAManager handle for the application.
	 * Application can fetch instances of DLNADeviceHandler & BrowseHandler
	 * using this.
	 * 
	 * @return an Instance of the DLNAManager.
	 */
	public static DLNAManager getInstance() {
		if (_Instance == null) {
			_Instance = new DLNAManagerImpl();
		}
		return _Instance;
	}

	/**
	 * @deprecated Replaced by {@link #createDLNADeviceHandler(final
	 *             DLNADeviceDiscoveryFilter deviceFilter)}.
	 * 
	 *             Method returns a DLNADeviceHandler object to the application,
	 *             which handles device discovery operations It also gives
	 *             Device Update notifications to Application. Application can
	 *             fetch device list from this handler.
	 * 
	 *             On successfully getting the DLNADeviceHandler, Application
	 *             must close the device handler when not in use.
	 *             {@link #destroyDLNADeviceHandler(DLNADeviceHandler dlnaDeviceHandler)}
	 *             shall be used for removing the device handler.
	 * 
	 * @param discoverDeviceType
	 *            Type of the DLNA devices for which this handler is being
	 *            created for. The Device Handler returned by this method would
	 *            discover and support all the DLNA devices those belong to the
	 *            requested device category. It can be any one of
	 *            {@link DLNADeviceHandler#DISCOVERY_DEVICE_TYPE_DMS},
	 *            {@link DLNADeviceHandler#DISCOVERY_DEVICE_TYPE_DMR},
	 *            {@link DLNADeviceHandler#DISCOVERY_DEVICE_TYPE_ALL}.
	 * 
	 * @return DLNADeviceHandler an Instance of the DLNADeviceHandler
	 *         {@link DLNADeviceHandler}.
	 * 
	 * @throws IllegalArgumentException
	 *             If the given discoverDeviceType is invalid.
	 * 
	 */
	public abstract DLNADeviceHandler getDLNADeviceHandler(
			int discoverDeviceType) throws IllegalArgumentException;

	/**
	 * Method returns a DLNADeviceHandler object to the application, which
	 * handles device discovery operations. It also gives Device Update
	 * notifications to Application. Application can fetch device list from this
	 * handler. On successfully getting the DLNADeviceHandler, Application must
	 * close the device handler when not in use.
	 * {@link #destroyDLNADeviceHandler(DLNADeviceHandler dlnaDeviceHandler)}
	 * shall be used for removing the device handler.
	 * 
	 * @param deviceFilter
	 *            Type of the DLNA devices for which this handler is being
	 *            created for. The Device Handler returned by this method would
	 *            discover and support all the DLNA devices those belong to the
	 *            requested device category.
	 * 
	 * @return DLNADeviceHandler an Instance of {@link DLNADeviceHandler}.
	 * 
	 * @throws IllegalArgumentException
	 *             If the given deviceFilter is null or the filter parameters
	 *             are invalid.
	 */
	public abstract DLNADeviceHandler createDLNADeviceHandler(
			DLNADeviceDiscoveryFilter deviceFilter);
			

	/**
	 * @deprecated Replaced by {@link #destroyDLNADeviceHandler(final
	 *             DlnaDeviceFilter deviceFilter)}
	 * 
	 *             Method to remove the DLNA Device Handler, created for the
	 *             given DLNA Device type.
	 * 
	 * @param discoverDeviceType
	 *            Type of the DLNA devices whose Handler has to be removed.
	 * @throws IllegalArgumentException
	 *             on invalid discoverDeviceType
	 */
	public abstract void removeDLNADeviceHandler(int discoverDeviceType)
			throws IllegalArgumentException;

	/**
	 * Method to remove the DLNA Device Handler, created for the given
	 * deviceFilter.
	 * 
	 * @param dlnaDeviceHandler
	 *            DLNA handler of that particular DLNA device type.
	 * @throws IllegalArgumentException
	 *             if dlnaDeviceHandler is null.
	 */
	public abstract void destroyDLNADeviceHandler(
			DLNADeviceHandler dlnaDeviceHandler);
			

	/**
	 * Method returns an instance of {@link DLNABrowseHandler}.
	 * 
	 * @return DLNABrowseHandler an Instance of the {@link DLNABrowseHandler},
	 *         which handles the functionality of browsing the DLNA devices for
	 *         media content.
	 */
	public abstract DLNABrowseHandler getDLNABrowseHandler();

	/**
	 * Set parameters to configure STB-Mediashare server communication, For Ex.,
	 * Parameter such as UserAgentString.
	 * 
	 * @param settings
	 *            {@link com.nds.core.dlna.DLNASettings}
	 *
	 * @throws DLNAException
	 *              If failed to set
	 */
	public abstract void configureDLNASettings(DLNASettings settings)
			throws DLNAException;

	/**
	 * @deprecated use the new method
	 *             {@link com.nds.epg.system.SystemManager#getUPNPDeviceSettings()}
	 *
	 *             Get instance of DLNAServer (Singleton). DLNAServer provides
	 *             functionality related to MR DVR Server. This should not be
	 *             confused with DMS device. The functionality provided by
	 *             DLNAServer is related to MR DVR only.
	 *
	 * @see DLNAServer {@link com.nds.core.dlna.DLNAServer}
	 * 
	 */
	public abstract DLNAServer getDLNAServer();

	/**
	 * Method to get the device information from the UDN string.
	 * 
	 * @param udn
	 * 
	 * @return DLNADevice of the given UDN string.
	 * 
	 * @throws IllegalArgumentException
	 *             If udn is passed as null or empty String.
	 * 
	 * @throws DLNAException
	 *             DLNAException.DLNA_DEVICE_NOT_AVAILABLE When the specified
	 *             UDN is not available.
	 */
	public abstract DLNADevice getDLNADevice(String udn) throws DLNAException;
}
//[FEATURE_MEDIA_EXTENDER_END]//
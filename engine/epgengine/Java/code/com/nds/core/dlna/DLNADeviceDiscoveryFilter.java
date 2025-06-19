/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        : DLNA                                            	*
 *  Task/Module Name    : com.nds.core.dlna										*
 *  File Name           : DLNADeviceDiscoveryFilter                     		*
 *  Author              : Ajith J  	                                    		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : This class defines the filter details for which the	* 
 *  					discovery need to be triggered.							*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * The DLNADeviceDiscoveryFilter object with filter details will have to be used
 * by APP as a unique key to get the DLNADeviceHandler for the particular
 * discovery session. Application can create the object of this class and
 * directly pass it to
 * {@link DLNAManager#createDLNADeviceHandler(DLNADeviceDiscoveryFilter) and get the
 * {@link DLNADeviceHandler} object to start and stop the device discovery.
 */
public final class DLNADeviceDiscoveryFilter {

	/**
	 * Indicates that only DMS type DLNA devices shall be searched in Device
	 * discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_DMS = 1;

	/**
	 * Indicates that only DMR type DLNA devices shall be searched in Device
	 * discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_DMR = 2;

	/**
	 * Indicates that all types of DLNA devices shall be searched in Device
	 * discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_ALL = 3;

	/**
	 * Constant defined to start discovery of MediaShare servers. This constant
	 * is mapped to a MediaShare Server string defined in client configuration.
	 */
	public static final int DISCOVERY_DEVICE_FILTER_MEDIASHARE = 0x0001;

	/**
	 * Constant defined to start discovery of MRDVR servers. This constant is
	 * mapped to a Multi Room DVR Server string defined in client configuration.
	 */
	public static final int DISCOVERY_DEVICE_FILTER_MRDVR = 0x0002;

	/**
	 * Constant defined to start discovery of MEDIAGATEWAY servers. This constant is
	 * mapped to a MEDIAGATEWAY Server string defined in client configuration.
       This device will be exposed in next sprint when discovery session is started 
       by Application 
	 */
	public static final int DISCOVERY_DEVICE_FILTER_MEDIAGATEWAY = 0x0004;

	/*
	 * Maximum value of filter mask that can be set by EPG. This value may
	 * change accordingly, depending on the number of server types.
	 */
	private static final int DISCOVERY_DEVICE_FILTER_MAX_VALUE = DISCOVERY_DEVICE_FILTER_MEDIASHARE
			| DISCOVERY_DEVICE_FILTER_MRDVR | DISCOVERY_DEVICE_FILTER_MEDIAGATEWAY;

	/*
	 * Type of the DLNA devices, which this handler would discover and support.
	 */
	private int discoverDeviceType;

	/*
	 * Type of servers that this handler would discover.
	 */
	private int deviceDiscoveryFilter;

	/**
	 * This object will be used to set the device filter details for discovery.
	 * After getting the object APP need to set the device and filter types.
	 */
	public DLNADeviceDiscoveryFilter() {
		this.discoverDeviceType = DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_DMS;
		this.deviceDiscoveryFilter = DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MEDIASHARE;
	}

	/**
	 * This object will be used to set the device filter details for discovery.
	 * After getting the object APP need to set the device and filter types with
	 * the device type and filter type passed.
	 */
	public DLNADeviceDiscoveryFilter(final int deviceType, final int filterType) {
		if ((deviceType < DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_DMS || deviceType > DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_ALL)
				| (filterType < DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MEDIASHARE || filterType > DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MAX_VALUE)) {
			throw new IllegalArgumentException();
		}
		this.discoverDeviceType = deviceType;
		this.deviceDiscoveryFilter = filterType;
	}

	/**
	 * Method to set the discovery device type, like discover only media
	 * renderer or media server etc
	 * 
	 * @param discoverDeviceType
	 *            Type of the DLNA devices for which discovery need to be done.
	 *            It can be any one of
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMS},
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMR},
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_ALL}.
	 * 
	 * @return None
	 * 
	 * @throws IllegalArgumentException
	 *             If the given discoverDeviceType is invalid.
	 */
	public void setDeviceType(final int discoverDeviceType) {
		if (discoverDeviceType < DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_DMS
				|| discoverDeviceType > DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_ALL) {
			throw new IllegalArgumentException();
		}
		this.discoverDeviceType = discoverDeviceType;
	}

	/**
	 * Method returns the discover Device Type. It can be any one of
	 * {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMS},
	 * {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMR},
	 * {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_ALL}.
	 */
	public int getDeviceType() {
		return discoverDeviceType;
	}

	/**
	 * Method to set the discovery filter type. This filter is applied on top of
	 * device type. Example: for discovering MRDVR devices, discoverDeviceType
	 * will be {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMS} and
	 * filter type will be
	 * {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MRDVR}.
	 * 
	 * @param deviceDiscoveryFilter
	 *            Filter that need to be applied on top of the
	 *            discoverDeviceType. It can be any one of
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MEDIASHARE}
	 *            ,
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MRDVR}
	 *            ,
	 *            {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MEDIAGATEWAY}
	 *            .It can also take a combination of all .
	 * 
	 * @return None.
	 * 
	 * @throws IllegalArgumentException
	 *             If the given deviceDiscoveryFilter is invalid.
	 */
	public void setFilterType(final int deviceDiscoveryFilter) {
		if (deviceDiscoveryFilter < DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MEDIASHARE
				|| deviceDiscoveryFilter > DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MAX_VALUE) {
			throw new IllegalArgumentException();
		}
		this.deviceDiscoveryFilter = deviceDiscoveryFilter;
	}

	/**
	 *  returns the device Discovery Filter
	 */
	public int getFilterType() {
		return deviceDiscoveryFilter;
	}

	/*
	 * Overrides the default equals(). This will compare the variables in the
	 * object and return true if all are equal.
	 */
	public boolean equals(final Object obj) {
		boolean isEqual = false;

		if (obj instanceof DLNADeviceDiscoveryFilter) {
			if ((this.discoverDeviceType == ((DLNADeviceDiscoveryFilter) obj)
					.getDeviceType())
					&& (this.deviceDiscoveryFilter == ((DLNADeviceDiscoveryFilter) obj)
							.getFilterType())) {
				isEqual = true;
			}
		}
		return isEqual;
	}

	/*
	 * Overrides the default hasCode() and will return '0' always so that the
	 * key will be same when it gets added to the hashtable in {@link
	 * DLNAManager}. And key matching will relay on overridden function equals()
	 */
	public int hashCode() {
		return 0;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//

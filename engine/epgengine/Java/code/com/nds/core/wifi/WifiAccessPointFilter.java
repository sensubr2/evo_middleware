/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  WiFi extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.wifi
 *  File Name           :  WifiAccessPointFilter.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 *  
 * <code>WifiAccessPointFilter</code> provides filter information of
 * access point list which can be set by application to get the updated list.
 * 
 *  <h5>Filter criteria can be: </h5>
 *  1. Get the full scanned list of access points containing duplicate and hidden SSID entries.<br>
 *  2. Get the scanned list of access points after filtering hidden SSIDs or duplicate SSID.<br>
 *  3. Get the scanned list of access points after filtering both hidden SSID and duplicate SSID.	 
 */
public abstract class WifiAccessPointFilter {
	/**
	 * Constant used to specify that no filter will be applied for scanned access
	 * point list.
	 */
	public static final int SSID_MASK_NONE = 0x00;

	/**
	 * Constant used to specify to filter the duplicate SSIDs in the scanned
	 * access point list.
	 * 
	 */
	public static final int REMOVE_DUPLICATE_SSID_MASK = 0x01;
	/**
	 * Constant used to specify to filter the hidden SSIDs in the scanned
	 * access point list.
	 */
	public static final int REMOVE_HIDDEN_SSID_MASK = 0x02;

	/*
	 * protected constructor
	 */
	protected WifiAccessPointFilter() {
		/* Default constructor */
	}

	/**
	 * Method to get the <code>WifiAccessPointFilter</code> object with default
	 * values.
	 *
	 * @return <code>WifiAccessPointFilter</code> object.
	 *
	 */
	public static WifiAccessPointFilter getWifiAccessPointFilter() {
			return new WifiAccessPointFilterImpl();
	}

	/**
	 * Below method can be used to set the filter for the scanned access point
	 * list. Application uses <code>WifiAccessPointFilter</code> to get the
	 * updated scanned list by using
	 * {@link WifiManager#getScanResults(WifiAccessPointFilter)}.
	 * 
	 * @param filter
	 *            - Filter parameter is mask value and can be one or more (ORed)
	 *            of below types.<br> {@link #SSID_MASK_NONE}<br>
	 *            {@link #REMOVE_DUPLICATE_SSID_MASK}<br>
	 *            {@link #REMOVE_HIDDEN_SSID_MASK}<br>
	 * @throws IllegalArgumentException - if filterMask is invalid.
	 */
	public abstract void setSSIDFilterMask(int filterMask);
	
	/**
	 * Below method can be used to get the filter mask which has applied for the
	 * scanned access point list.
	 * 
	 * @return - ssidMask value which can be one or more (ORed) of below types.<br>
	 *         {@link #SSID_MASK_NONE}<br> {@link #REMOVE_DUPLICATE_SSID_MASK}<br>
	 *         {@link #REMOVE_HIDDEN_SSID_MASK}<br>
	 * 
	 */
	public abstract int getSSIDFilterMask();

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//
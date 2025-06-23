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
 *  File Name           :  WifiAccessPoint.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains interface for access point identity.
 *
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 * Interface <code>WifiAccessPoint</code> provides information of access point
 * like name and MAC(Media Access Control)address.
 * 
 */
public interface WifiAccessPoint {

	/**
	 * Maximum length of access point name (also called as SSID).
	 */
	public static final int WIFI_ACCESS_POINT_NAME_MAX_LENGTH = 32;

	/**
	 * Method to get Access Point name which is also called SSID(Service Set
	 * Identifier).
	 * 
	 * @return - String object containing SSID which has max length of
	 *         {@link #WIFI_ACCESS_POINT_NAME_MAX_LENGTH}.
	 */
	public String getName();

	/**
	 * Method to get MAC address for the access point.
	 * 
	 * @return - MAC address byte array.
	 */
	public byte[] getMACAddress();

	/**
	 * Method to get the information of the scanned access points.<br>
	 * 
	 * @return - 1.{@link WifiAccessPointInfo} object.<br>
	 *         2. null object, if get Wi-Fi access point info request fails.
	 * @throws WifiException 
	 */
	public WifiAccessPointInfo getWifiAccessPointInfo() throws WifiException;
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

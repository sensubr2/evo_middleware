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
 *  File Name           :  WifiPersistentInfo.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         : Interface for wifi persistent information
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <p>
 * <code>WifiPersistentInfo</code> provides information about the last
 * successful connected access point.
 * </p>
 * <code>WifiPersistentInfo</code> contains following information:<br>
 * 1. Provide information of currently connected access point device.
 * {@link WifiAccessPointInfo}<br>
 * 2. Connection type for Wifi devices.<br>
 * <strong>Application can call {@link WifiManager#getWifiPersistentInfo()}, in
 * order to get information for the last successful connected access
 * point.</strong>
 */
public interface WifiPersistentInfo {

	/**
	 * Manual connection type.Used for connection of an access point which
	 * contains hidden SSID.
	 */
	public static final int WIFI_CONNECTION_TYPE_MANUAL = 0x00;
	/**
	 * Network connection Type.Used for scan of all access point devices present
	 * in network.
	 */
	public static final int WIFI_CONNECTION_TYPE_NETWORK = 0x01;
	/**
	 * If WPS connection requested which is pin based.
	 */
	public static final int WIFI_CONNECTION_TYPE_WPS_PIN_BASED = 0x02;
	/**
	 * If WPS connection requested which is PUSH button based.
	 */
	public static final int WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON = 0x03;

	/*
	 * Method to get last successfully connected access point information.
	 * 
	 * @return - <code>WifiAccessPoint</code> object
	 *
	public WifiAccessPoint getWifiAccessPoint();*/

	/**
	 * Method to get the access point conectionType.It will be one of the
	 * following type:<br> {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_MANUAL}<br>
	 * {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_NETWORK}<br>
	 * {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_WPS_PIN_BASED}<br>
	 * {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON}<br>
	 * 
	 * @return - one of the specified connection type.
	 */
	public int getAccessPointConnectionType();

	/**
	 * Method to get the status of Wifi power state.
	 * 
	 * @return - true while enabled or false for disabled Wifi network.
	 */
	 public boolean isWifiEnabled();

	/**
	 * Method to get connection information of last successfully connected
	 * access point. <code>WifiConnectionInfo</code> methods can be use to get
	 * connection information like encryption type, encryption keys etc.
	 * 
	 * @return - {@link WifiConnectionInfo} object
	 */
	public WifiConnectionInfo getConnectionInfo();
	/**
	 * Method to get the operating mode of the last successfully connected access point.
	 * @return -  {@link WifiDevice#WIFI_OPERATING_MODE_MANAGED} or <br>
	 * {@link WifiDevice#WIFI_OPERATING_MODE_MASTER} <br>
	 */
	public int getOperatingMode();

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

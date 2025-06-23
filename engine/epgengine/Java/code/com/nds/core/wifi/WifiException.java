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
 *  File Name           :  WifiException.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Wifi exception class
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>WifiException</code> provide exceptions which are being handled for
 * wifi feature.
 * </p>
 */
public class WifiException extends Exception {
	/**
	 * Exception raised when scan request fails.
	 */
	public static final int SCAN_REQUEST_FAILED = 1;

	/**
	 * Exception raised when scan abort fails.
	 */
	public static final int SCAN_ABORT_FAILED = 2;

	/**
	 * Exception raised when connect to an access point request fails.
	 */
	public static final int CONNECTION_REQUEST_FAILED = 3;

	/**
	 * Exception raised when abort connection request fails.
	 */
	public static final int CONNECTION_DISCONNECT_FAILED = 4;

	/**
	 * Exception raised when WPS registration request fails.
	 */
	public static final int WPS_REISTRATION_REQUEST_FAILED = 5;

	/**
	 * Exception raised if wifi device is not configured.
	 */
	public static final int WIFI_DEVICE_NOT_CONFIGURED = 6;
	/**
	 * Exception raised if scan request raised with Wifi device power mode off.
	 */
	public static final int SCAN_REQUEST_WITH_POWER_MODE_OFF = 7;
	/**
	 * Exception raised if connect request raised with Wifi device power mode
	 * off.
	 */
	public static final int CONNECT_REQUEST_WITH_POWER_MODE_OFF = 8;
	/**
	 * Exception raised when WPS registration request raised with wifi device
	 * power mode off.
	 */
	public static final int WPS_REGISTER_REQUEST_WITH_POWER_MODE_OFF = 9;
	/**
	 * Exception raised when WPS device password generation request fails..
	 */
	public static final int WPS_DEVICE_GENERATED_PASSWORD_FAILED = 10;
	/**
	 * Exception raised if getting of WPS register info object request fails.
	 */
	public static final int GET_WPS_REGISTER_INFO_FAILED = 11;
	/**
	 * Exception raised if getting of access point connection info object
	 * request fails.
	 */
	public static final int GET_AP_CONNECT_INFO_FAILED = 12;
	/**
	 * Exception raised if getting of access point connection info object
	 * request fails.
	 */
	public static final int GET_WPS_AP_CONNECT_INFO_FAILED = 13;
	/**
	 * Exception raised if WPS connect request raised without successful WPS
	 * registration.
	 */
	public static final int WPS_CONNECT_INFO_REQ_WITHOUT_REGISTRATION = 14;
	/**
	 * Exception raised if getting of connection info object request fails.
	 */
	public static final int GET_WPS_CONNECT_INFO_FAILED = 15;
	/**
	 * Exception raised if getting of access point info object request fails.
	 */
	public static final int GET_ACCESS_POINT_INFO_FAILED = 16;
	/**
	 * Exception raised if get signal strength request fails.
	 */
	public static final int GET_SIGNAL_STRENGTH_FAILED = 17;
	/**
	 * Exception raised if invalid power mode return while requesting for power
	 * mode from native.
	 */
	public static final int INVALID_POWER_MODE = 18;
	/**
	 * Exception raised if scan info list creation fails.
	 */
	public static final int SCAN_INFO_LIST_CREATION_FAILED = 19;
	/**
	 * Exception raised if Wifi device handle is not valid.
	 */
	public static final int ILLEGAL_WIFI_DEVICE_HANDLE = 20;
	/**
	 * Exception raised if <code>WifiDevice</code> object creation fails.
	 */
	public static final int WIFI_DEVICE_CREATE_INSTANCE_FAILED = 21;
	/**
	 * Exception raised if getting of persistent info request gets failed.
	 */
	public static final int GET_WIFI_PERSISTENT_INFO_FAILED = 22;
	/**
	 * Exception raised if configuring of Wifi device gets failed.
	 */
	public static final int WIFI_DEVICE_CONFIGURATION_FAILED = 23;
	/**
	 * Exception raised if Invalid mac address recieves in access point
	 * information. .
	 */
	public static final int INVALID_MAC_ADDRESS = 24;
	/**
	 * Exception raised if getting of access point information request fails. .
	 */
	public static final int GET_AP_INFO_FAILED = 25;
	/**
	 * Exception raised if Wifi device is in same power state.
	 */
	public static final int WIFI_DEVICE_POWER_STATE_SAME = 26;
	/**
	 * Exception raised if setting power mode gets failed.
	 */
	public static final int WIFI_DEVICE_SET_POWER_MODE_FAILED = 27;
	/**
	 * Exception raised if default persistent info is returned.
	 */
	public static final int WIFI_DEFAULT_PERSISTENT_INFO = 28;
	/**
	 * Exception raised if scan abort raised with Wifi device power mode off.
	 */
	public static final int SCAN_ABORT_WITH_POWER_MODE_OFF = 29;
	/**
	 * Exception raised if getting scan results request raised with Wifi device
	 * power mode off.
	 */
	public static final int GET_SCAN_RESULT_WITH_POWER_MODE_OFF = 30;
	/**
	 * Exception raised if getting scan results request raised with Wifi device
	 * power mode off.
	 */
	public static final int DISCONNECT_REQUEST_WITH_POWER_MODE_OFF = 31;
	/**
	 * Exception raised if wps password generate request raised with Wifi device
	 * power mode off.
	 */
	public static final int WPS_PASSWD_GEN_REQUEST_WITH_POWER_MODE_OFF = 32;
	
	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public WifiException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a Wifi Exception with the given ID.
	 * 
	 * @param exceptionID
	 *            exception id
	 * 
	 */
	public WifiException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a Wifi Exception with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	public WifiException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID.
	 * 
	 * @return Exception Id
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message Reason for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case SCAN_REQUEST_FAILED:
				message = "SCAN_REQUEST_FAILED";
				break;
			case SCAN_ABORT_FAILED:
				message = "SCAN_ABORT_FAILED";
				break;
			case CONNECTION_REQUEST_FAILED:
				message = "CONNECTION_REQUEST_FAILED";
				break;
			case CONNECTION_DISCONNECT_FAILED:
				message = "CONNECTION_DISCONNECT_FAILED";
				break;
			case WPS_REISTRATION_REQUEST_FAILED:
				message = "WPS_REISTRATION_REQUEST_FAILED";
				break;
			case WIFI_DEVICE_NOT_CONFIGURED:
				message = "WIFI_DEVICE_NOT_CONFIGURED";
				break;
			case SCAN_REQUEST_WITH_POWER_MODE_OFF:
				message = "SCAN_REQUEST_WITH_POWER_MODE_OFF";
				break;
			case CONNECT_REQUEST_WITH_POWER_MODE_OFF:
				message = "CONNECT_REQUEST_WITH_POWER_MODE_OFF";
				break;
			case WPS_REGISTER_REQUEST_WITH_POWER_MODE_OFF:
				message = "WPS_REGISTER_REQUEST_WITH_POWER_MODE_OFF";
				break;
			case WPS_DEVICE_GENERATED_PASSWORD_FAILED:
				message = "WPS_DEVICE_GENERATED_PASSWORD_FAILED";
				break;
			case GET_WPS_REGISTER_INFO_FAILED:
				message = "GET_WPS_REGISTER_INFO_FAILED";
				break;
			case GET_AP_CONNECT_INFO_FAILED:
				message = "GET_AP_CONNECT_INFO_FAILED";
				break;
			case GET_WPS_AP_CONNECT_INFO_FAILED:
				message = "GET_WPS_AP_CONNECT_INFO_FAILED";
				break;
			case WPS_CONNECT_INFO_REQ_WITHOUT_REGISTRATION:
				message = 
						"WPS_CONNECT_INFO_REQ_WITHOUT_REGISTRATION";
				break;
			case GET_WPS_CONNECT_INFO_FAILED:
				message = "GET_WPS_CONNECT_INFO_FAILED";
				break;
			case GET_ACCESS_POINT_INFO_FAILED:
				message = "GET_ACCESS_POINT_INFO_FAILED";
				break;
			case GET_SIGNAL_STRENGTH_FAILED:
				message = "GET_SIGNAL_STRENGTH_FAILED";
				break;
			case INVALID_POWER_MODE:
				message = "INVALID_POWER_MODE";
				break;
			case SCAN_INFO_LIST_CREATION_FAILED:
				message = "SCAN_INFO_LIST_CREATION_FAILED";
				break;
			case ILLEGAL_WIFI_DEVICE_HANDLE:
				message = "ILLEGAL_WIFI_DEVICE_HANDLE";
				break;
			case WIFI_DEVICE_CREATE_INSTANCE_FAILED:
				message = "WIFI_DEVICE_CREATE_INSTANCE_FAILED";
				break;
			case GET_WIFI_PERSISTENT_INFO_FAILED:
				message = "GET_WIFI_PERSISTENT_INFO_FAILED";
				break;
			case WIFI_DEVICE_CONFIGURATION_FAILED:
				message = "WIFI_DEVICE_CONFIGURATION_FAILED";
				break;
			case INVALID_MAC_ADDRESS:
				message = "INVALID_MAC_ADDRESS";
				break;
			case GET_AP_INFO_FAILED:
				message = "GET_AP_INFO_FAILED";
				break;
			case WIFI_DEVICE_POWER_STATE_SAME:
				message = "WIFI_DEVICE_POWER_STATE_SAME";
				break;
			case WIFI_DEVICE_SET_POWER_MODE_FAILED:
				message = "WIFI_DEVICE_SET_POWER_MODE_FAILED";
				break;
			case WIFI_DEFAULT_PERSISTENT_INFO:
				message = "WIFI_DEFAULT_PERSISTENT_INFO";
				break;
			case SCAN_ABORT_WITH_POWER_MODE_OFF:
				message = "SCAN_ABORT_WITH_POWER_MODE_OFF";
				break;
			case GET_SCAN_RESULT_WITH_POWER_MODE_OFF:
				message = "GET_SCAN_RESULT_WITH_POWER_MODE_OFF";
				break;
			case DISCONNECT_REQUEST_WITH_POWER_MODE_OFF:
				message = "DISCONNECT_REQUEST_WITH_POWER_MODE_OFF";
				break;
			case WPS_PASSWD_GEN_REQUEST_WITH_POWER_MODE_OFF:
				message = "WPS_PASSWD_GEN_REQUEST_WITH_POWER_MODE_OFF";
				break;	
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

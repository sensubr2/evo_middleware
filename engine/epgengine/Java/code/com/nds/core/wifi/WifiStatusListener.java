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
 *  File Name           :  WifiStatusListener.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Wifi event status listener interface
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 * <p>
 * <code>WifiStatusListener</code> listener interface for Wifi devices.
 * </p>
 * <code>WifiStatusListener</code> needs to be implemented by application to
 * capture Wifi access point device related events.<br>
 * Application should register for Wifi device status related listener event by
 * calling {@link WifiManager#addWifiStatusListener}.<br>
 * WifiStatusListener callback provides below mentioned Wifi status to
 * application. <li>Provides scan status for access point about failure or
 * success.</li> <li>Provides connection status for access point about
 * connection established or discarded.</li> <li>Provides WPS registration
 * status information whether WPS connection success or not, if not reason with
 * proper status events.<br>
 * Also @see {@link WifiManager#removeWifiStatusListener(WifiStatusListener)}
 * for removal of listener once application does not need this notification
 * anymore.
 */
public interface WifiStatusListener {

	/**
	 * This method will be invoked to notify application about start scan
	 * status. Application will receive {@link WifiStatusEvent}as a payload.<br>
	 * Methods of <code>WifiStatusEvent</code><li>
	 * {@link WifiStatusEvent#getDevice()}</li> <li>
	 * {@link WifiStatusEvent#getEventStatus()} :</li> can be used to get the
	 * status of the start scan operation along with the Wifi device object.<br>
	 * 
	 * Possible status for start scan operation are:<br>
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_COMPLETED}<br>
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_FAILED_NO_DEVICE}<br>
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_TIME_OUT}</li><br>
	 * 
	 * @param event
	 *            - <code>WifiStatusEvent</code> object
	 */

	public void notifyScanStatus(WifiStatusEvent event);

	/**
	 * This method will be invoked to notify application about connection status
	 * of an access point. Application will receive {@link WifiStatusEvent}as a
	 * payload.<br>
	 * Methods of <code>WifiStatusEvent</code><li>
	 * {@link WifiStatusEvent#getDevice()}</li> <li>
	 * {@link WifiStatusEvent#getEventStatus()}</li> can be used to get the
	 * status of the access point connect operation along with the Wifi device
	 * object.<br>
	 * 
	 * Possible status for connect operation are:<br>
	 * {@link WifiStatusEvent#WIFI_EV_CONNECTION_STATUS_ESTABLISHED}<br>
	 * {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_DROPPED}<br>
	 * {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_AUTH_FAILED}<br>
	 * {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_TIME_OUT}</li><br>
	 * @param event
	 *            - <code>WifiStatusEvent</code> object
	 */

	public void notifyConnectionStatus(WifiStatusEvent event);

	/**
	 * This method will be invoked to notify application about WPS registration
	 * status. Application will receive {@link WifiStatusEvent} as a payload.<br>
	 * Methods of <code>WifiStatusEvent</code><li>
	 * {@link WifiStatusEvent#getDevice()}</li> <li>
	 * {@link WifiStatusEvent#getEventStatus()} :</li> can be used to get the
	 * status of WPS registration operation along with the Wifi device object.<br>
	 * Possible status for WPS registration operation are:<br>
	 * 
	 * {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_SUCCESS}<br>
	 * {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_FAILED}<br>
	 * {@link WifiStatusEvent#WIFI_WPS_STATUS_MULTIPLE_PBC_SESSIONS_DETECTED} <br>
	 * {@link WifiStatusEvent#WIFI_WPS_INVALID_PIN}<br>
	 * {@link WifiStatusEvent#WIFI_WPS_STATUS_REGISTRATION_TIME_OUT}</li><br>
	 * 
	 * @param event
	 *            - <code>WifiStatusEvent</code> object
	 */
	public void notifyWpsRegistrationStatus(WifiStatusEvent event);

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

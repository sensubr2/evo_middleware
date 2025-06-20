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
 *  File Name           :  WifiStausEvent.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <code>WifiDeviceStausEvent</code> provide information for all kind of Wifi
 * Device status events.
 *
 */

public class WifiStatusEvent {

	private WifiDevice device;
	private int eventStatus;

	/**
	 * Constant indicates scan status completion (i.e. successful scan). Scan
	 * can initiated by application using {@link WifiManager#startScan(int)}.
	 */
	public static final int WIFI_SCAN_STATUS_COMPLETED = 0x00;

	/*
	 * Constant indicates scan status failure .
	 *
	 * public static final int WIFI_SCAN_STATUS_FAILED_NO_DEVICE = (0x02);
	 */
	/**
	 * Constant indicates scan time out if scan request not able to performed
	 * successfully within time duration given by application.
	 */
	public static final int WIFI_SCAN_STATUS_TIME_OUT = 0x01;
	/**
	 * Constant indicates connection status successful which was established
	 * using {@link WifiManager#connect(WifiConnectInfo)}
	 */
	public static final int WIFI_CONNECTION_STATUS_ESTABLISHED = 0x00;
	/**
	 * notify to application for the connection drop for the requested access
	 * point connection.
	 */
	public static final int WIFI_CONNECTION_STATUS_DROPPED = 0x01;
	/**
	 * notify to application for the connection time out, which was requested
	 * using {@link WifiManager#connect(int, WifiConnectionInfo)}.
	 */
	public static final int WIFI_CONNECTION_STATUS_TIME_OUT = 0x02;
	/*
	 * notify to application for the connection failure due to wrong encryption
	 * type or key which was given during connect call.
	 *
	 * public static final int WIFI_CONNECTION_STATUS_AUTH_FAILED = (0x03);
	 */
	/**
	 * notify application about the successful registration which was initiated
	 * by calling
	 * {@link WifiManager#initiateWpsRegistration(WifiWpsRegisterInfo)}
	 */
	public static final int WIFI_WPS_REGISTRATION_STATUS_SUCCESS = 0x00;
	/**
	 * notify application about the failure of WPS registration.
	 */
	public static final int WIFI_WPS_REGISTRATION_STATUS_FAILED = 0x01;
	/**
	 * Notify to application about multiple PBC detection during WPS
	 * registration.
	 */
	public static final int WIFI_WPS_STATUS_MULTIPLE_PBC_SESSIONS_DETECTED = 0x02;
	/**
	 * Notify application for invalid pin which user has entered during PIN
	 * based registration using
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_DEFAULT} as device password
	 * type.
	 */
	public static final int WIFI_WPS_INVALID_PIN = 0x03;
	/**
	 * Notify to application about WPS registration time out.
	 */
	public static final int WIFI_WPS_STATUS_REGISTRATION_TIME_OUT = 0x04;

	/*
	 * Default Protected constructor
	 */
	protected WifiStatusEvent() {
		/* Default constructor */
	}

	/*
	 * Protected constructor
	 */
	protected WifiStatusEvent(WifiDevice device, int eventStatus) {

		this.eventStatus = eventStatus;
		this.device = device;
	}

	/**
	 * Method to get the Wifi device for which <code>WifiDeviceStausEvent</code>
	 * is being notified.
	 *
	 * @return - {@link #WifiDevice} object
	 */
	public WifiDevice getDevice() {
		return this.device;
	}

	/**
	 * Method to get event status for below operations.<br>
	 * 1. Access point scan.<br>
	 * 2. Access point connection <br>
	 * 3. Access point WPS registration<br>
	 *
	 * @return - the operation status for above mentioned operations.
	 */
	public int getStatus() {
		return this.eventStatus;
	}

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

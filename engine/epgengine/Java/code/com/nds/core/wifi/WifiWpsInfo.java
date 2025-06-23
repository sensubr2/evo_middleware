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
 *  File Name           :  WifiWpsInfo.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi protected setup info used by wifi manager.
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <p>
 * <code>WifiWpsInfo</code> provides information of WPS(wireless protected
 * setup)for access point.
 * </p>
 * Application can get WPS info for each access point found as scan result using
 * methods of{@link WifiAccessPointInfo#getWpsInfo()}.<br>
 * <strong>Note:</strong> WPS info will be valid only if
 * {@link WifiAccessPointInfo#hasWpsInfo()} status is true.
 */

public interface WifiWpsInfo {

	/**
	 * Informs that WPS is disabled on the specified AP or registrar.
	 */
	public static final int WIFI_WPS_STATE_DISABLED = 0x00;
	/**
	 * Informs that WPS is not configured on provided Access point/Registrar.
	 */
	public static final int WIFI_WPS_STATE_NOT_CONFIGURED = 0x01;
	/**
	 * Informs application that WPS configured on provided Access point or
	 * registrar.
	 */
	public static final int WIFI_WPS_STATE_CONFIGURED = 0x02;

	/**
	 * Method to get Access point lock state.
	 * 
	 * @return the isApLocked<br>
	 *         1: true, access point shall not accept any new registrars to be
	 *         added.<br>
	 *         2: false, access shall accept new registrars to be added.<br>
	 */
	public boolean isAPLocked();

	/**
	 * Indicate if the registrar is activated to add new enrollee.
	 * 
	 * @return 1: if registrar is active<br>
	 *         0: if registrar is active
	 */
	public int isRegistrarActive();

	/**
	 * Method to get WPS device password type to be used to register with access
	 * point.It shall be one of he following type:
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_DEFAULT}<br>
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_USER_SPECIFIED}<br>
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED}<br>
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_REKEY}<br>
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_PUSH_BUTTON}<br>
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED}<br>
	 * 
	 * @return the wpsDevicePasswordType
	 */
	public int getWpsDevicePasswordType();

	/**
	 * Method to get Device config method.It shall be bit field containing one
	 * or more of following type:
	 * {@link WifiDevice#WIFI_WPS_CONFIG_NOT_SUPPORTED}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_LABEL}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_DISPLAY}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_PUSH_BUTTON}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_KEYPAD}<br>
	 * 
	 * @return the wpsDeviceConfigMethod
	 */
	public int getWpsDeviceConfigMethod();

	/**
	 * Method to get the UUID [Universally unique identifier] present status.
	 * Indicates if the UUID of access point is available.It should be available
	 * if the access point supports dual band and push button configuration is
	 * available in both bands.
	 * 
	 * @return the UUID status.<br>
	 *         1. UUID is available.<br>
	 *         0. UUID is not available.
	 */
	public int hasUUID();

	/**
	 * Method to get RF bands.It shall be bit field containing one or more of
	 * the following type: {@link WifiDevice#WIFI_FREQUENCY_BAND_MASK_2_4GHZ}
	 * {@link WifiDevice#WIFI_FREQUENCY_BAND_MASK_5GHZ}
	 * 
	 * @return the rfBands
	 */
	public int getRfBands();

	/**
	 * Method to get WPS state.It shall be one of the following types:
	 * {@link #WIFI_WPS_STATE_CONFIGURED}<br> {@link #WIFI_WPS_STATE_NOT_CONFIGURED}<br>
	 * {@link #WIFI_WPS_STATE_DISABLED}<br>
	 * 
	 * @return the wpsState - one of the specified states
	 */
	public int getWpsState();

	/**
	 * Method to get UUID of the access point.It should be present only if
	 * {@link WifiWpsInfo#hasUUID} returns true.
	 * 
	 * @return 1. UUID if {@link #hasUUID()} is true.<br>
	 *         2. null , if {@link #hasUUID()} is false.
	 */
	public byte[] getUUID();
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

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
 *  File Name           :  WifiWpsRegisterInfo.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  WPS interfaces
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <p>
 * <code>WifiWpsRegisterInfo</code> provides interfaces to configure the
 * information required for WPS registration i.e.
 * {@link WifiManager#initiateWpsRegistration(WifiWpsRegisterInfo)}.<br>
 * Application needs to fill the registration information by calling
 * <code>WifiWpsRegisterInfo</code> methods before initiate the WPS
 * registration.
 */
public interface WifiWpsRegisterInfo {

	/**
	 * WPS devicePasswordType Default,used for PIN based registration.<br>
	 * Device password shall be set by generating password using
	 * {@link WifiManager#generateWpsDevicePassword()}.<br>
	 * If generated password is invalid, application will receive
	 * {@link WifiStatusEvent#WIFI_WPS_INVALID_PIN} status.
	 */
	public static final int WIFI_WPS_PIN_TYPE_DEFAULT = 0x0000;
	/**
	 * User specified PIN.Application should create this password manually.<br>
	 * Password shall be 4 digit or 8 digit in length.
	 */
	public static final int WIFI_WPS_PIN_TYPE_USER_SPECIFIED = 0x0001;
	/**
	 * Machine specified PIN.Device password is machine generated and already
	 * known to he registrar.<br>
	 * Application should set password field as 0 by using
	 * {@link #setDevicePassword(byte[])}.
	 */
	public static final int WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED = 0x0002;
	/**
	 * The device password is the rekey password generated based on previous WPS
	 * registration by the Wifi network.<br>
	 * Application should set password field as 0 by using
	 * {@link #setDevicePassword(byte[])}.
	 */
	public static final int WIFI_WPS_PIN_TYPE_REKEY = 0x0003;
	/**
	 * Push button Type. Application should set password field as 0 by using
	 * {@link #setDevicePassword(byte[])}.
	 */
	public static final int WIFI_WPS_PIN_TYPE_PUSH_BUTTON = 0x0004;
	/**
	 * The device password is provided by registrar and is known to the
	 * registrar previously. Application shall specify registrar provided
	 * password using {@link #setDevicePassword(byte[])}.
	 */
	public static final int WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED = 0x0005;

	/**
	 * Max length of device password to be entered.
	 */
	public static final int WIFI_WPS_MAX_DEVICE_PWD_LENGTH = 8;

	/**
	 * Method to get UUID value. UUID value can be obtained by calling
	 * {@link WifiDevice#getUUID()}.
	 * 
	 * @return uuid (universally unique identifier)
	 */
	public String getDeviceUUID();

	/**
	 * Method to set UUID value. UUID value can be obtained by calling
	 * {@link WifiDevice#getUUID()}.
	 * 
	 * @param uuid
	 *            (universally unique identifier)
	 * @throws NullPointerException
	 *             - if uuid is null.
	 */
	public void setDeviceUUID(String uuid) throws NullPointerException;

	/**
	 * Method to get device password.Maximum length of password will be
	 * {@link #WIFI_WPS_MAX_DEVICE_PWD_LENGTH}
	 * 
	 * @return - password of the wifi device which supports WPS.
	 */
	public byte[] getDevicePassword();

	/**
	 * Method to set device password.Maximum length of password will be
	 * {@link #WIFI_WPS_MAX_DEVICE_PWD_LENGTH}
	 * 
	 * @param passwd
	 *            - password to be entered.
	 */
	public void setDevicePassword(byte[] passwd);

	/**
	 * Method to get WPS configuration methods supported by the AP or registrar.
	 * This shall be bitfield of the following type:
	 * {@link WifiDevice#WIFI_WPS_CONFIG_NOT_SUPPORTED}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_LABEL}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_DISPLAY}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_PUSH_BUTTON}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_KEYPAD}<br>
	 * 
	 * @return configMethod - wps configuration method for the wifi device.
	 * 
	 */
	public int getConfigMethod();

	/**
	 * Method to set WPS configuration methods supported by the AP or registrar.
	 * This shall be bitfield of the following types:
	 * {@link WifiDevice#WIFI_WPS_CONFIG_NOT_SUPPORTED}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_LABEL}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_DISPLAY}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_PUSH_BUTTON}<br>
	 * {@link WifiDevice#WIFI_WPS_CONFIG_KEYPAD}<br>
	 * 
	 * @param configMethod
	 *            - one of the wps configuration method to be set.
	 * @throws IllegalArgumentException
	 *             - if configMethod is invalid.
	 */
	public void setConfigMethod(int configMethod)
			throws IllegalArgumentException;

	/**
	 * Method to get WPS device password type to be used to register with the AP
	 * or registrar. This shall be a one of the following type:<br>
	 * {@link #WIFI_WPS_PIN_TYPE_DEFAULT}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_USER_SPECIFIED}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_REKEY}<br> {@link #WIFI_WPS_PIN_TYPE_PUSH_BUTTON}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED}<br>
	 * 
	 * @return devicePasswordType - one of the specified password type
	 */
	public int getDevicePasswordType();

	/**
	 * Method to set WPS device password type to be used to register with the AP
	 * or registrar. This shall be a one of the following type:<br>
	 * {@link #WIFI_WPS_PIN_TYPE_DEFAULT}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_USER_SPECIFIED}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_REKEY}<br> {@link #WIFI_WPS_PIN_TYPE_PUSH_BUTTON}<br>
	 * {@link #WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED}<br>
	 * 
	 * @param devicePasswordType
	 *            - one of the specified password type
	 * @throws IllegalArgumentException
	 *             - if devicePwdType is invalid.
	 */
	public void setDevicePasswordType(int devicePwdType)
			throws IllegalArgumentException;

	/*
	 * Method to set the length of the password which is set using {@link
	 * WifiWpsRegisterInfo#setDevicePassword(byte[])}
	 * 
	 * @param devicePasswordLength - length of password
	 * 
	 * @throws IllegalArgumentException - if devicePwdLength is invalid.
	 * 
	 * public void setDevicePasswordLength(int devicePwdLength) throws
	 * IllegalArgumentException;
	 */

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

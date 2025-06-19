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
 *  File Name           :  WifiWpsRegisterInfoImpl
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi protected setup info used by wifi manager
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <p>
 * <code>WifiWpsRegisterInfoImpl</code> provides implementation for
 * <code>WifiWpsRegisterInfo</code>.
 * </p>
 */
public class WifiWpsRegisterInfoImpl implements WifiWpsRegisterInfo {
	private String uuid;
	private byte[] devicePassword;
	private int configMethod;
	private int devicePasswordType;

	/*
	 * protected default constructor
	 */
	protected WifiWpsRegisterInfoImpl() {
		this.uuid = null;
		this.devicePassword = null;
		this.configMethod = WifiDevice.WIFI_WPS_CONFIG_NOT_SUPPORTED;
		this.devicePasswordType = WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_DEFAULT;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#getDeviceUUID()
	 */
	public String getDeviceUUID() {
		return this.uuid;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.wifi.WifiWpsRegisterInfo#setDeviceUUID(java.lang.String)
	 */
	public void setDeviceUUID(String uuid) throws NullPointerException {
		if (uuid == null) {
			throw new NullPointerException();
		}

		this.uuid = uuid;

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#getConfigMethod()
	 */
	public int getConfigMethod() {
		return this.configMethod;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#setConfigMethod(int)
	 */
	public void setConfigMethod(int configMethod)
			throws IllegalArgumentException {
		if ((configMethod > (WifiDevice.WIFI_WPS_CONFIG_KEYPAD
				| WifiDevice.WIFI_WPS_CONFIG_DISPLAY | WifiDevice.WIFI_WPS_CONFIG_LABEL))
				|| (configMethod < WifiDevice.WIFI_WPS_CONFIG_NOT_SUPPORTED)) {
			throw new IllegalArgumentException();
		}
		this.configMethod = configMethod;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#getDevicePassword()
	 */
	public byte[] getDevicePassword() {
		return this.devicePassword;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#setDevicePassword(byte[])
	 */
	public void setDevicePassword(byte[] passwd) {
		this.devicePassword = passwd;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#getDevicePasswordType()
	 */
	public int getDevicePasswordType() {
		return this.devicePasswordType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiWpsRegisterInfo#setDevicePasswordType(int)
	 */
	public void setDevicePasswordType(int devicePwdType)
			throws IllegalArgumentException {
		if ((devicePwdType < WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_DEFAULT)
				|| (devicePwdType > WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED)) {
			throw new IllegalArgumentException();
		}
		this.devicePasswordType = devicePwdType;
	}
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

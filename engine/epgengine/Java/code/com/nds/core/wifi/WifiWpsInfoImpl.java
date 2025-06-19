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
 *  File Name           :  WifiWpsInfoImpl.java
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
 * <code>WifiWpsInfoImpl</code> provides implementation for WifiWpsInfo.
 * </p>
 */

public class WifiWpsInfoImpl implements WifiWpsInfo {
	private byte[] uuID;
	private int wpsState;
	private boolean isAPLocked;
	private int isRegistrarActive;
	private int wpsDevicePasswordType;
	private int wpsDeviceConfigMethod;
	private int hasUUID;
	private int rfBands;

	/*
	 * Protected default Constructor
	 */
	protected WifiWpsInfoImpl() {		
		this.wpsState = WIFI_WPS_STATE_DISABLED;
		this.isAPLocked = false;
		this.isRegistrarActive = 0;
		this.wpsDeviceConfigMethod = WifiDevice.WIFI_WPS_CONFIG_NOT_SUPPORTED;
		this.wpsDevicePasswordType = WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_DEFAULT;
		this.hasUUID = 0;
		this.rfBands = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#isAPLocked()
	 */
	public boolean isAPLocked() {
		return this.isAPLocked;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#isRegistrarActive()
	 */
	public int isRegistrarActive() {
		return this.isRegistrarActive;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#getWpsDevicePasswordType()
	 */
	public int getWpsDevicePasswordType() {
		return this.wpsDevicePasswordType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#getWpsDeviceConfigMethod()
	 */
	public int getWpsDeviceConfigMethod() {
		return this.wpsDeviceConfigMethod;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#hasUUID()
	 */
	public int hasUUID() {
		return this.hasUUID;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#getRfBands()
	 */
	public int getRfBands() {
		return this.rfBands;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#getWpsState()
	 */
	public int getWpsState() {
		return this.wpsState;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiWpsInfo#getUUID()
	 */
	public byte[] getUUID() {
		return this.uuID;
	}
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

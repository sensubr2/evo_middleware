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
 *  File Name           :  WifiPersistentInfoImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         : Interface implementation for wifi persistent information
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 * <p>
 * <code>WifiPersistentInfoImpl</code> provides implementation for
 * <code>WifiPersistentInfo</code> interface.
 * </p>
 */
public class WifiPersistentInfoImpl implements WifiPersistentInfo {

	private WifiConnectionInfo connectionInfo;
	private int connectionType;
	private int operatingMode;
	private boolean isWifiEnable;
	private static final int WIFI_DEFAULT_PERSISTENT_INFO = 0x03;

	/*
	 * Protected constructor
	 */
	protected WifiPersistentInfoImpl(int deviceHandle) throws WifiException {
		int ret = -1;
		connectionInfo = new WifiConnectionInfoImpl(deviceHandle);

		ret = natGetWifiPersistentInfo(this);
		if (ret == WifiManager.JNI_ERROR) {
			throw new WifiException(
					WifiException.GET_WIFI_PERSISTENT_INFO_FAILED);
		} else if (ret == WIFI_DEFAULT_PERSISTENT_INFO) {
			throw new WifiException(WifiException.WIFI_DEFAULT_PERSISTENT_INFO);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiPersistentInfo#getAccessPointConnectionType()
	 */
	public int getAccessPointConnectionType() {
		return this.connectionType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiPersistentInfo#isWifiEnabled()
	 */
	public boolean isWifiEnabled() {

		return this.isWifiEnable;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiPersistentInfo#getConnectionInfo()
	 */
	public WifiConnectionInfo getConnectionInfo() {
		return this.connectionInfo;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiPersistentInfo#getOperatingMode()
	 */
	public int getOperatingMode() {
		return this.operatingMode;
	}

	// native method
	private static native int natGetWifiPersistentInfo(WifiPersistentInfo objPersistentInfo);

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

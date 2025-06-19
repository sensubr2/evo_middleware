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
 *  File Name           :  WifiAccessPointImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Implements WifiAccessPoint interface for access point identity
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
 * <code>WifiAccessPointImpl</code > provides implementation of WifiAccessPoint.
 * </p>
 *
 */
public class WifiAccessPointImpl implements WifiAccessPoint {

	// private WifiAccessPointInfo accessPointInfo;
	/*
	 * Access point name which is also called as SSID.
	 */
	private String apName;
	/*
	 * Mac Address of the Wifi access point device
	 */
	private byte[] macAddr;
	/*
	 * device handle of Wifi Device
	 */
	private int deviceHandle;

	protected WifiAccessPointImpl() {
		/* Default constructor */
	}

	/*
	 * protected constructor
	 */
	protected WifiAccessPointImpl(int deviceHandle) {
		this.deviceHandle = deviceHandle;
	}

	protected WifiAccessPointImpl(String accessPointName) {
		this.apName = accessPointName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPoint#getMACAddress()
	 */
	public byte[] getMACAddress() {
		return this.macAddr;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPoint#getName()
	 */
	public String getName() {
		return this.apName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPoint#getWifiAccessPointInfo()
	 */
	public WifiAccessPointInfo getWifiAccessPointInfo() throws WifiException {

		if (this.macAddr == null) {

			throw new WifiException(WifiException.INVALID_MAC_ADDRESS);
		}
		final WifiAccessPointInfo accessPointInfo = new WifiAccessPointInfoImpl();

		if (natGetAccessPointInformation(this.deviceHandle, this.macAddr,
				accessPointInfo) != WifiManager.JNI_OK) {
			throw new WifiException(WifiException.GET_AP_INFO_FAILED);
		}
		return accessPointInfo;
	}

	// Native method
	public static native int natGetAccessPointInformation(int devicehandle,
			byte[] macAddr, WifiAccessPointInfo accessPointInfo);

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

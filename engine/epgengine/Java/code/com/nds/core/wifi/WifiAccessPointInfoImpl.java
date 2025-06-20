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
 *  File Name           :  WifiAccessPointInfoImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  implements WifiAccessPointInfo
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 *
 * <p>
 * <code>WifiAccessPointInfoImpl</code> provides implementation for
 * <code>WifiAccessPointInfo</code>
 * </p>
 *
 */
public class WifiAccessPointInfoImpl implements WifiAccessPointInfo {
	private WifiEncryption[] encryptions = null;
	private WifiWpsInfo wpsInfo;
	private int standards;
	private int operatingMode;
	private int signalStrength;
	private int channelNumber;
	private boolean hasWpsInfo;

	/*
	 * protected constructor
	 */
	protected WifiAccessPointInfoImpl() {
		wpsInfo = (WifiWpsInfo) new WifiWpsInfoImpl();
		encryptions = new WifiEncryptionImpl[MAX_ENCRYPTIONS_SUPPORTED_BY_AP];
		for (int index = 0; index < MAX_ENCRYPTIONS_SUPPORTED_BY_AP; index++) {
			this.encryptions[index] = (WifiEncryption) new WifiEncryptionImpl();
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getSupportedEncryptionInfo()
	 */
	public WifiEncryption[] getSupportedEncryptionInfo() {
		return this.encryptions;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getWpsInfo()
	 */
	public WifiWpsInfo getWpsInfo() {

		if (this.hasWpsInfo) {
			return this.wpsInfo;
		}else{
			return null;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getOperatingMode()
	 */
	public int getOperatingMode() {
		return this.operatingMode;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getChannelNumber()
	 */
	public int getChannelNumber() {
		return this.channelNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getStandards()
	 */
	public int getStandards() {
		return this.standards;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#getSignalStrength()
	 */
	public int getSignalStrength() {
		return this.signalStrength;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiAccessPointInfo#hasWpsInfo()
	 */
	public boolean hasWpsInfo() {
		return this.hasWpsInfo;
	}

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

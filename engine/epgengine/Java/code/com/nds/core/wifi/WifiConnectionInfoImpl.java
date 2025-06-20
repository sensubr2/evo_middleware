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
 *  File Name           :  WifiConnectInfoImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains Wifi connection info used by Wifi manager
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

import com.nds.core.util.OperationNotSupportedException;

/**
 *
 * <p>
 * <code>WifiConnectInfoImpl</code> provides implementation for WifiConnectInfo
 * interface.
 * </p>
 *
 */
public class WifiConnectionInfoImpl implements WifiConnectionInfo {
	/*
	 * <code>WifiAccessPoint</code>which contains Wifi access point name, MAC
	 * address of an access point device and access point information.
	 */
	protected WifiAccessPoint ap;
	/*
	 * Encryption key wich is also called as pass phrase.
	 */
	protected byte[] key;
	/*
	 * Type of encryption supported by the access point.
	 */
	protected int encryptionType;
	/*
	 * Authentication algorithm used for WEP encryption type.
	 */
	protected int authenticationAlg;

	/*
	 * This flag is used to indicate ASCII or Non-ASCII encryption key type and
	 * only for encryption type WPA/WPA2 .
	 */
	protected boolean isAscii;
	
	protected WifiConnectionInfoImpl(WifiAccessPoint ap) {
		this.ap = ap;
		this.encryptionType = WIFI_ENCRYPTION_NONE;
		this.authenticationAlg = WIFI_WEP_AUTH_ALG_NONE;
		this.key = null;
		this.isAscii = true;
	}

	/*
	 * protected constructor
	 */
	protected WifiConnectionInfoImpl() {

		ap = new WifiAccessPointImpl();
		this.encryptionType = WIFI_ENCRYPTION_NONE;
		this.authenticationAlg = WIFI_WEP_AUTH_ALG_NONE;
		this.key = null;
		this.isAscii = true;
	}

	/*
	 * protected constructor
	 */
	protected WifiConnectionInfoImpl(int deviceHandle) {

		ap = new WifiAccessPointImpl(deviceHandle);
		this.encryptionType = WIFI_ENCRYPTION_NONE;
		this.authenticationAlg = WIFI_WEP_AUTH_ALG_NONE;
		this.key = null;
		this.isAscii = true;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#getAccessPoint()
	 */
	public WifiAccessPoint getAccessPoint() {
		return this.ap;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#getEncryptionAlg()
	 */
	public int getEncryptionAlg() {
		return this.authenticationAlg;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#getEncryptionKey()
	 */
	public byte[] getEncryptionKey() {
		return this.key;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#getEncryptionType()
	 */
	public int getEncryptionType() {
		return this.encryptionType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionAlg(int)
	 */
	public void setEncryptionAlg(int encryptionAlg)
			throws IllegalArgumentException, OperationNotSupportedException {
		if ((encryptionAlg != WIFI_WEP_AUTH_ALG_OPEN)
				&& (encryptionAlg != WIFI_WEP_AUTH_ALG_SHARED_KEY)) {
			throw new IllegalArgumentException();
		}
		this.authenticationAlg = encryptionAlg;
	}

	/*
	 * @deprecated
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionKey(byte[])
	 */
	public void setEncryptionKey(byte[] key) throws NullPointerException {
		if (key == null) {
			throw new NullPointerException();
		}
		this.key = key;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionKey(byte[],
	 * boolean isAscii)
	 */
	public void setEncryptionKey(final byte[] key, final boolean isAscii) {
		if ((key == null) || (key.length == 0)) {
			throw new IllegalArgumentException();
		}
		this.key = key;

		if ((this.encryptionType == WIFI_ENCRYPTION_WPA)
				|| (this.encryptionType == WIFI_ENCRYPTION_WPA2) || (this.encryptionType == WIFI_ENCRYPTION_WPA2_MIXED)) {
			this.isAscii = isAscii;
		}
	}
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiConnectionInfo#setEncryptionType(int)
	 */
	public void setEncryptionType(int encryptionType)
			throws IllegalArgumentException, OperationNotSupportedException {
		if ((encryptionType != WIFI_ENCRYPTION_WPA2_MIXED)&&(encryptionType < WIFI_ENCRYPTION_UNDEF
				|| encryptionType > WIFI_ENCRYPTION_WPA2)) {
			throw new IllegalArgumentException();
		}
		this.encryptionType = encryptionType;
	}

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

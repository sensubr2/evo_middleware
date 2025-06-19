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
 *  Task/Module Name    :  Proj.com.nds.epg.ip
 *  File Name           :  WifiEncryptionImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi encryption info used by wifi manager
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
 * <code>WifiEncryption</code> provides implementation of
 * <code>WifiEncryption</code>.
 * 
 * </p>
 */
public class WifiEncryptionImpl implements WifiEncryption {

	private int encryption;
	private int groupCiphers;
	private int pairwiseCiphers;
	private int authenticationSuite;

	/*
	 * Protected default constructor
	 */
	protected WifiEncryptionImpl() {		
		this.encryption = 0;
		this.groupCiphers = 0;
		this.pairwiseCiphers = 0;
		this.authenticationSuite = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiEncryption#getSupportedEncryption()
	 */
	public int getSupportedEncryption() {
		return encryption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiEncryption#getGroupCiphers()
	 */
	public int getGroupCiphers() {
		return groupCiphers;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiEncryption#getPairwiseCiphers()
	 */
	public int getPairwiseCiphers() {
		return pairwiseCiphers;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.wifi.WifiEncryption#getAuthenticationSuite()
	 */
	public int getAuthenticationSuite() {
		return authenticationSuite;
	}
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

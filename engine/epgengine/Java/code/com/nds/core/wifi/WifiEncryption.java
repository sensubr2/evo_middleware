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
 *  File Name           :  WifiEncryption.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi encryption info used by wifi manager
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

/**
 * <p>
 * <code>WifiEncryption</code> provides information for wifi encryption
 * parameters of an access point.
 * </p>
 */
public interface WifiEncryption {

	/**
	 * No cipher suite
	 */
	public static final int WIFI_CIPHER_SUITE_NONE = 0x01;
	/**
	 * Unsupported cipher suite
	 */
	public static final int WIFI_CIPHER_SUITE_UNSUPPORTED = 0x02;
	/**
	 * Cipher Suite TKIP
	 */
	public static final int WIFI_CIPHER_SUITE_TKIP = 0x04;
	/**
	 * Cipher Suite CCMP
	 */
	public static final int WIFI_CIPHER_SUITE_CCMP = 0x08;
	/**
	 * No authentication suite
	 */
	public static final int WIFI_AUTHENTICATION_SUITE_NONE = 0x01;
	/**
	 * Unsupported authentication suite
	 */
	public static final int WIFI_AUTHENTICATION_SUITE_UNSUPPORTED = 0x02;
	/**
	 * PSK authentication suite
	 */
	public static final int WIFI_AUTHENTICATION_SUITE_PSK = 0x04;

	/**
	 * Method to get encryption type.It shall be one of the following types:
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_UNDEF}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_NONE}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_UNSUPPORTED}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_WEP128}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_WEP64}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_WPA}<br>
	 * {@link WifiConnectionInfo#WIFI_ENCRYPTION_WPA2}<br>
	 * 
	 * @return - one of the specified encryption type
	 */
	public int getSupportedEncryption();

	/**
	 * Method to get group cipher type.It shall be one of the following type:
	 * {@link WifiEncryptionWIFI_CIPHER_SUITE_NONE}
	 * {@link WIFI_CIPHER_SUITE_UNSUPPORTED} {@link WIFI_CIPHER_SUITE_TKIP}
	 * {@link WIFI_CIPHER_SUITE_CCMP}
	 * 
	 * @return - one of the specified group ciphers
	 */
	public int getGroupCiphers();

	/**
	 * Method to get pairwise ciphers.
	 * 
	 * @return - pairwise ciphers
	 */
	public int getPairwiseCiphers();

	/**
	 * Authentication suite supported by the AP. This shall be one of constants.<br>
	 * {@link WifiEncryption#WIFI_AUTHENTICATION_SUITE_PSK}<br>
	 * {@link WifiEncryption#WIFI_AUTHENTICATION_SUITE_UNSUPPORTED}<br>
	 * {@link WifiEncryption#WIFI_AUTHENTICATION_SUITE_PSK}<br>
	 * 
	 * @return - one of the specified suites
	 */
	public int getAuthenticationSuite();
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

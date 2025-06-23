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
 *  File Name           :  WifiConnectInfo.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains wifi access point connection info
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.util.OperationNotSupportedException;

/**
 * <p>
 * <code>WifiConnectionInfo</code> provides interfaces for connection info of an
 * access point device.
 * </p>
 *
 * Application can use <code>WifiConnectionInfo</code> object to establish the
 * connection using {@link WifiManager#connect(WifiConnectionInfo)}. <br>
 * Application needs to provides the information of encryption type,encryption
 * algorithms and application specified encryption keys of selected access point
 * device for connection establishment.
 *
 */
public interface WifiConnectionInfo {

	/**
	 * Maximum length of WEP64 key set by application using
	 * {@link #setEncryptionKey(byte[])} , provided encryption type as
	 * {@link WifiDevice#WIFI_ENCRYPTION_WEP64}.
	 */
	public static final int WIFI_WEP64_KEY_LENGTH = 5;
	/**
	 *
	 * Maximum length of WEP128 key, provided encryption type as
	 * {@link WifiDevice#WIFI_ENCRYPTION_WEP128}.
	 */
	public static final int WIFI_WEP128_KEY_LENGTH = 13;
	/**
	 *
	 * Maximum length of WPA ASCII key, provided encryption type as
	 * {@link WifiDevice#WIFI_ENCRYPTION_WPA} or
	 * {@link WifiDevice#WIFI_ENCRYPTION_WPA2}.
	 *
	 */
	public static final int WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH = 63;

	/**
	 *
	 * Minimum length of WPA/WPA2 ASCII key, provided encryption type as
	 * {@link WifiDevice#WIFI_ENCRYPTION_WPA} or
	 * {@link WifiDevice#WIFI_ENCRYPTION_WPA2}.
	 *
	 */
	public static final int WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH = 8;

	/**
	 * WEP(Wired Equivalent Privacy) Authentication algorithm types, which are
	 * set by {@link #setEncryptionAlg(int)}. No authentication algorithm for
	 * WEP encryption type.
	 */
	public static final int WIFI_WEP_AUTH_ALG_NONE = 0x00;
	/**
	 * Authentication algorithm is OPEN for WEP encryption type.
	 */
	public static final int WIFI_WEP_AUTH_ALG_OPEN = 0x01;
	/**
	 * Authentication algorithm is SHARED for WEP encryption type.
	 */
	public static final int WIFI_WEP_AUTH_ALG_SHARED_KEY = 0x02;

	/**
	 * Undefined encryption method.
	 */
	public static final int WIFI_ENCRYPTION_UNDEF = 0x00;
	/**
	 * Encryption type will Open.Unsecure network.
	 */
	public static final int WIFI_ENCRYPTION_NONE = 0x01;
	/**
	 * Unsupported encryption method.
	 */
	public static final int WIFI_ENCRYPTION_UNSUPPORTED = 0x02;
	/**
	 * WEP64(also known as Wired Equivalent Privacy) encryption mechanism
	 */
	public static final int WIFI_ENCRYPTION_WEP64 = 0x04;
	/**
	 * WEP-128 encryption mechanism
	 */
	public static final int WIFI_ENCRYPTION_WEP128 = 0x08;
	/**
	 * WPA encryption mechanism
	 */
	public static final int WIFI_ENCRYPTION_WPA = 0x10;
	/**
	 * WPA-2 encryption mechanism
	 */
	public static final int WIFI_ENCRYPTION_WPA2 = 0x20;
	/**
	 * WPA/WPA-2 encryption mechanism
	 * New Macro introduced to support mixed mode encryption i.e both WPA and WPA2 are supported by AP and WiFi helper as well
	 * If any other mixed mode encryption to be supported in future, please do use the contiguous numbers from here for the new macros introduced
	 */
	public static final int WIFI_ENCRYPTION_WPA2_MIXED = 0x50;
	/**
	 * Method used to set encryption type.<br>
	 * Possible types type could be:<br> {@link WifiDevice#WIFI_ENCRYPTION_UNDEF}<br>
	 * {@link #WIFI_ENCRYPTION_NONE}<br> {@link #WIFI_ENCRYPTION_UNSUPPORTED}<br>
	 * {@link #WIFI_ENCRYPTION_WEP128}<br> {@link #WIFI_ENCRYPTION_WEP64}<br>
	 * {@link #WIFI_ENCRYPTION_WPA}<br> {@link #WIFI_ENCRYPTION_WPA2}<br>
	 * {@link #WIFI_ENCRYPTION_WPA2_MIXED}<br>
	 *
	 * @param - encryptionType
	 * @throws IllegalArgumentException
	 *             - if invalid encryptionType
	 * @throws OperationNotSupportedException
	 *             - if application tries to set encryption type for an access
	 *             point which was discover during WPS registration.
	 */
	public void setEncryptionType(int encryptionType)
			throws IllegalArgumentException, OperationNotSupportedException;

	/**
	 * Method to set WEP authentication algorithm to be used. Client shall try
	 * for both WIFI_WEP_AUTH_ALG_OPEN and WIFI_WEP_AUTH_ALG_SHARED_KEY
	 * authorization , if the first one chosen fails to authenticate.
	 *
	 * @param encryptionAlg
	 *            type - {@link WifiConnectionInfo#WIFI_WEP_AUTH_ALG_OPEN},
	 *            {@link WifiConnectionInfo#WIFI_WEP_AUTH_ALG_SHARED_KEY}
	 * @throws IllegalArgumentException
	 *             - if invalid encryptionAlg
	 * @throws OperationNotSupportedException
	 *             - if application tries to set encryption algo for an access
	 *             point which was discover during WPS registration.
	 */
	public void setEncryptionAlg(int encryptionAlg)
			throws IllegalArgumentException, OperationNotSupportedException;

	/**
	 * @deprecated use setEncryptionKey(byte[] key, boolean isAscii).<br>
	 * Method to set actual encryption key for the access point. Length of keys
	 * varies according to encryption type.<br>
	 * 1. {@link #WIFI_WEP64_KEY_LENGTH} for WIFI_ENCRYPTION_WEP64.<br>
	 * 2. {@link #WIFI_WEP128_KEY_LENGTH} for WIFI_ENCRYPTION_WEP128.<br>
	 * 3. In case of WPA/WPA2 minimum length of the encryption key used by
	 * application will be {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH} and
	 * maximum length will be {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH}.
	 *
	 * @param key
	 *            - byte array which has the key value.
	 * @throws NullPointerException
	 *             - If key is null.<strong>Key value can be set to 0 in case of
	 *             unsecured connection.</strong>
	 *
	 * @throws OperationNotSupportedException
	 *             - if application tries to set encryption key for an access
	 *             point which was discover during WPS registration.
	 */
	public void setEncryptionKey(byte[] key)
			throws OperationNotSupportedException, NullPointerException;

	/**
	 * Method to set actual encryption key and a flag to indicate ascii or
	 * non-ascii encryption key for the access point(specific to WPA/WPA2
	 * encryption type). Length of key varies according to encryption type.<br>
	 * 1. {@link #WIFI_WEP64_KEY_LENGTH} for WIFI_ENCRYPTION_WEP64.<br>
	 * 2. {@link #WIFI_WEP128_KEY_LENGTH} for WIFI_ENCRYPTION_WEP128.<br>
	 * 3. In case of WPA/WPA2 minimum length of the encryption key used by
	 * application will be {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH} and
	 * maximum length will be {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH}.
	 * 
	 * @param key
	 *            - byte array which has the key value.
	 * 
	 * @param isAscii
	 *            - flag which indicates ascii or non-ascii encryption key type.
	 *            This flag is specific only to WPA/WPA2 encryption type. If the
	 *            flag is set to true then the max buffer allocated for the
	 *            encryption key in the native will be 64 bytes, otherwise 32
	 *            bytes.
	 * @throws IllegalArgumentException
	 *             - If key is null.<strong>Key value can be set to 0 in case of
	 *             unsecured connection.</strong><br>
	 *             - If length of key is 0.
	 * 
	 * @throws OperationNotSupportedException
	 *             - if application tries to set encryption key for an access
	 *             point which was discover during WPS registration.
	 */
	public void setEncryptionKey(byte[] key, boolean isAscii);

	/**
	 * Method to get encryption type supported by the access point.<br>
	 * Possible encryption types are: <br> {@link #WIFI_ENCRYPTION_NONE}<br>
	 * {@link #WIFI_ENCRYPTION_UNSUPPORTED}<br> {@link #WIFI_ENCRYPTION_WEP128}<br>
	 * {@link #WIFI_ENCRYPTION_WEP64}<br> {@link #WIFI_ENCRYPTION_WPA}<br>
	 * {@link #WIFI_ENCRYPTION_WPA2}<br>
	 *
	 * @return - encryption type <br>
	 */
	public int getEncryptionType();

	/**
	 * Method to get encryption algorithm for WEP encryption types.
	 *
	 * @return - encryption algorithm {@link #WIFI_WEP_AUTH_ALG_OPEN} or
	 *         {@link #WIFI_WEP_AUTH_ALG_SHARED_KEY}
	 */
	public int getEncryptionAlg();

	/**
	 * Method to get encryption key for access point.Possible length of
	 * encryption keys will be:<br>
	 * 1. {@link #WIFI_WEP64_KEY_LENGTH} for WIFI_ENCRYPTION_WEP64.<br>
	 * 2. {@link #WIFI_WEP128_KEY_LENGTH} for WIFI_ENCRYPTION_WEP128.<br>
	 * 3.In case of WPA/WPA2 minimum and maximum length would be
	 * {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH},
	 * {@link #WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH}.
	 *
	 * @return - byte array contains key.
	 */
	public byte[] getEncryptionKey();

	/**
	 * Method to get Access point which application has used for connection.
	 *
	 * @return - <code>WifiAccessPoint</code> object.
	 */
	public WifiAccessPoint getAccessPoint();

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

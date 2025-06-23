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
 *  File Name           :  WifiAccessPointInfo.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Contains the interfaces related to scanned Wifi access point. 
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;


/**
 * <p>
 * <code>WifiAccessPointInfo</code> provides information of an access point
 * like: <br>
 * 1. Supported encryption types for the specified AP. <br>
 * 2. Standards used for Wifi network.<br>
 * 3. WPS (wireless protected setup)information, if specified Access point
 * supports WPS.<br>
 * 4. Signal strength for connected access point signal.
 * </p>
 */
public interface WifiAccessPointInfo {

	/**
	 * WiFi standard 802.11a network
	 */
	public static final int WIFI_STANDARD_802_11_A = 0x01;
	/**
	 * WiFi standard 802.11b network
	 */
	public static final int WIFI_STANDARD_802_11_B = 0x02;
	/**
	 * WiFi standard 802.11g network
	 */
	public static final int WIFI_STANDARD_802_11_G = 0x04;
	/**
	 * WiFi standard 802.11n network
	 */
	public static final int WIFI_STANDARD_802_11_N = 0x08;

	/**
	 * Maximum encryptions supported by an access point.
	 */
	public static final int MAX_ENCRYPTIONS_SUPPORTED_BY_AP = 3;

	/*
	 * Method to get Access point name and MAC address.Application can call
	 * <code>WifiAccessPoint</code> methods:<br> {@link
	 * WifiAccessPoint#getName()}<br> {@link WifiAccessPoint#getMACAddress()}
	 * and to get the access point name and MAC address <br>
	 * 
	 * @return - <code>WifiAccessPoint</code> object
	 * 
	 * public WifiAccessPoint getWifiAccessPoint();
	 */

	/*
	 * Method to get supported encryption type by access device point. Possible
	 * types of encryption:<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_UNDEF}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_NONE}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_UNSUPPORTED}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_WEP128}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_WEP64}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_WPA}<br> {@link
	 * WifiConnectionInfo#WIFI_ENCRYPTION_WPA2}<br>
	 * 
	 * @return - supported Wifi encryption type
	 * 
	 * public int getSupportedEncryptionInfo();
	 */
	/**
	 * Method to get encryption info.
	 * <code>WifiEncryption<code> object methods can be used to get supported encryption information for an access point.<br>
	 *  {@link WifiEncryption#getAuthenticationSuite()}<br>
	 *  {@link WifiEncryption#getSupportedEncryption()()}<br>
	 *  {@link WifiEncryption#getGroupCiphers()}<br>
	 *  {@link WifiEncryption#getPairwiseCiphers()}<br>
	 * 
	 * @return - Array of <code>WifiEncryption</code> object.<br>
	 *         Maximum size of array would be
	 *         {@link #MAX_ENCRYPTIONS_SUPPORTED_BY_AP}.An Access point can
	 *         support up to maximum MAX_ENCRYPTIONS_SUPPORTED_BY_AP
	 *         encryptions.<br>
	 *         <strong>Note:</strong> Unused entries in the array will have
	 *         {@link WifiEncryption#getSupportedEncryption()} as
	 *         {@link WifiConnectionInfo#WIFI_ENCRYPTION_UNDEF}.
	 * 
	 */
	public WifiEncryption[] getSupportedEncryptionInfo();

	/**
	 * Method to get Wifi WPS info for the access point.<strong>This information
	 * will be present only if {@link #ishasWpsInfo} returns true.</strong>
	 * <code>WifiWpsInfo</code> Methods available to get WPS info are:<br>
	 * {@link WifiWpsInfo#isAPLocked()}<br> {@link WifiWpsInfo#isRegistrarActive()}<br>
	 * {@link WifiWpsInfo#hasUUID()}<br> {@link WifiWpsInfo#getRfBands()}<br>
	 * {@link WifiWpsInfo#getUUID()}<br>
	 * {@link WifiWpsInfo#getWpsDeviceConfigMethod()}<br>
	 * {@link WifiWpsInfo#getWpsDevicePasswordType()}<br>
	 * {@link WifiWpsInfo#getWpsState()}<br>
	 * 
	 * @return <br>
	 *         1: <code>WifiWpsInfo</code> object, if {@link #hasWpsInfo} return
	 *         true.<br>
	 *         2: null if {@link #hasWpsInfo} returns false.
	 */
	public WifiWpsInfo getWpsInfo();

	/**
	 * Method to get operating mode.It tells whether AP is working as
	 * <code>WIFI_MANAGED_MODE</code> or <code>WIFI_MASTER_MODE</code>.
	 * 
	 * @return - operating mode
	 */
	public int getOperatingMode();

	/**
	 * Method to get channel number of wifi access point.
	 *
	 * Using channel number, application can decide the frequency band supported by the access point.<br>
	 * 1. Channel number falls in range of 1-14, then frequency band would be 2.4 Ghz <br>
	 * 2. Channel number greater than 14, will fall under 5Ghz frequency band.<br>
	 * NOTE: as of now this logic holds good for all the countries other than Japan and 0 is invalid default value.
	 *
	 * @return - channel number
	 */
	public int getChannelNumber();

	/**
	 * Method to get Wifi network standard.It shall be one or more(bitwise ORed)
	 * of the following type:<br> {@link #WIFI_STANDARD_802_11_A}<br>
	 * {@link #WIFI_STANDARD_802_11_B}<br> {@link #WIFI_STANDARD_802_11_G}<br>
	 * {@link #WIFI_STANDARD_802_11_N} <br>
	 * 
	 * @return - supported standards by the access point
	 */
	public int getStandards();

	/**
	 * Method to get the strength of the received Access point's signal. <br>
	 * The value is monotonic and is higher for stronger signals. Application
	 * can get minimum and maximum value of signal strength by calling:<br>
	 * {@link WifiManager#getMinSignalStrength()}<br>
	 * {@link WifiManager#getMaxSignalStrength()}<br>
	 * 
	 * @return - signal strength
	 */
	public int getSignalStrength();

	/**
	 * Method to get the WPS present status for the current access point. Based
	 * on this status,WPS information will be present in {@link WifiWpsInfo}
	 * 
	 * @return - true if this access point has WPS support or false if no WPS
	 *         supported for this access point.
	 */
	public boolean hasWpsInfo();

}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

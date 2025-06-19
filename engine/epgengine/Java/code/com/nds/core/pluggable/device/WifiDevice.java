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
 *  Task/Module Name    :  Proj.com.nds.core.pluggable.device
 *  File Name           :  WifiDevice.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Device Interface for Wifi feature
 *
 *
 ******************************************************************************/

//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>WifiDevice</code> provide interface to get capabilities of wireless
 * network interface.
 * </p>
 *
 */

public interface WifiDevice extends Device {

	/**
	 * Operating mode None.
	 */
	public static final int WIFI_OPERATING_MODE_NONE = 0x00;
	/**
	 * Managed mode. Wifi device act as managed station.
	 */
	public static final int WIFI_OPERATING_MODE_MANAGED = 0x01;

	/**
	 * Master mode. Wifi device act as an access point.
	 */
	public static final int WIFI_OPERATING_MODE_MASTER = 0x02;

	/**
	 * 2.4 GHz frequency band: Wifi Access point scan restricted to this band.
	 */
	public static final int WIFI_FREQUENCY_BAND_MASK_2_4GHZ = 0x01;
	/**
	 * 5 GHz frequency band: Wifi Access point scan restricted to this band.
	 */
	public static final int WIFI_FREQUENCY_BAND_MASK_5GHZ = 0x02;

	/**
	 * If this flag is set, this wireless network interface supports MAC address
	 * based access control lists (ACLs) when the wireless network interface is
	 * configured in AP mode.
	 */
	public static final int WIFI_FEATURE_ACL = 0x01;

	/**
	 * If this flag is set, this wireless network interface supports retrieving
	 * a list of MAC address of STAs which have requested a connection but have
	 * not been allowed to connect due to access control restrictions.
	 */
	public static final int WIFI_FEATURE_DENIED_LIST = 0x02;
	/**
	 * If this flag is set, the capabilities of the wireless network interface
	 * shall include the UUID.
	 */
	public static final int WIFI_FEATURE_UUID_AVAILABLE = 0x04;
	/**
	 * If this flag is set, the capabilities of the wireless network interface
	 * shall include an estimated time for scanning operations to complete.
	 */
	public static final int WIFI_FEATURE_ESTIMATED_SCAN_TIME = 0x08;
	/**
	 * If this flag is set, the capabilities of the wireless network interface
	 * shall include an estimated time for connection operations to complete.
	 */
	public static final int WIFI_FEATURE_ESTIMATED_CONNECT_TIME = 0x10;

	/**
	 * WPS config not supported
	 */
	public static final int WIFI_WPS_CONFIG_NOT_SUPPORTED = 0x0000;
	/**
	 * WPS registration is PIN based and the pin will obtained from the label or
	 * a sticker on the enrollee's hardware.
	 */
	public static final int WIFI_WPS_CONFIG_LABEL = 0x0001;
	/**
	 * WPS registration is PIN based and the pin will obtained from the display
	 * of enrollee.<br>
	 * The pin on the display can be a static pin configured on the enrollee's
	 * NVRAM or dynamically generated for each WPS registration session.
	 */
	public static final int WIFI_WPS_CONFIG_DISPLAY = 0x0002;
	/**
	 * WPS registration is based on the Push Button method.Application will not
	 * provide device password.<br>
	 * password {@link #setDevicePassword(byte[])} will be null and length
	 * {@link #setDevicePasswordLength(int)} will be 0, while calling the WPS
	 * registration
	 * {@link WifiManager#initiateWpsRegistration(WifiWpsRegisterInfo)} for PUSH
	 * Button based connection.
	 */
	public static final int WIFI_WPS_CONFIG_PUSH_BUTTON = 0x0004;
	/**
	 * WPS registration is PIN based and pin will be obtained from keypad device
	 * by manually typing the password.
	 */
	public static final int WIFI_WPS_CONFIG_KEYPAD = 0x0008;
	
	/**
	 * Method to get Device MAC Address.
	 * 
	 * @return - Device MAC address.
	 */
	public byte[] getDeviceMacAddress();

	/**
	 * @deprecated replaced by {@link Device#getName()}
	 *             <p>
	 *             Method to get the Wifi Device name.
	 *             </p>
	 * 
	 * @return String - Wifi Device name.
	 */
	public String getWifiDeviceName();

	/**
	 * Method to get UUID (universally unique identifier)of the wireless network
	 * interface.
	 *
	 * @return UUID name
	 */
	public String getUUID();

	/**
	 * Method to get the operating mode supported by the wireless network
	 * interface. Following are the operating modes defined as:<br>
	 * {@link WifiDevice#WIFI_OPERATING_MODE_MANAGED}<br>
	 * {@link WifiDevice#WIFI_OPERATING_MODE_MASTER} <br>
	 *
	 * @return supported operating mode
	 */
	public int getOperatingMode();

	/**
	 * Method to get the features supported by the wireless network interface.<br>
	 * It returns a bitfield where one or more below mentioned features bits are
	 * set to indicate the feature supported by the wireless network interface.
	 * {@link WifiDevice#WIFI_FEATURE_ACL}<br>
	 * {@link WifiDevice#WIFI_FEATURE_DENIED_LIST}<br>
	 * {@link WifiDevice#WIFI_FEATURE_UUID_AVAILABLE}<br>
	 * {@link WifiDevice#WIFI_FEATURE_ESTIMATED_SCAN_TIME}<br>
	 * {@link WifiDevice#WIFI_FEATURE_ESTIMATED_CONNECT_TIME}<br>
	 *
	 * @return - supported feature
	 */
	public int getFeatures();

	/**
	 * Method to get WPS configuration methods supported by the wireless network
	 * interface.Possible config methods are:<br>
	 * {@link #WIFI_WPS_CONFIG_NOT_SUPPORTED}<br> {@link #WIFI_WPS_CONFIG_LABEL}<br>
	 * {@link #WIFI_WPS_CONFIG_DISPLAY}<br> {@link #WIFI_WPS_CONFIG_PUSH_BUTTON}<br>
	 * {@link #WIFI_WPS_CONFIG_KEYPAD}<br>
	 *
	 * @return - Bitmask containing one or more of above mentioned config method
	 *         constants.
	 */
	public int getWpsConfigMethods();

	/**
	 * This provides an estimated scanning time of the wireless network
	 * interface in seconds. This is valid only if the
	 * {@link #WIFI_FEATURE_ESTIMATED_CONNECT_TIME} bit is set in features flag.
	 *
	 * @return - time in seconds
	 */
	public int getEstimatedScanTime();

	/**
	 * This provides an estimated connection time of the wireless network
	 * interface in seconds. This is valid only if the
	 * {@link #WIFI_FEATURE_ESTIMATED_CONNECT_TIME} bit is set in features flag.
	 *
	 * @return - time in seconds
	 */
	public int getEstimatedConnectTime();

}
//[FEATURE_PLUGGABLE_DEVICE_END]//


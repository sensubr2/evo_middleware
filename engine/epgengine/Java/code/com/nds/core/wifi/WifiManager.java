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
 *  File Name           :  WifiManager.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Interface for Wifi manager
 *
 *
 ******************************************************************************/

//[FEATURE_WIFI_USB_CLIENT_SUPPORT_START]//
package com.nds.core.wifi;

import com.nds.core.pluggable.device.WifiDevice;

/**
 * <code>WifiManager</code> is a singleton class to provides the primary
 * information for managing the all functionalities of WiFi connectivity.<br>
 * It deals with several categories of items: <br>
 * 1. Provide mechanism to scan all the access point devices which are in
 * wireless network. <br>
 * 2. List of scanned access points info {@link WifiAccessPointList} which
 * contains the information {@link WifiAccessPoint} of each access point device.
 * 3. Connectivity with an access point can be established using
 * {@link #connect(WifiConnectionInfo)},connection can be aborted using
 * {@link #disconnect()} and currently connected access point device information
 * can be queried using {@link #getWifiPersistentInfo()}.<br>
 * 4. Provides interface for WPS (WiFi protected setup) feature.Application can
 * start the registration of WPS using
 * {@link #initiateWpsRegistration(WifiWpsRegisterInfo)} and it can get WPS
 * connection info {@link #getWpsAccessPointConnectionInfo()}, provided WPS
 * registration was successful.<br>
 * 5. Provides WiFi device listener events add and remove mechanism <br>
 * {@link #addWifiStatusListener(WifiStatusListener)}<br>
 * {@link #removeWifiStatusListener(WifiStatusListener)} which can be used by
 * application to receive Wifi status. i.e scan, access point connection status,
 * WPS registration status.<br>
 * <br>
 *
 * <strong>Code Snippet:</strong><br>
 *
 * <pre>
 * Wifi test class for the reference of Wifi feature usage.
 * public class test {
 *
 * 	// Step 1. Get the Wi-fi device object as a part of device attach
 * 	// notification from {@link com.nds.core.pluggable.device#DeviceManager}
 * 	// When application receives Wifi device attach notification {@link
 * 	// com.nds.core.pluggable.device#DeviceConnectionListener},
 * 	// It should follow below mentioned code to get the Wifi device object.
 *
 * 	// Get WifiManager instance:
 * 	private WifiManager wifiMgr = (WifiManagerImpl) WifiManager.getInstance();
 * 	WifiDevice wifiDevice = null;
 *
 * 	public void deviceStatusChanged(Device device, int deviceStatus) {
 * 		if (deviceStatus == DeviceStatus.DEVICE_ATTACHED &amp;&amp; device != null
 * 				&amp;&amp; device.getType() == DeviceType.WIFI) {
 * 			wifiDevice = (WifiDevice) device;
 * 		}
 * 	}
 *
 * 	// implementation of WifiStatusListener interface.
 * 	public class WifiStatusListenerImpl implements WifiStatusListener {
 *
 * 		// Connection status notification
 * 		public void notifyConnectionStatus(WifiStatusEvent event) {
 * 			if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_ESTABLISHED) {
 * 				// Connection to Access point is established.
 * 			}
 *
 * 		}
 *
 * 		// Scan status notification.
 * 		public void notifyScanStatus(WifiStatusEvent event) {
 * 			if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
 * 				// Scan is successfully completed and application can get scan
 * 				// result and connect to a scanned access point
 * 				connectToAccessPoint();
 * 			}
 *
 * 		}
 *
 * 		// WPS registration notification.
 * 		public void notifyWpsRegistrationStatus(WifiStatusEvent event) {
 * 			if (event.getStatus() == WifiStatusEvent.WIFI_WPS_REGISTRATION_STATUS_SUCCESS) {
 * 				// WPS registration is successful.Application can get the
 * 				// connection info of WPS supported
 * 				// access point(step 4.4) and establish the connection in step
 * 				// 4.5 .
 *
 * 			}
 *
 * 		}
 *
 * 	}
 *
 * 	// Step 2. Once application has valid {@link WifiDevice}object from step 1,
 * 	// then below steps can be followed to perform the scan over the wifi
 * 	// device.
 * 	public void scanWifiDevice() throws IllegalArgumentException,
 * 			NullPointerException, WifiException {
 * 		// 2.1 Add Wifi device status listener:
 * 		wifiMgr.addWifiStatusListener(new WifiStatusListenerImpl());
 * 		// 2.2 Configure Wifi device to wireless network with operating mode and
 * 		// regulatory domain.
 * 		// Configuring the Wifi device must be done before doing other
 * 		// operations on Wifi Device.
 * 		// Specify operating mode and regulatory domain.Assume currently Wifi
 * 		// Device works as managed station.
 * 		// in case of managed mode, regulatory domain will be set to null.
 * 		wifiMgr.configureDevice(wifiDevice,
 * 				WifiDevice.WIFI_OPERATING_MODE_MANAGED, null);
 *
 * 		// 2.3 Set the Power mode for configured wifi device
 *
 * 		try {
 * 			wifiMgr.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
 * 		} catch (IllegalArgumentException e) {
 * 			e.printStackTrace();
 * 		} catch (WifiException e) {
 * 			e.printStackTrace();
 * 		}
 *
 * 		// 2.4 Now application can scan for access point devices, if require.
 * 		// Assume scan for all the bands.
 * 		try {
 * 			int timeOut = 0;
 * 			wifiMgr.startScan(timeOut);
 * 		} catch (IllegalArgumentException e) {
 * 			e.printStackTrace();
 * 		} catch (WifiException e) {
 * 			e.printStackTrace();
 * 		}
 * 	}
 *
 * 	// 3. Once application has performed successful scan in step 2 then
 * 	// application can query the scan result based on the filter and can perform the connect
 * 	// operation.
 * 	public void connectToAccessPoint() {
 * 		// 3.1 Get the scanned result.
 * 		WifiAccessPointFilter filter = WifiAccessPointFilter.getWifiAccessPointFilter();
 *		//Assuming application wants to filter both duplicate and hidden SSIDs.
		filter.setSSIDFilterMask(WifiAccessPointFilter.REMOVE_DUPLICATE_SSID_MASK | WifiAccessPointFilter.REMOVE_HIDDEN_SSID_MASK);
 * 		WifiAccessPointInfoList list = null;
 * 		try {
 * 			list = wifiMgr.getScanResults(filter);
 * 		} catch (WifiException e1) {
 * 			e1.printStackTrace();
 * 		}
 *
 * 		// 3.2 Get the connection info for selected AP from 3.1 list. Let us say
 * 		// user has selected first access point in the list.
 * 		WifiConnectionInfo wifiConnectInfo = wifiMgr
 * 				.getWifiConnectionInfo((WifiAccessPoint) (list.get(0)));
 * 		// Now fill connection info.
 * 		byte[] key = null; // valid key value should be entered.
 * 		wifiConnectInfo.setEncryptionType(((WifiAccessPoint) (list.get(0)))
 * 				.getWifiAccessPointInfo().getEncryptionInfo());
 * 		wifiConnectInfo.setEncryptionKey(key);
 * 		try {
 * 			int timeOut = 0;
 * 			wifiMgr.connect(timeOut, wifiConnectInfo);
 * 		} catch (WifiException e) {
 * 			e.printStackTrace();
 * 		}
 * 		// 3.3 On successful connection.It receives connection status
 * 		// notification WIFI_EV_CONNECTION_STATUS_ESTABLISHED in step 1.
 *
 * 	}
 *
 * 	// 4. Application can also initiates WPS connection.Application has to
 * 	// ensure that step 2.1, 2.2 and 2.3 is already performed
 * 	// before initiating the WPS connection.
 * 	public void WpsRegistrationAndConnection() {
 * 		// 4.1 Get the WPS Registration info.
 * 		WifiWpsRegisterInfo wifiWpsRegisterInfo = wifiMgr
 * 				.getWifiWPSRegisterInfo();
 *
 * 		// Fill wifiWpsRegisterInfo object for required WPS connection type.
 *
 * 		// 4.1.1 WPS Pin based Registration.For pin based registration,
 * 		// application has to generate
 * 		// the WPS device password.
 * 		byte[] passwd = new byte[WifiWpsRegisterInfo.WIFI_WPS_MAX_DEVICE_PWD_LENGTH];
 * 		try {
 * 			passwd = wifiMgr.generateWpsDevicePassword();
 * 		} catch (WifiException e1) {
 * 			e1.printStackTrace();
 * 		}
 *
 * 		// Once WPS device password is generated , fill the wifiWpsRegisterInfo
 * 		// object for pin based WPS registration.
 * 		wifiWpsRegisterInfo.setConfigMethod(WifiDevice.WIFI_WPS_CONFIG_DISPLAY
 * 				| WifiDevice.WIFI_WPS_CONFIG_KEYPAD
 * 				| WifiDevice.WIFI_WPS_CONFIG_LABEL);
 * 		wifiWpsRegisterInfo
 * 				.setDevicePasswordType(WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_DEFAULT);
 * 		wifiWpsRegisterInfo.setDevicePassword(passwd);
 * 		wifiWpsRegisterInfo.setDeviceUUID(wifiDevice.getUUID());
 *
 * 		// 4.1.2 WPS PUSH based connection.
 * 		wifiWpsRegisterInfo
 * 				.setConfigMethod(WifiDevice.WIFI_WPS_CONFIG_PUSH_BUTTON);
 * 		wifiWpsRegisterInfo
 * 				.setDevicePasswordType(WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_PUSH_BUTTON);
 * 		wifiWpsRegisterInfo.setDevicePassword(null);
 * 		wifiWpsRegisterInfo.setDeviceUUID(wifiDevice.getUUID());
 *
 * 		// 4.2 Now application can initiate the WPS registration for step 4.1.1
 * 		// or step 4.1.2 connection type.
 * 		try {
 * 			int timeOut = 0;
 * 			wifiMgr.initiateWpsRegistration(timeOut, wifiWpsRegisterInfo);
 * 		} catch (NullPointerException e1) {
 * 			e1.printStackTrace();
 * 		} catch (WifiException e1) {
 * 			e1.printStackTrace();
 * 		}
 *
 * 		// 4.3 On successful registration, application receives
 * 		// WifiStatusEvent.WIFI_EV_WPS_REGISTRATION_STATUS_SUCCESS in step 1.
 *
 * 		// 4.4 After successful registration application query for WPS
 * 		// connection info of the registered access point.
 * 		WifiConnectionInfo wifiWpsConnectionInfo = null;
 * 		try {
 * 			wifiWpsConnectionInfo = wifiMgr.getWpsAccessPointConnectionInfo();
 * 		} catch (WifiException e1) {
 * 			e1.printStackTrace();
 * 		}
 *
 * 		// 4.5 After successful invocation of step 4.4, application can connect
 * 		// to the access point.
 * 		try {
 * 			int timeOut = 0;
 * 			wifiMgr.connect(timeOut, wifiWpsConnectionInfo);
 * 		} catch (WifiException e) {
 * 			e.printStackTrace();
 * 		}
 *
 * 		// 4.6 To get the information of Wifi device state (enable or disable)
 * 		// and successfully connected scan point
 * 		// information along with encryption info, application can call below
 * 		// method.
 * 		try {
 * 			WifiPersistentInfo persistentInfo = wifiMgr.getWifiPersistentInfo();
 * 		} catch (WifiException e) {
 * 			e.printStackTrace();
 * 		}
 *
 * 	}
 *
 * 	// 5. Application can establish manual connection to an access point.
 * 	// Application has to ensure that step 2.1, 2.2 and 2.3 is already
 * 	// performed.
 * 	public void manualConnection() {
 * 		// 5.1 - Query for access point object
 * 		String accessPointName = null; // Give proper SSID name
 * 		WifiAccessPoint objAccessPoint = wifiMgr
 * 				.getWifiAccessPoint(accessPointName);
 * 		// 5.2 - after successful invocation of step 5.1, application can query
 * 		// for connection object to establish the connection.
 * 		wifiMgr.getWifiConnectionInfo(objAccessPoint);
 * 		// Once application gets the connection info object, It can initiate
 * 		// connection using step 3.2 and 3.3.
 *
 * 	}
 * }
 *
 * </pre>
 *
 */

public abstract class WifiManager {

	/**
	 * Macro defined & used to switch off the power for Wifi device.
	 *
	 * @see {@link #setPowerMode(int)}
	 */
	public static final int WIFI_POWER_MODE_OFF = 0x01;

	/**
	 * Macro defined & used to switch on the power for Wifi device.
	 *
	 * @see {@link #setPowerMode(int)}
	 */
	public static final int WIFI_POWER_MODE_ON = 0x02;

	/**
	 * Scan timeOut value.Application use this for the scan of access points
	 * {@link WifiManager#startScan(long)}.
	 */
	public static final int WIFI_TIMEOUT_AP_SCAN = 0x00;

	/**
	 * Connection timeOut value.Application use this for the connection of an
	 * access points {@link WifiManager#connect(long, int, WifiConnectionInfo)}.
	 */
	public static final int WIFI_TIMEOUT_AP_CONNECTION = 0x01;

	/**
	 * WPS registration timeOut value.Application use this for the registration
	 * of WPS supported wifi device {@link WifiManager#startScan(long)}.
	 */
	public static final int WIFI_TIMEOUT_WPS_REGISTRATION = 0x02;

	protected static final int JNI_OK = 0;
	protected static final int JNI_ERROR = -1;

	public static final int WIFI_POWER_MODE_SAME_STATUS = 0x03;

	/*
	 * private manager instance
	 */
	private static WifiManager _Instance = null;

	/**
	 * Method returns Singleton WifiManager object.
	 *
	 * @return an Instance of the WifiManager.
	 */
	public static WifiManager getInstance() {
		if (_Instance == null) {
			_Instance = new WifiManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to add the Wifi events status listener object
	 * {@link WifiStatusListener}to get all kind of Wifi device status events.<br>
	 *
	 * The listener methods will be invoked when any of the status event
	 * received.<br>
	 * {@link WifiStatusListener#notifyConnectionStatus(WifiStatusEvent)} - on
	 * connection related status<br>
	 * {@link WifiStatusListener#notifyScanStatus(WifiStatusEvent)} - on scan
	 * related status <br>
	 * {@link WifiStatusListener#notifyWpsRegistrationStatus(WifiStatusEvent)} -
	 * on WPS registration related status<br>
	 *
	 * @param listener
	 *            - {@link WifiStatusListener}
	 *
	 * @throws NullPointerException
	 *             : if input listener object is null.
	 */
	public abstract void addWifiStatusListener(WifiStatusListener listener)
			throws NullPointerException;

	/**
	 * Method to remove the Wifi device status listener.
	 *
	 * @param listener
	 *            : {@link WifiStatusListener}
	 * @throws NullPointerException
	 *             : if input listener object is null.
	 */

	public abstract void removeWifiStatusListener(WifiStatusListener listener)
			throws NullPointerException;

	/**
	 * Method used to configures the wireless network device with operating mode
	 * and regulatory domain.<br>
	 * <br>
	 * whenever application attach the Wifi device below method should be invoke
	 * to configure the device with respective working mode. <br>
	 * whenever application detects of Wifi device below method should be invoke
	 * to configure the null device with respective working mode.
	 *
	 * @param device
	 *            - object of {@link WifiDevice}.If below method gets called
	 *            with device object as null, It will act as as de-configure the
	 *            device.
	 *
	 * @param operating_mode
	 *            - {@link WifiDevice#WIFI_OPERATING_MODE_MANAGED} or <br>
	 *            {@link WifiDevice#WIFI_OPERATING_MODE_MASTER}<br>
	 *
	 * @param domain
	 *            - This should be null for WIFI_OPERATING_MODE_MANAGED & should
	 *            be a proper domain for WIFI_OPERATING_MODE_MASTER.
	 *
	 * @throws IllegalArgumentException
	 *             - if operatingMode is invalid.
	 * @throws WifiException
	 *             - if configure device request fails provided device as valid
	 *             object.
	 * @throws NullPointerException
	 *             - if operatingMode is set to
	 *             {@link WifiDevice#WIFI_OPERATING_MODE_MASTER} with domain as
	 *             null.
	 *
	 */
	public abstract void configureDevice(WifiDevice device, int operatingMode,
			String domain) throws IllegalArgumentException,
			NullPointerException, WifiException;

	/*
	 * Method to configure Wifi device as Managed mode.<br> Whenever application
	 * detects the Wifi device below method should be invoke to configure the
	 * device as {@link WifiDevice#WIFI_OPERATING_MODE_MANAGED} for working
	 * mode.
	 *
	 * @param device - {@link #WifiDevice} object
	 *
	 * @throws IllegalArgumentException - if device is null.
	 *
	 * @throws WifiException - If device configuration request gets failed.
	 *
	 * public abstract void configureDeviceAsManged(WifiDevice device) throws
	 * IllegalArgumentException, WifiException;
	 */

	/*
	 * Method to configure Wifi device as Master Mode so that Wifi device will
	 * act as an access point station. Whenever application detects the Wifi
	 * device below method should be invoke to configure the device as {@link
	 * WifiDevice#WIFI_OPERATING_MODE_MASTER} for working mode.
	 *
	 * @param device - {@link #WifiDevice} object
	 *
	 * @param domain - Predefined unique string to set the regulatory mode.<br>
	 * Note: Predefined unique string information will be updated later.
	 *
	 * @throws IllegalArgumentException - if device or domain is null.
	 *
	 * @throws WifiException - If device configuration request gets failed.
	 *
	 * public abstract void configureDeviceAsMaster(WifiDevice device, String
	 * domain) throws IllegalArgumentException, WifiException;
	 */

	/*
	 * Method to set the device information.This information needs to set while
	 * configuring the device {@link #configureDeviceAsManged(WifiDevice)} or
	 * {@link #configureDeviceAsMaster(WifiDevice)}.
	 *
	 * @param device - {@link #WifiDevice} object
	 *
	 * @throws IllegalArgumentException - if device is null.
	 *
	 * @throws WifiException - If setting current device request gets failed.
	 *
	 * public abstract void setCurrentDevice(WifiDevice device) throws
	 * IllegalArgumentException, WifiException;
	 */

	/**
	 * Method to initiate the scan for access points.<br>
	 * Once application has configured a Wifi device [i.e.
	 * {@link #configureDevice(WifiDevice, int, String)}] application can call
	 * this method to start the scan for all access point devices which are in
	 * the Wifi network.<br>
	 *
	 * On the successful invocation of below method application will be notified
	 * with the status of scan via
	 * {@link WifiStatusListener#notifyScanStatus(WifiStatusEvent)}method with
	 * one of the possible scan status:<br>
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_COMPLETED} or
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_FAILED_NO_DEVICE}<br>
	 * {@link WifiStatusEvent#WIFI_SCAN_STATUS_TIME_OUT}<br>
	 * If user aborts scan in between while scanning is performed, then there is
	 * no event notification.<br> {@link #getScanResults} method can be called after
	 * abort scan to get access point info which were discovered by that time.<br>
	 *
	 * <strong>Note:</strong><br>
	 * Application should configure and add the WifiStatusListener before below
	 * method invocation.
	 *
	 * @param scanTimeOut
	 *            - Time out value for scan.<br>
	 *            Application will be notified via
	 *            {@link WifiStatusListener#notifyScanStatus(WifiStatusEvent)}
	 *            with {@link WifiStatusEvent#WIFI_SCAN_STATUS_TIME_OUT} event
	 *            status.
	 *
	 *
	 * @throws IllegalArgumentException
	 *             - If timeOut value is invalid.
	 * @throws WifiException
	 *             - <br>
	 *             1. If start scan request fails.<br>
	 *             2. if power mode is {@link #WIFI_POWER_MODE_OFF} and
	 *             application requests for scan.<br>
	 *             3. If current device is not configured
	 *             {@link #configureDevice(WifiDevice, int, String)}.
	 */
	public abstract void startScan(long scanTimeOut)
			throws IllegalArgumentException, WifiException;

	/**
	 * Method can be used to abort scan request at any time while scanning is in
	 * progress.<br>
	 * If abort request is successful during the scanning of access point
	 * devices then application will not receive any event related to scan
	 * status. Application can use {@link WifiManager#getScanResults()} to get
	 * the scanned access points till abort operation.
	 *
	 * @throws WifiException
	 *             - <br>
	 *             If abort operation fails. <br>
	 *             Abort will fails if: 1. Application request to abort while
	 *             scan is not in progress.<br>
	 *             2. Application aborts scan after it receives
	 *             {@link WifiStausEvent#WIFI_EV_SCAN_STATUS_COMPLETED}.
	 *
	 */
	public abstract void abortScan() throws WifiException;

	/**
	 * Method can be used to put the Wifi device into the specified power state.<br>
	 * While putting power mode to WIFI_POWER_MODE_OFF state ,if scan i.e.
	 * {@link #startScan(int)} or connection i.e.
	 * {@link #connect(WifiConnectionInfo)} is in progress than it will be
	 * aborted and application will not be intimated any events for these
	 * operations.
	 *
	 * @param powerMode
	 *            - {@link #WIFI_POWER_MODE_ON} or {@link #WIFI_POWER_MODE_OFF}
	 *
	 * @throws IllegalArgumentException
	 *             - if power mode is not valid.
	 * @throws WifiException
	 *             - If set power mode operations fails.
	 */
	public abstract void setPowerMode(int powerMode)
			throws IllegalArgumentException, WifiException;

	/**
	 * Method to retrieve the {@link WifiConnectionInfo} object for selected
	 * access point. Application need to configure the connection parameter for
	 * an access point by using below method before invocation of the actual
	 * connection request i.e.{@link #connect(WifiConnectionInfo)}.<br>
	 * {@link WifiConnectionInfo#setEncryptionAlg(int)}<br>
	 * {@link WifiConnectionInfo#setEncryptionType(int)} and <br>
	 * {@link WifiConnectionInfo#setEncryptionKey(byte[])}<br>
	 *
	 * @param accessPoint
	 *            object of {@link WifiAccessPoint}, using
	 *            {@link #getScanResults()} list, which contains list of scanned
	 *            {@link WifiAccessPoint}.
	 *
	 * @return - {@link WifiConnectionInfo} object
	 * @throws NullPointerException
	 *             - If accessPoint object is null.
	 */
	public abstract WifiConnectionInfo getWifiConnectionInfo(
			WifiAccessPoint accessPoint) throws NullPointerException;

	/**
	 * Method can be use to connect to the selected access point.<br>
	 * Application needs to pass {@link WifiConnectionInfo} object, which
	 * internally has selected access point with required connection
	 * information.
	 *
	 * On the successful invocation of below method, application will be
	 * notified via
	 * {@link WifiStatusListener#notifyConnectionStatus(WifiStatusEvent)} with
	 * one of the below possible connection status:<br>
	 * {@link WifiStatusEvent#WIFI_EV_CONNECTION_STATUS_ESTABLISHED},
	 * {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_DROPPED} or
	 * {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_AUTH_FAILED}.
	 *
	 * @param wifiConnectInfo
	 *            - {@link WifiConnectionInfo}object.
	 * @param connectionTimeOut
	 *            - time out value for connection request.<br>
	 *            Application needs to set time out.If access point connection
	 *            is not successfully performed during this time out period, It
	 *            will be notified via
	 *            {@link WifiStatusListener#notifyConnectionStatus(WifiStatusEvent)}
	 *            with {@link WifiStatusEvent#WIFI_CONNECTION_STATUS_TIME_OUT}.
	 * @param connectionType
	 *            - This can be one of the connection types used by application.<br>
	 *            {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_MANUAL}<br>
	 *            {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_NETWORK}<br>
	 *            {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_WPS_PIN_BASED}<br>
	 *            {@link WifiPersistentInfo#WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON}
	 * <br>
	 *
	 * @throws NullPointerException
	 *             - if wifiConnectInfo is null.
	 * @throws IllegalArgumentException
	 *             - if timeOut value is invalid.
	 * @throws WifiException
	 *             -<br>
	 *             1.if connect request fails.<br>
	 *             2. if power mode is {@link #WIFI_POWER_MODE_OFF} and
	 *             application requests for connection.<br>
	 *             3. If current device is not configured
	 *             {@link #configureDevice(WifiDevice, int, String)}.
	 */
	public abstract void connect(long connectionTimeOut, int connectionType,
			WifiConnectionInfo wifiConnectInfo) throws WifiException,
			NullPointerException, IllegalArgumentException;

	/**
	 * Method used to disconnect the currently active access point.
	 *
	 * @throws WifiException
	 *             - if disconnect request fails.
	 */
	public abstract void disconnect() throws WifiException;

	/**
	 * @depricated replaced by {@link #getScanResults(WifiAccessPointFilter)()}
	 * <br>
	 * Use <code>WifiAccessPointFilter</code> filter object to get the updated
	 * scanned access point list using {@link #getScanResults(WifiAccessPointFilter)().
	 * @see WifiManager.getScanResults(WifiAccessPointFilter filter) to get the
	 * 		scanned list based on the filter.
	 * </br>
	 *
	 * @return - {@link WifiAccessPointList} object.
	 *
	 * @throws WifiException
	 *             - if get result fails.
	 */

	public abstract WifiAccessPointList getScanResults()
			throws WifiException;

	/**
	 * API to get the results <code>WifiAccessPointList</code> of the latest
	 * access points scan based on {@link WifiAccessPointFilter} filter.
	 * <code>WifiAccessPointFilter</code> method can be used to filter the
	 * hidden SSID or duplicate SSIDs or both by setting the filter parameter
	 * {@link WifiAccessPointFilter#setSSIDFilterMask(int)}. *
	 * <code>WifiAccessPointList</code> is the list of
	 * <code> WifiAccessPoint</code> objects.Each {@link WifiAccessPoint}
	 * denotes an access point along with its properties. Whenever application
	 * receives{@link WifiStatusEvent#WIFI_EV_SCAN_STATUS_COMPLETED} event or
	 * application aborts the ongoing scan than below method can be called to
	 * get the list of access points which were discovered during scan.<br>
	 *
	 * Application can get access point information by calling
	 * <code>WifiAccessPoint</code> methods:<br> {@link WifiAccessPoint#getName()} <br>
	 * {@link WifiAccessPoint#getMACAddress()}<br>
	 * {@link WifiAccessPoint#getWifiAccessPointInfo()}<br>
	 *
	 * <h5>Code snippet to use filter</h5><br>
	 *
	 * <pre>
	 * 1. To get the WifiAccessPointFilter object.
	 * 	  WifiAccessPointFilter filter = WifiAccessPointFilter.getWifiAccessPointFilter();.
	 * 2. Set filter options.Assuming application wants to filter both duplicate and hidden SSIDs
	 * 	  filter.setSSIDFilterMask(WifiAccessPointFilter.REMOVE_DUPLICATE_SSID_MASK | WifiAccessPointFilter.REMOVE_HIDDEN_SSID_MASK);
	 * 3. Get the updated list
	 * 		  WifiAccessPointInfoList list = null;
	 * 		  try {
	 * 			list = wifiMgr.getScanResults(filter);
	 * 		  } catch (WifiException e1) {
	 * 			e1.printStackTrace();
	 * 		  }
	 * </pre>
	 *
	 * @return - {@link WifiAccessPointList} object.
	 *
	 * @throws WifiException
	 *             - if get result fails.
	 */

	public abstract WifiAccessPointList getScanResults(
			WifiAccessPointFilter filter) throws WifiException;

	/**
	 * Application can use below method to get <code>WifiWpsRegisterInfo</code>
	 * object.<br>
	 * This object is needed by application to initiate the WPS registration
	 * using {@link #initiateWpsRegistration(WifiWpsRegisterInfo)}.<br>
	 *
	 * Application should fill the required WPS info using below methods before
	 * initiating the WPS registration.
	 * {@link #initiateWpsRegistration(WifiWpsRegisterInfo)}.
	 * {@link WifiWpsRegisterInfo#setConfigMethod(int)}<br>
	 * {@link WifiWpsRegisterInfo#setDevicePassword(byte[])}<br>
	 * {@link WifiWpsRegisterInfo#setDevicePasswordType(int)}<br>
	 *
	 * @return {@link WifiWpsRegisterInfo} object
	 */

	public abstract WifiWpsRegisterInfo getWifiWPSRegisterInfo();

	/**
	 * Method to initiate WPS(Wifi protected setup) registration. WPS is a
	 * standard for easy and secure wireless network set up and connections.<br>
	 *
	 * Application needs to pass WPS registration info object i.e.
	 * {@link WifiWpsRegisterInfo}<br>
	 *
	 * On the successful invocation of below method, application will be
	 * notified the status of the WPS registration via listener method
	 * {@link WifiStatusListener#notifyWpsRegistrationStatus(WifiStatusEvent)}
	 * with one of the possible status:<br>
	 * {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_SUCCESS}<br>
	 * {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_FAILED}<br>
	 * {@link WifiStatusEvent#WIFI_WPS_STATUS_MULTIPLE_PBC_SESSIONS_DETECTED} <br>
	 * {@link WifiStatusEvent#WIFI_WPS_INVALID_PIN}.<br>
	 *
	 * If user aborts WPS registration {@link #cancelWpsRegistration()} in
	 * between ( i.e. while registration is on progress) then there will not be
	 * WPS event notification.<br>
	 *
	 * @param obj
	 *            - {@link WifiWpsRegisterInfo}object
	 * @param WpsRegisterTimeOut
	 *            - Time out value for WPS registration request.Application
	 *            needs to set time out.If registration is not successfully
	 *            performed during this time out period, It will be notified via
	 *            {@link WifiStatusListener#notifyWpsRegistrationStatus(WifiStatusEvent)}
	 *            with
	 *            {@link WifiStatusEvent#WIFI_WPS_STATUS_REGISTRATION_TIME_OUT}.
	 * @throws NullPointerException
	 *             - Input WifiWpsRegisterInfo object is null
	 * @throws WifiException
	 *             - <br>
	 *             1:if initiate registration calls fails.<br>
	 *             2: If current device is not configured
	 *             {@link #configureDevice(WifiDevice, int, String)}.
	 * @throws IllegalArgumentException
	 *             - if timeOut value is invalid.
	 *
	 */
	public abstract void initiateWpsRegistration(long WpsRegisterTimeOut,
			WifiWpsRegisterInfo obj) throws NullPointerException,
			WifiException, IllegalArgumentException;

	/**
	 * Method can be use to cancel the in progress WPS registration request.
	 *
	 * @throws WifiException
	 *             : If cancel registration operation fails.<br>
	 *             Can registration may fails if : <br>
	 *             1.Application request to cancel while WPS registration is not
	 *             in progress.<br>
	 *             2.Application cancel registration when it receives
	 *             {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_SUCCESS}
	 */
	public abstract void cancelWpsRegistration() throws WifiException;

	/**
	 * Method to get WPS access point connection information.<br>
	 * To get connection information application needs to follow below mentioned
	 * points:
	 *
	 * <li>Application needs to calls {@link #initiateWpsRegistration} to
	 * initiate WPS registration.</li> <li>On success of
	 * <code>initiateWpsRegistration</code> ,application will receive
	 * {@link WifiStatusEvent#WIFI_WPS_REGISTRATION_STATUS_SUCCESS} status in
	 * {@link WifiStatusListener} listener.</li> <li>Now application can call
	 * below method to get WPS connection information of an access points which
	 * supports WPS and found during WPS registration.<br> <li>Now application
	 * can use <code>WifiConnectionInfo</code> object to connect to defined
	 * access point using {@link #connect(WifiConnectionInfo)}
	 *
	 * @return - <code>WifiConnectionInfo </code> object
	 * @throw WifiException - <br>
	 *        1.If get WPS connection information request fails.<br>
	 *        2.If WPS registration is not successful and application request
	 *        for WPS connection information.
	 */
	public abstract WifiConnectionInfo getWpsAccessPointConnectionInfo()
			throws WifiException;

	/**
	 * Method to generate WPS device password.<br>
	 * If user selects WPS registration
	 * {@link #initiateWpsRegistration(WifiWpsRegisterInfo)} with
	 * {@link WifiWpsRegisterInfo#WIFI_WPS_PIN_TYPE_DEFAULT} password type
	 * options, then below method should call to generate WPS password,which
	 * application should set using
	 * {@link WifiWpsRegisterInfo#setDevicePassword(byte[])} to initiate
	 * registration.
	 *
	 * @return byte[] - Generated password
	 * @throw WifiException - if WPS password generation fails.
	 */

	public abstract byte[] generateWpsDevicePassword() throws WifiException;

	/**
	 * Method used to get the Wifi persistent info {@link #WifiPersistentInfo}
	 * for last successfully connected Wifi access point.
	 * <code>WifiPersistentInfo</code> has methods to get the details of access
	 * point and connection type using below methods.
	 * {@link WifiPersistentInfo#getWifiAccessPointInfo()}<br>
	 * {@link WifiPersistentInfo#getAccessPointConnectionType()}<br>
	 * {@link WifiPersistentInfo#getConnectionInfo()}<br>
	 * {@link WifiPersistentInfo#getOperatingMode()}<br>
	 *
	 * @return - WifiPersistentInfo object.
	 * @throws WifiException
	 *             - If getting of persistent information fails.
	 */
	public abstract WifiPersistentInfo getWifiPersistentInfo()
			throws WifiException;

	/**
	 * Method to get the current operating mode for Wifi device. It will be one
	 * of the following:<br> {@link WifiDevice#WIFI_OPERATING_MODE_MANAGED}<br>
	 * {@link WifiDevice#WIFI_OPERATING_MODE_MASTER} <br>
	 *
	 * @return - operating mode.
	 * @throws WifiException
	 *             - If operating mode was not configured.
	 */
	public abstract int getCurrentOperatingMode() throws WifiException;

	/**
	 * Method to get maximum possible signal strength value of an access point.
	 * Application use this value to calculate the actual signal percentage .
	 *
	 * @return - Maximum signal strength of an access point.
	 * @throws WifiException
	 *             - if get request fails.
	 */
	public abstract int getMaxSignalStrength() throws WifiException;

	/**
	 * Method to get minimum signal strength value of an access
	 * point.Application use this value to calculate the actual signal
	 * percentage .
	 *
	 * @return - Minimum signal strength of an access point.
	 * @throws WifiException
	 *             - - if get request fails.
	 */
	public abstract int getMinSignalStrength() throws WifiException;

	/**
	 * Method to get the current power mode of Wifi device.
	 *
	 * @return - {@link #WIFI_POWER_MODE_ON} or {@link #WIFI_POWER_MODE_OFF}
	 * @throws WifiException
	 *             - If get power mode operations request fails.
	 */
	public abstract int getPowerMode() throws WifiException;

	/**
	 * Method to get the current connection status.<br>
	 *
	 * @return - true : if connection to an access point is established.<br>
	 *         false: if not connected to any access point. *
	 */
	public abstract boolean getConnectionStatus();

	/**
	 * Method to get the {@link WifiAccessPoint} object. Application can query
	 * for access point object in case of manual connection. Below mentioned
	 * steps need to be followed for manual connection.<br>
	 * 1: To get an access point object application can call below method by
	 * passing accessPointName (which is also called as SSID).<br>
	 * 2: Once application has the valid <code>WifiAccessPoint</code> object, It
	 * can query for {@link WifiConnectionInfo} object using
	 * {@link #getWifiConnectionInfo(WifiAccessPoint)}.<br>
	 * 3: Now application can connect with the specified access point using
	 * {@link #connect(int, WifiConnectionInfo)}.
	 *
	 * @param - String object containing SSID which has max length of
	 *        {@link #WIFI_ACCESS_POINT_NAME_MAX_LENGTH}.
	 * @return - <code>WifiAccessPoint</code> object.
	 * @throws NullPointerException
	 *             - if accessPointName is null.
	 */
	public abstract WifiAccessPoint getWifiAccessPoint(String accessPointName)
			throws NullPointerException;

	/**
	 * Below method used to get the timeout values which can be used for scan,
	 * connection and WPS registration requests.
	 *
	 * @param TimeOutType
	 *            - {@link #WIFI_TIMEOUT_AP_SCAN} or
	 *            {@link #WIFI_TIMEOUT_AP_CONNECTION} or
	 *            {@link #WIFI_TIMEOUT_WPS_REGISTRATION}
	 * @return - time out value.
	 * @throws IllegalArgumentException
	 *             - If TimeOutType is invalid.
	 */
	public abstract int getWifiTimeOutValues(int TimeOutType)
			throws IllegalArgumentException;


	/*
	 * Method to get access point scan timeout value.Application used this time
	 * out value when calling {@link #startScan(int)}.
	 *
	 * @return - scan time out in mili seconds
	 *
	 * @throws WifiException - if get request fails.
	 *
	 * public abstract int getAccessPointScanTimeOut() throws WifiException;
	 */

	/*
	 * Method to get access point connection timeout value.Application used this
	 * time out value when calling {@link #connect(int, WifiConnectionInfo)}.
	 *
	 * @return - connection time out in mili seconds
	 *
	 * @throws WifiException - if get request fails.
	 *
	 * public abstract int getAccessPointConnectionTimeOut() throws
	 * WifiException;
	 */

	/*
	 * Method to get WPS registration timeout value.Application used this time
	 * out value when calling {@link #connect(int, WifiConnectionInfo)}.
	 *
	 * @return - time out in mili seconds
	 *
	 * @throws WifiException - if get request fails.
	 *
	 * public abstract int getWpsRegistrationTimeOut() throws WifiException;
	 */

	/**
	 * Method used to get wifi regulatory domain. EPG displays this in IP
	 * diagnostics screen.<br>
	 *
	 * @return - string - wifi regulatory domain
	 *
	 * @throws WifiException
	 *             - if wifi regulatory domain is not configured
	 */
	public abstract String getRegulatoryDomain() throws WifiException;

	/**
	 * Method used to get country code. EPG gets the dvb country code , using
	 * locale utility, gets the country name and displays on IP diagnostics
	 * sceen<br>
	 *
	 * @return - string - dvb country code
	 *
	 * @throws WifiException
	 *             - if wifi country code is not configured
	 */
	public abstract String getCountryCode() throws WifiException;

	/**
	 * Method can be used to provide the control to application for
	 * enabling/disabling the wifi.
	 *
	 * @param wifiEnable
	 *            true: if wifi is enabled false: if wifi is disabled
	 */
	public abstract void enableWifi(boolean wifiEnable);

	/**
	 * Method can be used to get the wifi mode set by Application as part of
	 * enableWifi.
	 * 
	 * @return - wifiEnable
	 * 
	 */
	public abstract boolean isWifiEnabled();
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

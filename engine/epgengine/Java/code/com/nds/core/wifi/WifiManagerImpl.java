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
 *  File Name           :  WifiManagerImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Interface implementation for Wifi manager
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

import java.util.Vector;

import com.nds.core.pluggable.device.DeviceImpl;
import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

/**
 *
 * <code>WifiManagerImpl</code> provides implementation for
 * <code>WifiManager</code> interface.
 *
 */
public class WifiManagerImpl extends WifiManager {

	private WifiStatusHandler wifiStatusHandler = null;
	private WifiDevice wifiDevice = null;
	private int deviceHandle = DeviceImpl.ILLEGAL_HANDLE;
	private boolean isWPSDeviceRegistered = false;

	/*
	 * Protected WifimanagerImpl constructor
	 */
	protected WifiManagerImpl() {
		this.deviceHandle = natGetWifiDeviceHandle();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.wifi.WifiManager#addWifiStatusListener(com.nds.core.wifi
	 * .WifiStatusListener)
	 */
	public void addWifiStatusListener(WifiStatusListener listener)
			throws NullPointerException {

		if (listener == null) {
			throw new NullPointerException();
		}
		if (wifiStatusHandler == null) {
			this.wifiStatusHandler = new WifiStatusHandler();
		}
		wifiStatusHandler.registerWifiStatusListener(listener);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.wifi.WifiManager#removeWifiStatusListener(com.nds.core.wifi
	 * .WifiStatusListener)
	 */
	public void removeWifiStatusListener(WifiStatusListener listener)
			throws NullPointerException {
		if (listener == null) {
			throw new NullPointerException();
		}
		if (wifiStatusHandler != null) {
			wifiStatusHandler.deRegisterWifiStatusListener(listener);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.wifi.WifiManager#configureDevice(com.nds.core.pluggable.
	 * device.WifiDevice, int, java.lang.String)
	 */
	public void configureDevice(WifiDevice device, int operatingMode,
			String domain) throws IllegalArgumentException,
			NullPointerException, WifiException {

		if (device == null) {
			throw new NullPointerException();
		}

		if ((operatingMode != WifiDevice.WIFI_OPERATING_MODE_MANAGED)
				&& (operatingMode != WifiDevice.WIFI_OPERATING_MODE_MASTER)) {
			throw new IllegalArgumentException();
		}

		if ((domain == null) && (operatingMode == WifiDevice.WIFI_OPERATING_MODE_MASTER)) {
			throw new NullPointerException();
		}
		if (natConfigureDevice(device.getHandle(), operatingMode, domain) != JNI_OK) {
			throw new WifiException(
					WifiException.WIFI_DEVICE_CONFIGURATION_FAILED);
		}
		this.deviceHandle = device.getHandle();
		this.wifiDevice = device;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#setPowerMode(int)
	 */
	public void setPowerMode(int powerMode) throws IllegalArgumentException,
			WifiException {

		if ((powerMode != WIFI_POWER_MODE_OFF)
				&& ((powerMode != WIFI_POWER_MODE_ON))) {
			throw new IllegalArgumentException();
		}

		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (powerMode == this.getPowerMode()) {
			throw new WifiException(WifiException.WIFI_DEVICE_POWER_STATE_SAME);
		}
		final int ret = natSetPowerMode(this.deviceHandle, powerMode);
		if (ret != JNI_OK) {
			throw new WifiException(
					WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED);
		}

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#startScan(int)
	 */
	public void startScan(long scanTimeOut) throws IllegalArgumentException,
			WifiException {
		if (scanTimeOut < 0) {
			throw new IllegalArgumentException();
		}
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.SCAN_REQUEST_WITH_POWER_MODE_OFF);
		}

		if (natStartScanRequest(this.deviceHandle, scanTimeOut) != JNI_OK) {
			throw new WifiException(WifiException.SCAN_REQUEST_FAILED);
		}

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#abortScan()
	 */
	public void abortScan() throws WifiException {
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.SCAN_ABORT_WITH_POWER_MODE_OFF);
		}
		if (natAbortScanRequest(this.deviceHandle) != JNI_OK) {
			throw new WifiException(WifiException.SCAN_ABORT_FAILED);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getScanResults()
	 */
	public WifiAccessPointList getScanResults() throws WifiException {

		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.GET_SCAN_RESULT_WITH_POWER_MODE_OFF);
		}	
		final WifiAccessPointFilter filter = WifiAccessPointFilter.getWifiAccessPointFilter();
		filter.setSSIDFilterMask(WifiAccessPointFilter.SSID_MASK_NONE );		
		return new WifiAccessPointListImpl(this.deviceHandle,filter);
	}
	

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.wifi.WifiManager#getScanResults(com.nds.core.wifi.WifiAccessPointFilter)
	 */
	public WifiAccessPointList getScanResults(WifiAccessPointFilter filter)
			throws WifiException {
		if(filter == null){
			throw new NullPointerException();
		}
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.GET_SCAN_RESULT_WITH_POWER_MODE_OFF);
		}
		return new WifiAccessPointListImpl(this.deviceHandle,filter);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.core.wifi.WifiManager#getWifiConnectionInfo(com.nds.core.wifi
	 * .WifiAccessPoint)
	 */
	public WifiConnectionInfo getWifiConnectionInfo(WifiAccessPoint accessPoint)
			throws NullPointerException {
		if (accessPoint == null) {
			throw new NullPointerException();
		}

		/* WifiConnectionInfo object creation */
		return new WifiConnectionInfoImpl(accessPoint);

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#connect(int,
	 * com.nds.core.wifi.WifiConnectionInfo)
	 */
	public void connect(long connectionTimeOut, int connectionType,
			WifiConnectionInfo wifiConnectInfo) throws WifiException,
			NullPointerException, IllegalArgumentException {
		if (connectionTimeOut < 0) {
			throw new IllegalArgumentException();
		}
		if (wifiConnectInfo == null) {
			throw new NullPointerException();
		}

		if ((connectionType < WifiPersistentInfo.WIFI_CONNECTION_TYPE_MANUAL)
				|| (connectionType > WifiPersistentInfo.WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON)) {
			throw new IllegalArgumentException();
		}
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}

		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.CONNECT_REQUEST_WITH_POWER_MODE_OFF);
		}

		if (natConnect(this.deviceHandle, wifiConnectInfo,
				connectionTimeOut, connectionType) != JNI_OK) {
			throw new WifiException(WifiException.CONNECTION_REQUEST_FAILED);
		}

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#disconnect()
	 */
	public void disconnect() throws WifiException {
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.DISCONNECT_REQUEST_WITH_POWER_MODE_OFF);
		}
		if (natDisconnect(this.deviceHandle) != JNI_OK) {
			throw new WifiException(WifiException.CONNECTION_DISCONNECT_FAILED);
		}

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getWifiWPSRegisterInfo()
	 */
	public WifiWpsRegisterInfo getWifiWPSRegisterInfo() {
		return new WifiWpsRegisterInfoImpl();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#initiateWpsRegistration(int,
	 * com.nds.core.wifi.WifiWpsRegisterInfo)
	 */
	public void initiateWpsRegistration(long WpsRegisterTimeOut,
			WifiWpsRegisterInfo wpsRegisterInfo) throws NullPointerException,
			WifiException, IllegalArgumentException {
		if (WpsRegisterTimeOut < 0) {
			throw new IllegalArgumentException();
		}
		if (wpsRegisterInfo == null) {
			throw new NullPointerException();
		}
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}

		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.CONNECT_REQUEST_WITH_POWER_MODE_OFF);
		}

		if (natInitiateWpsRegistration(this.deviceHandle,
				wpsRegisterInfo, WpsRegisterTimeOut) != JNI_OK) {
			isWPSDeviceRegistered = false;
			throw new WifiException(
					WifiException.WPS_REISTRATION_REQUEST_FAILED);
		}
		isWPSDeviceRegistered = true;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#cancelWpsRegistration()
	 */
	public void cancelWpsRegistration() throws WifiException {

		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.DISCONNECT_REQUEST_WITH_POWER_MODE_OFF);
		}
		if (natCancelWpsRegistration(this.deviceHandle) != JNI_OK) {
			throw new WifiException(
					WifiException.WPS_REISTRATION_REQUEST_FAILED);
		}
		isWPSDeviceRegistered = false;

	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#generateWpsDevicePassword()
	 */
	public byte[] generateWpsDevicePassword() throws WifiException {

		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		if (this.getPowerMode() == WIFI_POWER_MODE_OFF) {
			throw new WifiException(
					WifiException.WPS_PASSWD_GEN_REQUEST_WITH_POWER_MODE_OFF);
		}
		final byte[] passwd = natGetWpsGeneratedPasswd(this.deviceHandle);
		if (passwd == null) {
			throw new WifiException(
					WifiException.WPS_DEVICE_GENERATED_PASSWORD_FAILED);
		}
		return passwd;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getWpsAccessPointConnectionInfo()
	 */
	public WifiConnectionInfo getWpsAccessPointConnectionInfo()
			throws WifiException {

		if (!isWPSDeviceRegistered) {
			throw new WifiException(
					WifiException.WPS_CONNECT_INFO_REQ_WITHOUT_REGISTRATION);
		}
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		return new WifiWpsConnectionInfoImpl(this.deviceHandle);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getCurrentOperatingMode()
	 */
	public int getCurrentOperatingMode() throws WifiException {
		if (this.deviceHandle == DeviceImpl.ILLEGAL_HANDLE) {
			throw new WifiException(WifiException.WIFI_DEVICE_NOT_CONFIGURED);
		}
		return natGetWifiOperatingMode();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getMaxSignalStrength()
	 */
	public int getMaxSignalStrength() throws WifiException {
		int sigStrength = 0;
		sigStrength = natGetMaxSignalStrength();
		if (sigStrength < 0) {
			throw new WifiException(WifiException.GET_SIGNAL_STRENGTH_FAILED);
		}
		return sigStrength;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getMinSignalStrength()
	 */
	public int getMinSignalStrength() throws WifiException {
		int sigStrength = 0;
		sigStrength = natGetMinSignalStrength();
		if (sigStrength < 0) {
			throw new WifiException(WifiException.GET_SIGNAL_STRENGTH_FAILED);
		}
		return sigStrength;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getWifiAccessPoint(java.lang.String)
	 */
	public WifiAccessPoint getWifiAccessPoint(String accessPointName)
			throws NullPointerException {
		if (accessPointName == null) {
			throw new NullPointerException();
		}
		return new WifiAccessPointImpl(accessPointName);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getConnectionStatus()
	 */
	public boolean getConnectionStatus() {
		return natGetConnectionStatus();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getPowerMode()
	 */
	public int getPowerMode() throws WifiException {
		final int powerMode = natGetPowerMode();
		if ((powerMode != WifiManager.WIFI_POWER_MODE_OFF)
				&& (powerMode != WifiManager.WIFI_POWER_MODE_ON)) {
			throw new WifiException(WifiException.INVALID_POWER_MODE);
		}
		return powerMode;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getWifiPersistentInfo()
	 */
	public WifiPersistentInfo getWifiPersistentInfo() throws WifiException {
		return new WifiPersistentInfoImpl(this.deviceHandle);
	}

	private class WifiStatusHandler {

		/*
		 * Vector that maintains the Wifi status listener objects
		 */
		private Vector wifiStatusListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Scan type event.
		 */
		private static final int WIFI_EVENT_TYPE_SCAN = 1;
		/*
		 * Connection type event
		 */
		private static final int WIFI_EVENT_TYPE_CONNECTION = 2;
		/*
		 * WPS registration type event
		 */
		private static final int WIFI_EVENT_TYPE_WPS_REGISTRATION = 3;

		/*
		 * Callback method registered with native to get the Wifi event type and
		 * status.
		 */
		public void wifiStatusEvent(int handle, int eventType,
				int eventStatus) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			if (deviceHandle == handle) {
				for (int i = 0; i < wifiStatusListenerList.size(); i++) {

					// Notify the EPG only if the listener state is STATE_ALIVE
					if (((AbstractListener) (wifiStatusListenerList
							.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
						// Notification of the wifi status based on event type
						final WifiStatusListener listener = (WifiStatusListener) ((AbstractListener) (wifiStatusListenerList
								.elementAt(i))).getListener();

						wifiStatusHandler.notifyWifiStatus(listener, eventType,
								eventStatus);
					}
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(wifiStatusListenerList);

				if (wifiStatusListenerList.size() == 0) {
					natSetWifiStatusCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;

		}

		private void notifyWifiStatus(WifiStatusListener listener,
				int eventType, int eventStatus) {

			final WifiStatusEvent statusEvent = new WifiStatusEvent(wifiDevice,
					eventStatus);
			switch (eventType) {
			case WIFI_EVENT_TYPE_SCAN:
				listener.notifyScanStatus(statusEvent);
				break;
			case WIFI_EVENT_TYPE_CONNECTION:
				listener.notifyConnectionStatus(statusEvent);
				break;
			case WIFI_EVENT_TYPE_WPS_REGISTRATION:
				listener.notifyWpsRegistrationStatus(statusEvent);
				break;
			default:
				break;
			}
		}

		/*
		 * Default constructor.
		 */
		public WifiStatusHandler() {
			wifiStatusListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register Wifi status Listener.
		 */
		private void registerWifiStatusListener(WifiStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (wifiStatusListenerList.size() == 0) {
				natSetWifiStatusCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add abstract listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					wifiStatusListenerList, listener))) {
				wifiStatusListenerList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register Wifi status Listener.
		 */
		private void deRegisterWifiStatusListener(WifiStatusListener listener) {

			if (wifiStatusListenerList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(wifiStatusListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						wifiStatusListenerList.removeElement(obj);
					}
				}

				if (wifiStatusListenerList.size() == 0) {
					natSetWifiStatusCallback(null);
				}
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#getWifiTimeOutValues(int)
	 */
	public int getWifiTimeOutValues(int timeOutType)
			throws IllegalArgumentException {
		if ((timeOutType < WIFI_TIMEOUT_AP_SCAN)
				|| (timeOutType > WIFI_TIMEOUT_WPS_REGISTRATION)) {
			throw new IllegalArgumentException();
		}
		return natGetWifiTimeOut(timeOutType);
	}

	public String getRegulatoryDomain() throws WifiException {
		final String WifiRegulatoryDomain = natGetWifiRegulatoryDomain();
		if (WifiRegulatoryDomain == null) {
			throw new WifiException(
					WifiException.WIFI_DEVICE_CONFIGURATION_FAILED);
		}
		return WifiRegulatoryDomain;
	}

	public String getCountryCode() throws WifiException {
		final String WifiCountryCode = natGetCountryCode();
		if (WifiCountryCode == null) {
			throw new WifiException(
					WifiException.WIFI_DEVICE_CONFIGURATION_FAILED);
		}
		return WifiCountryCode;
	}
  
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#enableWifiMode(boolean)
	 */
	public void enableWifi(boolean wifiEnable) {
		natEnableWifi(wifiEnable);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.wifi.WifiManager#isWifimodeEnabled()
	 */
	public boolean isWifiEnabled() {
		return natIsWifiEnabled();
	}
	
	/* Native methods */

	private static native int natConfigureDevice(int deviceHandle,
			int operatingMode, String domain);

	private static native int natSetPowerMode(int deviceHandle, int powerMode);

	private static native void natSetWifiStatusCallback(
			WifiStatusHandler wifiStatushandler);

	private static native int natStartScanRequest(int deviceHandle,
			long scanTimeOut);

	private static native int natAbortScanRequest(int deviceHandle);

	private static native int natConnect(int deviceHandle,
			WifiConnectionInfo wifiConnectInfo, long connectionTimeOut,
			int connectioType);

	private static native int natDisconnect(int deviceHandle);

	private static native int natInitiateWpsRegistration(int deviceHandle,
			WifiWpsRegisterInfo wpsRegisterInfo, long timeOut);

	private static native int natCancelWpsRegistration(int deviceHandle);

	private static native byte[] natGetWpsGeneratedPasswd(int deviceHandle);

	private static native int natGetMaxSignalStrength();

	private static native int natGetMinSignalStrength();

	private static native boolean natGetConnectionStatus();

	private static native int natGetPowerMode();

	private static native int natGetWifiTimeOut(int timeOutType);

	private static native int natGetWifiDeviceHandle();

	private static native int natGetWifiOperatingMode();

	private static native String natGetWifiRegulatoryDomain();

	private static native String natGetCountryCode();

	private static native void natEnableWifi(boolean wifiEnable);

	private static native boolean natIsWifiEnabled();
}
//[FEATURE_WIFI_USB_CLIENT_SUPPORT_END]//

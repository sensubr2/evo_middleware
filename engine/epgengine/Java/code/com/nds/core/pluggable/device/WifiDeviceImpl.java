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
 *  File Name           :  WifiDeviceImpl.java
 *  Author              :  Kartikay Singh
 *  Originated          :
 *  Description         :  Device Interface for Wifi feature
 *
 ******************************************************************************/

//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <code>WifiDeviceImpl</code> provide implementation for
 * <code>WifiDevice</code> interface .
 * 
 */
public class WifiDeviceImpl extends DeviceImpl implements WifiDevice {
	private byte[] devMacAddr;
	private String uuID;
	private int operatingModes;
	private int wpsConfigMethods;
	private int features;
	private int estimatedScanTime;
	private int estimatedConnectTime;

	/*
	 * Protected default constructor
	 */
	public WifiDeviceImpl() {
		this.devMacAddr = null;
		this.uuID = null;
		this.operatingModes = WIFI_OPERATING_MODE_NONE;
		this.wpsConfigMethods = WIFI_WPS_CONFIG_NOT_SUPPORTED;
		this.features = 0;
		this.estimatedConnectTime = 0;
		this.estimatedScanTime = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getEstimatedConnectTime()
	 */
	public int getEstimatedConnectTime() {
		return this.estimatedConnectTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getEstimatedScanTime()
	 */
	public int getEstimatedScanTime() {
		return this.estimatedScanTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getFeatures()
	 */
	public int getFeatures() {
		return this.features;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getOperatingMode()
	 */
	public int getOperatingMode() {
		return this.operatingModes;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getUUID()
	 */
	public String getUUID() {
		return this.uuID;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getWifiDeviceName()
	 */
	public String getWifiDeviceName() {
		return this.getName();
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.pluggable.device.WifiDevice#getWpsConfigMethods()
	 */
	public int getWpsConfigMethods() {
		return this.wpsConfigMethods;
	}
	
	/*
	 * (non-Javadoc)
	 * @see com.nds.core.pluggable.device.WifiDevice#getDeviceMacAddress()
	 */
	public byte[] getDeviceMacAddress(){
		return this.devMacAddr;
	}	

}
//[FEATURE_PLUGGABLE_DEVICE_END]//
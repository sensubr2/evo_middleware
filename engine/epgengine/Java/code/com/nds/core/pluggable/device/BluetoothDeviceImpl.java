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
 *  Project Name        :  Bluetooth extension to STB 
 *  Task/Module Name    :  Proj.com.nds.core.pluggable.device
 *  File Name           :  BluetoothDeviceImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Device Interface for Bluetooth feature
 *
 ******************************************************************************/

//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <code>BluetoothDeviceImpl</code> provide implementation for
 * <code>BluetoothDevice</code> interface .
 * 
 */
public class BluetoothDeviceImpl extends DeviceImpl implements BluetoothDevice {
	private String name;

	/*
	 * Protected default constructor
	 */
	public BluetoothDeviceImpl() {
		this.deviceType = DeviceType.BLUETOOTH;
		this.name = "TEST_BT_DEVICE";
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.pluggable.device.BluetoothDevice#getName()
	 */
	public String getName(){
		return this.name;
	}
}
//[FEATURE_PLUGGABLE_DEVICE_END]//
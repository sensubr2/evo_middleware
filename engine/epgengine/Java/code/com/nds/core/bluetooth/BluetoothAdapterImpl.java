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
 *  Task/Module Name    :  Proj.com.nds.core.bluetooth
 *  File Name           :  BluetoothAdapterImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothAdapter Interface for Bluetooth
 *  						Adapter
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

public class BluetoothAdapterImpl implements BluetoothAdapter {
	/*
	 * Adapter Id for the Bluetooth Adapter
	 */
	private AdapterServices adapterServices;
	private AdapterStates adapterStates;
	private String address;
	private String friendlyName;
	private int bluetoothAdapterId;
	private int deviceClass;

	public BluetoothAdapterImpl() {
		this.adapterServices = new AdapterServicesImpl();
		this.adapterStates = new AdapterStatesImpl();
		this.address = null;
		this.friendlyName = null;
		this.bluetoothAdapterId = 0;
		this.deviceClass = 0;
	}

	public int getId() {
		return this.bluetoothAdapterId;
	}

	public String getAddress() {
		return this.address;
	}

	public int getDeviceClass() {
		return this.deviceClass;
	}

	public String getFriendlyName() {
		return this.friendlyName;
	}

	public void setFriendlyName(String friendlyName) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_FRIENDLY_NAME,
				new String(friendlyName));
	}

	public AdapterServices getAdapterServices() {
		return this.adapterServices;
	}

	public AdapterStates getAdapterStates() {
		return this.adapterStates;
	}
}
//[FEATURE_BLUETOOTH_END]//

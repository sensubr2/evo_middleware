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
 *  File Name           :  BluetoothScannedDeviceImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothScannedDevice Interface for Bluetooth
 *  						Scanned Devices
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

public class BluetoothScannedDeviceImpl implements BluetoothScannedDevice {
	private String address;
	private String friendlyName;
	private String icon;
	private String name;
	private int numServices;
	private int deviceClass;
	private int rssi;
	private boolean isBroadcaster;
	private boolean isLegacyPairingSupported;
	private boolean isPaired;

	public String getAddress() {
		return this.address;
	}

	public boolean isBroadcaster() {
		return this.isBroadcaster;
	}

	public int getDeviceClass() {
		return this.deviceClass;
	}

	public String getFriendlyName() {
		return this.friendlyName;
	}

	public String getIcon() {
		return this.icon;
	}

	public boolean isLegacyPairingSupported() {
		return this.isLegacyPairingSupported;
	}

	public String getName() {
		return this.name;
	}

	public int getNumServices() {
		return this.numServices;
	}

	public boolean isPaired() {
		return this.isPaired;
	}

	public int getRssi() {
		return this.rssi;
	}

}
//[FEATURE_BLUETOOTH_END]//
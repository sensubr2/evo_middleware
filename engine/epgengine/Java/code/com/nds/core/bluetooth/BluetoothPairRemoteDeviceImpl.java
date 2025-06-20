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
 *  File Name           :  BluetoothPairRemoteDeviceImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothPairRemoteDevice Interface for Bluetooth
 *  						Paired Remote Devices
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

public class BluetoothPairRemoteDeviceImpl implements BluetoothPairRemoteDevice {
	private String address;
	private String friendlyName;
	private String icon;
	private String name;
	private int deviceClass;
	private int productId;
	private int vendorId;
	private int vendorSource;
	private int version;
	private boolean isBlocked;
	private boolean isConnected;
	private boolean isLegacyPairingSupported;
	private boolean isTrusted;
	private boolean isPaired;

	public BluetoothPairRemoteDeviceImpl() {
		address = "";
		friendlyName = "";
		icon = "";
		name = "";
		deviceClass = 0;
		productId = 0;
		vendorId = 0;
		vendorSource = 0;
		version = 0;
		isBlocked = false;
		isConnected = false;
		isLegacyPairingSupported = false;
		isTrusted = false;
		isPaired = false;
	}

	public String getAddress() {
		return address;
	}

	public String getFriendlyName() {
		return friendlyName;
	}

	public String getIcon() {
		return icon;
	}

	public String getName() {
		return name;
	}

	public int getDeviceClass() {
		return deviceClass;
	}

	public int getProductId() {
		return productId;
	}

	public int getVendorId() {
		return vendorId;
	}

	public int getVendorSource() {
		return vendorSource;
	}

	public int getVersion() {
		return version;
	}

	public boolean isBlocked() {
		return isBlocked;
	}

	public boolean isConnected() {
		return isConnected;
	}

	public boolean isLegacyPairingSupported() {
		return isLegacyPairingSupported;
	}

	public boolean isTrusted() {
		return isTrusted;
	}

	public boolean isPaired() {
		return isPaired;
	}
}
//[FEATURE_BLUETOOTH_END]//
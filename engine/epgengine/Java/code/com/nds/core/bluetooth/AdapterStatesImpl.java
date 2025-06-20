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
 *  File Name           :  AdapterStatesImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements AdapterStates Interface for Bluetooth
 *  						Adapter States
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import com.nds.epg.appbase.JNI;

public class AdapterStatesImpl implements AdapterStates {
	private int bluetoothAdapterId;
	private int discoverableTimeout;
	private int pairableTimeout;
	private boolean isDiscoverable;
	private boolean isDiscovering;
	private boolean isPairable;
	private boolean isPoweredOn;

	protected AdapterStatesImpl() {
		this.bluetoothAdapterId = 0;
	}

	protected AdapterStatesImpl(int bluetoothAdapterId) {
		this.bluetoothAdapterId = bluetoothAdapterId;
	}

	public void start() throws BluetoothException {
		if (natStartBluetoothAdapter(this.bluetoothAdapterId) != JNI.OK) {
			throw new BluetoothException(BluetoothException.ADAPTER_START_REQUEST_FAILED);
		}
	}

	public void stop() throws BluetoothException {
		if (natStopBluetoothAdapter(this.bluetoothAdapterId) != JNI.OK) {
			throw new BluetoothException(BluetoothException.ADAPTER_STOP_REQUEST_FAILED);
		}
	}

	public boolean isDiscoverable() {
		return this.isDiscoverable;
	}

	public void setDiscoverable(boolean discoverable) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_DISCOVERABLE,
				new Boolean(discoverable));
	}

	public boolean isDiscovering() {
		return this.isDiscovering;
	}

	public int getDiscoverableTimeout() {
		return this.discoverableTimeout;
	}

	public void setDiscoverableTimeout(int timeout) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT,
				new Integer(timeout));
	}

	public boolean isPairable() {
		return this.isPairable;
	}

	public void setPairable(boolean pairable) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_PAIRABLE,
				new Boolean(pairable));
	}

	public int getPairableTimeout() {
		return this.pairableTimeout;
	}

	public void setPairableTimeout(int timeout) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT,
				new Integer(timeout));
	}

	public boolean isPoweredOn() {
		return this.isPoweredOn;
	}

	public void powerOn(boolean on) throws BluetoothException {
		BluetoothManager.getInstance().setAdapterProperty(AdapterProperties.ADAPTOR_PROPERTY_POWERED, new Boolean(on));
	}

	private static native int natStartBluetoothAdapter(int bluetoothAdapterId);

	private static native int natStopBluetoothAdapter(int bluetoothAdapterId);
}
//[FEATURE_BLUETOOTH_END]//
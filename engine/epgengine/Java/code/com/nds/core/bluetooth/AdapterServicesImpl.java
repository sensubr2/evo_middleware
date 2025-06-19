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
 *  File Name           :  AdapterServicesImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements AdapterServices Interface for Bluetooth
 *  						Adapter Services
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import com.nds.epg.appbase.JNI;

public class AdapterServicesImpl implements AdapterServices {
	private int bluetoothAdapterId;

	protected AdapterServicesImpl() {
		this.bluetoothAdapterId = 0;
	}

	protected AdapterServicesImpl(int bluetoothAdapterId) {
		this.bluetoothAdapterId = bluetoothAdapterId;
	}

	public void startScan() throws BluetoothException {
		if (natStartBluetoothScan(this.bluetoothAdapterId) != JNI.OK) {
			throw new BluetoothException(BluetoothException.SCAN_REQUEST_FAILED);
		}
	}

	public void abortScan() throws BluetoothException {
		if (natCancelBluetoothScan(this.bluetoothAdapterId) != JNI.OK) {
			throw new BluetoothException(BluetoothException.SCAN_ABORT_FAILED);
		}
	}

	public void stopScan() throws BluetoothException {
		if (natStopBluetoothScan(this.bluetoothAdapterId) != JNI.OK) {
			throw new BluetoothException(BluetoothException.SCAN_STOP_FAILED);
		}
	}

	public void pair(BluetoothRemoteDevice device) throws BluetoothException {
		if (device.isPaired() == false) {
			if (natPairRemoteDevice(this.bluetoothAdapterId,
					device.getAddress()) != JNI.OK) {
				throw new BluetoothException(
						BluetoothException.PAIR_REQUEST_FAILED);
			}
		} else {
			throw new BluetoothException(BluetoothException.PAIR_REQUEST_FAILED);
		}
	}


	public void setPin(BluetoothRemoteDevice device, String pin)
			throws BluetoothException {
		if (natSetRemoteDevicePin(this.bluetoothAdapterId, device.getAddress(),
				pin) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_PIN_SET_FAILED);
		}
	}

	public void unPair(BluetoothRemoteDevice device) throws BluetoothException {
		if (device.isPaired() == true) {
			if (natCancelRemoteDevicePairing(this.bluetoothAdapterId,
					device.getAddress()) != JNI.OK) {
				throw new BluetoothException(
						BluetoothException.UNPAIR_REQUEST_FAILED);
			}
		} else {
			throw new BluetoothException(
					BluetoothException.UNPAIR_REQUEST_FAILED);
		}
	}

	public void remove(BluetoothRemoteDevice device) throws BluetoothException {
		if (device.isPaired() == true) {
			if (natRemoveRemoteDevice(this.bluetoothAdapterId,
					device.getAddress()) != JNI.OK) {
				throw new BluetoothException(
						BluetoothException.REMOTE_DEVICE_REMOVAL_FAILED);
			}
		} else {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_REMOVAL_FAILED);
		}
	}

	public BluetoothScannedDevicesList getScannedDevicesList()
			throws BluetoothException {
		return new BluetoothScannedDevicesListImpl(this.bluetoothAdapterId);
	}

	public BluetoothPairedRemoteDevicesList getPairedDevicesList()
			throws BluetoothException {
		return new BluetoothPairedRemoteDevicesListImpl(this.bluetoothAdapterId);
	}

	public void setPairingPasskey(int requestHandle, int passkey)
			throws BluetoothException {
		if (natSetPairingPasskey(requestHandle, passkey) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_SET_PASSKEY_FAILED);
		}
	}

	public void setPairingPincode(int requestHandle, String pincode)
			throws BluetoothException {
		if (natSetPairingPincode(requestHandle, pincode) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_SET_PINCODE_FAILED);
		}
	}

	public void setPairingResponse(int requestHandle, int response)
			throws BluetoothException {
		if (natSetPairingResponse(requestHandle, response) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_SET_RESPONSE_FAILED);
		}
	}

	public BluetoothPairRemoteDevice getRemoteDeviceInfo(String remoteDevAddr)
			throws BluetoothException {
		BluetoothPairRemoteDevice remoteDevice = new BluetoothPairRemoteDeviceImpl();
		if (natGetRemoteDeviceInfo(this.bluetoothAdapterId, remoteDevAddr,
				remoteDevice) != JNI.OK) {
			throw new BluetoothException(
					BluetoothException.REMOTE_DEVICE_GET_REMOTE_DEVICE_INFO_FAILED);
		}
		return remoteDevice;
	}

	private static native int natStartBluetoothScan(int bluetoothAdapterId);

	private static native int natStopBluetoothScan(int bluetoothAdapterId);

	private static native int natCancelBluetoothScan(int bluetoothAdapterId);

	private static native int natPairRemoteDevice(int bluetoothAdapterId,
			String remoteDevAddr);

	private static native int natSetRemoteDevicePin(int bluetoothAdapterId,
			String remoteDevAddr, String pin);

	private static native int natSetPairingPincode(int requestHandle,
			String pincode);

	private static native int natSetPairingPasskey(int requestHandle,
			int passkey);

	private static native int natSetPairingResponse(int requestHandle,
			int response);

	private static native int natCancelRemoteDevicePairing(
			int bluetoothAdapterId, String remoteDevAddr);

	private static native int natGetRemoteDeviceInfo(int bluetoothAdapterId,
			String remoteDevAddr, BluetoothPairRemoteDevice device);

	private static native int natRemoveRemoteDevice(int bluetoothAdapterId,
			String remoteDevAddr);
}
//[FEATURE_BLUETOOTH_END]//

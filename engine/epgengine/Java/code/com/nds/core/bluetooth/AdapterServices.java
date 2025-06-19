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
 *  File Name           :  AdapterServices.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Adapter Services Interface for Bluetooth feature
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>AdapterServices</code> provide interface to get Services provided by
 * Bluetooth Adapter device.
 * </p>
 * 
 * Application can use <code>BluetoothAdapter<code> object to get the
 * corresponding Adapter Services supported by the particular Adapter Device
 */

public interface AdapterServices {
	/**
	 * Method to start the scan of Bluetooth remote devices nearby.
	 * 
	 * @throws BluetoothException
	 *             - If Scan start request failed
	 */
	public void startScan() throws BluetoothException;

	/**
	 * Method to cancel the scan of Bluetooth remote devices nearby. Cancel will
	 * cancel the running scan but the scanned devices list will not be
	 * available
	 * 
	 * @throws BluetoothException
	 *             - If Scan stop request failed
	 */
	public void abortScan() throws BluetoothException;

	/**
	 * Method to stop the scan of Bluetooth remote devices nearby. Stop will
	 * stop the running scan but the scanned devices list will be available
	 * 
	 * @throws BluetoothException
	 *             - If Scan stop request failed
	 */
	public void stopScan() throws BluetoothException;

	/**
	 * Method to pair a scanned bluetooth remote device.
	 * 
	 * @param device
	 *            - scanned bluetooth remote device
	 *            {@link #BluetoothScannedDevice}
	 * @throws IllegalArgumentException
	 *             - if invalid device
	 * @throws BluetoothException
	 *             - If pair request failed
	 */
	public void pair(BluetoothRemoteDevice device) throws BluetoothException;

	/**
	 * Method to set pin to a bluetooth remote device.
	 * 
	 * @param device
	 *            - scanned bluetooth remote device
	 *            {@link #BluetoothScannedDevice} pin - Pin to be set to the
	 *            remote device
	 * @throws IllegalArgumentException
	 *             - if invalid device
	 * @throws BluetoothException
	 *             - If set pin request failed
	 */
	public void setPin(BluetoothRemoteDevice device, String pin)
			throws BluetoothException;

	/**
	 * Method to unpair an already paired bluetooth remote device.
	 * 
	 * @param device
	 *            - paired bluetooth remote device
	 *            {@link #BluetoothPairRemoteDevice}
	 * @throws IllegalArgumentException
	 *             - if invalid device
	 * @throws BluetoothException
	 *             - If unpair request failed
	 */
	public void unPair(BluetoothRemoteDevice device) throws BluetoothException;

	/**
	 * Method to remove an already paired bluetooth remote device.
	 * 
	 * @param device
	 *            - paired bluetooth remote device
	 *            {@link #BluetoothPairRemoteDevice}
	 * @throws IllegalArgumentException
	 *             - if invalid device
	 * @throws BluetoothException
	 *             - If remove request failed
	 */
	public void remove(BluetoothRemoteDevice device) throws BluetoothException;

	/**
	 * Method to get the list of scanned bluetooth remote devices.
	 * 
	 * @throws BluetoothException
	 *             - If scanned device list fetching fails
	 * 
	 * @return - List of bluetooth scanned devices
	 *         {@link #BluetoothScannedDevicesList}
	 */
	public BluetoothScannedDevicesList getScannedDevicesList()
			throws BluetoothException;

	/**
	 * Method to get the list of paired bluetooth remote devices.
	 * 
	 * @throws BluetoothException
	 *             - If paired device list fetching fails
	 * 
	 * @return - List of Remote bluetooth paired devices
	 *         {@link #BluetoothPairedRemoteDevicesList}
	 */
	public BluetoothPairedRemoteDevicesList getPairedDevicesList()
			throws BluetoothException;

	/**
	 * Method to set passkey for pairing request
	 * 
	 * @param device
	 *            - Pairing requestHandle - Pairing passkey
	 * 
	 * @throws BluetoothException
	 *             - If setting passkey request failed
	 */
	public void setPairingPasskey(int requestHandle, int passkey)
			throws BluetoothException;

	/**
	 * Method to set pincode for pairing request
	 * 
	 * @param device
	 *            - Pairing requestHandle - Pairing pincode
	 * 
	 * @throws BluetoothException
	 *             - If setting pincode request failed
	 */
	public void setPairingPincode(int requestHandle, String pincode)
			throws BluetoothException;

	/**
	 * Method to set pairing response
	 * 
	 * @param device
	 *            - Pairing requestHandle - Pairing response
	 * 
	 * @throws BluetoothException
	 *             - If setting response request failed
	 */
	public void setPairingResponse(int requestHandle, int response)
			throws BluetoothException;

	/**
	 * Method to get remote device information
	 * 
	 * @param device
	 *            - Pairing requestHandle - Pairing response
	 * 
	 * @throws BluetoothException
	 *             - If setting passkey request failed
	 */

	public BluetoothPairRemoteDevice getRemoteDeviceInfo(String remoteDevAddr)
			throws BluetoothException;
}
//[FEATURE_BLUETOOTH_END]//

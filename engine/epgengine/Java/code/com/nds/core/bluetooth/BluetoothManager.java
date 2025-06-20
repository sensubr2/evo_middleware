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
 *  File Name           :  BluetoothManager.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Interface for Bluetooth Manager
 *  Steps				:  Sequential Application Steps to perform bluetooth operations:
 *  						1. BluetoothManager.getInstance() - get an instance
 *  							of the bluetooth manager
 *  						2. BluetoothManager.configureDevice() - Configure
 *  							the manager with the pluggable BT device attached
 *  						3. BluetoothManager.getBluetoothAdapter() - Obtain
 *  							the BT adapter associated with the attached
 *  							BT device which was configured above
 *  						4. BluetoothManager.addBluetoothStatusListener()/
 *  							removeBluetoothStatusListener() - Add or Remove
 *  							the status listeners for the status of BT adapter
 *  							obtained above.
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import com.nds.core.pluggable.device.BluetoothDevice;

/**
 * <code>BluetoothManager</code> is a singleton class to provide the primary
 * information for managing the basic functionalities of Bluetooth connectivity. <br>
 * It deals with following categories of items: <br>
 * 1. Provides Bluetooth device listener events add and remove mechanism <br>
 * {@link #addWifiStatusListener(WifiStatusListener)}<br>
 * {@link #removeWifiStatusListener(WifiStatusListener)} which can be used by
 * application to receive Bluetooth status. i.e scan, pair from STB, pair from
 * Remote device, connect from remote device.<br>
 * <br>
 * 
 */
public abstract class BluetoothManager {
	/*
	 * private manager instance
	 */
	private static BluetoothManager _Instance = null;

	/**
	 * Method returns Singleton BluetoothManager object.
	 * 
	 * @return an Instance of the BluetoothManager.
	 */
	public static BluetoothManager getInstance() {
		if (_Instance == null) {
			_Instance = new BluetoothManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to add the Bluetooth device pairing status listener object
	 * {@link BluetoothPairingStatusListener}to get Bluetooth device pairing
	 * status events.<br>
	 * 
	 * @param listener
	 *            - {@link BluetoothPairingStatusListener}
	 * 
	 * @throws IllegalArgumentException
	 *             : if input listener object is null.
	 */

	public abstract void addBluetoothPairingStatusListener(
			BluetoothPairingStatusListener listener);

	/**
	 * Method to remove the bluetooth device pairing status listener.
	 * 
	 * @param listener
	 *            : {@link BluetoothPairingStatusListener}
	 * @throws IllegalArgumentException
	 *             : if input listener object is null.
	 */
	public abstract void removeBluetoothPairingStatusListener(
			BluetoothPairingStatusListener listener);

	/**
	 * Method to add the Bluetooth Piaring confirmation request listener object
	 * {@link BluetoothPairingStatusListener}to get Bluetooth device pairing
	 * status events.<br>
	 * 
	 * @param listener
	 *            - {@link BluetoothPairingConfirmationRequestListener}
	 * 
	 * @throws IllegalArgumentException
	 *             : if input listener object is null.
	 */

	public abstract void addBluetoothPairingConfirmationRequestListener(
			BluetoothPairingConfirmationRequestListener listener);

	/**
	 * Method to remove the bluetooth Piaring confirmation request listener.
	 * 
	 * @param listener
	 *            : {@link BluetoothPairingConfirmationRequestListener}
	 * @throws IllegalArgumentException
	 *             : if input listener object is null.
	 */
	public abstract void removeBluetoothPairingConfirmationRequestListener(
			BluetoothPairingConfirmationRequestListener listener);

	/**
	 * Method to get the bluetooth adapter for corresponding bluetooth device.
	 * 
	 * @throws BluetoothException
	 *             : if getting adapter information fails.
	 */
	public abstract BluetoothAdapter getBluetoothAdapter()
			throws BluetoothException;

	/**
	 * Method to configure the bluetooth device.
	 * 
	 * @param device
	 *            : {@link BluetoothDevice}
	 * @throws IllegalArgumentException
	 *             : if input device object is null.
	 */
	public abstract void configureDevice(BluetoothDevice device)
			throws BluetoothException;

	/**
	 * Method to set the bluetooth adapter property.
	 * 
	 * @param adapterProperty
	 *            : The property of the adapter to be set
	 * @param adapterPropertyDataObject
	 *            : The value of the adapter property to be set. It can be
	 *            integer, string or boolean depending upon the object
	 * @throws BluetoothException
	 *             : if setting adapter property fails.
	 */
	protected abstract void setAdapterProperty(int adapterProperty,
			Object adapterPropertyDataObject) throws BluetoothException;
}
//[FEATURE_BLUETOOTH_END]//
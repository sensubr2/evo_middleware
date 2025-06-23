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
 *  File Name           :  BluetoothAdapter.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Adapter Device Interface for Bluetooth feature
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothAdapter</code> provide interface to get capabilities of
 * Bluetooth Adapter device interface.
 * </p>
 *
 */

public interface BluetoothAdapter {
	/**
	 * Method to get logical Adapter device Id.
	 * 
	 * @return - Logical Adapter Device Id.
	 */
	public int getId();

	/**
	 * Method to get Adapter Device address.
	 * 
	 * @return - Adapter device address.
	 */
	public String getAddress();

	/**
	 * Method to get Adapter device class.
	 * 
	 * @return - Adapter device class.
	 */
	public int getDeviceClass();

	/**
	 * Method to get Adapter device friendly name.
	 * 
	 * @return - Adapter device friendly name.
	 */
	public String getFriendlyName();

	/**
	 * Method to set Adapter device friendly name.
	 * 
	 * @param friendlyName
	 *            - Friendly Name of the Adapter
	 * @throws BluetoothException
	 *             - If friendly name set request failed
	 */
	public void setFriendlyName(String friendlyName) throws BluetoothException;

	/**
	 * Method to get Services supported by the Adapter device.
	 * 
	 * @return - Adapter Services {@link #AdapterServices}.
	 */
	public AdapterServices getAdapterServices();

	/**
	 * Method to get device State operations supported by the Adapter device.
	 * 
	 * @return - Adapter State {@link #AdapterStates}.
	 */
	public AdapterStates getAdapterStates();
}
//[FEATURE_BLUETOOTH_END]//

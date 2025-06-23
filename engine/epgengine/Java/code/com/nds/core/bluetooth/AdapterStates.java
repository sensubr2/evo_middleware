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
 *  File Name           :  AdapterStates.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Adapter States Interface for Bluetooth feature
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>AdapterStates</code> provide interface to get Adapter States of
 * Bluetooth Adapter device interface.
 * </p>
 *
 * Application can use <code>BluetoothAdapter<code> object to get the
 * corresponding Adapter States for the particular Adapter Device
 */

public interface AdapterStates {
	/**
	 * Method to start the Bluetooth functionality of the bluetooth adapter.
	 * 
	 * @throws BluetoothException
	 *             - If start request failed
	 */
	public void start() throws BluetoothException;

	/**
	 * Method to stop the Bluetooth functionality of the bluetooth adapter.
	 * 
	 * @throws BluetoothException
	 *             - If stop request failed
	 */
	public void stop() throws BluetoothException;

	/**
	 * Method to check if Bluetooth Adapter is discoverable by other Bluetooth
	 * Devices or not.
	 * 
	 * @return - Boolean value
	 */
	public boolean isDiscoverable();

	/**
	 * Method to enable/disable the Bluetooth Adapter discoverable by other
	 * Bluetooth Devices.
	 * 
	 * @param discoverable
	 *            - true to enable the Bluetooth Adapter discoverable - false to
	 *            disable the Bluetooth Adapter discoverable
	 * @throws BluetoothException
	 *             - If state set request failed
	 */
	public void setDiscoverable(boolean discoverable) throws BluetoothException;

	/**
	 * Method to check if Bluetooth Adapter is currently discovering other
	 * Bluetooth Devices or not.
	 * 
	 * @return - Boolean value
	 */
	public boolean isDiscovering();

	/**
	 * Method to get Bluetooth Adapter's Discoverable timeout in seconds.
	 * 
	 * @return - integer timeout value
	 */
	public int getDiscoverableTimeout();

	/**
	 * Method to set Bluetooth Adapter's Discoverable timeout in seconds.
	 * 
	 * @param timeout
	 *            - integer timeout value in seconds
	 * @throws BluetoothException
	 *             - If discoverable timeout set failed
	 */
	public void setDiscoverableTimeout(int timeout) throws BluetoothException;

	/**
	 * Method to check if Bluetooth Adapter is pairable with other Bluetooth
	 * Devices or not.
	 * 
	 * @return - Boolean value
	 */
	public boolean isPairable();

	/**
	 * Method to enable/disable the Bluetooth Adapter pairable by other
	 * Bluetooth Devices.
	 * 
	 * @param pairable
	 *            - true to enable the Bluetooth Adapter pairable - false to
	 *            disable the Bluetooth Adapter pairable
	 * @throws BluetoothException
	 *             - If pairable set failed
	 */
	public void setPairable(boolean pairable) throws BluetoothException;

	/**
	 * Method to get Bluetooth Adapter's Pairable timeout in seconds.
	 * 
	 * @return - integer timeout value
	 */
	public int getPairableTimeout();

	/**
	 * Method to set Bluetooth Adapter's Pairable timeout in seconds.
	 * 
	 * @param timeout
	 *            - integer timeout value in seconds
	 * @throws BluetoothException
	 *             - If Pairable timeout set failed
	 */
	public void setPairableTimeout(int timeout) throws BluetoothException;

	/**
	 * Method to check if Bluetooth Adapter is powered or not.
	 * 
	 * @return - Boolean value
	 */
	public boolean isPoweredOn();

	/**
	 * Method to power on/off the Bluetooth Adapter for bluetooth
	 * functionalities.
	 * 
	 * @param pairable
	 *            - true to power on the bluetooth adapter device - false to
	 *            power off the bluetooth adapter device
	 * @throws BluetoothException
	 *             - If poweron set failed
	 */
	public void powerOn(boolean on) throws BluetoothException;
}
//[FEATURE_BLUETOOTH_END]//

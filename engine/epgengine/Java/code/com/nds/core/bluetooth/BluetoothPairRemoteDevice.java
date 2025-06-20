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
 *  File Name           :  BluetoothPairRemoteDevice.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Paired Remote Device Interface for Bluetooth feature
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothPairRemoteDevice</code> provide interface to get capabilities
 * of paired bluetooth remote device. It gives information of whether the device 
 * is connected to STB, and if its blocked or trusted device or not, etc
 * </p>
 * 
 */

public interface BluetoothPairRemoteDevice extends BluetoothRemoteDevice {

	/**
	 * Method to check if the paired remote bluetooth device is blocked or not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isBlocked();

	/**
	 * Method to check if the paired remote bluetooth device is connected or
	 * not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isConnected();

	/**
	 * Method to get product id of the paired Remote Bluetooth Device.
	 * 
	 * @return - product id string value.
	 */
	public int getProductId();

	/**
	 * Method to check if the paired remote bluetooth device is trusted or not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isTrusted();

	/**
	 * Method to get vendor id of the paired Remote Bluetooth Device.
	 * 
	 * @return - vendor id string value.
	 */
	public int getVendorId();

	/**
	 * Method to get vendor source of the paired Remote Bluetooth Device.
	 * 
	 * @return - vendor source string value.
	 */
	public int getVendorSource();

	/**
	 * Method to get version of the paired Remote Bluetooth Device.
	 * 
	 * @return - version string value.
	 */
	public int getVersion();
}
//[FEATURE_BLUETOOTH_END]//

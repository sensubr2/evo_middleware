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
 *  File Name           :  BluetoothRemoteDevice.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Interface for Bluetooth remote device
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothRemoteDevice</code> provide interface to get capabilities of
 * bluetooth remote device such as its address, name and if its paired or not etc.
 * </p>
 * 
 */

public interface BluetoothRemoteDevice {
	/**
	 * Method to get Address of the Remote Bluetooth Device.
	 * 
	 * @return - Remote Bluetooth Device address.
	 */
	public String getAddress();

	/**
	 * Method to get device class of the Remote Bluetooth Device.
	 * 
	 * @return - Remote Bluetooth Device device class.
	 */
	public int getDeviceClass();

	/**
	 * Method to get friendly name of the Remote Bluetooth Device.
	 * 
	 * @return - friendly name string value.
	 */
	public String getFriendlyName();

	/**
	 * Method to get icon of the Remote Bluetooth Device.
	 * 
	 * @return - icon string value.
	 */
	public String getIcon();

	/**
	 * Method to get name of the Remote Bluetooth Device.
	 * 
	 * @return - name string value.
	 */
	public String getName();
	
	/**
	 * Method to check if the remote bluetooth device supports Legecy
	 * Pairing or not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isLegacyPairingSupported();	

	/**
	 * Method to check if the remote bluetooth device is paired or not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isPaired();
}
//[FEATURE_BLUETOOTH_END]//

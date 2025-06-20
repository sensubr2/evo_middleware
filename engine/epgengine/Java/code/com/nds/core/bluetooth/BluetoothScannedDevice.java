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
 *  File Name           :  BluetoothScannedDevice.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Scanned Remote Device Interface for Bluetooth feature
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothScannedDevice</code> provide interface to get capabilities of
 * bluetooth device scanned by STB.
 * </p>
 *
 */

public interface BluetoothScannedDevice extends BluetoothRemoteDevice{
	/**
	 * Method to check if the scanned bluetooth device is a broadcaster or not.
	 * 
	 * @return - boolean value.
	 */
	public boolean isBroadcaster();

	/**
	 * Method to get number of services provided by the scanned bluetooth Device
	 * .
	 * 
	 * @return - integer value.
	 */
	public int getNumServices();

	/**
	 * Method to get last known RSSI value of the scanned bluetooth Device .
	 * 
	 * @return - integer value.
	 */
	public int getRssi();
}
//[FEATURE_BLUETOOTH_END]//
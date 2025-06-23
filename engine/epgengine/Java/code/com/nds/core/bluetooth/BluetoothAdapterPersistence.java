/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  Bluetooth extension to STB                           *
 *  Task/Module Name    :  Proj.com.nds.core.bluetooth							*
 *  File Name           :  BluetoothAdapterPersistence.java 			   		*
 *  Author              :  Ritesh Ghosh                                  		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Adapter Persistence Settings Interface for 			*
 *  						Bluetooth feature									*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <code> AdapterPersistence </code> Interface to persist properties of
 * Bluetooth Device Adapter in persistent storage.
 * <p>
 * This interface provides methods to get persistent storage settings of the STB
 * BT Adapter. <br>
 * </p>
 */

public interface BluetoothAdapterPersistence {

	/**
	 * Gets the friendly name of BT Adaptor device from persistent storage.
	 *
	 * @return friendly name string representing the BT Adaptor device.
	 *
	 */
	public String getFriendlyName();

	/**
	 * Set the friendly name property of BT Adaptor device to persistent
	 * storage. <br>
	 *
	 * @param name
	 *            device friendly name String
	 *
	 * @throws NullPointerException
	 *             if null friendly name is passed.
	 */
	public void setFriendlyName(String name);

	/**
	 * Gets the device address of BT Adaptor device from persistent storage.
	 *
	 * @return address string representing the BT Adaptor device.
	 *
	 */
	public String getDeviceAddress();

	/**
	 * Sets the device address of BT Adaptor device from persistent storage.
	 *
	 */
	public void setDeviceAddress(String address);
}
//[FEATURE_BLUETOOTH_END]//
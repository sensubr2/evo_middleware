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
 *  File Name           :  BluetoothPairingStatusEvent.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <code>BluetoothPairingStatusEvent</code> provide information of bluetooth
 * pairing status event.
 * 
 */

public interface BluetoothPairingStatusEvent {
	/**
	 * This Method is used to get the adapterId
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getAdapterId();

	/**
	 * This Method is used to get the requestHandle
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getRequestHandle();

	/**
	 * This Method is used to get the pairingStatus
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getPairingStatus();
}
//[FEATURE_BLUETOOTH_END]//
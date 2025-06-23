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
 *  File Name           :  BluetoothPairingConfirmationRequestEvent.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <code>BluetoothPairingConfirmationRequestEvent</code> provide information of
 * bluetooth pairing confirmation request event. T
 */

public interface BluetoothPairingConfirmationRequestEvent {
	/**
	 * This Method is used to get the remoteAddress
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public String getRemoteAddress();

	/**
	 * This Method is used to get the adapterId
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getAdapterId();

	/**
	 * This Method is used to get the requestHandle
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getRequestHandle();

	/**
	 * This Method is used to get the pairingStatus
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getPairingRequest();

	/**
	 * This Method is used to get the passkey
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getPasskey();

	/**
	 * This Method is used to get the pincode
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public String getPincode();
}
//[FEATURE_BLUETOOTH_END]//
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
 *  File Name           :  BluetoothPairingStatusEventImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <code>BluetoothPairingStatusEventImpl</code> provide information of bluetooth
 * pairing status event.
 * 
 */

public class BluetoothPairingStatusEventImpl implements
		BluetoothPairingStatusEvent {
	private int adapterId;
	private int requestHandle;
	private int pairingStatus;

	BluetoothPairingStatusEventImpl(final int adapterId,
			final int requestHandle, final int pairingStatus) {
		this.adapterId = adapterId;
		this.requestHandle = requestHandle;
		this.pairingStatus = pairingStatus;
	}

	/**
	 * This Method is used to get the adapterId
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getAdapterId() {
		return this.adapterId;
	}

	/**
	 * This Method is used to get the requestHandle
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getRequestHandle() {
		return this.requestHandle;
	}

	/**
	 * This Method is used to get the pairingStatus
	 * 
	 * @see BluetoothPairingStatusListener
	 */
	public int getPairingStatus() {
		return this.pairingStatus;
	}
}
//[FEATURE_BLUETOOTH_END]//
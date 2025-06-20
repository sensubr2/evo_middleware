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
 *  File Name           :  BluetoothPairingConfirmationRequestEventImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <code>BluetoothPairingConfirmationRequestEventImpl</code> provide information
 * of bluetooth pairing status event.
 * 
 */

public class BluetoothPairingConfirmationRequestEventImpl implements
		BluetoothPairingConfirmationRequestEvent {
	private String remoteAddress;
	private String pincode;
	private int adapterId;
	private int requestHandle;
	private int pairingRequest;
	private int passkey;

	BluetoothPairingConfirmationRequestEventImpl(final int adapterId,
			final int requestHandle, final String remoteAddress,
			final int pairingRequest, final int passkey, final String pincode) {
		this.remoteAddress = remoteAddress;
		this.pincode = pincode;
		this.adapterId = adapterId;
		this.requestHandle = requestHandle;
		this.pairingRequest = pairingRequest;
		this.passkey = passkey;
	}

	/**
	 * This Method is used to get the remoteAddress
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public String getRemoteAddress() {
		return this.remoteAddress;
	}

	/**
	 * This Method is used to get the adapterId
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getAdapterId() {
		return this.adapterId;
	}

	/**
	 * This Method is used to get the requestHandle
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getRequestHandle() {
		return this.requestHandle;
	}

	/**
	 * This Method is used to get the pairingStatus
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getPairingRequest() {
		return this.pairingRequest;
	}

	/**
	 * This Method is used to get the passkey
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public int getPasskey() {
		return this.passkey;
	}

	/**
	 * This Method is used to get the pincode
	 * 
	 * @see BluetoothPairingConfirmationRequestListener
	 */
	public String getPincode() {
		return this.pincode;
	}
}
//[FEATURE_BLUETOOTH_END]//
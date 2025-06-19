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
 *  File Name           :  BluetoothPairingConfirmationRequestListener.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Bluetooth device Pairing confirmation request
 *                         event information
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothPairingConfirmationRequestListener</code> listener interface
 * for Bluetooth painrg status.
 * </p>
 * <code>BluetoothPairingConfirmationRequestListener</code> needs to be
 * implemented by application to capture bluetooth pairing status event.<br>
 * Application should register for Bluetooth pairing status related listener
 * event by calling
 * {@link BluetoothManager#addBluetoothPairingConfirmationRequestListener}.<br>
 * BluetoothPairingConfirmationRequestListener callback provides below mentioned
 * Bluetooth status to application. <li>Provides details of remote device used for pairing
 * Type of pairing mechanism like passkey, pincode, reqest handle for pairing session etc
 * or its initiated. Also @see
 * {@link BluetoothManager#removeBluetoothPairingConfirmationRequestListener(BluetoothPairingConfirmationRequestListener)}
 * for removal of listener once application does not need this notification
 * anymore.
 */
public interface BluetoothPairingConfirmationRequestListener {

	/*
	 * Pairing request for passkey entry.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_PASSKEY = 0;
	/*
	 * Pairing request for passkey confirmation on screen.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_PASSKEY_CONFIRMATION = 1;
	/*
	 * Pairing request for pincode entry.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_PINCODE = 2;
	/*
	 * Pairing request for displaying the passkey to user.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_DISPLAY_PASSKEY = 3;
	/*
	 * Pairing request for displaying the pincode to user.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_DISPLAY_PINCODE = 4;
	/*
	 * Pairing request for cancellation of pairing request.
	 */
	public static final int BLUETOOTH_PAIRING_REQUEST_CANCELATION = 5;

	/*
	 * Pairing response OK in case of dispay/confirmation.
	 */
	public static final int BLUETOOTH_PAIRING_RESPONSE_OK = 100;

	/*
	 * Pairing response NOT_OK in case of dispay/confirmation.
	 */
	public static final int BLUETOOTH_PAIRING_RESPONSE_NOT_OK = 101;

	/*
	 * Pairing response timeout in case of dispay/confirmation.
	 */
	public static final int BLUETOOTH_PAIRING_RESPONSE_TIMED_OUT = 102;

	/*
	 * Pairing response timeout in case of dispay/confirmation.
	 */
	public static final int BLUETOOTH_PAIRING_RESPONSE_REQUEST_NOT_PROCESSED = 103;

	public void notifyPairingConfirmationRequest(
			BluetoothPairingConfirmationRequestEvent event);

}
//[FEATURE_BLUETOOTH_END]//

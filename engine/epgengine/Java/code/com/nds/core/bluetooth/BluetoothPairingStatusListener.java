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
 *  File Name           :  BluetoothPairingStatusListener.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Contains Wifi device status event information
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

/**
 * <p>
 * <code>BluetoothPairingStatusListener</code> listener interface for Bluetooth
 * painrg status.
 * </p>
 * <code>BluetoothPairingStatusListener</code> needs to be implemented by
 * application to capture bluetooth pairing status event.<br>
 * Application should register for Bluetooth pairing status related listener
 * event by calling {@link BluetoothManager#addBluetoothPairingStatusListener}.<br>
 * BluetoothPairingStatusListener callback provides below mentioned Bluetooth
 * status to application. <li>Provides pairing status success, failure or its
 * initiated. Also @see
 * {@link BluetoothManager#removeBluetoothPairingStatusListener(BluetoothPairingStatusListener)}
 * for removal of listener once application does not need this notification
 * anymore.
 */
public interface BluetoothPairingStatusListener {

	/*
	 * Pairing started.
	 */
	public static final int BLUETOOTH_PAIRING_STATUS_INIT = 0;
	/*
	 * Pairing succeded.
	 */
	public static final int BLUETOOTH_PAIRING_STATUS_SUCCESS = 1;
	/*
	 * Pairing failed.
	 */
	public static final int BLUETOOTH_PAIRING_STATUS_FAILED = 2;

	public void notifyPairingStatus(BluetoothPairingStatusEvent event);

}
//[FEATURE_BLUETOOTH_END]//

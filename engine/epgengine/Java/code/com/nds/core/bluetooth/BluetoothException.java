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
 *  File Name           :  BluetoothException.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Bluetooth Exception class
 *
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>BluetoothException</code> provide exceptions which are being handled
 * for bluetooth feature.
 * </p>
 */
public class BluetoothException extends Exception {
	/**
	 * Exception raised when scan request fails.
	 */
	public static final int SCAN_REQUEST_FAILED = 1;

	/**
	 * Exception raised when scan abort fails.
	 */
	public static final int SCAN_ABORT_FAILED = 2;

	/**
	 * Exception raised when pair request fails.
	 */
	public static final int PAIR_REQUEST_FAILED = 3;

	/**
	 * Exception raised when unpair request fails.
	 */
	public static final int UNPAIR_REQUEST_FAILED = 4;

	/**
	 * Exception raised when scanned devices list fetching fails.
	 */
	public static final int SCANNED_DEVICES_FETCH_FAILED = 5;

	/**
	 * Exception raised when paired devices list fetching fails.
	 */
	public static final int PAIRED_DEVICES_FETCH_FAILED = 6;

	/**
	 * Exception raised when adapter's discoverable timeout setting fails.
	 */
	public static final int DISCOVERABLE_TIMEOUT_SET_FAILED = 7;

	/**
	 * Exception raised when adapter's pairable timeout setting fails.
	 */
	public static final int PAIRABLE_TIMEOUT_SET_FAILED = 8;

	/**
	 * Exception raised when Adapter Start fails.
	 */
	public static final int ADAPTER_START_REQUEST_FAILED = 9;

	/**
	 * Exception raised when Adapter Stop fails.
	 */
	public static final int ADAPTER_STOP_REQUEST_FAILED = 10;

	/**
	 * Exception raised when Adapter State get fails.
	 */
	public static final int ADAPTER_STATE_GET_FAILED = 11;

	/**
	 * Exception raised when Adapter State set fails.
	 */
	public static final int ADAPTER_STATE_SET_FAILED = 12;

	/**
	 * Exception raised when Adapter Info get fails.
	 */
	public static final int ADAPTER_INFO_GET_FAILED = 13;

	/**
	 * Exception raised when Adapter Info failed fails.
	 */
	public static final int SCAN_STOP_FAILED = 14;

	/**
	 * Exception raised when Remote Device Removal fails.
	 */
	public static final int REMOTE_DEVICE_REMOVAL_FAILED = 15;

	/**
	 * Exception raised when Remote Device Pin Set fails.
	 */
	public static final int REMOTE_DEVICE_PIN_SET_FAILED = 16;

	/**
	 * Exception raised when Remote Device set passkey fails.
	 */
	public static final int REMOTE_DEVICE_SET_PASSKEY_FAILED = 17;

	/**
	 * Exception raised when Remote Device set pincode fails.
	 */
	public static final int REMOTE_DEVICE_SET_PINCODE_FAILED = 18;

	/**
	 * Exception raised when Remote Device set response fails.
	 */
	public static final int REMOTE_DEVICE_SET_RESPONSE_FAILED = 19;

	/**
	 * Exception raised when getting Remote Device info fails.
	 */
	public static final int REMOTE_DEVICE_GET_REMOTE_DEVICE_INFO_FAILED = 20;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public BluetoothException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a Bluetooth Exception with the given ID.
	 * 
	 * @param exceptionID
	 *            exception id
	 * 
	 */
	public BluetoothException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a Bluetooth Exception with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	public BluetoothException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID.
	 * 
	 * @return Exception Id
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message Reason for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case SCAN_REQUEST_FAILED:
				message = "SCAN_REQUEST_FAILED";
				break;
			case SCAN_ABORT_FAILED:
				message = "SCAN_ABORT_FAILED";
				break;
			case PAIR_REQUEST_FAILED:
				message = "PAIR_REQUEST_FAILED";
				break;
			case UNPAIR_REQUEST_FAILED:
				message = "UNPAIR_REQUEST_FAILED";
				break;
			case SCANNED_DEVICES_FETCH_FAILED:
				message = "SCANNED_DEVICES_FETCH_FAILED";
				break;
			case PAIRED_DEVICES_FETCH_FAILED:
				message = "PAIRED_DEVICES_FETCH_FAILED";
				break;
			case DISCOVERABLE_TIMEOUT_SET_FAILED:
				message = "DISCOVERABLE_TIMEOUT_SET_FAILED";
				break;
			case PAIRABLE_TIMEOUT_SET_FAILED:
				message = "PAIRABLE_TIMEOUT_SET_FAILED";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}
//[FEATURE_BLUETOOTH_END]//

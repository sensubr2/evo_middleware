package com.nds.core.rf4ce;

import com.nds.buildconfig.BuildConfig;

public class RF4CEDeviceException extends Exception {

	/**
	 * Exception ID - Operation not supported by the Device.
	 */
	public static final int DEVICE_SCAN_FAILED = 1;
	public static final int DEVICE_BATTERY_INFO_UNAVAILABLE = 2;
	public static final int DEVICE_SET_PAIRING_STATUS_FAILED = 3;
	public static final int DEVICE_GET_PAIRED_LIST_FAILED = 4;
	public static final int DEVICE_UNPAIR_FAILED = 5;
	public static final int GET_INFO_FAILED = 6;
	public static final int OPERATION_FAILED = 7;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public RF4CEDeviceException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a RFException with the given ID
	 * 
	 * @param exceptionID
	 *            exception id
	 * 
	 */
	public RF4CEDeviceException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a RFException with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	public RF4CEDeviceException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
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
			case DEVICE_SCAN_FAILED:
				message = "RF Device Scan failed";
				break;
			case DEVICE_BATTERY_INFO_UNAVAILABLE:
				message = "RF Device battery info unavailable";
				break;
			case DEVICE_SET_PAIRING_STATUS_FAILED:
				message = "RF Device set pairing status failed";
				break;
			default:
				message = "Unrecognised exception";
				break;
			}
		}
		return message;
	}
}

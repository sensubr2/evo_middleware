/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.pluggable.device                        *
 *  File Name           :  DeviceValidationReport.java                          *
 *  Author              :  Kunal Kishor                                         *
 *  Description         :  Device validation report.                            *
 *                      :                                                       *
 *******************************************************************************/
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>DeviceValidationReport</code> provide methods to get the device
 * validation status and respective error codes along with device object.
 * Application can get the below error code only through synchronous query
 * {@link com.nds.core.pluggable.device.DeviceManager#getValidationReport(Device device)}
 * .
 * </p>
 */
public interface DeviceValidationReport {

	/**
	 * Device validation status when validation has not started <br>
	 * 
	 * This state is only possible if device is detached or XTV has not notified
	 * about the device state (foreign format / active state).
	 * 
	 */
	public static final byte VALIDATION_NOT_STARTED = 0;

	/**
	 * Device validation status when validation is initiated.
	 */
	public static final byte VALIDATION_STARTED = 1;

	/**
	 * Device validation status when validation has failed.
	 */
	public static final byte VALIDATION_FAILED = 2;

	/**
	 * Device validation status when validation has passed.
	 */
	public static final byte VALIDATION_PASSED = 3;

	/**
	 * Device validation status when basic validation has passed but white list
	 * validation has failed <br>
	 * On getting validation status as FURTHER_VALIDATION_REQUIRED, Application
	 * needs to tune to linkage service to get the latest white list from air
	 * through DSMCC.
	 */
	public static final byte FURTHER_VALIDATION_REQUIRED = 4;

	/**
	 * Method to get device from which
	 * <code>DeviceValidationReport</coded> is being notified.
	 * 
	 * @see com.nds.core.pluggable.device.Device
	 * @return {@link Device}
	 */
	public Device getDevice();

	/**
	 * Method to get validation status for the device <br>
	 * Application can invoke this method to know the validation status of the
	 * device.
	 * 
	 * @return status of the validation.<br>
	 *         Possible status are: {@link #VALIDATION_NOT_STARTED} or
	 *         {@link #VALIDATION_STARTED} or {@link #VALIDATION_FAILED} or
	 *         {@link #VALIDATION_PASSED} or
	 *         {@link #FURTHER_VALIDATION_REQUIRED} .
	 */

	public byte getStatus();

	/**
	 * Method to get device validation error codes <br>
	 * Application can invoke this method to know the device validation error
	 * code <br>
	 * 
	 * @return {@link com.nds.core.pluggable.device.DeviceValidationErrorCode}. <br>
	 *         If device validation report is for storage device than it will
	 *         return {@link StorageDeviceValidationErrorCode} else null object
	 *         is returned.
	 */
	public DeviceValidationErrorCode getErrorCode();

}

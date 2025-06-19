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
 *  File Name           :  StorageDeviceValidationErrorCode.java                *
 *  Author              :  Kunal Kishor                                         *
 *                                                                              *
 *  Description         :  Storage device validation error codes.               *
 *******************************************************************************/
package com.nds.core.pluggable.device;

/**
 * <code>StorageDeviceValidationErrorCode</code> provides method and error codes
 * for storage device validation. <br>
 * Below is the order of the error codes. <br>
 * 1. {@link #NOT_IN_XTVFS_FORMAT} <br>
 * 2. {@link #XTV_BIT_IS_NOT_SET} <br>
 * 3. {@link #INVALID_SIZE} <br>
 * 4. {@link #INVALID_BUS_SPEED} <br>
 *
 * @see DeviceValidationListener <br>
 * @see DeviceValidationReport#getErrorCode() <br>
 */
public interface StorageDeviceValidationErrorCode extends
		DeviceValidationErrorCode {

	/**
	 * Error code which indicates device is in foreign format (i.e.: Not in XTV
	 * file system format).
	 */
	public static int NOT_IN_XTVFS_FORMAT = 1;

	/**
	 * Error code which indicates XTV subscription is not there in smart card
	 * (i.e. Personal bit not set.)
	 */
	public static int XTV_BIT_IS_NOT_SET = 2;

	/**
	 * Error code which indicates device size is not valid (i.e. Disk size does
	 * not pass the client configured disk size)
	 */
	public static int INVALID_SIZE = 3;

	/**
	 * Error code which indicate device bus speed is not valid (i.e. Bus speed
	 * does not pass the client configured bus speed)
	 */
	public static int INVALID_BUS_SPEED = 4;

	/**
	 * Error code which indicates disk expansion entitlement (personal) bit is
	 * not set in smart card.
	 */
	public static int DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET = 5;

	/**
	 * Error code for whitelist check failure or whitelist update failure.
	 * If the project supports white list update via dsmcc then this error code
	 * will be set after the whitelist update failure, else on whitelist check
	 * itself.
	 */
	public static int WHITELIST_FAILED = 6;

	/**
	 * Error code for greenList check failure. GreenList is performed only if 
	 * whitelist has failed.GreenList is used to check the throughput of 
	 * the plugged in device.
	 */
	public static int GREENLIST_FAILED = 7;

	/**
	 * Method to get storage device validation error codes <br>
	 * Application can invoke this method to know the storage device validation
	 * error code. Array size depends on the number of errorcode set. <br>
	 *
	 * @return error codes of the storage device. <br>
	 *         Possible error codes are {@link #NOT_IN_XTVFS_FORMAT} or
	 *         {@link #XTV_BIT_IS_NOT_SET} or {@link #INVALID_SIZE} or
	 *         {@link #INVALID_BUS_SPEED} <br>
	 */
	public int[] getErrorCode();

}

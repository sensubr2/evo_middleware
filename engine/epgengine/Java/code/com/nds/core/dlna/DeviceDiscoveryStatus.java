/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  
 *  File Name           :  DeviceDiscoveryStatus.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * The <code>DeviceDiscoveryStatus</code> holds the device discovery status.
 * This will be notifed to Application through DeviceDiscoveryStatusListener
 * whenever Navigator notifies to Engine.
 * </p>
 */

public class DeviceDiscoveryStatus {

	/**
	 * Indicates that the device discovery operation failed.
	 */
	public static final int DEVICE_DISCOVERY_STATUS_DISCOVERY_FAILED = 1;

	/**
	 * Indicates that the device discovery operation is completed.
	 */
	public static final int DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED = 2;

	/**
	 * Details of the Error occurred in Browse operation performed.
	 */
	private DLNAErrorCode errorCode = null;

	/**
	 * Device discovery status.
	 */
	private int discoveryStatus = 0;

	protected DeviceDiscoveryStatus() {
		// For restricting creation of object outside this package.
	}

	/**
	 * Default constructor.
	 * 
	 * @param discoveryStatus
	 *            Device discovery operation status. Status shall be
	 *            {@link DeviceDiscoveryStatus#DEVICE_DISCOVERY_STATUS_DISCOVERY_FAILED},
	 *            {@link DeviceDiscoveryStatus#DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED},
	 *            {@link DeviceDiscoveryStatus#DEVICE_DISCOVERY_STATUS_DISCOVERY_STOP_SUCCESS}
	 * 
	 * @param errorId
	 * @param operationCode
	 */
	protected DeviceDiscoveryStatus(int discoveryStatus, int errorId,
			int operationCode) {
		this.discoveryStatus = discoveryStatus;
		if (discoveryStatus == DEVICE_DISCOVERY_STATUS_DISCOVERY_FAILED) {
			this.errorCode = new DLNAErrorCode(errorId, operationCode);
		}
	}

	/**
	 * Method that gives the Discovery status.
	 * 
	 * @return int Device discovery status.
	 */
	public int getDiscoveryStatus() {
		return discoveryStatus;
	}

	/**
	 * Method to get the details of the Error occurred in system while
	 * performing a Browse operation. Will be NULL if the device discovery was
	 * success.
	 * 
	 * @return DLNAErrorCode Error code object.
	 */
	public DLNAErrorCode getErrorCode() {
		return this.errorCode;
	}

}
//[FEATURE_MEDIA_EXTENDER_END]//
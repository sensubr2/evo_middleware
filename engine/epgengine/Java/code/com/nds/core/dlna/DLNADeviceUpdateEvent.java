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
 *  File Name           :  DLNADeviceUpdateEvent.java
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
 * DLNADeviceUpdateEvent class gives the device discovery update information. An
 * object of this class would be given to Application through
 * <code>DLNADeviceUpdateListener</code> whenever there is device discovery
 * update.
 * </p>
 */

public class DLNADeviceUpdateEvent {

	/**
	 * Indicates that a compatible DLNA Device is added in the existing device
	 * list.
	 */
	public static final int COMPATIBLE_DEVICE_ADDED = 0;

	/**
	 * Indicates that some device is removed from the existing device list.
	 */
	public static final int DEVICE_REMOVED = 1;

	/**
	 * Indicates that some existing device's status is updated.
	 */
	public static final int DEVICE_UPDATED = 2;

	/**
	 * Device which is newly added in home network or removed from it.
	 */
	private DLNADevice device;

	/**
	 * Device Update Event ID.
	 */
	private int updateEventId;

	protected DLNADeviceUpdateEvent() {
		// For restricting creation of object outside this package.
	}

	/**
	 * Constructor.
	 * 
	 * @param updateEventId
	 * @param device
	 */
	protected DLNADeviceUpdateEvent(int updateEventId, DLNADevice device) {
		this.updateEventId = updateEventId;
		this.device = device;
	}

	/**
	 * Method to get Device Update Event ID.
	 * 
	 * @return int Device Update Event ID. Possible values are
	 *         {@link DLNADeviceUpdateEvent#COMPATIBLE_DEVICE_ADDED},
	 *         {@link DLNADeviceUpdateEvent#DEVICE_REMOVED},
	 *         {@link DLNADeviceUpdateEvent#DEVICE_UPDATED}
	 */
	public int getId() {
		return this.updateEventId;
	}

	/**
	 * Method to get the Updated DLNA device.
	 * 
	 * @return DLNADevice Updated DLNA device {@link DLNADevice}.
	 */
	public DLNADevice getDevice() {
		return this.device;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//
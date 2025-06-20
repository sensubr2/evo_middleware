/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  DeviceStatusInfoImpl.java
 *  Author              :  Ramanan M
 *  Originated          :
 *  Description         :  The DeviceStatusInfo class implementation is here
 *
 *
 ******************************************************************************/

package com.nds.core.epg.system;

import com.nds.core.DeviceErrorReason;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.DeviceConstants;
import com.nds.epg.system.DeviceStatusInfo;

/**
 * <code>DeviceStatusInfoImpl</code> is the implementation of the abstract class
 * <code>DeviceStatusInfo</code>
 * 
 */
public final class DeviceStatusInfoImpl implements DeviceStatusInfo {

	/**
	 * Device Type HDD/Tuner/STB
	 */
	private int deviceType;

	/**
	 * Device ID All/Particular device
	 */
	private int deviceID;

	/**
	 * Status Mode Power/Thermal state
	 */
	private int statusMode;

	/**
	 * Current status ON/OFF etc.
	 */
	private int currentStatus;

	/**
	 * Constructs an <code>DeviceStatusInfoImpl</code> object with default
	 * values
	 */
	public DeviceStatusInfoImpl() {
		/* Initialise attributes to default values */
		this.deviceType = DeviceConstants.DEVICEINFO_DEVICE_UNDEF;
		this.deviceID = DeviceConstants.DEVICEINFO_TYPE_UNDEF;
		this.statusMode = DeviceConstants.DEVICEINFO_STATUS_UNDEF;
		this.currentStatus = JNI.ERROR;
	}

	/**
	 * Constructs an <code>DeviceStatusInfoImpl</code> object with specified
	 * values
	 */
	public DeviceStatusInfoImpl(final int userDeviceType,
			final int userDeviceID, final int userStatusMode,
			final int userCurrentStatus) {
		/* Initialise attributes to defined values */
		this.deviceType = userDeviceType;
		this.deviceID = userDeviceID;
		this.statusMode = userStatusMode;
		this.currentStatus = userCurrentStatus;
	}

	/**
	 * Get the device ID of the selected device
	 * 
	 * @return device id
	 */
	public int getDeviceID() {
		return deviceID;
	}

	/**
	 * Get the device type of the selected device
	 * 
	 * @return device type
	 */
	public int getDeviceType() {
		return deviceType;
	}

	/**
	 * Get the status mode of the selected device
	 * 
	 * @return status mode
	 */
	public int getDeviceStatusMode() {
		return statusMode;
	}

	/**
	 * Get the curret status of the selected device
	 * 
	 * @return current status
	 */
	public int getDeviceCurrentStatus() {
		return currentStatus;
	}

	/**
	 * Get the temperature of the selected device in degrees kelvin
	 * 
	 * @return temperature
	 */
	public int getDeviceTemperature() {
		int retValue;

		retValue = natGetDeviceTemperature(deviceType, deviceID);

		return retValue;
	}

	public int getDeviceFailureReason() throws ControlException {
		int retVal = DeviceErrorReason.UNKNOWN;

		if (DeviceConstants.DEVICEINFO_TYPE_HDD == deviceType) {
			if (DeviceConstants.DEVICEINFO_DISK_STATE_FAILED == currentStatus) {
				retVal = natGetDiskFailureReason();
				if (JNI.ERROR == retVal) {
					throw new ControlException(
							ControlException.GET_OPERATION_FAILED);
				}
			} else {
				retVal = DeviceErrorReason.NONE;
			}
		} else {
			throw new ControlException(ControlException.OPERATION_UNSUPPORTED);
		}
		return retVal;
	}

	/**
	 * get the current device status
	 * 
	 * @param deviceType
	 * @param deviceID
	 */
	private static native int natGetDeviceTemperature(int deviceType,
			int deviceID);

	private static native int natGetDiskFailureReason();
}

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
 *  File Name           :  DeviceStatusInfo.java
 *  Author              :  Ramanan M
 *  Originated          :
 *  Description         :  Contains the information about the device, from which
 *						   EPG can retrieve the status values of the selected device
 *
 *
 ******************************************************************************/

package com.nds.epg.system;

/**
 * The interface <code>DeviceStatusInfo</code> Contains the information about the device,
 * from which application can retrieve the status values of the selected device.
 * Application to know the reason for device failure should first get an instance
 * of this object by calling SystemManager.getDeviceStatus by passing appropriate params.
 * Calling getDeviceFailureReason on the returned object will return the failure reason.
 *
 */

public interface DeviceStatusInfo {

	/**
	 * This method is used to get the device ID of the selected device
	 * @return device id
	 */
	public int getDeviceID();

	/**
	 * This method is used to get the device type of the selected device
	 * @return device type
	 * {@link com.nds.epg.system.DeviceConstants}
	 */
	public int getDeviceType();

	/**
	 * This method is used to get the status mode of the selected device
	 * @return status mode
	 * {@link com.nds.epg.system.DeviceConstants}
	 */
	public int getDeviceStatusMode();

	/**
	 * This method is used to get the current status of the selected device. Selected device can be any type
	 * of devices mentioned in DeviceConstants. e.g. DeviceConstants.DEVICEINFO_TYPE_STB
	 * @return The current status of the device as defined in DeviceConstants.
	 * {@link com.nds.epg.system.DeviceConstants}
	 * E.g. DeviceConstants.DEVICEINFO_STATUS_FAILED is returned if device has failed
	 */
	public int getDeviceCurrentStatus();

	/**
	 * This method is used to get the temperature of the selected device in degrees Kelvin. Selected device can be any type
	 * of devices mentioned in DeviceConstants. e.g. DeviceConstants.DEVICEINFO_TYPE_STB
	 * @return Temperature of the specified device in Kelvin
	 * {@link com.nds.epg.system.DeviceConstants}
	 */
	public int getDeviceTemperature();

	/**
	 * This method is used to get the reason for device failure. If there is no device failure then
	 * DeviceErrorReason.NONE is returned. For any unknown device failure
	 * DeviceErrorReason.UNKNOWN is returned. Currently this API is valid only
	 * for PVR box and device type disk and hence will throw exception for other devices
	 *
	 * @return The failure reason for the device as an integer. The return type constants
	 * are mentioned in DeviceErrorReason interface. E.g. DeviceErrorReason.DISK_FAIL_HARDWARE
	 * is returned when device was used as a PVR device and a hardware error occurs
	 * {@link com.nds.epg.system.DeviceErrorReason}
	 * @throws ControlException
	 * 			if the operation fails - ControlException.GET_OPERATION_FAILED
	 * 			if the device is not disk - ControlException.OPERATION_UNSUPPORTED
	 * {@link com.nds.epg.system.ControlException}
	 */
	public int getDeviceFailureReason () throws ControlException;
}


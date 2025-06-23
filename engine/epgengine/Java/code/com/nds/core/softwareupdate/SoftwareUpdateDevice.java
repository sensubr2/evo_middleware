/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateEnabler.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This interface enables a Device's capability to update its software
 */
public abstract class SoftwareUpdateDevice {

	/**
	 * Software update for a device type INVALID
	 */
	public static final int DEVICE_TYPE_INVALID = 0;

	/**
	 * Software update for a device type RF4CE
	 */
	public static final int DEVICE_TYPE_RF4CE = 1;

	/**
	 * Singleton constructor
	 */
	protected SoftwareUpdateDevice(){
	}

	/**
	 * Method returns Singleton SoftwareUpdateDevice handle to application.
	 * Application can perform the software download operation using this device instance.
	 *
	 * @return an Instance of the SoftwareUpdateDevice.
	 */

	public static SoftwareUpdateDevice getInstance() {
		return new SoftwareUpdateDeviceImpl();
	}

	/**
	 * Gives the type of the Device. e.g.,
	 * {@link SoftwareUpdateDevice#DEVICE_TYPE_RF4CE}
	 *
	 * @return Device type
	 */
	public abstract int getDeviceType();

	/**
	 * Method to set the device type
	 * @param deviceType
	 *              Specifies the device type on which device software update will be performed.
	 *              {@link SoftwareUpdateDevice#DEVICE_TYPE_RF4CE}
	 *
	 * @throws SoftwareUpdateException
	 *             on invalid device_type
	 */
	public abstract void setDeviceType(int deviceType) throws SoftwareUpdateException;

	/**
	 * Method to set the MAC address for the software update device.
	 *
	 * @param address
	 *            Specifies the device address on which device software update will be performed.
	 */
	public abstract void setMacAddress(byte[] address);

}

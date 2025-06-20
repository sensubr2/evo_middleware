/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                      	*
 *  File Name           :  DeviceImpl.java	     	        				    *
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device implementation class.							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

import com.nds.core.DeviceErrorReason;
/**
 * <p>
 * <code>DeviceImpl</code> is an implementation of Device interface.
 * </p>
 */

public class DeviceImpl implements Device {
	public static final int ILLEGAL_HANDLE = -1;

	protected String name;

	protected int busType;

	protected int deviceType;

	protected int deviceHandle;

	protected int lastError;

	protected int lastErrorReason;

	/*
	 * DeviceImpl Constructor
	 */
	public DeviceImpl() {
		this.busType = BusType.UNKNOWN;
		this.deviceType = DeviceType.UNKNOWN;
		this.deviceHandle = DeviceImpl.ILLEGAL_HANDLE;
		this.lastError = DeviceLastError.NONE;
		this.lastErrorReason = DeviceErrorReason.NONE;
	}

	public int getType() {
		return this.deviceType;
	}

	/**
	 * <p>
	 * Method to get the device handle of notified device. WARNING: This device
	 * handle might be NULL and that is not error value because, some devices
	 * might not have device handle at all. The illegal device handle value is
	 * -1.
	 * </p>
	 */
	public int getHandle() {
		return this.deviceHandle;
	}

	public BusInformation getBusInformation() {

		BusInformation busInfo = null;

		if (this.busType == BusType.USB) {
			final USBBusInformation usbBusInfo = new USBBusInformationImpl(
					deviceHandle);
			busInfo = (BusInformation) usbBusInfo;
		} else if (this.busType == BusType.ESATA) {
			final ESATABusInformation esataBusInfo = new ESATABusInformationImpl(
					deviceHandle);
			busInfo = (BusInformation) esataBusInfo;
		} else if (this.busType == BusType.RGMII) {
			final RGMIIBusInformation rgmiiBusInfo = new RGMIIBusInformationImpl(
					deviceHandle);
			busInfo = (BusInformation) rgmiiBusInfo;
		}
		return busInfo;
	}

	public int getLastError() {
		return this.lastError;
	}

	public int getLastErrorReason() {
		return this.lastErrorReason;
	}

	public String getName() {
		return this.name;
	}

	/* The class which extends device impl has to implement this method */
	public int getStatus() throws DeviceException {
		return DeviceStatus.DEVICE_UNDEFINE;
	}
}
//[FEATURE_PLUGGABLE_DEVICE_END]//

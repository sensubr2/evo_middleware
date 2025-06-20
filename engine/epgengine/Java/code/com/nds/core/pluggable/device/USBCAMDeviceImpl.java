/* ****************************************************************************
 * Copyright 2023 Synamedia, All rights reserved
 *
 * P R O P R I E T A R Y &amp; C O N F I D E N T I A L
 * 
 * The copyright of this code and related documentation together with any other
 * associated intellectual property rights are vested in Synamedia and may not
 * be used except in accordance with the terms of the licence that you have
 * entered into with Synamedia. Use of this material without an express
 * licence from Synamedia shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 ******************************************************************************
 *
 *  Project Name        :  USBCAM extension to STB 
 *  Task/Module Name    :  Proj.com.nds.core.pluggable.device
 *  File Name           :  USBCAMDeviceImpl.java
 *  Author              :  Suvendu Mohanty
 *  Originated          :
 *  Description         :  Device Interface for USB_CAM feature
 *
 ******************************************************************************/

//[FEATURE_USB_CAM_START]//
package com.nds.core.pluggable.device;

/**
 * <code>USBCAMDeviceImpl</code> provide implementation for
 * <code>USBCAMDevice</code> interface .
 * 
 */
public class USBCAMDeviceImpl extends DeviceImpl implements USBCAMDevice {
	private String name;

	/*
	 * Protected default constructor
	 */
	public USBCAMDeviceImpl() {		
		this.deviceType = DeviceType.USB_CAM;
		this.name = "USB_CAM_DEVICE";
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.pluggable.device.USBCAMDevice#getName()
	 */
	public String getName(){
		return this.name;
	}
	
	public int getStatus() throws DeviceException {
		return natGetUsbCamStatus(this.deviceHandle);
	}
	
	private static native int natGetUsbCamStatus(int deviceHandle);
}
//[FEATURE_USB_CAM_END]//
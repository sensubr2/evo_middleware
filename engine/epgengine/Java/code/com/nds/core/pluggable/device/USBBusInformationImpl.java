/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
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
 *  File Name           :  USBBusInformationImpl.java	     	        		*
 *  Author              :  Anoop Samar                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class contains the implementation of					*
 *                      :  USBBusInformation & BusInformation.                  *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                 				*
 ****************************************************************************** */
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>USBBusInformationImpl</code> is an implementation of USBBusInformation
 * interface.
 * </p>
 */
public class USBBusInformationImpl implements USBBusInformation {

	private String vendorName;

	/*
	 * this serial no. may not be unique as it's length is limited to 256 by USB
	 * helper. If it is more than 256, USB helper truncates it
	 */
	private String serialNumber;

	/*
	 * this is used by XTV for the read/write operations on disk, if it is mass
	 * storage device
	 */
	private String deviceName;

	private String productName;

	private int busType;

	private int vendorId;

	private int productId;

	private int deviceClass;

	private int subClass;

	private int protocol;

	private int busSpeed;

	private static final byte UNKNOWN = -1;

	/*
	 * USBBusInformationImpl Constructor
	 */

	public USBBusInformationImpl() {
		busType = BusType.UNKNOWN;
		vendorId = USBBusInformationImpl.UNKNOWN;
		productId = USBBusInformationImpl.UNKNOWN;
		deviceClass = USBBusInformationImpl.UNKNOWN;
		subClass = USBBusInformationImpl.UNKNOWN;
		protocol = USBBusInformationImpl.UNKNOWN;
		busSpeed = USBBusInformationImpl.UNKNOWN;
		vendorName = new String();
		serialNumber = new String();
		deviceName = new String();
		productName = new String();
	}

	protected USBBusInformationImpl(final int deviceHandle) {
		busType = BusType.UNKNOWN;
		vendorId = USBBusInformationImpl.UNKNOWN;
		productId = USBBusInformationImpl.UNKNOWN;
		deviceClass = USBBusInformationImpl.UNKNOWN;
		subClass = USBBusInformationImpl.UNKNOWN;
		protocol = USBBusInformationImpl.UNKNOWN;
		busSpeed = USBBusInformationImpl.UNKNOWN;
		vendorName = new String();
		serialNumber = new String();
		deviceName = new String();
		productName = new String();
		natGetUSBBusInfoFromDeviceHandle(deviceHandle, this);
	}

	public int getType() {
		return busType;
	}

	public int getVendorId() {
		return vendorId;
	}

	public int getProductId() {
		return productId;
	}

	public int getDeviceClass() {
		return deviceClass;
	}

	public int getSubClass() {
		return subClass;
	}

	public int getProtocol() {
		return protocol;
	}

	public int getBusSpeed() {
		return this.busSpeed;
	}

	public String getVendorName() {
		return vendorName;
	}

	public String getDeviceName() {
		return deviceName;
	}

	public String getProductName() {
		return productName;
	}

	public String getSerialNumber() {
		return serialNumber;
	}

	/* Native method */
	private static native int natGetUSBBusInfoFromDeviceHandle(
			int deviceHandle, USBBusInformationImpl usbBusInfo);
}
//[FEATURE_PLUGGABLE_DEVICE_END]//

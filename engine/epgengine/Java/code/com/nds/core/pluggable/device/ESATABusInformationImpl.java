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
 *  File Name           :  ESATABusInformationImpl.java	     	        		*
 *  Author              :  Pradeep R                                	        *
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
 * <code>ESATABusInformationImpl</code> is an implementation of
 * ESATABusInformation interface.
 * </p>
 */
public class ESATABusInformationImpl implements ESATABusInformation {

	private String modelNumber;

	private String serialNumber;

	private String deviceName;

	private String firmwareRevision;

	private String manufacturerID;

	private int busType;

	/*
	 * ESATABusInformationImpl Constructor
	 */

	public ESATABusInformationImpl() {
		busType = BusType.UNKNOWN;
		modelNumber = new String();
		serialNumber = new String();
		deviceName = new String();
		firmwareRevision = new String();
		manufacturerID = new String();
	}

	protected ESATABusInformationImpl(final int deviceHandle) {
		busType = BusType.UNKNOWN;
		modelNumber = new String();
		serialNumber = new String();
		deviceName = new String();
		firmwareRevision = new String();
		manufacturerID = new String();
		natGetESATABusInfoFromDeviceHandle(deviceHandle, this);
	}

	public int getType() {
		return busType;
	}

	public String getModelNumber() {
		return modelNumber;
	}

	public String getManufacturerID() {
		return manufacturerID;
}

	public String getDeviceName() {
		return deviceName;
	}

	public String getSerialNumber() {
		return serialNumber;
	}

	public String getFirmwareRevisionNumber() {
		return firmwareRevision;
	}

	/* Native method */
	private static native int natGetESATABusInfoFromDeviceHandle(
			int deviceHandle, ESATABusInformationImpl esataBusInfo);
}
//[FEATURE_PLUGGABLE_DEVICE_END]//

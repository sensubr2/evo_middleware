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
 *  Author              :  Sunil Kumar R                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class contains the implementation of					*
 *                      :  RGMIIBusInformation & BusInformation.                *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  --------------------------------------------------------------------------  *
 *                                                                 				*
 ****************************************************************************** */
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>RGMIIBusInformationImpl</code> is an implementation of
 * RGMIIBusInformation interface.
 * </p>
 */
public class RGMIIBusInformationImpl implements RGMIIBusInformation {

	private final static byte UNKNOWN = -1;
	
	private int busType;
	
	/*
	 * RGMIIBusInformationImpl Constructor
	 */
	public RGMIIBusInformationImpl() {
		busType = BusType.UNKNOWN;
	}

	protected RGMIIBusInformationImpl(final int deviceHandle) {
		busType = BusType.UNKNOWN;
		natGetRGMIIBusInfoFromDeviceHandle(deviceHandle, this);
	}

	public int getType() {
		return busType;
	}

	/* Native method */
	private static native int natGetRGMIIBusInfoFromDeviceHandle(
			int deviceHandle, RGMIIBusInformationImpl rgmiiBusInfo);
}
//[FEATURE_PLUGGABLE_DEVICE_END]//

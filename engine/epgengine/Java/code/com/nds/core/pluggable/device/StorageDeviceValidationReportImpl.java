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
 *  File Name           :  StorageDeviceValidationReportImpl	     	        * 
 *  Author              :  Anoop Samar                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class contains the implementation of					*
 *                      :  StorageDeviceValidationReport.                  		*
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
 * <code>StorageDeviceValidationReportImpl</code> is an implementation of
 * StorageDeviceValidationReport interface.
 * </p>
 */

public class StorageDeviceValidationReportImpl implements
		StorageDeviceValidationReport {

	private int readThroughput;

	private int writeThroughput;

	private int validationStatus;

	private static final byte UNKNOWN = -1;

	/*
	 * StorageDeviceValidationReportImpl Constructor
	 */
	protected StorageDeviceValidationReportImpl() {

		readThroughput = StorageDeviceValidationReportImpl.UNKNOWN;
		writeThroughput = StorageDeviceValidationReportImpl.UNKNOWN;
		validationStatus = StorageDeviceValidationReportImpl.UNKNOWN;
	}

	public int getValidationStatus() {
		return this.validationStatus;
	}
}
//[FEATURE_PLUGGABLE_DEVICE_END]//

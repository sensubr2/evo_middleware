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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.pluggable.device						*
 *  File Name           :  StorageDeviceValidationReport.java                   *
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Notify Application about Device Validation 	        *
 *  					                                    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * @deprecated replaced by
 *             {@link com.nds.core.pluggable.device.DeviceValidationReport}.
 *             <p>
 *             <code>StorageDeviceValidationReport</code> Interface gives the
 *             information about storage device validation status.
 *             </p>
 */
public interface StorageDeviceValidationReport {
	/**
	 * WHITE_LIST_PASS, when white list validation test passes for storage
	 * device.
	 */
	public static final byte WHITE_LIST_PASS = 1;

	/**
	 * GREEN_LIST_PASS, when green list validation test passes for storage
	 * device.
	 */
	public static final byte GREEN_LIST_PASS = 2;

	/**
	 * FAIL, when validation test fails for storage device.
	 */
	public static final byte FAIL = 3;

	/**
	 * WHITE_LIST_UPDATE_REQUIRED, when need of starting run time update for
	 * tuning to the linkage service which has white list file.
	 */
	public static final byte WHITE_LIST_UPDATE_REQUIRED = 4;

	/**
	 * Method to get the Validation status for connected storage device.
	 * 
	 * @return validationStatus. storage device validation status value.
	 */
	public int getValidationStatus();

}

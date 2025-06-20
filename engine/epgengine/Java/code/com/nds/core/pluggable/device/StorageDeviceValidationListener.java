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
 *  File Name           :  StorageDeviceValidationListener.java                	*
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
 *  $Revision:   1.13  $$Author:   adityaa  $$Date:   Jun 05 2007 16:14:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * @deprecated replaced by
 *             {@link com.nds.core.pluggable.device.DeviceValidationListener}.
 *             <p>
 *             <code>StorageDeviceStatusListener</code> Interface provides
 *             method to notify Application about Storage device and Storage
 *             device validation report.
 *             </p>
 */
public interface StorageDeviceValidationListener {
	/**
	 * Method to notify JEPG about storage device and storage device validation
	 * report.
	 * 
	 * @param storageDevice
	 * @see com.nds.core.pluggable.device.StorageDevice
	 * 
	 * @param storageDeviceValidationReport
	 * @see com.nds.core.pluggable.device.StorageDeviceValidationReport
	 */
	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport);
}

/********************************************************************************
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
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  StorageDeviceValidationErrorCodeImpl.java  			*
 *  Author              :  Kunal Kishor                             	        *
 *  Description         :  Device validation report.							*
 *                      :                                                      	*
 *******************************************************************************/
//[FEATURE_PLUGGABLE_DEVICE_START]//

package com.nds.core.pluggable.device;

public class StorageDeviceValidationErrorCodeImpl implements
		StorageDeviceValidationErrorCode {
	private int[] errorCode = null;

	public StorageDeviceValidationErrorCodeImpl(final int deviceHandle) {
		natGetStorageDeviceValidationErrorCode(deviceHandle);
	}

	public int[] getErrorCode() {
		return errorCode;
	}

	private native int natGetStorageDeviceValidationErrorCode(int devicehandle);

}
//[FEATURE_PLUGGABLE_DEVICE_END]//


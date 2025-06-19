/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPG engine                                           *
 *  Task/Module Name    :  com.nds.core.pluggable.device                        *
 *  File Name           :  DeviceValidationReportImpl.java                      *
 *  Author              :  Kunal Kishor                                         *
 *  Description         :  Device validation report.                            *
 *                      :                                                       *
 *******************************************************************************/
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

public class DeviceValidationReportImpl implements DeviceValidationReport {

	private Device device;
	private int reportStatus;

	DeviceValidationReportImpl(final Device device) {

		this.device = device;

		if (this.device.getHandle() != DeviceImpl.ILLEGAL_HANDLE) {
			natFillDeviceValidationReport(this.device.getHandle());
		}
	}

	public Device getDevice() {
		return device;
	}

	public byte getStatus() {
		return (byte) reportStatus;
	}

	public DeviceValidationErrorCode getErrorCode() {

		DeviceValidationErrorCode errorCode = null;
		if (this.device.getType() == DeviceType.MASS_STORAGE) {
			errorCode = new StorageDeviceValidationErrorCodeImpl(
					this.device.getHandle());
		}
		return errorCode;
	}

	private native int natFillDeviceValidationReport(int deviceHandle);
}
//[FEATURE_PLUGGABLE_DEVICE_END]//


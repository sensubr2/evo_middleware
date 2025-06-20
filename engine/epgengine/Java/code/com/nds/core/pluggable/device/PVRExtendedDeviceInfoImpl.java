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
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.core.pluggable.device                        *
 *  File Name           :  PVRExtendedDeviceInfoImpl.java                       *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to get disk space information              *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

public class PVRExtendedDeviceInfoImpl implements PVRExtendedDeviceInfo {

    private int partitionType = 0;
	private int deviceHandle = 0;
	private int fullSize = 0;
	private int freeSize = 0;
	private int usedSize = 0;
	private int estimatedSize = 0;
	private int fullDuration = 0;
	private int freeDuration = 0;
	private int usedDuration = 0;
	private int estimatedDuration = 0;

	public PVRExtendedDeviceInfoImpl(final int deviceHandle, final int partitionType)
			throws DeviceException {
		this.partitionType = partitionType;
		this.deviceHandle = deviceHandle;
		this.fullSize = 0;
		this.freeSize = 0;
		this.usedSize = 0;
		this.estimatedSize = 0;
		this.fullDuration = 0;
		this.freeDuration = 0;
		this.usedDuration = 0;
		this.estimatedDuration = 0;
		if (natGetPVRExtendedDeviceInfo() == -1) {
			throw new DeviceException(DeviceException.OPERATION_FAILED);
		}
	}

	public int getFullSize() {
		return this.fullSize;
	}

	public int getFreeSize() {
		return this.freeSize;
	}

	public int getUsedSize() {
		return this.usedSize;
	}

	public int getEstimatedSize() {
		return this.estimatedSize;
	}

	public int getActualFreeSize() throws DeviceException {
		final int actualFreeSize = natGetActualFreeDiskSize(this.partitionType,
				this.deviceHandle);
		if (actualFreeSize == -1) {
			throw new DeviceException(DeviceException.OPERATION_FAILED);
		}
		return actualFreeSize;
	}

	public int getFullDuration() {
		return this.fullDuration;
	}

	public int getFreeDuration() {
		return this.freeDuration;
	}

	public int getUsedDuration() {
		return this.usedDuration;
	}

	public int getEstimatedDuration() {
		return this.estimatedDuration;
	}

	/* Native call */
	private native int natGetPVRExtendedDeviceInfo();

	private native int natGetActualFreeDiskSize(int partitionType,
			int deviceHandle);

}
//[FEATURE_PLUGGABLE_DEVICE_END]//

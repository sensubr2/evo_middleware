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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  StorageDeviceImpl.java	     	        			*
 *  Author              :  Surendra Singh                                	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  class contains implementaion of storage device		*
 *  						 													*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device;

import com.nds.epg.system.DiskPartitionType;
import com.nds.core.FeatureNotSupportedException;
/**
 * <p>
 * <code>StorageDeviceImpl</code> is an implementation of StorageDevice
 * interface.
 * </p>
 */

public class StorageDeviceImpl extends DeviceImpl implements StorageDevice {

	private StorageDeviceValidationHandler storageDeviceValidationHandler = null;

	private StorageDeviceStatusHandler storageDeviceStatusHandler = null;

	private long sectorCount;

	private int deviceMode;

	private int sectorSize;

	private int powerState;

	private boolean isInternal;

	private static final byte UNKNOWN = -1;

	/*
	 * StorageDeviceImpl Constructor
	 */
	public StorageDeviceImpl() {
		super();
		this.storageDeviceValidationHandler = null;
		this.storageDeviceStatusHandler = null;
		this.deviceMode = DeviceMode.NONE;
		this.sectorCount = StorageDeviceImpl.UNKNOWN;
		this.sectorSize = StorageDeviceImpl.UNKNOWN;
		this.powerState = StorageDeviceImpl.UNKNOWN;
	}
	
	/*
	 * Overridden equals method to find if two devices objects represent the
	 * same device.
	 * 
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	public boolean equals(final Object obj) {
		if ((obj == null) || !(obj instanceof StorageDeviceImpl)) {
			return false;
		}

		boolean result = false;
		final StorageDeviceImpl storageDevice = (StorageDeviceImpl) obj;

		if (storageDevice.getHandle() == this.deviceHandle) {
			result = true;
		}
		return result;
	}

	public int hashCode() {
		return this.deviceHandle;
	}

	private class StorageDeviceValidationHandler {

		private StorageDeviceValidationListener storageDeviceValidationListener;

		private StorageDeviceImpl storageDevice;

		private boolean listenerRegistered = false;

		public void notifyDeviceValidation(final int deviceHandle) {
			final StorageDeviceValidationReport validationReport = new StorageDeviceValidationReportImpl();

			natFillValidationReport(validationReport, deviceHandle);

			storageDeviceValidationListener.notifyValidationReport(
					storageDevice, validationReport);
		}

		/**
		 * Default constructor.
		 *
		 * @param listener
		 */
		public StorageDeviceValidationHandler(final StorageDeviceImpl device,
				final StorageDeviceValidationListener listener) {

			storageDeviceValidationListener = listener;
			storageDevice = device;
		}

		/*
		 * Method to register Storage Device Validation Listener.
		 */
		private void registerValidationListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered) {
				return;
			}
			listenerRegistered = true;
			natRegisterDeviceValidationListener(this);
		}

		/*
		 * Method to de-register Storage Device Validation Listener.
		 */
		private void deRegisterValidationListener() {
			natDeRegisterDeviceValidationListener(this);
			listenerRegistered = false;
		}
	}

	private class StorageDeviceStatusHandler {

		private StorageDeviceStatusListener storageDeviceListener;

		private StorageDeviceImpl storageDevice;

		private boolean listenerRegistered = false;

		public void notifyDeviceStatus(final int deviceStatus) {
			storageDeviceListener.storageDeviceStatusChanged(storageDevice,
					deviceStatus);
		}

		/**
		 * Default constructor.
		 */
		public StorageDeviceStatusHandler(final StorageDeviceImpl device,
				final StorageDeviceStatusListener listener) {

			storageDeviceListener = listener;
			storageDevice = device;
		}

		/*
		 * Method to register Storage Device status Listener.
		 */
		private void registerDeviceStatusListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered) {
				return;
			}
			listenerRegistered = true;
			natRegisterDeviceStatusListener(this);
		}

		/*
		 * Method to de-register Storage Device status Listener.
		 */
		private void deRegisterStatusDeviceListener() {
			natDeRegisterDeviceStatusListener(this);
			listenerRegistered = false;
		}

	}

	public int getMode() {
		int jRet = -1;

		jRet = natGetDeviceMode(this.deviceHandle);
		if (jRet != -1) {
			return jRet;
		} else {
			return DeviceMode.NONE;
		}
	}

	/*
	 * If device mode is DeviceMode.XTV then this.deviceMode is updated
	 * asynchronously on notifyDeviceStatus and if its for FAT32 then its
	 * updated synchronously.
	 */
	public void setMode(final int deviceMode, final boolean proceed)
			throws IllegalArgumentException, DeviceException {

		int jRet = -1;

		if ((deviceMode < DeviceMode.NONE)
				|| (deviceMode > StorageDeviceMode.MEDIA_PLAYER)) {
			throw new IllegalArgumentException("Invalid device mode");
		}

		jRet = natSetDeviceMode(this.deviceHandle, deviceMode, proceed);
		if (jRet != 0) {
			throw new DeviceException(jRet);
		}
	}

	/*
	 * Register the listener for Storage Device Status.
	 */
	public void addStatusListener(final StorageDeviceStatusListener listener)
			throws IllegalArgumentException {

		if ((listener == null) || (storageDeviceStatusHandler != null)) {
			throw new IllegalArgumentException("Null listener Object");
		}

		storageDeviceStatusHandler = new StorageDeviceStatusHandler(this,
				listener);
		storageDeviceStatusHandler.registerDeviceStatusListener();
	}

	/*
	 * De-Register the listener for Storage Device Status.
	 */
	public void removeStatusListener(final StorageDeviceStatusListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		if (storageDeviceStatusHandler != null) {
			if (storageDeviceStatusHandler.storageDeviceListener == listener) {
				storageDeviceStatusHandler.deRegisterStatusDeviceListener();
				storageDeviceStatusHandler = null;
			}
		}

	}

	/*
	 * Register the listener for Storage Device Validation.
	 */
	public void addValidationListener(
			final StorageDeviceValidationListener listener)
			throws IllegalArgumentException {

		if ((listener == null) || (storageDeviceValidationHandler != null)) {
			throw new IllegalArgumentException("Null listener Object");
		}

		storageDeviceValidationHandler = new StorageDeviceValidationHandler(
				this, listener);
		storageDeviceValidationHandler.registerValidationListener();
	}

	/*
	 * De-Register the listener for Storage Device Validation.
	 */
	public void removeValidationListener(
			final StorageDeviceValidationListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		if (storageDeviceValidationHandler != null) {
			if (storageDeviceValidationHandler.storageDeviceValidationListener == listener) {
				storageDeviceValidationHandler.deRegisterValidationListener();
				storageDeviceValidationHandler = null;
			}
		}
	}

	/*
	 * This function returns the File system Type of the Device connected.
	 * The values returned are EXTFS,FAT16,FAT32,EXT2,EXT3 and NONE. 
	 */
	public int getFileSystemType() throws DeviceException {
//[FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			int jRet = -1;
			Integer partitionType = new Integer(-1);
			jRet = natGetDevicePartitionType(this.deviceHandle, partitionType);
			if (jRet < 0) {
				throw new DeviceException(DeviceException.OPERATION_FAILED);
			}
			return partitionType.intValue();
		} else
//[FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DEFER_DEVICE_NOTIFIACTION_TO_XTV);
		}
	}
	
	public long getCapacity() {
		long capacity = 0;

		capacity = this.sectorCount * this.sectorSize;
		return capacity;
	}

	public int getStatus() throws DeviceException {
		int status = -1;

		status = natGetStatus(this.deviceHandle);
		if (status < 0) {
			throw new DeviceException(DeviceException.OPERATION_FAILED);
		}
		return status;
	}

	public boolean isInternal() {
		return this.isInternal;
	}

	public ExtendedDeviceInfo getExtendedDeviceInformation(final int partitionType)
			throws IllegalArgumentException, DeviceException {

		ExtendedDeviceInfo deviceInfo = null;

		if (partitionType < DiskPartitionType.USER
				|| partitionType > DiskPartitionType.MASTER) {
			throw new IllegalArgumentException();
		}

		final PVRExtendedDeviceInfo pvrDeviceInfo =
			new PVRExtendedDeviceInfoImpl(this.deviceHandle, partitionType);
		deviceInfo = (ExtendedDeviceInfo) pvrDeviceInfo;
		return deviceInfo;
	}
	
	/* Native methods */

	private native void natRegisterDeviceValidationListener(
		StorageDeviceValidationHandler handler);

	private static native void natDeRegisterDeviceValidationListener(
			StorageDeviceValidationHandler handler);

	private native void natRegisterDeviceStatusListener(
			StorageDeviceStatusHandler handler);

	private static native void natDeRegisterDeviceStatusListener(
			StorageDeviceStatusHandler handler);

	private static native int natGetDeviceMode(int deviceHandle);

	private static native int natSetDeviceMode(int deviceHandle,
			int deviceMode, boolean proceed);

	private static native int natFillValidationReport(
			StorageDeviceValidationReport validationReport, int deviceHandle);

	private static native int natGetStatus(int deviceHandle);

	private static native int natGetDevicePartitionType(int deviceHandle, Object partitionType);
	

}
//[FEATURE_PLUGGABLE_DEVICE_END]//

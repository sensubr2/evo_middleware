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
 *  File Name           :  StorageDeviceFormator.java	     	        		*
 *  Author              :  Surendra Singh                                	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  class contains functions to start format and cancel	*
 *  						format functions 									*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.pluggable.device;

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>StorageDeviceFormator</code> is a class which can be used to
 * start/cancel the storage device format.
 */

public class StorageDeviceFormator {
	//[FEATURE_PLUGGABLE_DEVICE_START]//
	private StorageDevice storageDevice = null;
	//[FEATURE_PLUGGABLE_DEVICE_END]//
	public static final boolean featureEnabled = true;

	/**
	 * Constructor to get StorageDeviceFormator object.
	 * 
	 * @param storageDevice
	 * @see com.nds.core.pluggable.device.StorageDevice
	 * 
	 * @exception IllegalArgumentException
	 *                if storage device object is null.
	 */
	public StorageDeviceFormator(final StorageDevice storageDevice)
			throws IllegalArgumentException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			if ((storageDevice == null)
					|| (((StorageDeviceImpl) storageDevice).getHandle() == DeviceImpl.ILLEGAL_HANDLE)) {
				throw new IllegalArgumentException(
						"Storage device object is null");
			}
			this.storageDevice = storageDevice;
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Method to start the device format.
	 * 
	 * @param rebootRequired
	 *            - true if system need to reboot after format the device else
	 *            false.
	 * 
	 * @exception DeviceException
	 *                if Operation is not supported by the Device.
	 */
	public void start(final boolean rebootRequired) throws DeviceException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			int jRet = -1;

			jRet = natFormat(((StorageDeviceImpl) storageDevice).getHandle(),
					true, rebootRequired);
			if (jRet != 0) {
				throw new DeviceException(jRet);
			}
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Method to cancel the device format.
	 * 
	 * @param rebootRequired
	 *            - true if system need to reboot after cancel format else false
	 * 
	 * @exception DeviceException
	 *                if Operation is not supported by the Device.
	 */
	public void cancel(final boolean rebootRequired) throws DeviceException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			int jRet = -1;

			jRet = natFormat(((StorageDeviceImpl) storageDevice).getHandle(),
					false, rebootRequired);
			if (jRet != 0) {
				throw new DeviceException(jRet);
			}
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	//[FEATURE_PLUGGABLE_DEVICE_START]//
	/* Native Methods */
	private static native int natFormat(int deviceHandle, boolean formatMode,
			boolean rebootRequired);
	//[FEATURE_PLUGGABLE_DEVICE_END]//
}

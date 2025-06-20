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
 *  File Name           :  StorageDeviceValidator.java                   		*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : Class to initiate Device Validation 	        		*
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

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>StorageDeviceValidator</code> is a class which can be used to
 * initiate/cancel the storage device validation.
 */
public class StorageDeviceValidator {
	//[FEATURE_PLUGGABLE_DEVICE_START]//
	private StorageDevice storageDevice = null;
	//[FEATURE_PLUGGABLE_DEVICE_END]//

	public static final boolean featureEnabled = true;

	/**
	 * Constructor to get Storage Device Validator object.
	 * 
	 * @param storageDevice
	 * @see com.nds.core.pluggable.device.StorageDevice
	 * 
	 * @exception IllegalArgumentException
	 *                if storage device object is null.
	 */
	public StorageDeviceValidator(final StorageDevice storageDevice)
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
	 * Method to initiate the device validation process.
	 * 
	 * @exception DeviceException
	 *                if Operation is not supported by the Device.
	 */
	public void initiateValidation() throws DeviceException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			int jRet = -1;

			jRet = natProcessValidation(
					((StorageDeviceImpl) storageDevice).getHandle(), true);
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
	 * Method to cancel the device validation process.
	 * 
	 * @exception DeviceException
	 *                if Operation is not supported by the Device.
	 */
	public void cancelValidation() throws DeviceException {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			int jRet = -1;

			jRet = natProcessValidation(
					((StorageDeviceImpl) storageDevice).getHandle(), false);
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
	/* Native methods */
	private static native int natProcessValidation(int deviceHandle,
			boolean operationMode);
	//[FEATURE_PLUGGABLE_DEVICE_END]//
}

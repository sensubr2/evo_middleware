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
 *  File Name           :  DeviceFilter.java	     	        				*
 *  Author              :  Surendra Singh                                	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device Filter class.									*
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
 * <p>
 * <code>DeviceFilter</code> is a class which can be used to get the object of
 * Device Filter and to set the filter type.
 * </p>
 */

public class DeviceFilter {
	private int busType;

	private int deviceType;

	private static final int TYPE_ANY = 0xFFFF;

	public static final boolean featureEnabled = true;

	/**
	 * Constructor to get Device Filter object.
	 */
	public DeviceFilter() {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			this.busType = DeviceFilter.TYPE_ANY;
			this.deviceType = DeviceFilter.TYPE_ANY;
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Method to get the Bus type for the Filter.
	 * 
	 * @return busType
	 * @see com.nds.core.pluggable.device.BusType
	 */
	public int getBusType() {
		return this.busType;
	}

	/**
	 * Method to set the Bus type for the Filter.
	 * 
	 * @param busType
	 * @see com.nds.core.pluggable.device.BusType
	 */
	public void setBusType(final int busType) {
		this.busType = busType;
	}

	/**
	 * Method to get the Device type for the Filter.
	 * 
	 * @return deviceType
	 * @see com.nds.core.pluggable.device.DeviceType
	 */
	public int getDeviceType() {
		return this.deviceType;
	}

	/**
	 * Method to set the Device type for the Filter.
	 * 
	 * @param deviceType
	 * @see com.nds.core.pluggable.device.DeviceType
	 */
	public void setDeviceType(final int deviceType) {
		this.deviceType = deviceType;
	}
}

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
 *  Task/Module Name    :  com.nds.core.pluggable.device                 		*
 *  File Name           :  DeviceConnectionListener.java	    	        	*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device Connection Listener.							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>DeviceConnectionListener</code> Interface provides method to notify
 * Application about device and device status.
 * </p>
 */

public interface DeviceConnectionListener {

	/**
	 * Method to notify JEPG about Plug-in device and device status.
	 * 
	 * @param device
	 * @see com.nds.core.pluggable.device.Device
	 * 
	 * @param deviceStatus
	 * @see com.nds.core.pluggable.device.DeviceStatus
	 */

	public void deviceStatusChanged(Device device, int deviceStatus);

}

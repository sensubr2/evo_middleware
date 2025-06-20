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
 *  Task/Module Name    :  com.nds.core.pluggable.device 						*
 *  File Name           :  DeviceMode.java                   					*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *  Description         :  Interface to deal with Device Modes 			 	    *
 *  					                                    					*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>DeviceMode</code> Interface gives the device mode information.
 * </p>
 */

public interface DeviceMode {
	/**
	 * If Application doesn’t want to change the device mode.
	 */
	public static final int NONE = 1;

	/**
	 * @deprecated replaced by {@link StorageDeviceMode#PVR} This constant is
	 *             specific to storage device. So it is moved to new interface
	 *             StorageDeviceMode. <br>
	 * 
	 *             If Application want to activate device in XTV Mode.
	 */
	public static final int XTV = 2;

}

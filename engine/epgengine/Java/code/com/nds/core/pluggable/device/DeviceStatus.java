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
 *  File Name           :  DeviceStatus.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device Status is a interface that exposes functions  *
 *  					   which JEPG can use to extract the information 		*
 *  						from payload										*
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
 * <code>DeviceStatus</code> Interface gives the information about ActionType.
 * </p>
 */

public interface DeviceStatus {

	/**
	 * DEVICE_UNDEF notification is received by application when event is
	 * undefined or not supported.
	 */
	public static final byte DEVICE_UNDEFINE = -1;

	/**
	 * DEVICE_ATTACH notification is received by the application when a device
	 * is connected to the STB.
	 */
	public static final byte DEVICE_ATTACHED = 0;

	/**
	 * DEVICE_DETACH notification is received by the application when a device
	 * is disconnected to the STB.
	 */
	public static final byte DEVICE_DETACHED = 1;
}

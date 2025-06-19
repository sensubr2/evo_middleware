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
 *  File Name           :  DeviceLastError.java	   	        					*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device errors               							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>DeviceLastError</code> Interface gives the information about last error
 * of the device.
 * </p>
 */

public interface DeviceLastError {

	/* Storage Device status constants */
	/**
	 * If there is no error.
	 */
	public static final byte NONE = 0;

	/**
	 * If device validation fails.
	 */
	public static final byte VALIDATION_FAIL = 1;

	/**
	 * If device mounting fails.
	 */
	public static final byte MOUNTING_FAIL = 2;

	/**
	 * If device format fails.
	 */
	public static final byte FORMAT_FAIL = 3;

	/**
	 * If device activation fails.
	 */
	public static final byte ACTIVATION_FAIL = 4;

	/**
	 * If device de-activation fails.
	 */
	public static final byte DEACTIVATION_FAIL = 5;

	/**
	 * If device is not XTV compatible.
	 */
	public static final byte NOT_COMPATIBLE = 6;

}

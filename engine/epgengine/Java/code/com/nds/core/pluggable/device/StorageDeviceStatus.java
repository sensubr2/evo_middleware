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
 *  File Name           :  StorageDeviceStatus.java	   	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Storage Device action items               			*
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
 * <code>StorageDeviceStatus</code> Interface gives the information about
 * Storage device status.
 * </p>
 */

public interface StorageDeviceStatus {

	/* Storage Device status constants */
	/**
	 * STORAGE_DEVICE_EVENT_UNDEF is notification type received by application
	 * when external Storage device is undefined.
	 */
	public static final byte STORAGE_DEVICE_EVENT_UNDEF = 0;

	/**
	 * STORAGE_DEVICE_MOUNTING_START is notification type received by
	 * application when external Storage device partition mount process is
	 * started.
	 */
	public static final byte STORAGE_DEVICE_MOUNTING_START = 1;

	/**
	 * STORAGE_DEVICE_MOUNTING_SUCCESS is notification type received by
	 * application when external Storage device partition mount process is
	 * success.
	 */
	public static final byte STORAGE_DEVICE_MOUNTING_SUCCESS = 2;

	/**
	 * STORAGE_DEVICE_MOUNTING_FAIL is notification type received by application
	 * when external Storage device partition mount process is failed.
	 */
	public static final byte STORAGE_DEVICE_MOUNTING_FAIL = 3;

	/**
	 * STORAGE_DEVICE_UNMOUNTING_START is notification type received by
	 * application when external Storage device partition unmount process is
	 * started.
	 */
	public static final byte STORAGE_DEVICE_UNMOUNTING_START = 4;

	/**
	 * STORAGE_DEVICE_UNMOUNTING_SUCCESS is notification type received by
	 * application when external Storage device partition unmount process is
	 * success.
	 */
	public static final byte STORAGE_DEVICE_UNMOUNTING_SUCCESS = 5;

	/**
	 * STORAGE_DEVICE_UNMOUNTING_FAIL is notification type received by
	 * application when external Storage device partition unmount process is
	 * failed.
	 */
	public static final byte STORAGE_DEVICE_UNMOUNTING_FAIL = 6;

	/**
	 * STORAGE_DEVICE_FORMAT_START is notification type received by application
	 * when external Storage device Format process is started.
	 */
	public static final byte STORAGE_DEVICE_FORMAT_START = 7;

	/**
	 * STORAGE_DEVICE_FORMAT_SUCCESS is notification type received by
	 * application when external Storage device Format process is Success.
	 */
	public static final byte STORAGE_DEVICE_FORMAT_SUCCESS = 8;

	/**
	 * STORAGE_DEVICE_FORMAT_FAIL is notification type received by application
	 * when external Storage device Format process is Failed.
	 */
	public static final byte STORAGE_DEVICE_FORMAT_FAIL = 9;

	/**
	 * STORAGE_DEVICE_ACTIVATED is notification type received by application
	 * when external Storage device is activated and ready to use.
	 */
	public static final byte STORAGE_DEVICE_ACTIVATED = 10;

	/**
	 * STORAGE_DEVICE_ACTIVATION_FAIL is notification type received by
	 * application when external Storage device activation fails.
	 */
	public static final byte STORAGE_DEVICE_ACTIVATION_FAIL = 11;

	/**
	 * STORAGE_DEVICE_ACTIVATION_DISABLED is notification type received by
	 * application when external Storage device functionality disabled.
	 */
	public static final byte STORAGE_DEVICE_ACTIVATION_DISABLED = 12;

	/**
	 * STORAGE_DEVICE_DEACTIVATED is notification type received by application
	 * when external Storage device deactivated successfully.
	 */
	public static final byte STORAGE_DEVICE_DEACTIVATED = 13;

	/**
	 * STORAGE_DEVICE_DEACTIVATION_FAIL is notification type received by
	 * application when external Storage device deactivation fails.
	 */
	public static final byte STORAGE_DEVICE_DEACTIVATION_FAIL = 14;

	/**
	 * STORAGE_DEVICE_NOT_COMPATIBLE is notification type received by
	 * application when external Storage device is non compatible.
	 */
	public static final byte STORAGE_DEVICE_NOT_COMPATIBLE = 15;

	/**
	* STORAGE_DEVICE_UNORDERLY_DEACTIVATED notification type received by application
	* when external Storage device is deactivated successfully on disorderly removal.
	*/
	public static final byte STORAGE_DEVICE_UNORDERLY_DEACTIVATED = 16;

}

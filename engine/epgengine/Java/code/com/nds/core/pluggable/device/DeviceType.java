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
 *  File Name           :  DeviceType.java	     	        					*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device type interface                				*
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
 * <code>DeviceType</code> Interface gives the types of devices information.
 * </p>
 */

public interface DeviceType {

	/**
	 * Unknown device.
	 */
	public static final byte UNKNOWN = -1;

	/**
	 * Connected device configuration class device.
	 */
	public static final byte CDC = 0;

	/**
	 * Mass storage device like pen drive, USB hard disk.
	 */
	public static final byte MASS_STORAGE = 1;

	/**
	 * Wifi device
	 */
	public static final byte WIFI = 2;

	/**
	 * Human interface device like mouse, joystick.
	 */
	public static final byte HID = 3;

        /**
	 * Audio device like Microphone.
	 */
	 public static final byte AUDIO = 4;

	/**
	 * USB device used as a tuner like satellite tuner, terrestrial tuner.
	 */
	public static final byte TUNER = 5;
	
	/**
	 * Bluetooth device
	 */
	public static final byte BLUETOOTH = 6;
	
	/**
	 * USB CAM  device
	 */
	public static final byte USB_CAM = 7;
}

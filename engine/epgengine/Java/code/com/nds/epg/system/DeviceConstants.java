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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  DeviceConstants.java    								*
 *  Author              :  Ramanan M	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the various information about the	*
 *						   device inf									        *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * Device constants contains the various values of the Device ID, device
 * types and device power modes, .
 */
public interface DeviceConstants {

    /**
     * Device type undefined
     */
    public static final int DEVICEINFO_TYPE_UNDEF				= -1;

    /**
     * Device Type is Tuner
     */
    public static final int DEVICEINFO_TYPE_TUNER				= 0;

    /**
     * Device Type is LNB
     */
    public static final int DEVICEINFO_TYPE_LNB				= 1;

    /**
     * Device Type is Phone
     */
    public static final int DEVICEINFO_TYPE_PHONE				= 2;

    /**
     * Device Type is Set Top Box
     */
    public static final int DEVICEINFO_TYPE_STB				= 3;

    /**
     * Device Type is Hard Disk Drive
     */
    public static final int DEVICEINFO_TYPE_HDD				= 4;

    /**
     * Device id is undefined
     */
    public static final int DEVICEINFO_DEVICE_UNDEF				= 0;

    /**
     * Device id is All
     */
    public static final int DEVICEINFO_DEVICE_ALL 				= 1;

    /**
     * Device id is HDD 1
     */
    public static final int DEVICEINFO_DEVICE_DISK1				= 2;


    /**
     * HDD power state is undefined
     */
    public static final int DEVICEINFO_POWER_STATE_UNDEF		= 0;

    /**
     * HDD power state is Power state ON
     */
    public static final int DEVICEINFO_POWER_STATE_ON			= 1;

    /**
     * HDD power state is Power state OFF
     */
    public static final int DEVICEINFO_POWER_STATE_OFF			= 2;

    /**
     * HDD power state is Power state Tunrning ON
     */
    public static final int DEVICEINFO_POWER_STATE_TURNING_ON	= 3;

    /**
     * HDD power state is Power state Turning OFF
     */
    public static final int DEVICEINFO_POWER_STATE_TURNING_OFF	= 4;

    /**
     * HDD power state is Power state Turning OFF
     */
    public static final int DEVICEINFO_DISK_STATE_FAILED       = 5;
	
	/**
     * Status Mode is Undefined
     */
    public static final int DEVICEINFO_STATUS_UNDEF				= 0;

    /**
     * Status Mode is Power states of the device
     */
    public static final int DEVICEINFO_STATUS_POWER_STATE		= 1;

    /**
     * Status Mode is Thermal state of the device
     */
    public static final int DEVICEINFO_STATUS_THERMAL_STATE		= 2;

 	/**
     * Status Mode is Failed states of the device
     */

	public static final int DEVICEINFO_STATUS_FAILED			= 3;

    /**
    * HDD is not unavailable
    */
    public static final int DEVICEINFO_STATUS_HDD_UNAVAILABLE  = 4;

	/**
     * Status Mode is Thermal warning state off
     */
    public static final int DEVICEINFO_THERMAL_STATE_WARNING_OFF  = 0;

   /**
     * Status Mode is Thermal warning state on. If the thermal state is ON for
     * more than 2 minutes Core will send DEVICEINFO_THERMAL_STATE_SHUTDOWN
     * notification.
     */
    public static final int DEVICEINFO_THERMAL_STATE_WARNING_ON  = 1;

   /**
     * Status Mode is Thermal warning SHUTDOWN. When this device status is
     * reached, the box will be shutdown automatically.
     */
    public static final int DEVICEINFO_THERMAL_STATE_SHUTDOWN	= 2;

   /**
     * These LNB states will notify the overcurrent state to EPG
     */
    public static final int DEVICEINFO_LNB_STATE_NORMAL      = 0;

    public static final int DEVICEINFO_LNB_STATE_OVERCURRENT = 1;

}


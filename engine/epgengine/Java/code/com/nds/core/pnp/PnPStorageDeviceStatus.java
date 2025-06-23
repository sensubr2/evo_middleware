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
 *  Task/Module Name    :  Proj.com.nds.core.Pnp                  				*
 *  File Name           :  PnPStorageDeviceStatus.java	   	        			*
 *  Author              :  Ramanan M.                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Storage Device action items               *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.pnp;


/**
* This interface gives the information related with ActionType(like Storage
* device mount start,Storage device format start ),
* DeviceType (like USB )
*                 Object of PnPDeviceInterfaceType -{@link com.nds.core.PnP.PnpDeviceType}
* ,SubDeviceType (like HDD,WiFi)
*                 Object of PnPDeviceType -{@link com.nds.core.PnP.PnpSubDeviceType}
*/

 public interface PnPStorageDeviceStatus extends PnPDeviceStatus{

	/*Storage Device status constants*/
	/**
	* STORAGE_DEVICE_MOUNTING_START is notification type received by application
	* when external Storage device partition mount process is started.
	*/
	public static final int STORAGE_DEVICE_EVENT_UNDEF = 0x00;

	/**
	* STORAGE_DEVICE_MOUNTING_START is notification type received by application
	* when external Storage device partition mount process is started.
	*/
	public static final int STORAGE_DEVICE_MOUNTING_START = 0x01;

	/**
	* STORAGE_DEVICE_MOUNTING_SUCCESS is notification type received by
	* application when external Storage device partition mount process is success.
	*/
	public static final int STORAGE_DEVICE_MOUNTING_SUCCESS = 0x02;

	/**
	* STORAGE_DEVICE_MOUNTING_FAIL is notification type received by application
	* when external Storage device partition mount process is failed.
	*/
	public static final int STORAGE_DEVICE_MOUNTING_FAIL = 0x03;

	/**
	* STORAGE_DEVICE_UNMOUNTING_START is notification type received by
	* application when external Storage device partition unmount process is started.
	*/
	public static final int STORAGE_DEVICE_UNMOUNTING_START = 0x04;

	/**
	* STORAGE_DEVICE_UNMOUNTING_SUCCESS is notification type received by
	* application when external Storage device partition unmount process is success.
	*/
	public static final int STORAGE_DEVICE_UNMOUNTING_SUCCESS = 0x05;

	/**
	* STORAGE_DEVICE_UNMOUNTING_FAIL is notification type received by
	* application when external Storage device partition unmount process is failed.
	*/
	public static final int STORAGE_DEVICE_UNMOUNTING_FAIL = 0x06;

	/**
	* STORAGE_DEVICE_FORMAT_START is notification type received by application
	* when external Storage device Format process is started.
	*/
	public static final int STORAGE_DEVICE_FORMAT_START = 0x07;

	/**
	* STORAGE_DEVICE_FORMAT_SUCCESS is notification type received by application
	* when external Storage device Format process is Success.
	*/
	public static final int STORAGE_DEVICE_FORMAT_SUCCESS = 0x08;

	/**
	* STORAGE_DEVICE_FORMAT_FAIL is notification type received by application
	* when external Storage device Format process is Failed.
	*/
	public static final int STORAGE_DEVICE_FORMAT_FAIL = 0x09;

	/**
	* STORAGE_DEVICE_ACTIVATED is notification type received by application
	* when external Storage device is activated and ready to use.
	*/
	public static final int STORAGE_DEVICE_ACTIVATED = 0x0A;
 }



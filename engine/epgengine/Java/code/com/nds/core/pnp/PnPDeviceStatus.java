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
 *  Task/Module Name    :  Proj.com.nds.core.pnp                  				*
 *  File Name           :  PnPDeviceStatus.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device is a interface that exposes functions which JEPG can use to extract the information from payload*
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
* This interface gives the information related with ActionType(like DEVICE_ATTACH,DEVICE_DETACH ),
* DeviceType (like USB )
*                 Object of PnPDeviceInterfaceType -{@link com.nds.core.PnP.PnpDeviceType}
* ,SubDeviceType (like HDD,WiFi)
*                 Object of PnPDeviceType -{@link com.nds.core.PnP.PnpSubDeviceType}
*/

 public interface PnPDeviceStatus{

	/**
	* DEVICE_UNDEF notification is received by application when event is undefined or not supported.
	*/
	 public static final int DEVICE_UNDEFINE = -1;

	/**
	* DEVICE_ATTACH notification is received by the application when a PNP device is connected to the STB.
	*/
	 public static final int DEVICE_ATTACHED = 0x00;
	/**
	* DEVICE_DETACH notification is received by the application when a PNP device is disconnected to the STB.
	*/
	 public static final int DEVICE_DETACHED = 0x01;


	/**
	* It gives the ActionType like device attached or Deattached for the device.
	* It also gives the ActionType like device status of the connected device.
	*/

	 public int getStatus();


	/**
	* It gives the Device object for which the application get notified.
	*/
	 public PnPDevice getPnPDevice();
 }


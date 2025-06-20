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
 *  Task/Module Name    :  Proj.com.nds.core.PnP                  				*
 *  File Name           :  PnPDeviceType.java	     	        			*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device action items                	*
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
* 	This Interface gives the Types of sub devices connected through USB.
 */


public interface PnPDeviceType{

/**
*Unknown device.
*/
public static final byte UNKNOWN = -1;

/**
*CDC class device.
*/
public static final byte CDC = 0x00;

/**
*mass storage device like pen drive, USB hard disk.
*/
public static final byte MASS_STORAGE = 0x01;

/**
Wifi device
*/
public static final byte WIFI = 0x02;

/**
*Human interface device like mouse,joystick
*/
public static final byte HID = 0x03;

/**
*Unsupported device
*/
public static final byte UNSUPPORTED = 0x04;

}


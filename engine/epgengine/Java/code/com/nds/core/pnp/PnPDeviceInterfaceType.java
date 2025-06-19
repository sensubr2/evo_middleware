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
 *  File Name           :  PnPDeviceInterfaceType.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device Interface.                    	*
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
*<br>
* This is a interface that lists the Type of device connected.
*/


 public interface PnPDeviceInterfaceType{

 /**
 *Unknown devvice
 */
 public static final int UNKNOWN = 0xFFFF;

 /**
 *Unsupported device
 */
 public static final int UNSUPPORTED = 0x01;

 /**
 *USB devvice
 */
 public static final int USB = 0x02;

 /**
 *Unsupported devvice
 */
 public static final int SATA = 0x03;

 /**
 *Unsupported devvice
 */
 public static final int ESATA = 0x04;

 }


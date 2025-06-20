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
 *  File Name           :  PnPStorageDeviceStatusimpl.java	   	        		*
 *  Author              :  Ramanan M                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Storage Device action items            *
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

 
 class PnPStorageDeviceStatusimpl implements PnPStorageDeviceStatus{

	 private int action;
	 private PnPDevice pnpDevice;

	 public PnPStorageDeviceStatusimpl() {
		 action = -1;
		 pnpDevice = (PnPDevice)new PnPDeviceImpl ();
	 }

	 public PnPStorageDeviceStatusimpl(int actionType, PnPDevice pnpDeviceInfo) {
		 this.action = actionType;
		 this.pnpDevice = pnpDeviceInfo;
	 }

	 public int getStatus()
	 {
		return action;
	 }

	 public PnPDevice getPnPDevice()
	 {
		return this.pnpDevice;
	 }
 }



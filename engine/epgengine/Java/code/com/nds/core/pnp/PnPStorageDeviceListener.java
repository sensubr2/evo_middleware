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
 *  File Name           :  PnPStorageDeviceListener.java	     	        	*
 *  Author              :  Ramanan M                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play StorageDevice status Listener          *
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



public interface PnPStorageDeviceListener{


	/**
	 * This method is invoked to notify the JEPG about Plug-in StorageDevice status.
	 * PnpStorageDeviceStatus is a payload for the plug-in device.
	 */

	public void pnpStorageDeviceStatusChanged(PnPStorageDeviceStatus pnpStorageDeviceStatus);

	}



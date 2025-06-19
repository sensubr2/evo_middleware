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
 *  File Name           :  StorageDeviceStatusListener.java	     	        	*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  StorageDevice status Listener          				*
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
 * <code>StorageDeviceStatusListener</code> Interface provides method to notify
 * Application about Storage device and Storage device status.
 * </p>
 */

public interface StorageDeviceStatusListener {

	/**
	 * Method to notify the JEPG about Plug-in StorageDevice status.
	 * StorageDevice and StorageDeviceStatus is a payload for the plug-in
	 * device.
	 * 
	 * @param storageDevice
	 * @see com.nds.core.pluggable.device.StorageDevice
	 * 
	 * @param storageDeviceStatus
	 * @see com.nds.core.pluggable.device.StorageDeviceStatus
	 */

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus);

}

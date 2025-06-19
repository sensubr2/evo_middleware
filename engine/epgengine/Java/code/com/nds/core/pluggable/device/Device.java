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
 *  Task/Module Name    :  com.nds.core.pluggable.device                		*
 *  File Name           :  Device.java		     	        				 	*
 *  Author              :  Surendra Singh                                	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device Interface.		                    		*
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
 * <code>Device</code> Interface gives the device related information.
 * </p>
 */

public interface Device {

	/**
	 * Gives the type of the Device as mentioned in DeviceType. e.g. if a device
	 * is mass storage then DeviceType.MASS_STORAGE is returned.
	 *
	 * @return Device type as an integer as defined in DeviceType. e.g.
	 *         DeviceType.MASS_STORAGE for mass storage device
	 * 
	 * @see com.nds.core.pluggable.device.DeviceType
	 */
	public int getType();

	/**
	 * Gives the handle of the Device. This device handle might be NULL. and
	 * that is not error value because, some devices might not have device
	 * handle at all. The illegal device handle value is ILLEGAL_HANDLE.
	 *
	 * @return device handle.
	 *
	 */
	public int getHandle();

	/**
	 * Gives the Bus information of the Device. Currently bus information can be
	 * either USBBusInformation or ESATABusInformation
	 *
	 * @return object of bus information class i.e. BusInformation
	 * 
	 * @see com.nds.core.pluggable.device.BusInformation
	 */
	public BusInformation getBusInformation();

	/**
	 * Gives the last error of the device, if there is any otherwise it returns
	 * NONE. Currently only error related to PVR failure functionality is
	 * implemented.
	 * 
	 * @return The error for the device as an integer which is defined in
	 *         DeviceLastError. E.g. if formatting a device for PVR
	 *         functionality fails then DeviceLastError.FORMAT_FAIL is returned.
	 * 
	 * @see com.nds.core.pluggable.device.DeviceLastError
	 */
	public int getLastError();

	/**
	 * Gives the reason for last error of the device, if any otherwise it
	 * returns NONE. Currently only error reasons related to PVR failure
	 * functionality is implemented. This API can be queried to know failure
	 * reason when system is initializing for PVR mode.
	 * 
	 * @return The failure reason for the device as an integer. The return type
	 *         constants are mentioned in DeviceErrorReason interface. E.g.
	 *         DeviceErrorReason.DISK_FAIL_HARDWARE is returned when device was
	 *         used as a PVR device and a hardware error occurs
	 * @see com.nds.core.DeviceErrorReason
	 */
	public int getLastErrorReason();


	/**
	 * Method to get the name of the <code>Device</code>.
	 * 
	 * @return the device name.
	 */
	public String getName();

	/**
	 * Method to get the current device status <br>
	 * 
	 * @see StorageDevice#getStatus().
	 * @throws DeviceException
	 *             if failed to get the current device status
	 */
	public int getStatus() throws DeviceException;

}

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
 *  File Name           :  StorageDevice.java	     	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Storage device Interface 							*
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
 * <code>StorageDevice</code> Interface gives the information for storage
 * device.
 * </p>
 * 
 * <p>
 * <code>StorageDevice</code> will provide the functionalities. <br>
 * 1. Storage device validation listener management. <br>
 * 2. Storage device status listener management. <br>
 * 3. Set storage device mode (PVR/NONE). <br>
 * </p>
 */
public interface StorageDevice extends Device {

	/**
	 * Method to get the storage device mode.
	 * 
	 * @return device mode
	 * @see com.nds.core.pluggable.device.DeviceMode
	 * @see StorageDeviceMode
	 * 
	 */
	public int getMode();

	/**
	 * Method to set the storage device modes.
	 * 
	 * @param deviceMode
	 * @see com.nds.core.pluggable.device.StorageDeviceMode
	 * @see com.nds.core.pluggable.device.DeviceMode
	 * 
	 * @param proceed
	 *            (true:Proceed in specific mode like XTV, false: For safe
	 *            Removal)
	 * 
	 * @exception IllegalArgumentException
	 *                if device mode is wrong.
	 * @exception DeviceException
	 *                if Operation is not supported by the Device.
	 */
	public void setMode(int deviceMode, boolean proceed)
			throws IllegalArgumentException, DeviceException;

	/**
	 * @deprecated replaced by {@link DeviceManager#addDeviceValidationListener}
	 * 
	 *             Register to listen storage device validation notification.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.StorageDeviceValidationListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null or listener is already added.
	 */
	public void addValidationListener(StorageDeviceValidationListener listener)
			throws IllegalArgumentException;

	/**
	 * @deprecated replaced by
	 *             {@link DeviceManager#removeDeviceValidationListener}
	 * 
	 *             De-Register the listener for storage device validation
	 *             notification.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.StorageDeviceValidationListener
	 * 
	 * @exception IllegalArgumentException
	 *                if StorageDeviceValidationListener object is null.
	 */
	public void removeValidationListener(
			StorageDeviceValidationListener listener)
			throws IllegalArgumentException;

	/**
	 * Register to listen storage device status notification.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.StorageDeviceStatusListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null or listener is already added.
	 */

	public void addStatusListener(StorageDeviceStatusListener listener)
			throws IllegalArgumentException;

	/**
	 * De-Register the listener for storage device status.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.StorageDeviceStatusListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public void removeStatusListener(StorageDeviceStatusListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to Get Device capacity in bytes. It return the raw capacity(size)
	 * with out identifying format (FAT/XTVFS) of device.
	 * 
	 * @return capacity. storage device capacity in long.
	 */
	public long getCapacity();

	/**
	 * Method to get the current status of storage device <br>
	 * Application can also get storage device status using
	 * {@link #addStatusListener(StorageDeviceStatusListener)}.This method can
	 * be used to get the device status synchronously.
	 * 
	 * @return current status of storage devices.<br>
	 *         Below are the possible storage device status:
	 *         {@link StorageDeviceStatus#STORAGE_DEVICE_EVENT_UNDEF}<br>
	 *         {@link StorageDeviceStatus#STORAGE_DEVICE_MOUNTING_FAIL}<br>
	 *         {@link StorageDeviceStatus#STORAGE_DEVICE_FORMAT_SUCCESS}<br>
	 *         {@link StorageDeviceStatus#STORAGE_DEVICE_ACTIVATED}<br>
	 * 
	 * @throws DeviceException
	 *             if failed to get the current device status.
	 */
	public int getStatus() throws DeviceException;

	/**
	 * Method to get the current Storage device partition file system type. <br>
	 * 
	 * 
	 * @return current storage device partition.<br>
	 *         Below are the possible storage device status:
	 *         {@link StorageFileSystemType#NONE}<br>
	 *         {@link StorageFileSystemType#XTVFS}<br>
	 *         {@link StorageFileSystemType#FAT16}<br>
	 *         {@link StorageFileSystemType#FAT32}<br>
	 *         {@link StorageFileSystemType#EXT2}<br>
	 *         {@link StorageFileSystemType#EXT3}<br>
	 * 
	 * @throws DeviceException
	 *             if failed to get the current device partition type.
	 */
	public int getFileSystemType () throws DeviceException;

	/**
	 * Method to get whether the device is internal or not <br>
	 *
	 */
	public boolean isInternal();

	/**
	 * To Get the extended device information <br>
	 * Application can call this method get the extended device information.
	 *
	 * @param partitionType
	 *          takes values of com.nds.epg.system.DiskPartitionType
	 *
	 * @throws IllegalArgumentException
	 *             If input parameter is Invaild
	 *
	 * @throws DeviceException
	 *             if the operation Fails
	 *
	 */
      public ExtendedDeviceInfo getExtendedDeviceInformation(int partitionType)
              throws IllegalArgumentException, DeviceException;
}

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
 *  File Name           :  DeviceManager.java	     	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Device module. 				*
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

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.core.STBException;

/**
 * <p>
 * <code>DeviceManager</code> is a Singleton class that is the central point for
 * controlling the device Package.
 * </p>
 *
 * <p>
 * <code>DeviceManager</code> will provide the functionalities <br>
 * 1. Device monitoring(Attache/Detach) listener management <br>
 * 2. Device info <br>
 * </p>
 *
 * <p>
 * The system will have only one instance of the <code>DeviceManager</code>
 * </p>
 */

/**
 * <pre>
 * <strong>Code Snippet:</strong><br>
 *  Step 1 :- On boot up register the device validation Listener
 *  {@link com.nds.core.pluggable.device.DeviceValidationListener}
 *  and Connection Listener{@link com.nds.core.pluggable.device.DeviceConnectionListener}
 *  with device Manager {@link com.nds.core.pluggable.device.DeviceManager}.
 * 
 *  Step 2. Display the respective OSD according to device status as device attach
 *  notification from DeviceConnectionListener
 * 
 *  <code>public class test {</code>
 *  Get the device Manger class instance
 *  <code>DeviceManager devman = DeviceManager.getInstance();
 * 
 * public class DeviceValidationListenerImpl implements DeviceValidationListener {
 *   public void notifyDeviceValidation(DeviceValidationReport report) {
 *   if (report.getDevice().getType() == DeviceType.MASS_STORAGE) {</code>
 *     Check the validation status<code>
 *     if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED) {</code>
 *       Show OSD device validation started.<code>
 *     }
 *   }
 *   if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED) {</code>
 *      Show OSD device validation failed.<code>
 *     Device device = report.getDevice();
 *     DeviceValidationErrorCode errorCode = report.getErrorCode();
 *     if (device.getType() == DeviceType.MASS_STORAGE) {
 *       int[] errorCode1 = ((StorageDeviceValidationErrorCode)errorCode1).getErrorCode;
 *     }</code>
 *     Show the validation errors to user.<code>
 *     }
 *     if (report.getStatus() == DeviceValidationReport.VALIDATION_PASSED) {</code>
 *       Show OSD device validation success.<code>
 *     if (report.getStatus() == DeviceValidationReport.FURTHER_VALIDATION_REQUIRED) {</code>
 *         Application needs to tune to specific linkage service to
 *         get the DSMCC data for validation.<code>
 *       }
 *     }
 *   }
 * }</code>
 * Register the validation Listener
 * <code>DeviceValidationListenerImpl listener = new DeviceValidationListenerImpl();
 * devman.addDeviceValidationListener(listener);
 * 
 * public class DeviceConnectionListenerImpl implements
 * DeviceConnectionListener {
 * 
 * public void deviceStatusChanged(Device device, int deviceStatus)
 * {
 *   public void deviceStatusChanged(Device device, int deviceStatus) {
 *     if (deviceStatus == DeviceStatus.DEVICE_ATTACHED) {
 *       if (device.getType() == DeviceType.MASS_STORAGE) {</code>
 *          Display the icon that Storage device is connected<code>
 *       }
 *     } else if (device.getType() == DeviceStatus.DEVICE_DETACHED) {
 *       if (device.getType() == DeviceType.MASS_STORAGE) {</code>
 *         Display the icon that Storage device is disconnected</code>
 *       }
 *     }
 *   }
 * }
 * 
 * Register the device connection Listener
 * <code>DeviceConnectionListenerImpl connectionListener = new DeviceConnectionListenerImpl();
 * devman.addConnectionListener(connectionListener); </code>
 * 
 * Step 3: When application receives storage device validation notification,
 * it should do below mentioned steps to handle the Storage device validation.
 * 
 * Steps for validation :
 * (i)<b>Validation Started</b>
 *  If validation start notification has come.
 *  <code>if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED)</code>
 *  Display the Validation icon according to story board
 * 
 * (j)<b>Validation failed</b>
 *  If validation has failed, then Application should to get the actual reason
 *  for which validation has been failed.
 *  <code>if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED)
 *   {
 *     Device device = report.getDevice();
 *     DeviceValidationErrorCode errorCode = report.getErrorCode();
 *     if (device.getType() == DeviceType.MASS_STRORAGE)
 *     {
 *       int[] errorCode = ((StorageDeviceValidationErrorCode)errorCode).getErrorCode();
 *     }
 * 
 *   int loop;
 *   int errorReason;
 *   for (loop  = 0 ; loop < errorCode.len; loop++ )
 *   {
 *    switch(errorCode[loop]){
 *    case StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT:
 *      errorReason = StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT;
 *      break;
 *    case StorageDeviceValidationErrorCode.XTV_BIT_IS_NOT_SET:
 *      errorReason = StorageDeviceValidationErrorCode.XTV_BIT_IS_NOT_SET;
 *      break;
 *    case StorageDeviceValidationErrorCode.DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET:
 *      errorReason = StorageDeviceValidationErrorCode.DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET;
 *      break;
 *    case StorageDeviceValidationErrorCode.INVALID_SIZE:
 *      errorReason = StorageDeviceValidationErrorCode.INVALID_SIZE;
 *      break;
 *    case StorageDeviceValidationErrorCode.INVALID_BUS_SPEED:
 *      errorReason = StorageDeviceValidationErrorCode.INVALID_BUS_SPEED;
 *      break;
 *    default :
 *     break;
 *   }
 *   }</code>
 * 
 *   Display the respective reason why validation has failed.
 * 
 *   (K) Sub module of validation :<b>Validation Required Through DSMCC</b><br>
 *   If validation status has come as FURTHER_VALIDATION_REQUIRED
 *   Application needs to tune hard coded linkage type to download latest validation file
 *   from DSMCC carousel. Below is just an example : <br>
 * 
 *  <code>SIManager.getInstance().getLinkageService(TABLE_TYPE_NIT, 0xAA);
 *  StreamManager.getInstance().tune(); </code><br>
 * 
 *   Display Please wait screen because download of the file from DSMCC carousel might take time.
 *   If file is not received with-in specific time, validation will fail. If file is received,
 *   then Engine will compare the Product Id of device and product id from downloaded file.
 *   If product id has matched, the validation will be passed otherwise it will fail.
 * 
 *   (L) Sub module of validation :<b>validation Passed</b> <br>
 *   As the validation of device passed, now Application shall set the decide mode,
 *   that device will work as PVR disk or expansion disk. For DVRlite, device mode
 *   shall be set as PVR {@link com.nds.core.pluggable.device.StorageDeviceMode#PVR}
 *   <br>
 * 
 *    <code>device.setMode(StorageDeviceMode.PVR, true);</code> // DVRlite
 * 
 * </pre>
 */

public abstract class DeviceManager {

	private static DeviceManager _Instance = null;

	public static final boolean featureEnabled = true;

	/**
	 * Method to get the DeviceManager instance.
	 * 
	 * @return Object of DeviceManager class.
	 * @see com.nds.core.pluggable.device.DeviceManager
	 */
	public static DeviceManager getInstance() {
		//[FEATURE_PLUGGABLE_DEVICE_START]//
		if (featureEnabled) {
			if (_Instance == null) {
				_Instance = new DeviceManagerImpl();
			}
			return _Instance;
		} else
		//[FEATURE_PLUGGABLE_DEVICE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Register to listen for device Connection.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.DeviceConnectionListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void addConnectionListener(DeviceConnectionListener listener)
			throws IllegalArgumentException;

	/**
	 * De-Register the listener for device Connection.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.DeviceConnectionListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void removeConnectionListener(
			DeviceConnectionListener listener) throws IllegalArgumentException;

	/**
	 * Register to listen device validation notification.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.DeviceValidationListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null .
	 */
	public abstract void addDeviceValidationListener(
			DeviceValidationListener listener);

	/**
	 * De-Register the listener for device validation notification.
	 * 
	 * @param listener
	 * @see com.nds.core.pluggable.device.DeviceValidationListener
	 * 
	 * @exception IllegalArgumentException
	 *                if DeviceEventListner object is null.
	 */
	public abstract void removeDeviceValidationListener(
			DeviceValidationListener listener);

	/**
	 * Retrieve the device validation report for the device
	 * 
	 * @param device
	 * @see com.nds.core.pluggable.device.Device
	 * 
	 * @return DeviceValidationReport
	 * @see com.nds.core.pluggable.device.DeviceValidationReport
	 * 
	 * @exception IllegalArgumentException
	 *                If input device is null. * @exception STBException If
	 *                input device handle is invalid.
	 */
	public abstract DeviceValidationReport getValidationReport(Device device)
			throws STBException;

	/**
	 * Retrieve the list of devices which is connected by STB. Note: System
	 * supports only one device list at a time so Application should destroy the
	 * previous list trying to create new device list with different device
	 * filter.
	 * 
	 * If Application is caching the Device list then, On
	 * DEVICE_ATTACHED/DEVICE_DETACHED notification device list should be
	 * destroyed and it should be recreated
	 * 
	 * The Device list has to be destroyed if the system goes to freeze mode, as
	 * interactice application may need to create a device list.
	 * 
	 * @param filter
	 * @see com.nds.core.pluggable.device.DeviceFilter
	 * 
	 * @return DeviceList
	 * @see com.nds.core.pluggable.device.DeviceList
	 * 
	 * @exception ObjectNotCreatedException
	 *                if try to create new DeviceList list with out destroying
	 *                older DeviceList.
	 */
	public abstract DeviceList getDeviceList(DeviceFilter filter)
			throws ObjectNotCreatedException;

	/**
	 * To get Validation Mode <br>
	 * Application can call this method to know the Validation mode required
	 * while plugging device.
	 * 
	 * @throws STBException
	 *             Unable to read Data.
	 * @return {@link com.nds.core.pluggable.device.ValidationMode#DISABLE},
	 *         {@link com.nds.core.pluggable.device.ValidationMode#ENABLE}
	 */
	public abstract int getValidationMode() throws STBException;

	/**
	 * To Set Validation Mode <br>
	 * Application can call this method to Set the Validation mode.
	 * 
	 * @param validationMode
	 *            {@link com.nds.core.pluggable.device.ValidationMode#DISABLE},
	 *            {@link com.nds.core.pluggable.device.ValidationMode#ENABLE}
	 * 
	 * @throws IllegalArgumentException
	 *             If input parameter is Invaild.
	 * @throws STBException
	 *             Unable to write Data.
	 */
	public abstract void setValidationMode(int validationMode)
			throws IllegalArgumentException, STBException;

}

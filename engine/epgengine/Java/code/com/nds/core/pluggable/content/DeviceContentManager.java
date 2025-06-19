/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  DeviceContentManager.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;

/**
 * <p>
 * <code>DeviceContentManager</code> is the singleton class for brwosing the
 * content on the device.
 * </p>
 *
 * <p>
 * <code>DeviceContentManager</code> will provide the functionality to Browse
 * the content availalbe on the device and get information about the media
 * content. The system will have only one instance of the
 * <code>DeviceContentManager</code>
 * </p>
 *
 */
public abstract class DeviceContentManager {

	private static DeviceContentManager _Instance = null;

	/**
	 * Method returns Singleton DeviceContentManager handle for the application.
	 * Application can perform Browse operation using this.
	 *
	 * @return an Instance of the DeviceContentManager.
	 */

	public static DeviceContentManager getInstance() {
		if (_Instance == null) {
			_Instance = new DeviceContentManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to get the content list from a given device. <br>
	 *
	 * @param storageDevice
	 *            Object of StorageDevice - {@link com.nds.core.pluggable.device}
	 * @param Query
	 *            Object of ContentQuery -
	 *            {@link com.nds.core.pluggable.device.content.ContentQuery}
	 *
	 * @return content list <br>
	 *
	 * @throws DeviceException
	 *             if get Operation is failed
	 *             {@link DeviceException#OPERATION_FAILED}
	 * @throws ObjectNotCreatedException
	 *             if get Operation is failed
	 *             {@link ObjectNotCreatedException#NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY}
	 */
	public abstract DeviceContentList getDeviceContentList(Device storageDevice, ContentQuery query)
			throws DeviceException, ObjectNotCreatedException;

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

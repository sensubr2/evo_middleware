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
 *  File Name           :  DeviceContentManagerImpl.java
 *  Author              :  Sunil SH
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
 * <code>DeviceContentManagerImpl</code> is an implementation of
 * DeviceContentManager interface.
 * </p>
 */
public class DeviceContentManagerImpl extends DeviceContentManager {

	public DeviceContentList getDeviceContentList(Device storageDevice, ContentQuery query)
			throws DeviceException, ObjectNotCreatedException {
		return new DeviceContentListImpl(storageDevice, query);
	}

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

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
 *  File Name           :  Folder.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 *
 * <code>Folder</code> interface provides the folder details.
 *
 * @see {@link DeviceContentManager#getDeviceContentList()}
 */

public interface Folder extends Content {

	/**
	 * Returns true if this folder contains no media files.
	 *
	 * @return <code>true</code> if the folder is empty
	 */
	public boolean isEmpty();

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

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
 *  File Name           :  MediaFile.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import com.nds.core.pluggable.device.DeviceException;

/**
 *
 * <code>MediaFile</code> class provides the metadata of the media cotent of
 * type Video/Audio/Image.<br>
 *
 * @see {@link DeviceContentManager#getDeviceContentList()}
 */

public interface MediaFile extends Content {

	/**
	 * Method returns the http url path in String
	 *
	 * @return String
	 */
	 public String getHttpURLPath();

	/**
	 * Method returns the media content type in ContentFileType.
	 *
	 * @return int
	 */
	 public int getFileType();

	/**
	 * Method to get the Extended media file information. <br>
	 * This is applicable for {@link ContentType#CONTENT_TYPE_AUDIO_FILE} type only.
	 *
	 * @return Extended Media file object <br>
	 *         Note: Actual retrieval depends on availablity of this information.
	 *
	 * @throws DeviceException
	 *             if get Operation is not supported throw
	 *             {@link DeviceException#OPERATION_NOT_SUPPORTED}
	 */
	 public ExtendedMediaFile getExtendedMediaFile() throws DeviceException;

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

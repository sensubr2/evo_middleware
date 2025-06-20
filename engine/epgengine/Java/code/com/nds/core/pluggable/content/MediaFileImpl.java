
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
 *  File Name           :  MediaFileImpl.java
 *  Author              :  Sunil SH
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import java.util.Date;
import com.nds.core.pluggable.device.DeviceException;

/**
 * <p>
 * <code>MediaFileImpl</code> is an implementation of MediaFile interface.
 * </p>
 */
public class MediaFileImpl extends ContenImpl implements MediaFile {
	private int fileType;

	public String getHttpURLPath() {
		return natGetHttpURLPath(this.fileType, this.getName());
	}

	public int getFileType() {
		return fileType;
	}

	public ExtendedMediaFile getExtendedMediaFile() throws DeviceException {
		return new ExtendedMediaFile();
	}

    /* Native Methods */
	private static native String natGetHttpURLPath(int fileType, String name);
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

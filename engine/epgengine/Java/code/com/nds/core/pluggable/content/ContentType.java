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
 *  File Name           :  ContentType.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * Interface provides the Device content types.
 */
public interface ContentType {
	/**
	 * Media content type Folder.
	 */
	public final int CONTENT_TYPE_FOLDER = 4;

	/**
	 * Media content type File of type Audio.
	 */
	public final int CONTENT_TYPE_MEDIA_FILE = 8;
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

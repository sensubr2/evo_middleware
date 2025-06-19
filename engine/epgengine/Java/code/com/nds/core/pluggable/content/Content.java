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
 *  File Name           :  Content.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * <code>Content</code> is the basic interface that represents the device media
 * contents.
 *
 * <p>
 * <code>Content</code> defines the all possible media that can be available on
 * the Device storage. <br>
 * <code>Content</code> could be of following types:
 * <ol>
 * <li>Folder.</li>
 * <li>File Contents.</li>
 * <li>Image Contents.</li>
 * </ol>
 * <code>Content</code> could originate from:
 * <ol>
 * <li>Pluggable Device</li>
 * </ol>
 * </p>
 *
 */
public interface Content {

	/**
	 * Method returns the media content path.
	 *
	 * @return path
	 */
	public String getPath();

	/**
	 * Method returns the media content type.
	 *
	 * @return {@link com.nds.core.pluggable.device.content.ContentType}
	 */
	public int getType();

	/**
	 * Method Returns the name of the content.
	 *
	 * @return name of the content
	 */
	public java.lang.String getName();

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

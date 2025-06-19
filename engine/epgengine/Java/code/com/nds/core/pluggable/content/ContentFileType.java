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
 *  File Name           :  ContentFileType.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * Interface provides the Deivce content filter types.
 */
public interface ContentFileType {

	/**
	 * No Filter was applied.
	 */
	public static final int CONTENT_FILE_TYPE_NONE = 0x00;

	/**
	 * Filter to get video files of type MP4.
	 */
	public static final int CONTENT_FILE_TYPE_VIDEO_MP4 = 0x01;

	/**
	 * Filter to get video files of type AVI.
	 */
	public static final int CONTENT_FILE_TYPE_VIDEO_AVI = 0x02;

	/**
	 * Filter to get video files of type MKV.
	 */
	public static final int CONTENT_FILE_TYPE_VIDEO_MKV = 0x04;

	/**
	 * Filter to get video files of type FLV.
	 */
	public static final int CONTENT_FILE_TYPE_VIDEO_FLV = 0x08;

	/**
	 * Filter to get all video files.
	 */
	public static final int CONTENT_FILE_TYPE_VIDEO_ALL = CONTENT_FILE_TYPE_VIDEO_MP4 | CONTENT_FILE_TYPE_VIDEO_AVI | CONTENT_FILE_TYPE_VIDEO_MKV | CONTENT_FILE_TYPE_VIDEO_FLV;

	/**
	 * Filter to get audio files of type MP3.
	 */
	public static final int CONTENT_FILE_TYPE_AUDIO_MP3 = 0x100;

	/**
	 * Filter to get all audio files.
	 */
	public static final int CONTENT_FILE_TYPE_AUDIO_ALL = CONTENT_FILE_TYPE_AUDIO_MP3;

	/**
	 * Filter to get Image files of type JEPG.
	 */
	public static final int CONTENT_FILE_TYPE_IMAGE_JEPG = 0x10000;

	/**
	 * Filter to get Image files of type JPG.
	 */
	public static final int CONTENT_FILE_TYPE_IMAGE_JPG = 0x20000;

	/**
	 * Filter to get Image files of type PNG.
	 */
	public static final int CONTENT_FILE_TYPE_IMAGE_PNG = 0x40000;

	/**
	 * Filter to get all Image files.
	 */
	public static final int CONTENT_FILE_TYPE_IMAGE_ALL = CONTENT_FILE_TYPE_IMAGE_JEPG | CONTENT_FILE_TYPE_IMAGE_JPG | CONTENT_FILE_TYPE_IMAGE_PNG;

	/**
	 * Filter to get all files.
	 */
	public static final int CONTENT_FILE_TYPE_ALL = CONTENT_FILE_TYPE_VIDEO_ALL | CONTENT_FILE_TYPE_AUDIO_ALL | CONTENT_FILE_TYPE_IMAGE_ALL;

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//


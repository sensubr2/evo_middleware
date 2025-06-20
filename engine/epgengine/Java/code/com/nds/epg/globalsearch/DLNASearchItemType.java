//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  DLNASearchItemType.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

/**
 * <code>DLNASearchItemType</code> interface provides Application the DLNA Item
 * types which have to be searched.
 *
 * </p>
 */
public interface DLNASearchItemType {

	/**
	 * DLNA Item Type Invalid.
	 */
	public static final int DLNA_ITEM_TYPE_INVALID = 0x0000;

	/**
	 * DLNA Item Type DLNA_IMAGE_ITEM.
	 */
	public static final int DLNA_ITEM_TYPE_IMAGE = 0x0001;

	/**
	 * DLNA Item Type DLNA_AUDIO_ITEM.
	 */
	public static final int DLNA_ITEM_TYPE_AUDIO = 0x0002;

	/**
	 * DLNA Item Type DLNA_VIDEO_ITEM.
	 */
	public static final int DLNA_ITEM_TYPE_VIDEO = 0x0004;

	/**
	 * DLNA Item Type DLNA_PHOTO.
	 */
	public static final int DLNA_ITEM_TYPE_PHOTO = 0x0008;

	/**
	 * DLNA Item Type DLNA_MUSIC_TRACK.
	 */
	public static final int DLNA_ITEM_TYPE_MUSIC_TRACK = 0x0010;

	/**
	 * DLNA Item Type DLNA_AUDIO_BROADCAST.
	 */
	public static final int DLNA_ITEM_TYPE_AUDIO_BROADCAST = 0x0020;

	/**
	 * DLNA Item Type DLNA_AUDIO_BOOK.
	 */
	public static final int DLNA_ITEM_TYPE_AUDIO_BOOK = 0x0040;

	/**
	 * DLNA Item Type DLNA_VIDEO_BROADCAST.
	 */
	public static final int DLNA_ITEM_TYPE_VIDEO_BROADCAST = 0x0080;

	/**
	 * DLNA Item Type DLNA_MUSIC_VIDEOCLIP.
	 */
	public static final int DLNA_ITEM_TYPE_MUSIC_VIDEOCLIP = 0x0100;

	/**
	 * All supported DLNA Item and Container Types.
	 */
	public static final int DLNA_ITEM_TYPE_ALL = 0xFFFFFFFF;

}
//[FEATURE_GLOBAL_SEARCH_END]//

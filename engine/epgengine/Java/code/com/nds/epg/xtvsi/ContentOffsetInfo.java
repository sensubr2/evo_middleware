/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.xtvsi
 *  File Name           :  ContentOffsetInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *  Description         :  Interface to deal with content offsets
 *************************************************************************************/
package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.ContentOffsetInfoImpl;

/**
 * The ContentOffsetInfo provides the application with information about
 * the various types of content offset such as intro, summary, offset.
 * <p>
 */
public abstract class ContentOffsetInfo {

	/**
	 * Offset tag value used to specify the content introduction portion start point.
	 */
	public static final int OFFSET_INTRO_START        = 0x100;

	/**
	 * Offset tag value used to specify the content introduction portion end point.
	 */
	public static final int OFFSET_INTRO_END          = 0x101;

	/**
	 * Offset tag value used to specify the content summary portion start point.
	 */
	public static final int OFFSET_SUMMARY_START      = 0x102;

	/**
	 * Offset tag value used to specify the content summary portion end point.
	 */
	public static final int OFFSET_SUMMARY_END        = 0x103;

	/**
	 * Offset tag value used to specify the content credits information start point.
	 */
	public static final int OFFSET_CREDIT_INFO_START  = 0x104;

	/**
	 * Offset tag value used to specify the content credits information end point.
	 */
	public static final int OFFSET_CREDIT_INFO_END    = 0x105;

	/**
	 * Constant used to get maximum offsets used. This needs to be incremented
	 * depends on number of new offsets added.
	 */
	public static int MAX_OFFSETS_USED    = 6;
	private static ContentOffsetInfo _Instance = null;
	/**
	 * Method to create ContentOffsetInfo.
	 *
	 * @return void.
	 */
	public static ContentOffsetInfo[] getContentOffsetInfo(int numOffset) {
		ContentOffsetInfo[] content_offset_list = null;

		if((0 >= numOffset) && (MAX_OFFSETS_USED < numOffset)) {
			throw new IllegalArgumentException();
		}
		content_offset_list = new ContentOffsetInfoImpl[numOffset];

		for (int loopIndex = 0; loopIndex < numOffset; loopIndex++) {
			content_offset_list[loopIndex] = new ContentOffsetInfoImpl();
		}

		return content_offset_list;
	}

	/**
	 * Method to set the offset type.
	 *
	 * @return void.
	 */
	public abstract void setOffsetType(int offsetType);

	/**
	 * Method to get the offset type associated.
	 *
	 * @return offset type.
	 */
	public abstract int getOffsetType();

	/**
	 * Method to set the offset value in msec.
	 *
	 * @return void.
	 */
	public abstract void setOffsetValue(int offsetValue);

	/**
	 * Method to get the offset value.
	 *
	 * @return offset value in seconds.
	 */
	public abstract int getOffsetValue();
}


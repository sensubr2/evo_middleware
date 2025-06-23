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
 *  File Name           :  ContentSort.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * Interface provides the Device content sort types.
 *
 * @see {@link DeviceContentManager#getDeviceContentList()}
 */

public interface ContentSort {
	/**
	 * Sort Order - NONE
	 */
	public static final byte SORT_ORDER_NONE = 0;

	/**
	 * Sort Order - Ascending
	 */
	public static final byte SORT_ORDER_ASCENDING = 1;

	/**
	 * Sort Order - Descending
	 */
	public static final byte SORT_ORDER_DESCENDING = 2;

	/**
	 * Constant for sort type NONE.
	 */
	public static final int SORT_TYPE_NONE = 0;

	/**
	 * Constant for sorting results based on Title.
	 */
	public static final int SORT_TYPE_TITLE = 1;

	/**
	 * Constant for sorting results based on start time.
	 */
	public static final int SORT_TYPE_START_TIME = 2;
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.system                                   *
 *  File Name           :  SubtitleTrackFilter.java                             *
 *  Author              :  Devendhiran Subbaiah                                 *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various filter for Subtitle   *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.stream;

import com.nds.core.epg.stream.SubtitleTrackFilterImpl;

/**
 * <code>SubtitleTrackFilter</code> provides an interface for the Subtitle
 * Filter that is to be set while retrieving the Subtitle track list.
 */
public abstract class SubtitleTrackFilter {

	/**
	 * Subtitle Track Mask to get all the available types of subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_ALL = 0xFF;

	/**
	 * Subtitle Track Mask to get DVB Subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE = 0x01;

	/**
	 * Subtitle Track Mask to get VBI Subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_VBI_SUBTITLE = 0x02;

	/**
	 * Subtitle Track Mask to get TeleText Subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE = 0x04;

	/**
	 * Subtitle Track Mask to get Closed Caption 608 types.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608 = 0x08;

	/**
	 * Subtitle Track Mask to get Closed Caption 708 types.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708 = 0x10;

	/**
	 * Subtitle Track Mask to get SCTE27 Subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE = 0x20;

	/**
	 * Subtitle list type to query all available.
	 */
	public static final int SUBTITLE_LIST_TYPE_ALL = 0x01;

	/**
	 * Subtitle list type to query unique list based on name.
	 */
	public static final int SUBTITLE_LIST_TYPE_UNIQUE = 0x02;

	/**
	 * Subtitle type Mask to get all available.
	 */
	public static final int SUBTITLE_TYPE_MASK_ALL = 0xFF;

	/**
	 * Subtitle type Mask to get which are all marked NONE.
	 */
	public static final int SUBTITLE_TYPE_MASK_NONE = 0x01;

	/**
	 * Subtitle type Mask to get Normal Subtitles.
	 */
	public static final int SUBTITLE_TYPE_MASK_NORMAL = 0x02;

	/**
	 * Subtitle type Mask to get Subtitle with Hard of Hearing.
	 */
	public static final int SUBTITLE_TYPE_MASK_HARD_OF_HEARING = 0x04;

	/**
	 * To get the filter object
	 */
	static public SubtitleTrackFilter getSubtitleTrackFilter() {
		return new SubtitleTrackFilterImpl();
	}

	/**
	 * Method returns the list type set to the SubtitleTrackFilter. <br>
	 * It could be one of {@link #SUBTITLE_LIST_TYPE_ALL},
	 * {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 * 
	 * @return the listType
	 */
	public abstract int getListType();

	/**
	 * Method sets the list type for SubtitleTrackList. It could be one of
	 * {@link #SUBTITLE_LIST_TYPE_ALL}, {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 * 
	 * @param void
	 * 
	 * @throws IllegalArgumentException
	 *             If the listType received other than
	 *             {@link #SUBTITLE_LIST_TYPE_ALL},
	 *             {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 * 
	 */
	public abstract void setListType(int listType);

	/**
	 * Method returns the track type set to the SubtitleTrackFilter. <br>
	 * It could be one of {@link #SUBTITLE_TRACK_TYPE_MASK_ALL} Or combination of below.<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608}.
	 * 
	 * @return the trackTypeMask
	 */
	public abstract int getTrackTypeMask();

	/**
	 * Method sets the trackTypeMask for SubtitleTrackList. <br>
	 * It could be one of {@link #SUBTITLE_TRACK_TYPE_MASK_ALL} Or combination of below.<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608}.
	 * 
	 * @param void
	 * 
	 * @throws IllegalArgumentException
	 *             If the trackTypeMask received other than mentioned above.
	 * 
	 */
	public abstract void setTrackTypeMask(int trackTypeMask);

	/**
	 * Method returns the list sub type set to the SubtitleTrackFilter.<br>
	 * It could be one of {@link #SUBTITLE_TYPE_MASK_ALL} Or combination of below.<br>
	 * {@link #SUBTITLE_TYPE_MASK_NONE}, <br>{@link #SUBTITLE_TYPE_MASK_NORMAL},<br>
	 * {@link #SUBTITLE_TYPE_MASK_HARD_OF_HEARING}.
	 * 
	 * @return the subTypeMask
	 */
	public abstract int getListSubTypeMask();

	/**
	 * Method sets the list sub type for SubtitleTrackList. <br>
	 * It could be one of {@link #SUBTITLE_TYPE_MASK_ALL} Or combination of below.<br>
	 * {@link #SUBTITLE_TYPE_MASK_NONE}, <br>{@link #SUBTITLE_TYPE_MASK_NORMAL},<br>
	 * {@link #SUBTITLE_TYPE_MASK_HARD_OF_HEARING}.
	 * 
	 * @param void
	 * 
	 * @throws IllegalArgumentException
	 *             If the subTypeMask received other than other than mentioned
	 *             above.
	 * 
	 */
	public abstract void setListSubTypeMask(int subTypeMask);
}

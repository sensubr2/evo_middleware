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
 *  Task/Module Name    :  com.nds.core.epg.stream                              *
 *  File Name           :  SubtitleTrackFilterImpl.java                         *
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
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.stream.SubtitleTrackFilter;

/**
 * <p>
 * <code>SubtitleTrackFilterImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>SubtitleTrackFilterImpl</code> will implements the
 * <code>SubtitleTrackFilter</code> interface.
 * </p>
 * 
 */
public class SubtitleTrackFilterImpl extends SubtitleTrackFilter {

	private int listType;

	private int trackTypeMask;

	private int subTypeMask;

	/**
	 * Method returns the list type set to the SubtitleTrackFilter. It could be
	 * one of {@link #SUBTITLE_LIST_TYPE_ALL}, {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 *
	 * @return the listType
	 */
	public int getListType() {
		return this.listType;
	}

	/**
	 * Method sets the list type for SubtitleTrackList. It could be
	 * one of {@link #SUBTITLE_LIST_TYPE_ALL}, {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 * 
	 * @param void
	 *
	 * @throws IllegalArgumentException
	 *             If the listType received other than
	 *             {@link #SUBTITLE_LIST_TYPE_ALL},
	 *             {@link #SUBTITLE_LIST_TYPE_UNIQUE}.
	 *
	 */
	public void setListType(final int listType) {
		if ((listType != SUBTITLE_LIST_TYPE_ALL) &&
		    (listType != SUBTITLE_LIST_TYPE_UNIQUE)) {
			throw new IllegalArgumentException();
		}
		this.listType = listType;
	}

	/**
	 * Method returns the track type set to the SubtitleTrackFilter.
	 * 
	 * @return the trackTypeMask It could be one of
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_ALL}, <br>
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE},<br>
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE}, <br>
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE},<br>
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708}, <br>
	 *         {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608}.
	 */
	public int getTrackTypeMask() {
		return this.trackTypeMask;
	}

	/**
	 * Method sets the trackTypeMask for SubtitleTrackList. <br>
	 * It could be one of {@link #SUBTITLE_TRACK_TYPE_MASK_ALL}, <br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE}, <br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE},<br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708}, <br>
	 * {@link #SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608}.
	 * 
	 * @param void
	 * 
	 * @throws IllegalArgumentException
	 *             If the trackTypeMask received other than mentioned above.
	 * 
	 */
	public void setTrackTypeMask(final int trackTypeMask) {
		if ((trackTypeMask != SUBTITLE_TRACK_TYPE_MASK_ALL) &&
			((trackTypeMask < SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE) ||
			(trackTypeMask > (SUBTITLE_TRACK_TYPE_MASK_DVB_SUBTITLE |
				SUBTITLE_TRACK_TYPE_MASK_TELETEXT_SUBTITLE |
				SUBTITLE_TRACK_TYPE_MASK_SCTE27_SUBTITLE |
				SUBTITLE_TRACK_TYPE_MASK_EIA_CC_708 |
				SUBTITLE_TRACK_TYPE_MASK_EIA_CC_608)))) {
			throw new IllegalArgumentException();
		}
		this.trackTypeMask = trackTypeMask;
	}

	/**
	 * Method returns the list sub type set to the SubtitleTrackFilter. <br>
	 * It could be one of {@link #SUBTITLE_SUB_TYPE_MASK_ALL}, <br>
	 * {@link #SUBTITLE_SUB_TYPE_MASK_NORMAL},<br>
	 * {@link #SUBTITLE_SUB_TYPE_MASK_HARD_OF_HEARING}.
	 * 
	 * @return the subTypeMask
	 */
	public int getListSubTypeMask() {
		return this.subTypeMask;
	}

	/**
	 * Method sets the list sub type for SubtitleTrackList. <br>
	 * It could be one of {@link #SUBTITLE_TYPE_MASK_ALL}, <br>
	 * {@link #SUBTITLE_TYPE_MASK_NORMAL},<br>
	 * {@link #SUBTITLE_TYPE_MASK_HARD_OF_HEARING}.
	 * 
	 * @param void
	 * 
	 * @throws IllegalArgumentException
	 *             If the subTypeMask received other than
	 *             {@link #SUBTITLE_TYPE_MASK_ALL}.
	 * 
	 */
	public void setListSubTypeMask(final int subTypeMask) {
		if ((subTypeMask != SUBTITLE_TYPE_MASK_ALL) &&
			((subTypeMask < SUBTITLE_TYPE_MASK_NONE) ||
			(subTypeMask > (SUBTITLE_TYPE_MASK_NONE |
				SUBTITLE_TYPE_MASK_NORMAL |
				SUBTITLE_TYPE_MASK_HARD_OF_HEARING)))) {
			throw new IllegalArgumentException();
		}
		this.subTypeMask = subTypeMask;
	}
}


/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  SubtitleTrack.java    									*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

import com.nds.epg.appbase.ListIterator;

/**
 * <p>
 * SubtitleTracks interface is used to iterate over the set of available
 * Subtitle tracks for a given stream.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default Subtitle
 * track at the top.
 * 
 * By iterating over the list the user can identify all the Subtitle tracks and
 * override the default Subtitle track for the current event. At the end of the
 * event the Subtitle track will return to the system default.
 * </p>
 * <p>
 * The default Subtitle track will always be the first item in the list.
 * </p>
 * 
 * @see ListIterator
 */
public interface SubtitleTrack extends Track {

	/**
	 * Subtitle track type for DVB_SUBTITLE. This corresponds
	 * to the standard DVB subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_DVB_SUBTITLE = 0;

	/**
	 * Subtitle track type for VBI data. The data is directly given to the TV's
	 * for display.
	 */
	public static final int SUBTITLE_TRACK_TYPE_VBI = 1;

	/**
	 * Subtitle track type TeleText subtitle. The subtitle data will be
	 * transmitted in the Teletext Magazine page.
	 */
	public static final int SUBTITLE_TRACK_TYPE_TTXT = 2;

	/**
	 * Subtitle track type for Closed Caption EIA 608 standard. These captions
	 * will be referred as CC1, CC2, CC3, CC4.
	 */
	public static final int SUBTITLE_TRACK_TYPE_EIA_CC_608 = 3;

	/**
	 * Subtitle track type for Closed Caption EIA 708 standard. These captions
	 * are customizable for colours, fonts etc.
	 */
	public static final int SUBTITLE_TRACK_TYPE_EIA_CC_708 = 4;

	/**
	 * Subtitle track type SCTE27 subtitles.
	 */
	public static final int SUBTITLE_TRACK_TYPE_SCTE27_SUBTITLE = 5;

	/**
	 * Subtitle type None/Not defined.
	 */
	public static final int SUBTITLE_TYPE_NONE = 0x00;

	/**
	 * Subtitle type Normal.
	 */
	public static final int SUBTITLE_TYPE_NORMAL = 0x01;

	/**
	 * Subtitle type Hard of Hearing.
	 */
	public static final int SUBTITLE_TYPE_HARD_OF_HEARING = 0x02;

	/**
	 * This method returns the type of the Subtitle track. The different types
	 * of Subtitle tracks are defined in this interface.
	 * 
	 * @return An integer representing the type of the track.
	 */
	public int getSubtitleTrackType();

	/**
	 * This method returns the type of the Subtitle.
	 * 
	 * @return An integer representing the subtitle types. <br>
	 *         It can be any of the below, {@link #SUBTITLE_TYPE_NONE}, <br>
	 *         {@link #SUBTITLE_TYPE_NORMAL},<br>
	 *         {@link #SUBTITLE_TYPE_HARD_OF_HEARING}<br>
	 */
	public int getSubtitleType();
}

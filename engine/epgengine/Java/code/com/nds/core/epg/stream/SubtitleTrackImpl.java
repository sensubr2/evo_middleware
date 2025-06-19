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
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  SubtitleTrackImpl.java    								*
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

//[FEATURE_ALL_SUBTITLING_SERVICES_START]//

package com.nds.core.epg.stream;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.stream.LanguageOverrideFilter;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.SubtitleTrack;

/**
 * Implementation of the SubtitleTrack interface
 */
public class SubtitleTrackImpl extends TrackImpl implements SubtitleTrack {

	/* Value of constant is mapped to CT_SUBTITLES macro expose from CORE */
	private static final int COMPONENT_TYPE_SUBTITLE = 3;

	private int subtitleType;

	SubtitleTrackImpl(final int index, final int xConnection) {

		this.index = index;
		this.xConn = xConnection;
		this.iso639lang = new String();

		// Populate the Object in the Native layer
		if (natInitaliseSubtitleTrack(this) == JNI.ERROR) {
			throw new NoSuchElementException(
					"Not able to create the Subtitle Track");
		}
	}

	/**
	 * Overrides the user selected Subtitletrack and sets it to this one. The
	 * override only lasts as long as the current event.
	 */
	public void setAsActive() throws StreamException {

		if (natSetSubtitleTrackActive(index, xConn) == JNI.ERROR) {
			throw new StreamException(StreamException.SUBTITLE_TRACK_SET_FAILED,
					"Not able to set subtitle track as active");
		}
		// set is Active = true
		isActive = 1;
	}

	/**
	 * This method returns the type of the Subtitle track. The different types
	 * of Subtitle tracks are defined in this interface.
	 * 
	 * @return An integer representing the type of the track.
	 * @see SubtitleTrackTypes
	 */
	public int getSubtitleTrackType() {
		return trackType;
	}

	public int getSubtitleType() {
		return subtitleType;
	}

	/**
	 * API can be used to override the language for subtitle components. Sets
	 * the preference language based on Index/type. This will essentially be
	 * used only for multiple subtitles languages available in the stream.
	 * Interfaces available under LanguageOverrideFilter can be called by the
	 * application to set the language override criteria.
	 * 
	 * @param langFilter -
	 *            override language filter object. Application need to create a
	 *            Language filter and has to set all the required field to
	 *            override the language.
	 * 
	 * @throws InvalidParameterException -
	 *             if langFilter in null.
	 * @throws StreamException
	 *             If failed to override the requested language.
	 */

	public void overrideActiveLanguage(final LanguageOverrideFilter langFilter)
			throws InvalidParameterException, StreamException {
		if (langFilter == null) {
			throw new InvalidParameterException(0, "Lanugage filter is null");
		} else {
			if (langFilter.getTrackType() < SUBTITLE_TRACK_TYPE_DVB_SUBTITLE
					&& langFilter.getTrackType() > SUBTITLE_TRACK_TYPE_DVB_SUBTITLE) {
				throw new InvalidParameterException(0,
						"Invalid audio track Type");
			} else {
				overrideActiveLanguage(COMPONENT_TYPE_SUBTITLE, langFilter);
			}
		}
	}

	public DVBString getDescription() {
		return getDescription(COMPONENT_TYPE_SUBTITLE, this.componentTag, this.xConn);
	}
	
	/* ****** Native methods ******* */

	 private static native int natSetSubtitleTrackActive(
	 			int index, int xConnection);

	 private static native int natInitaliseSubtitleTrack(
			SubtitleTrackImpl SubtitleTrack);
}

//[FEATURE_ALL_SUBTITLING_SERVICES_END]//


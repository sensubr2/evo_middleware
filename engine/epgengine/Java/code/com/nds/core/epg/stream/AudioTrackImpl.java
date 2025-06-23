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
 *  File Name           :  AudioTrackImpl.java    								*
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

package com.nds.core.epg.stream;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.stream.AudioTrack;
import com.nds.epg.stream.LanguageOverrideFilter;
import com.nds.epg.stream.StreamException;

/**
 * Implementation of the AudioTrack interface
 */
public class AudioTrackImpl extends TrackImpl implements AudioTrack {

	/* Audio component Type */
	private static final int COMPONENT_TYPE_AUDIO = 1;

	/**
	 * constructor that creates an audio track at the given index in the list.
	 * 
	 * @param index
	 */
	AudioTrackImpl(final int index, final int xConnection) {

		this.index = index;
		this.xConn = xConnection;
		this.iso639lang = new String();
		this.componentTag = INVALID_COMPONENT_TAG;
		this.trackComponentType = AUDIO_COMPONENT_TYPE_NONE;

		// Populate the Object in the Native layer
		if (natInitaliseAudioTrack(this) == JNI.ERROR) {
			throw new NoSuchElementException(
					"Not able to create the Audio Track");
		}
	}

	/**
	 * Overrides the user selected audiotrack and sets it to this one. The
	 * override only lasts as long as the current event.
	 */
	public void setAsActive() throws StreamException {

		if (natSetAudioTrackActive(index, this.xConn) == JNI.ERROR) {
			throw new StreamException(StreamException.AUDIO_TRACK_SET_FAILED,
					"Not able to set Audio track as active");
		}
		isActive = 1;
	}

	/**
	 * This function returns the type of the audio track. The different types of
	 * audio tracks are define in AudioTrackTypes interface.
	 * 
	 * @return An integer representing the type of the track.
	 * @see AudioTrackTypes
	 */
	public int getAudioTrackType() {
		return trackType;
	}

	/**
	 * API can be used to override the language for audio components. Sets the
	 * preference language based on Index/type. This will essentially be used
	 * only for multiple audio languages available in the stream. Interfaces
	 * available under LanguageOverrideFilter can be called by the application
	 * to set the language override criteria.
	 * 
	 * @param langFilter
	 *            - override language filter object. Application need to create
	 *            a Language filter and has to set all the required field to
	 *            override the language.
	 * 
	 * @throws InvalidParameterException
	 *             - if langFilter in null.
	 * @throws StreamException
	 *             If failed to override the requested language.
	 */
	public void overrideActiveLanguage(final LanguageOverrideFilter langFilter)
			throws InvalidParameterException, StreamException {

		if (langFilter == null) {
			throw new InvalidParameterException(0, "Lanugage filter is null");
		} else {
			if (langFilter.getTrackType() < NO_AUDIO
					&& langFilter.getTrackType() > AUDIO_TYPE_MPEG_FOUR_AAC) {
				throw new InvalidParameterException(0,
						"Invalid audio track Type");
			} else {
				overrideActiveLanguage(COMPONENT_TYPE_AUDIO, langFilter);
			}
		}
	}

	public DVBString getDescription() {
		return getDescription(COMPONENT_TYPE_AUDIO, this.componentTag,
				this.xConn);
	}

	public int getComponentType() {
		return trackComponentType;
	}

	/* ****** Native methods ******* */

	private static native int natSetAudioTrackActive(int index, int xConn);

	private static native int natInitaliseAudioTrack(AudioTrackImpl audioTrack);
}

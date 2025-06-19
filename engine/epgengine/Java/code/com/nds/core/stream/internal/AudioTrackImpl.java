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
 *  Author              :  Sreejit R	                                    	*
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

package com.nds.core.stream.internal;

//[FEATURE_IXTV_START]//
import java.util.NoSuchElementException;
import com.nds.core.stream.StreamException;
import com.nds.core.stream.AudioTrack;
/**
 * Implementation of the AudioTrack interface
 */
public class AudioTrackImpl implements AudioTrack {

		protected static final int INVALID_COMPONENT_TAG = 0xFFFF;
		
		/**
		 * ISO639 Language code of the track
		 */
		protected String iso639lang;

		/**
		 * The index at which the track is in the audio track list
		 */
		protected int index;

		/**
		 * The Xconnection for which the track is associated
		 */
		protected int xConn;

		/**
		 * Is the given track active
		 */
		protected int isActive;

		/**
		 * track type
		 */
		protected int trackType;

	    /**
	     * Component tag used to identify the each component across SI table.
	     */
	    protected int componentTag;

	    /**
	    * Track component type.
	    */
	    protected int trackComponentType;
	
	/**
	 * constructor that creates an audio track at the given index in the list.
	 *
	 * @param index
	 */
	public AudioTrackImpl(final int index, final int xConnection) {
	

		// Populate the Object in the Native layer
		this.index = index;
		this.xConn = xConnection;
		this.iso639lang = new String();
		this.componentTag = INVALID_COMPONENT_TAG;
		this.trackComponentType = AUDIO_COMPONENT_TYPE_NONE;
		if (natInitaliseAudioTrack(this) == -1) {
			throw new NoSuchElementException(
					"Not able to create the Audio Track");
		}
	}

	/**
	 * Overrides the user preferences and sets the current track as
	 * the active track. The override is applicable only for the current event.
	 * that is being played
	 * @throws StreamException
	 *         when setting the track active has failed
	 */
	 
	public void setAsActive() throws StreamException {

		if (natSetAudioTrackActive(index, this.xConn) == -1) {
			throw new StreamException(StreamException.AUDIO_TRACK_SET_FAILED,
					"Not able to set Audio track as active");
		}
		isActive = 1;
	}

	/**
	 * This function returns the type of the audio track.
	 * 
	 * @return An integer representing the type of the audio track.
	 * 
	 */
	public int getAudioTrackType() {
		return trackType;
	}

	/**
	 * This function returns the component type of the audio track.
	 * 
	 * @return An integer representing the component type of the audio track.
	 * @see AudioTrack#AUDIO_COMPONENT_TYPE_DUAL_MONO
	 * @see AudioTrack#AUDIO_COMPONENT_TYPE_SINGLE_MONO
	 * 
	 */
	public int getComponentType() {
		return trackComponentType;
	}

    	/**
	* Get ISO639 language of the track.
	*
	* @return The ISO639 language code defining the language for the current
	*           track.
	*/
	public String getLanguage() {
		return this.iso639lang;
	}


	/**
	 * <p>
	 * Core automatically selects one of the audio tracks to play, this function
	 * returns true if this is that audio track.
	 * </p>
	 *
	 * @return true if the current track is the default track.
	 */
	public boolean isDefault() {
		return (index == 0);
	}

	/**
	 * <p>
	 * Only one audio track can be playing at a time, this function returns true
	 * if this is that audio track.
	 * </p>
	 * <p>
	 * Note, normally this would be the same track as the default one but will
	 * be different if the user has already overriden the selection.
	 * </p>
	 *
	 * @return true if the current track is the current active track.
	 */
	public boolean isActive() {
		return (isActive > 0);
	}

	/* ****** Native methods ******* */

	 private static native int natSetAudioTrackActive(int index,
			int xConn);

	 private static native int natInitaliseAudioTrack(
			AudioTrackImpl audioTrack);
}
//[FEATURE_IXTV_END]//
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
 *  File Name           :  AudioTrack.java    									*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

/**
 * <p>
 * AudioTracks interface is used to operate over the set of available audio
 * tracks for a given Stream.
 * </p>
 */
public interface AudioTrack extends Track {
	
	public static final int NO_AUDIO = 0;
	
	/**
	 * Audio track type for MPEG_ONE audio.
	 */
	public static final int AUDIO_TRACK_TYPE_MPEG_ONE_AUDIO = 1;

	/**
	 * Audio track type for MPEG_TWO audio.
	 */
	public static final int AUDIO_TRACK_TYPE_MPEG_TWO_AUDIO = 2;

	/**
	 * Audio track type for MPEG_FOUR audio.
	 */
	public static final int AUDIO_TRACK_TYPE_MPEG_FOUR_AUDIO = 3;

	/**
	 * Audio track type for AC3 audio.
	 */
	public static final int AUDIO_TRACK_TYPE_AC3_AUDIO = 4;

	/**
	 * Audio track type for AC3 plus audio.
	 */
	public static final int AUDIO_TRACK_TYPE_AC3_PLUS_AUDIO = 5;

	/**
	 * Audio type mpeg two AAC
	 */
	public static final int AUDIO_TYPE_MPEG_TWO_AAC = 6;

	/**
	 * Audio type mpeg four AAC
	 */
	public static final int AUDIO_TYPE_MPEG_FOUR_AAC = 7;


    /**
	 * List of Audio component type enum values. this should be syn with Engine
	 * enum values.
	 */
	public static final int AUDIO_COMPONENT_TYPE_NONE = 0x00;

	public static final int AUDIO_COMPONENT_TYPE_SINGLE_MONO = 0x01;

	public static final int AUDIO_COMPONENT_TYPE_DUAL_MONO = 0x02;

	public static final int AUDIO_COMPONENT_TYPE_STEREO = 0x03;

	public static final int AUDIO_COMPONENT_TYPE_MULTI_LINGUAL_CHANNEL = 0x04;

	public static final int AUDIO_COMPONENT_TYPE_SURROUND_SOUND = 0x05;

	public static final int AUDIO_COMPONENT_TYPE_VISUALLY_IMPAIRED = 0x06;

	public static final int AUDIO_COMPONENT_TYPE_HARD_OF_HEARING = 0x07;

	public static final int AUDIO_COMPONENT_TYPE_REC_MIXED_SUPPL_AUDIO = 0x08;

	/**
	 * This function returns the type of the audio track.
	 * 
	 * @return An integer representing the type of the audio track.
	 * 
	 */
	public int getAudioTrackType();

	/**
	 * This function returns the component type of the audio track.
	 * 
	 * @return An integer representing the component type of the audio track.
	 * @see AudioTrack#AUDIO_COMPONENT_TYPE_DUAL_MONO
	 * @see AudioTrack#AUDIO_COMPONENT_TYPE_SINGLE_MONO
	 * 
	 */
	public int getComponentType();
}

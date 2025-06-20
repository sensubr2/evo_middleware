/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  LanguageOverrideFilter.java          				*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *  Description         :  Interface to deal with override languages	        *
 *                      :                                                      	*
 ****************************************************************************** */
package com.nds.epg.stream;

import com.nds.core.epg.stream.LanguageOverrideFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code>LanguageOverrideFilter</code> provides interfaces to override
 * language for current decoding event. These interfaces can be called by the
 * application to select a component by index or by type to select override
 * language. These can be used for the audio or subtitle selection.
 */
public abstract class LanguageOverrideFilter {

	/**
	 * Selection criteria for component override is none.
	 */
	public static final int COMPONENT_OVERRIDE_SELECTION_NONE = 0;

	/**
	 * Selection criteria for component override by Index.
	 */
	public static final int COMPONENT_OVERRIDE_SELECTION_BY_INDEX = 1;

	/**
	 * Selection criteria for component override by type.
	 */
	public static final int COMPONENT_OVERRIDE_SELECTION_BY_TYPE = 2;

	/**
	 * Maximum length for ISO language code.
	 */
	public static final int ISO_LANG_CODE_STR_LENGTH = 3;

	/**
	 * Method returns the instance of language override filter with default
	 * value.
	 * 
	 * @return LanguageOverrideFilter Object
	 */
	static public LanguageOverrideFilter getLanguageOverrideFilter() {
		return new LanguageOverrideFilterImpl();
	}

	/**
	 * Set different component track type for that language need to be
	 * overriden.Presently API supports audio and subtitles components only.
	 * 
	 * @param trackType
	 *            <p>
	 *            1.If component selected for language overrideen is AUDIO . The
	 *            preference can be one of the following:-
	 *            {@link com.nds.epg.stream.AudioTrack#NO_AUDIO} or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TRACK_TYPE_MPEG_ONE_AUDIO}
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TRACK_TYPE_MPEG_TWO_AUDIO}
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TRACK_TYPE_MPEG_FOUR_AUDIO}
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TRACK_TYPE_AC3_AUDIO}
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TRACK_TYPE_AC3_PLUS_AUDIO}
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TYPE_MPEG_TWO_AAC},
	 *            or
	 *            {@link com.nds.epg.stream.AudioTrack#AUDIO_TYPE_MPEG_FOUR_AAC}
	 *            </p>
	 *            <p>
	 *            2.If component selected for language overrideen is SUBTITLE.
	 *            The preference can be one of the following:-
	 *            {@link com.nds.epg.stream.SubtitleTrack#SUBTITLE_TRACK_TYPE_DVB_SUBTITLE}
	 *            or
	 *            {@link com.nds.epg.stream.SubtitleTrack#SUBTITLE_TRACK_TYPE_TTXT}
	 *            </p>
	 */

	public abstract void setTrackType(int trackType);

	/**
	 * Get the Track type set by application.
	 * 
	 * @return track type
	 */
	public abstract int getTrackType();

	/**
	 * Set the language code for the component that need to be override.
	 * 
	 * @param isoLang
	 *            The ISO language code string.
	 * @throws InvalidParameterException
	 *             In case of Invalid language ISO code
	 */
	public abstract void setLanguageCode(String isoLang)
			throws InvalidParameterException;

	/**
	 * Set the selction type for component that need to overriden.presently
	 * interface supports two selection.
	 * <p>
	 * 1. Override the component selected by Type.
	 * </p>
	 * <p>
	 * 2. Override the component selected by Index.
	 * </p>
	 * In this case application need to set the Index for that language need to
	 * be overriden.
	 * 
	 * @param overridenSelectionType
	 *            The 'overridenSelectionType' selection criteria for language
	 *            override. The preference can be one of the following:-
	 *            <p>
	 *            1. COMPONENT_OVERRIDE_SELECTION_NONE,
	 *            </p>
	 *            <p>
	 *            2. COMPONENT_OVERRIDE_SELECTION_BY_INDEX,
	 *            </p>
	 *            <p>
	 *            3. COMPONENT_OVERRIDE_SELECTION_BY_TYPE,
	 *            </p>
	 *            The ISO language code string.
	 * @throws InvalidParameterException
	 *             In case of Invalid overridenSelectionType
	 */
	public abstract void setComponentOverrideSelction(int overridenSelectionType)
			throws InvalidParameterException;

	/**
	 * Set the selection index for the component that need to be override.
	 * 
	 * @param selectionIndex
	 *            The selection index for component for that languagae need to
	 *            be override.
	 * @throws InvalidParameterException
	 *             In case of Invalid [negative range] index value.
	 */
	public abstract void setIndex(int selectionIndex)
			throws InvalidParameterException;
}

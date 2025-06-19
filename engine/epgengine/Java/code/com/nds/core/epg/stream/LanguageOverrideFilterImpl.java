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
 *  File Name           :  LanguageOverrideFilterImpl.java           			*
 *  Author              :  SHIV KEDIA 											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with override components langauage	*
 ***************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.LanguageOverrideFilter;

/**
 * <p>
 * <code>LanguageOverrideFilterImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>LanguageOverrideFilterImpl</code> will implements the
 * <code>LanguageOverrideFilter</code> interface.
 * </p>
 * 
 */
public class LanguageOverrideFilterImpl extends LanguageOverrideFilter {

	/* ISO language code */
	private String isoLang;

	/* Component track type */
	int trackType;

	/* selction type */
	private int overridenSelectionType;

	/* selection index if selction type is base on Index */
	private int index;

	public LanguageOverrideFilterImpl() {
		this.trackType = -1;
		this.overridenSelectionType = -1;
		this.isoLang = null;
		this.index = -1;
	}

	/**
	 * Set different component type for that language need to be
	 * overriden.Presently API supports audio and subtitles components only.
	 * 
	 * @param trackType
	 *            The 'trackType' track type. 1.If component selected for
	 *            language overrideen is AUDIO . The preference can be one of
	 *            the following:- {@link com.nds.epg.stream.AudioTrack#NO_AUDIO}
	 *            or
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
	 * 
	 *            2.If component selected for language overrideen is SUBTITLE.
	 *            The preference can be one of the following:-
	 *            {@link com.nds.epg.stream.SubtitltTrack# SUBTITLE_TRACK_TYPE_DVB_SUBTITLE}
	 *            or
	 *            {@link com.nds.epg.stream.SubtitltTrack# SUBTITLE_TRACK_TYPE_TTXT}
	 */
	public void setTrackType(final int trackType) {

		this.trackType = trackType;

	}

	public int getTrackType() {
		return this.trackType;
	}

	/**
	 * Set the language code for the component that need to be override.
	 * 
	 * As per the ISO Part-2, the language code can be in 3-character and in
	 * part-1 the language code can be of 2-character too. so, we are handling
	 * both cases.
	 * 
	 * @param isoLang
	 *            The ISO language code string.
	 * @throws InvalidParameterException
	 *             In case of Invalid language ISO code
	 */
	public void setLanguageCode(final String isoLang)
			throws InvalidParameterException {
		if (isoLang == null || (isoLang.length() != 2 && isoLang.length() != 3)) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		}
		this.isoLang = isoLang;
	}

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
	public void setComponentOverrideSelction(final int overridenSelectionType)
			throws InvalidParameterException {
		switch (overridenSelectionType) {
		case COMPONENT_OVERRIDE_SELECTION_NONE:
		case COMPONENT_OVERRIDE_SELECTION_BY_INDEX:
		case COMPONENT_OVERRIDE_SELECTION_BY_TYPE:
			this.overridenSelectionType = overridenSelectionType;
			break;
		default:
			throw new InvalidParameterException(0, "Invalid selection type");
		}
	}

	/**
	 * Set the selection index for the component that need to be override.
	 * 
	 * @param selectionIndex
	 *            The selection index for component for that languagae need to
	 *            be override.
	 * @throws InvalidParameterException
	 *             In case of Invalid [negative range] index value.
	 */
	public void setIndex(final int selectionIndex) throws InvalidParameterException {
		if (selectionIndex < 0) {
			throw new InvalidParameterException(0, "Invalid selction index");
		} else {
			this.index = selectionIndex;
		}
	}
}
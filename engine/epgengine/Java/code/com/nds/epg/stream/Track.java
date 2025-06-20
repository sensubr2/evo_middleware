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
 *  File Name           :  Track.java    									*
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

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * Tracks interface is used to iterate over the set of available tracks for a
 * given Stream.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default track at the
 * top. By iterating over the list the user can identify all the tracks and
 * override the default track for the current event. At the end of the event the
 * track will return to the system default.
 * </p>
 * <p>
 * The default track will always be the first item in the list.
 * </p>
 * 
 * @see com.nds.epg.appbase.ListIterator
 */
public interface Track {

	/**
	 * Returns true if the track is the preferred track by the broadcaster(sent
	 * by headend as the default track). Default track may or may not be the
	 * active track, depending upon the user preferences. If the preference
	 * tracks are not availiable in the current stream, then the default track
	 * will be set as active.
	 * 
	 * @return true if the current track is the default track.
	 */
	public boolean isDefault();

	/**
	 * <p>
	 * Only one track can be playing at a time, this function returns true if
	 * this is that track.
	 * </p>
	 * <p>
	 * Note, normally this would be the same track as the default one but will
	 * be different if the user has already overriden the selection.
	 * </p>
	 * 
	 * @return true if the current track is the active track which is being
	 *         played.
	 */
	public boolean isActive();

	/**
	 * Overrides the user preferences and sets the current track as the active
	 * track. The override is applicable only for the current event. that is
	 * being played
	 * 
	 * @throws StreamException
	 *             when setting the track active has failed
	 */
	public void setAsActive() throws StreamException;

	/**
	 * Get ISO639 language of the track.
	 * 
	 * @return The ISO639 language code defining the language for the current
	 *         track.
	 * @see com.nds.epg.appbase.ISO639Lang
	 */
	public String getLanguage();

	/**
	 * API can be used to override the language for audio and subtitles
	 * components. This will essentially be used only for multiple
	 * audio/Subtitle languages available in the stream. Interfaces available
	 * under LanguageOverrideFilter can be called by the application to set the
	 * language override criteria.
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
	public abstract void overrideActiveLanguage(
			LanguageOverrideFilter langFilter)
			throws InvalidParameterException, StreamException;

	/**
	 * Gets the component description from SI tables.
	 * 
	 * @return DVBString - Return component description as a DVBString object.
	 *         Return null object in failure scenario.
	 * 
	 * @see com.nds.epg.appbase.DVBString
	 */
	public abstract DVBString getDescription();
}

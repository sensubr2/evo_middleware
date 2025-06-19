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
 *  File Name           :  TrackImpl.java    									*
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

package com.nds.core.epg.stream;

import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.JNI;
import com.nds.epg.stream.LanguageOverrideFilter;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.Track;

/**
 * Implementation of Track interface. This class is made abstract to avoid the
 * creation of an object of this class, rather to allow classes to be derviced
 * from this one. Note that the setAsActive method is made as absract in this
 * interface.
 * 
 */
public abstract class TrackImpl implements Track {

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

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.Track#setAsActive()
	 */
	public abstract void setAsActive() throws StreamException;

	/**
	 * This function returns a string representing the language of the audio
	 * track.
	 * 
	 * @return The ISO639 language code defining the language for the current
	 *         track.
	 */
	public String getLanguage() {
		return iso639lang;
	}

	/* method used to override the language for audio and subtiles */
	protected void overrideActiveLanguage(final int componentType,
			final LanguageOverrideFilter langFilter) throws StreamException {
		int status = JNI.ERROR;
		status = natSelectOverrideLanguage(componentType, langFilter);
		if (status != JNI.OK) {
			throw new StreamException(StreamException.SET_FAILED,
					"Failed to override language");
		}
	}
	
    public DVBString getDescription(final int componentType, final int componentTag, final int xConn) {
		DVBStringImpl componentDesc = null;
        int ret = JNI.ERROR;
		if (componentTag != INVALID_COMPONENT_TAG) {
			componentDesc = new DVBStringImpl();
			ret = natGetDescription(componentType, componentTag, xConn, componentDesc);

            if (ret != JNI.OK)
                componentDesc = null;
		}
		return componentDesc;
	}

		/* Native call for override component language */
	private static native int natSelectOverrideLanguage(int componentType,
			LanguageOverrideFilter langFilter);

	/* Native call for gets component description */
	private static native int natGetDescription(int componentType, int componentTag, int xConn,
	                    DVBStringImpl componentDesc);
}

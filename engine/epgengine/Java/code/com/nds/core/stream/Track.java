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
 *  Author              :  Sreejit R	                                    	*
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

package com.nds.core.stream;


//[FEATURE_IXTV_START]//
/**
 * <p>
 * Track is a basic interface that represents an individiual track from the available TrackList.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default track at the
 * top. By iterating over the list the user can identify all the tracks and
 * override the default track for the current event. At the end of the event the
 * track will return to the system default.
 * </p>
 * 
 */
public interface Track {

	/**
	 * <p>
	 * Core automatically selects one of the audio tracks to play, this function
	 * returns true if this is that audio track.
	 * </p>
	 *
	 * @return true if the current track is the default track.
	 */
	public boolean isDefault();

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
	public boolean isActive();

	/**
	 * Overrides the user preferences and sets the current track as
	 * the active track. The override is applicable only for the current event.
	 * that is being played
	 * @throws StreamException
	 *         when setting the track active has failed
	 */
	public abstract void setAsActive() throws StreamException;

}
//[FEATURE_IXTV_END]//
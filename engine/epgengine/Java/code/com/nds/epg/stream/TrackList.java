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
 *  File Name           :  TrackList.java    									*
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
import java.util.*;

/**
 * <p>
 * TrackList interface is used to iterate over the set of available tracks for a
 * given Stream.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default track at the
 * top. By iterating over the list the user can identify all the tracks and
 * override the default track for the current event. At the end of the event the
 * track will return to the system default. There are two types of tracks
 * currently supported: Audio and Subtitle.
 * </p>
 * <p>
 * The default track will always be the first item in the list.
 * </p>
 * 
 * @see ListIterator
 */
public interface TrackList extends ListIterator {

	/**
	 * <p>
	 * Returns the preferred track by the broadcaster(sent by headend as the
	 * default track). Default track may or may not be the active track,
	 * depending upon the user preferences. If the preference tracks are not
	 * availiable in the current stream, then the default track will be set as
	 * active.
	 * 
	 * @return Track the default track in the stream.
	 * @see Track#isDefault()
	 * @throws NoSuchElementException
	 *           when unable to get the default track object
	 */
	public Track getDefault() throws NoSuchElementException;

	/**
	 * <p>
	 * Only one track can be playing at a time, this function returns the track
	 * that is currently playing out.
	 * </p>
	 * <p>
	 * Note, normally this would be the same track as the default one but will
	 * be different if the user has already overriden the selection.
	 * </p>
	 * 
	 * @return Track the active track in the stream.
	 * 
	 * @see Track#isActive()
	 * @throws NoSuchElementException
	 *          when unable to get the active track object
	 */
	public Track getActive() throws NoSuchElementException;

    /**
     * <p>
     * Only one track can be playing at a time, this function returns the track
     * index which is currently playing out.
     * </p>
     * <p>
     * Note, normally this would be the same track as the default one but will
     * be different if the user has already overriden the selection.
     * </p>
     * 
     * @return Active track index in the stream.
     * 
     * @see Track#isActive()
     * @see TrackList#getActive()
     * @throws NoSuchElementException
     *          when unable to get the active track index.
     */
    public int getActiveIndex() throws NoSuchElementException;
}

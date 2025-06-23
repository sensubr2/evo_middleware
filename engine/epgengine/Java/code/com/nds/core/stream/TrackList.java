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
 *  Task/Module Name    :  com.nds.core.stream								*
 *  File Name           :  TrackList.java    								*
 *  Author              :  Sreejit R	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :            	*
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
import java.util.NoSuchElementException;

import com.nds.core.util.ListIterator;

/**
 * <p>
 * TrackList interface is used to iterate over the set of available tracks for a
 * given Stream.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default track at the
 * top. By iterating over the list the user can identify all the tracks and
 * override the default track for the current event. At the end of the event the
 * track will return to the system default. There is only one type of track
 * currently supported: Audio.
 * </p>
 * <p>
 * The default track will always be the first item in the list.
 * </p>
 * 
 * @see ListIterator
 */
public interface TrackList extends ListIterator{

     	/**
     	* TrackList type Audio.
     	*/
    	public static final int TRACKLIST_AUDIO   = 0;
		
	/**
	 * <p>
	 * Returns the preferred track by the broadcaster(sent by headend as the
	 * default track). Default track may or may not be the active track,
	 * depending upon the user preferences. If the preference tracks are not
	 * availiable in the current stream, then the default track will be set as
	 * active.
	 *
	 * @throws NoSuchElementException
	 */
	public abstract Track getDefault() throws NoSuchElementException;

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
	 * @throws NoSuchElementException
	 */
	public abstract Track getActive() throws NoSuchElementException;

	/**
	 * <p>
	 * Get the index from the list of the active track.
	 * </p>
	 *
	 * @throws NoSuchElementException
	 */

	public abstract int getCurrentIndex() throws NoSuchElementException;
	
	/**
	 * <p>
	 * Gets the total number of AudioTracks.
	 * </p>
	 *
	 * @throws NoSuchElementException if no AudioTracks are found.
	 */
	public abstract int getAudioTrackCount() throws NoSuchElementException;

    	/**
     	* Returns the previous element in the TrackList. 
     	*
     	* @return the previous element in the list.
     	* @exception NoSuchElementException if the iteration has no previous
     	*            element.
     	*/
     
    	public abstract Object previous()throws NoSuchElementException;

	/**
	 * Returns the next element in the TrackList
	 * 
	 * @return next <code>Object</code> from the list iterator.
	 * @throws NoSuchElementException if there is no such element.
	 */
	public abstract Object next() throws NoSuchElementException;

	/**
	* Returns the index of the element that would be returned by a subsequent
	* call to previous().(Returns -1 if the list iterator is at the
	* beginning of the list.)
	* @return the index of the element that would be returned by a subsequent
	* 	       call to previous(), or -1 if list iterator is at
	*	       beginning of list.
	*/ 
	public abstract int previousIndex();

	/**
	* Returns the index of the element that would be returned by a subsequent
	* call to next(). (Returns list size if the list iterator is at the
	* end of the list.)
	*
	* @return the index of the element that would be returned by a subsequent
	* 	       call to next(), or list size if list iterator is at end
	*	       of list. 
	*/
	public abstract int nextIndex();

	/**
	* Returns true if this list iterator has more elements when
	* traversing the list in the reverse direction. 
	*
	* @return true if the list iterator has more elements when
	*	       traversing the list in the reverse direction.
	*/
	public abstract boolean hasPrevious();

	/**
	 * Returns whether the TrackList has a next element or not.
	 * 
	 * @return <code>true</code> if the list has a next element.
	 */
	public abstract boolean hasNext();

	/**
	 * Get the <code>AudioTrack</code> from the given index in the iterator.
	 * 
	 * @param index
	 *            of the iterator object. Index starts from 0.
	 * @return Object from the current iterator.
	 * @throws NoSuchElementException
	 *             when the index is out of bounds.
	 */

	public abstract Object elementAt(int index) throws NoSuchElementException;
}
//[FEATURE_IXTV_END]//
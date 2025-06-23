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
 *  File Name           :  TrackListImpl.java    								*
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

 package com.nds.core.stream.internal;

//[FEATURE_IXTV_START]//
import java.util.NoSuchElementException;

import com.nds.core.stream.StreamException;
import com.nds.core.stream.Track;
import com.nds.core.stream.TrackList;
/**
 * <p>
 * <code>TrackListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>TrackListImpl</code> will implements the
 * <code>TrackList</code> interface.
 * </p>
 *
 */

public class TrackListImpl implements TrackList  { 

	private int type;
	private int xConn;

	private int size;
	private int currentIndex= -1;
	private int trackListType = -1;


    	public TrackListImpl(int trackListType) throws StreamException {

    		final int streamState = natGetCurrentStream(this);

		if(streamState == -1)
		{
			throw new StreamException(
						StreamException.AUDIO_TRACKLIST_CREATION_FAILED);
		}
		else
		{
			if(TrackList.TRACKLIST_AUDIO == trackListType) {
					size = natGetAudioTrackCount(xConn);
			}
			else
			{
				throw new StreamException(
						StreamException.LIST_EMPTY);
			}

			if (size < 0) {
				throw new StreamException(
						StreamException.LIST_EMPTY);
			}

			this.trackListType = trackListType;
		}
	}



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
	public Track getDefault() throws NoSuchElementException {
		currentIndex = 0;
		return new AudioTrackImpl((int) 0, xConn);
	}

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
	public Track getActive() throws NoSuchElementException {

		final int activeAudioTrack = natSeekActiveAudioTrack(xConn);
		currentIndex = activeAudioTrack;
		if (activeAudioTrack < 0) {
			throw new NoSuchElementException("Invalid Active Audio track");
		}
		return new AudioTrackImpl(activeAudioTrack, xConn);
	}

	/**
	 * <p>
	 * Get the index from the list of the active track.
	 * </p>
	 *
	 * @throws NoSuchElementException
	 */

	public int getCurrentIndex(){
		return currentIndex;
	}

	/**
	 * <p>
	 * Gets the total number of AudioTracks.
	 * </p>
	 *
	 * @throws NoSuchElementException if no AudioTracks are found.
	 */
	public int getAudioTrackCount() throws NoSuchElementException {

		final int audioTrackCount = natGetAudioTrackCount(xConn);
		if (audioTrackCount < 0) {
			throw new NoSuchElementException("Invalid Active Audio track count");
		}
		return audioTrackCount;
	}


    	/**
     	* Returns the previous element in the TrackList. 
     	*
     	* @return the previous element in the list.
     	* @exception NoSuchElementException if the iteration has no previous
     	*            element.
     	*/
     
    	public Object previous()throws NoSuchElementException {
			Track track = null;
			if(hasPrevious()){
				currentIndex--;
				track = new AudioTrackImpl(currentIndex, xConn);
			}
			else
			{
				throw new NoSuchElementException("Invalid Active Audio track count");
			}
		return track; 	
    	}
		
		
	/**
	 * Returns the next element in the TrackList
	 * 
	 * @return next <code>Object</code> from the list iterator.
	 * @throws NoSuchElementException if there is no such element.
	 */
	public Object next() throws NoSuchElementException  {
		Track track = null;
			if(hasNext()){
				currentIndex++;
				track = new AudioTrackImpl(currentIndex, xConn);
			}
			else
			{
				throw new NoSuchElementException("Invalid Active Audio track count");
			}
		return track;
	}

	/**
	* Returns the index of the element that would be returned by a subsequent
	* call to previous().(Returns -1 if the list iterator is at the
	* beginning of the list.)
	* @return the index of the element that would be returned by a subsequent
	* 	       call to previous(), or -1 if list iterator is at
	*	       beginning of list.
	*/ 
	public int previousIndex() {
		if (hasPrevious()) {
			return currentIndex - 1;
		} else {
		return -1;
		}
	}
	
	/**
	* Returns the index of the element that would be returned by a subsequent
	* call to next(). (Returns list size if the list iterator is at the
	* end of the list.)
	*
	* @return the index of the element that would be returned by a subsequent
	* 	       call to next(), or list size if list iterator is at end
	*	       of list. 
	*/
	public int nextIndex(){
		if (hasNext()) {
			return currentIndex + 1;
		} else {
			return size;
		}
	}

	/**
	* Returns true if this list iterator has more elements when
	* traversing the list in the reverse direction. 
	*
	* @return true if the list iterator has more elements when
	*	       traversing the list in the reverse direction.
	*/
	public boolean hasPrevious(){
		boolean isPrevAvaliable = false;
		if (currentIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

		
	/**
	 * Returns whether the TrackList has a next element or not.
	 * 
	 * @return <code>true</code> if the list has a next element.
	 */
	public boolean hasNext(){
		return ((size>0) &&  (currentIndex<size-1));
		}
	/**
	 * Get the <code>AudioTrack</code> from the given index in the iterator.
	 * 
	 * @param index
	 *            of the iterator object. Index starts from 0.
	 * @return Object from the current iterator.
	 * @throws NoSuchElementException
	 *             when the index is out of bounds.
	 */

	public Object elementAt(int index) throws NoSuchElementException {
			Track track = null;
			if((index>=0) && (index<size))
			{
				currentIndex = index;
				track = new AudioTrackImpl(currentIndex, xConn);
			}
			else
			{
				throw new NoSuchElementException("Invalid Active Audio track index");
			}
			return track;
		}
		
	/* Native functions */

	private static native int natGetCurrentStream(TrackListImpl tracklist);

	 private static native int natGetAudioTrackCount(int xConnection);

	 private static native int natSeekActiveAudioTrack(int xconn);
}
//[FEATURE_IXTV_END]//
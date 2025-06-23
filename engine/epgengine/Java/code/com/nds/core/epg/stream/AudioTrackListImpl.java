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
 *  File Name           :  StreamEventImpl.java    								*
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

package com.nds.core.epg.stream;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.Track;
import com.nds.epg.stream.TrackList;

/**
 * <p>
 * Implementation of the TrackList interface for audio
 * </p>
 * <p>
 * This interface is used to iterate over the set of available audio tracks for
 * a given StreamServiceEvent.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default audio track
 * at the top. By iterating over the list the user can identify all the audio
 * tracks and override the default audio track for the current event. At the end
 * of the event the audio track will return to the system default.
 * </p>
 * <p>
 * The default audio track will always be the first item in the list.
 * </p>
 * 
 * @see SimpleListIterator
 */
public class AudioTrackListImpl extends ListIteratorImpl implements TrackList {

	private int xConn;

	public AudioTrackListImpl(final int xConnection) throws StreamException {

		final int size = natGetAudioTrackCount(xConnection);

		if (size >= 0) {
			for (int i = 0; i < size; i++) {
				this.add(new Integer(i));
			}
		} else {
			throw new StreamException(
					StreamException.AUDIO_TRACKLIST_CREATION_FAILED);
		}
		this.xConn = xConnection;
	}

	/**
	 * <p>
	 * Returns the preferred track by the broadcaster(sent by headend as the
	 * default track). Default track may or may not be the active track,
	 * depending upon the user preferences. If the preference tracks are not
	 * availiable in the current stream, then the default track will be set as
	 * active.
	 * 
	 * @see isDefault
	 * @throws NoSuchElementException
	 */
	public Track getDefault() throws NoSuchElementException {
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
	 * @see isDefault
	 * @throws NoSuchElementException
	 */
	public Track getActive() throws NoSuchElementException {

		final int activeAudioTrack = natSeekActiveAudioTrack(xConn);

		if (activeAudioTrack < 0) {
			throw new NoSuchElementException("Invalid Active Audio track");
		}
		return new AudioTrackImpl(activeAudioTrack, xConn);
	}

	public int getActiveIndex() throws NoSuchElementException {

		final int activeAudioTrack = natSeekActiveAudioTrack(xConn);

		if (activeAudioTrack < 0) {
			throw new NoSuchElementException("Invalid Active Audio track");
		}
		return activeAudioTrack;
	}


	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {
		return new AudioTrackImpl(((Integer) super.previous()).intValue(),
				xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(final int index) throws IndexOutOfBoundsException {
		return new AudioTrackImpl(
				((Integer) super.elementAt(index)).intValue(), xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		return new AudioTrackImpl(((Integer) super.getCurrentElement())
				.intValue(), xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#next()
	 */
	public Object next() throws NoSuchElementException {
		return new AudioTrackImpl(((Integer) super.next()).intValue(), xConn);
	}

	/* Native functions */

	 private static native int natGetAudioTrackCount(int xConnection);

	 private static native int natSeekActiveAudioTrack(int xconn);
}

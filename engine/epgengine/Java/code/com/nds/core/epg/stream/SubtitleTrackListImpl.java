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
 *  File Name           :  SubtitleTrackImpl.java								*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
 
//[FEATURE_ALL_SUBTITLING_SERVICES_START]//

package com.nds.core.epg.stream;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.Track;
import com.nds.epg.stream.TrackList;
import com.nds.epg.stream.SubtitleTrackFilter;

/**
 * <p>
 * Implementation of TrackList interface for subtitle
 * </p>
 * <p>
 * This interface is used to iterate over the set of available Subtitle tracks
 * for a given StreamServiceEvent.
 * </p>
 * <p>
 * The interface represents an ordered list with the system default Subtitle
 * track at the top. By iterating over the list the user can identify all the
 * Subtitle tracks and override the default Subtitle track for the current
 * event. At the end of the event the Subtitle track will return to the system
 * default.
 * </p>
 * <p>
 * The default Subtitle track will always be the first item in the list.
 * </p>
 * 
 * @see SimpleListIterator
 */
public class SubtitleTrackListImpl extends ListIteratorImpl implements
		TrackList {

	private int xConn;

	protected SubtitleTrackListImpl(final int xConnection,
			final SubtitleTrackFilter filter) throws StreamException {

		final int[] subtitleTrack = natGetSubtitleTrackIndexes(xConnection, filter);

		if ((null != subtitleTrack) && (0 < subtitleTrack.length)) {
			for (int i = 0; i < subtitleTrack.length; i++) {
				this.add(new Integer(subtitleTrack[i]));
			}
		} else {
			throw new StreamException(
					StreamException.SUBTITLE_TRACKLIST_CREATION_FAILED);
		}

		this.xConn = xConnection;
	}

	/**
	 * <p>
	 * Move to the default Subtitle track.
	 * 
	 * @return SubtitleTrack of the Default track.
	 * @see isDefault
	 */
	public Track getDefault() throws NoSuchElementException {
		/* first iterator element is always default */
		final SubtitleTrackImpl track = new SubtitleTrackImpl((int) 0, xConn);

		return track;
	}

	/**
	 * <p>
	 * Move to the active Subtitle track.
	 * 
	 * @see isDefault
	 */
	public Track getActive() throws NoSuchElementException {

		final int activeSubTrack = natSeekActiveSubtitleTrack(xConn);

		if (activeSubTrack < 0) {
			throw new NoSuchElementException("Invalid subtitle track");
		}
		return new SubtitleTrackImpl(activeSubTrack, xConn);
	}

	public int getActiveIndex() throws NoSuchElementException {

		final int activeSubTrack = natSeekActiveSubtitleTrack(xConn);

		if (activeSubTrack < 0) {
			throw new NoSuchElementException("Invalid subtitle track");
		}
		return activeSubTrack;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#previous()
	 */
	public Object previous() throws NoSuchElementException {
		return new SubtitleTrackImpl(((Integer) super.previous()).intValue(),
				xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(final int index) throws IndexOutOfBoundsException {
		return new SubtitleTrackImpl(((Integer) super.elementAt(index))
				.intValue(), xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		return new SubtitleTrackImpl(((Integer) super.getCurrentElement())
				.intValue(), xConn);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.appbase.ListIterator#next()
	 */
	public Object next() throws NoSuchElementException {
		return new SubtitleTrackImpl(((Integer) super.next()).intValue(), xConn);
	}

	/* ****** Native methods ******* */

	private static native int[] natGetSubtitleTrackIndexes(
		int xConnection, SubtitleTrackFilter filter);

	 private static native int natSeekActiveSubtitleTrack(
			int xConnection);
}

//[FEATURE_ALL_SUBTITLING_SERVICES_END]//


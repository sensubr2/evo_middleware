/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :
 *  File Name           :  MusicTrack.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>MusicTrack</code> is concrete class which represents the Music Track .
 * Music Track class is extended from <code> AudioItem..
 * </p>
 *
 * <p>
 * <code>MusicTrack</code> class is used by EPG to get the Music Track
 * properties. Methods that are provided are to get artist,
 * album of the Music Track, original Track Number, playlist,contributor,date and storage Medium of
 * the Music Track.
 *
 */

public class MusicTrack extends AudioItem {

	private String artist = null;

	private String album = null;

	private String originalTrackNumber = null;

	private String playlist = null;

	private String storageMedium = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	protected MusicTrack() {
		// For restricting creation of object outside this package.
	}

	protected MusicTrack(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMusicTrack(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that return the name of artist of this Music Track.
	 *
	 * @return String.
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method that return the name of album of this Music Track.
	 *
	 * @return String.
	 */
	public String getAlbum() {
		return this.album;
	}

	/**
	 * Method that returns original track number of Music Track.
	 *
	 * @return String that indicates original track number.
	 */
	public String getOriginalTrackNumber() {
		return this.originalTrackNumber;
	}

	/**
	 * Method that return the playlist of Music Track.
	 *
	 * @return String that indicates the playlist.
	 */
	public String getPlaylist() {
		return this.playlist;
	}

	/**
	 * Method that returns the storage medium of Music Track.
	 *
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that retuns the contributor of Music Track.
	 *
	 * @return String that indicates the contributor of Music Track.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that indicates about the Music Track date.
	 *
	 * @return String that indicates the date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method to give creation time of Music Track.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	private static native int natGetMusicTrack(HNDObjectLocator loc,
			MusicTrack musicTrackObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
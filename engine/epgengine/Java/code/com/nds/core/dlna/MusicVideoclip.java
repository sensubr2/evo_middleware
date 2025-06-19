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
 *  File Name           :  MusicVideoclip.java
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
 * <code>MusicVideoclip</code> is concrete class which represents the Music
 * Video clip. MusicVideoclip class is extended from <code> VideoItem </code>
 * which can be of the media collection(image, playlist, photo, video clip,
 * video etc.).
 * </p>
 *
 * <p>
 * <code>MusicVideoclip</code> class is used by EPG to get the Music Videoclip
 * properties. Methods that are provided are to get artist, storage medium of
 * the Music Videoclip,album, langauge, scheduled start time relation,scheduled
 * endtime and director of the Music Videoclip.
 *
 */

public class MusicVideoclip extends VideoItem {

	private String artist = null;

	private String storageMedium = null;

	private String album = null;

	private String scheduledStartTime = null;

	private String scheduledEndTime = null;

	private String director = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	protected MusicVideoclip() {
		// For restricting creation of object outside this package.
	}

	protected MusicVideoclip(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMusicVideoclip(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns artisT of the Music Videoclip.
	 *
	 * @return String that indicates artisT.
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method that returns storage medium of the Music Videoclip.
	 *
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns album of the Music Videoclip.
	 *
	 * @return String that indicates album.
	 */
	public String getAlbum() {
		return this.album;
	}

	/**
	 * Method that returns scheduled start time of the Music Videoclip.
	 *
	 * @return String that indicates scheduled start time.
	 */
	public String getScheduledStartTime() {
		return this.scheduledStartTime;
	}

	/**
	 * Method that returns scheduled end time of the Music Videoclip.
	 *
	 * @return String that indicates scheduled end time.
	 */
	public String getScheduledEndTime() {
		return this.scheduledEndTime;
	}

	/**
	 * Method that returns director of the Music Videoclip.
	 *
	 * @return String that indicates director.
	 */
	public String getDirector() {
		return this.director;
	}

	/**
	 * Method that returns contributor of the Music Videoclip.
	 *
	 * @return String that indicates contributor.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that returns date of the Music Videoclip.
	 *
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns creation time of Music Videoclip.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	private static native int natGetMusicVideoclip(HNDObjectLocator loc,
			MusicVideoclip musicVideoclipObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
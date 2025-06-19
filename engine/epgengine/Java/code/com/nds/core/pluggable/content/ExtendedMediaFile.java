/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  AudioFile.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import com.nds.core.pluggable.device.DeviceException;

/**
 *
 * <code>ExtendedMediaFile</code> class provides the Extended metadata of the
 * media cotent of type Audio/Video.<br>
 *
 * @see {@link MediaFile#getExtendedMediaFile()}
 */

public class ExtendedMediaFile {

	private String title;

	private String album;

	private String artist;

	private String genre;

	private String track;

	private int date;

	private String composer;

	/**
	 * Method to get the title of media.
	 *
	 * @return title
	 *
	 */
	public String getTitle() {
		return this.title;
	}

	/**
	 * Method to get the album of media.
	 *
	 * @return album
	 *
	 */
	public String getAlbum() {
		return this.album;
	}

	/**
	 * Method to get the artist of media.
	 *
	 * @return artist
	 *
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method to get the genre of media.
	 *
	 * @return genre
	 *
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method to get the track of media.
	 *
	 * @return track
	 *
	 */
	public String getTrack() {
		return this.track;
	}

	/**
	 * Method to get the date of media.
	 *
	 * @return date
	 *
	 */
	public int getDate() {
		return this.date;
	}

	/**
	 * Method to get the composer of media.
	 *
	 * @return composer
	 *
	 */
	public String getComposer() {
		return this.composer;
	}
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//

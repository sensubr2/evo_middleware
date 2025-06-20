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
 *  File Name           :  PlaylistContainer.java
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
 * <code>PlaylistContainer</code> is concrete class which represents the
 * Playlist Container. Playlist Container class is extended from
 * <code> Container </code> .
 * </p>
 *
 * <p>
 * <code>PlaylistContainer</code> class is used by EPG to get the Playlist
 * Container properties. Methods that are provided are to get artist, genre long
 * description of the Playlist Container,producer, langauge, storage
 * medium,description,date,language and copy rights of the Playlist Container.
 *
 */

public class PlaylistContainer extends Container {

	private String artist = null;

	private String genre = null;

	private String longDescription = null;

	private String producer = null;

	private String storageMedium = null;

	private String description = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	private String language = null;

	private String rights = null;

	protected PlaylistContainer() {
		// For restricting creation of object outside this package.
	}

	protected PlaylistContainer(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetPlaylistContainer(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns artisT of Playlist Container.
	 *
	 * @return String that indicates artisT.
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method that returns genre of Playlist Container.
	 *
	 * @return String that indicates genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns storage medium of Playlist Container.
	 *
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns long description of Playlist Container.
	 *
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns description of Playlist Container.
	 *
	 * @return String that indicates description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns contributor of Playlist Container.
	 *
	 * @return String that indicates contributor.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that returns date of Playlist Container.
	 *
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns of creation time of Playlist Container.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	/**
	 * Method that returns producer of Playlist Container.
	 *
	 * @return String that indicates producer.
	 */
	public String getProducer() {
		return this.producer;
	}

	/**
	 * Method that returns language of Playlist Container.
	 *
	 * @return String that indicates language.
	 */
	public String getLanguage() {
		return this.language;
	}

	/**
	 * Method that returns copy rights of Playlist Container.
	 *
	 * @return String that indicates copy rights .
	 */
	public String getRights() {
		return this.rights;
	}

	private static native int natGetPlaylistContainer(HNDObjectLocator loc,
			PlaylistContainer playlistContainerObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
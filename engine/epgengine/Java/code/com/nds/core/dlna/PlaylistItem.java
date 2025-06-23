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
 *  File Name           :  PlaylistItem.java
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
 * <code>PlaylistItem</code> is concrete class which represents the Playlist
 * Item. Playlist item class is extended from <code> Item </code> which can be
 * of the media collection(image, playlist, photo, video clip, video etc.).
 * </p>
 * 
 * <p>
 * <code>PlaylistItem</code> class is used by EPG to get the Playlist item
 * properties. Methods that are provided are to get genre, artist of the
 * Playlist,date,long description,storage medium, langauge, description of the
 * Playlist Item.
 * 
 */

public class PlaylistItem extends Item {

	private String artist = null;

	private String genre = null;

	private String longDescription = null;

	private String storageMedium = null;

	private String description = null;

	private String date = null;

	private String time = null;

	private String language = null;

	protected PlaylistItem() {
		// For restricting creation of object outside this package.
	}

	protected PlaylistItem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetPlaylistItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns artisT of the Playlist Item
	 * 
	 * @return String that indicates artisT.
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method that returns genre of the Playlist Item.
	 * 
	 * @return String that indicates genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns long description of the Playlist Item.
	 * 
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns storage medium of the Playlist Item.
	 * 
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns description of the Playlist Item.
	 * 
	 * @return String that indicates Description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns date of the Playlist Item.
	 * 
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns time of creation of the Playlist Item.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	/**
	 * Method that returns language of the Playlist Item.
	 * 
	 * @return String that indicates language.
	 */
	public String getLanguage() {
		return this.language;
	}

	private static native int natGetPlaylistItem(HNDObjectLocator loc,
			PlaylistItem playlistItemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
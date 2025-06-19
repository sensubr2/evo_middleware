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
 *  File Name           :  MusicAlbum.java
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
 * <code>MusicAlbum</code> is concrete class which represents the Music Album.
 * Music Album class is extended from <code> Album </code>.
 * </p>
 * 
 * <p>
 * <code>MusicAlbum</code> class is used by EPG to get the Music Album
 * properties. Methods that are provided are to get artist, genre,producer
 * albumArtUrl of the Music Album, and toc of Music Album.
 * 
 */

public class MusicAlbum extends Album {

	private String artist = null;

	private String genre = null;

	private String producer = null;

	private String albumArtUrl = null;

	private String toc = null;

	protected MusicAlbum() {
		// For restricting creation of object outside this package.
	}

	protected MusicAlbum(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMusicAlbum(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns artist of the Music Album.
	 * 
	 * @return String that indicates artist.
	 */
	public String getArtist() {
		return this.artist;
	}

	/**
	 * Method that returns genre of the Music Album.
	 * 
	 * @return String that indicates genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns producer of the Music Album.
	 * 
	 * @return String that indicates producer.
	 */
	public String getProducer() {
		return this.producer;
	}

	/**
	 * Method that returns album art url of the Music Album.
	 * 
	 * @return String that indicates album art url.
	 */
	public String getAlbumArtUrl() {
		return this.albumArtUrl;
	}

	/**
	 * Method that returns toc of the Music Album.
	 * 
	 * @return String that indicates toc.
	 */
	public String getToc() {
		return this.toc;
	}

	private static native int natGetMusicAlbum(HNDObjectLocator loc,
			MusicAlbum musicAlbumObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
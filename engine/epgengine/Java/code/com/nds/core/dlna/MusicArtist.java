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
 *  File Name           :  MusicArtist.java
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
 * <code>MusicArtist</code> is concrete class which represents the Music
 * Artist. Music Artist class is extended from <code> Person </code> .
 * </p>
 * 
 * <p>
 * <code>MusicArtist</code> class is used by EPG to get the Music Artist
 * properties. Methods that are provided are to get genre, artist discography
 * uri of the Music Artist.
 * 
 */

public class MusicArtist extends Person {

	private String genre = null;

	private String artistDiscographyUri = null;

	protected MusicArtist() {
		// For restricting creation of object outside this package.
	}

	protected MusicArtist(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMusicArtist(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns genre of the Music Artist
	 * 
	 * @return String that indicates genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns discography uri of the Music Artist.
	 * 
	 * @return String that indicates discography uri.
	 */
	public String getArtistDiscographyUri() {
		return this.artistDiscographyUri;
	}

	private static native int natGetMusicArtist(HNDObjectLocator loc,
			MusicArtist musicArtistObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
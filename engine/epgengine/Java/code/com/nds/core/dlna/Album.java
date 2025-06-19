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
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :
 *  File Name           :  Album.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>Album</code> is concrete class which represents the Album. Album
 * class extends Container</code>.
 * </p>
 * <code>Album</code> class is used by EPG to get the Album properties.
 * Methods that are provided are get storage medium, Long description of the
 * Album, description ,publisher,contributor,date, relation and copy rights of
 * the Album.
 *
 */

public class Album extends Container {

	private String storageMedium = null;

	private String longDescription = null;

	private String description = null;

	private String publisher = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	private String relation = null;

	private String rights = null;

	protected Album() {
		// For restricting creation of object outside this package.
	}

	protected Album(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();
		int ret = DLNAConstants.ERROR;
		ret = natGetAlbum(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns storage Medium of Album.
	 *
	 * @return String that indicates storage Medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns long description of Album.
	 *
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns description of Album.
	 *
	 * @return String that indicates description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns publisher of Album.
	 *
	 * @return String that indicates publisher.
	 */
	public String getPublisher() {
		return this.publisher;
	}

	/**
	 * Method that returns contributor of Album.
	 *
	 * @return String that indicates contributor.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that returns date of Album. Format of the Date depends on Media
	 * Server.
	 *
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns album creation time.
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	/**
	 * Method that returns relation of Album.
	 *
	 * @return String that indicates relation.
	 */
	public String getRelation() {
		return this.relation;
	}

	/**
	 * Method that returns copy rights of Album.
	 *
	 * @return String that indicates copy rights.
	 */
	public String getRights() {
		return this.rights;
	}

	private static native int natGetAlbum(HNDObjectLocator loc, Album albumObj);
}
//[FEATURE_MEDIA_EXTENDER_END]//
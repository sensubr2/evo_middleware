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
 *  File Name           :  TextItem.java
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
 * <code>TextItem</code> is concrete class which represents the Text Item.
 * Text item class is extended from <code> Item </code>.
 * </p>
 *
 * <p>
 * <code>TextItem</code> class is used by EPG to get the TextItem properties.
 * Methods that are provided are to get author, protection of the TextItem, long
 * description, storage medium, relation,
 * description,publisher,contributor and copy rights of the Text Item.
 *
 */

public class TextItem extends Item {

	private String author = null;

	private String protection = null;

	private String longDescription = null;

	private String storageMedium = null;

	private String description = null;

	private String publisher = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	private String relation = null;

	private String language = null;

	private String rights = null;

	protected TextItem() {
		// For restricting creation of object outside this package.
	}

	protected TextItem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetTextItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns author of the Text Item.
	 *
	 * @return String that indicates author.
	 */
	public String getAuthor() {
		return this.author;
	}

	/**
	 * Method that returns protection of the Text Item.
	 *
	 * @return String that indicates protection.
	 */
	public String getProtection() {
		return this.protection;
	}

	/**
	 * Method that returns long description of the Text Item.
	 *
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns storage medium of the Text Item.
	 *
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns description of the Text Item.
	 *
	 * @return String that indicates description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns publisher of the Text Item.
	 *
	 * @return String that indicates publisher.
	 */
	public String getPublisher() {
		return this.publisher;
	}

	/**
	 * Method that returns contributor of the Text Item.
	 *
	 * @return String that indicates contributor.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that returns date of the Text Item.
	 *
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns time of creation time of Text Item.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	/**
	 * Method that returns relation of the Text Item.
	 *
	 * @return String that indicates relation.
	 */
	public String getRelation() {
		return this.relation;
	}

	/**
	 * Method that returns language of the Text Item.
	 *
	 * @return String that indicates language.
	 */
	public String getLanguage() {
		return this.language;
	}

	/**
	 * Method that returns copy rights of the Text Item.
	 *
	 * @return String that indicates copy rights.
	 */
	public String getRights() {
		return this.rights;
	}

	private static native int natGetTextItem(HNDObjectLocator loc,
			TextItem textItemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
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
 *  File Name           :  AudioItem.java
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
 * <code>AudioItem</code> is concrete class which represents the audio item.
 * Audio item class is extended from <code> Item </code>.
 * </p>
 * 
 * <p>
 * <code>AudioItem</code> class is used by EPG to get the audio item
 * properties. Methods that are provided are to get genre,description, long
 * description,publisher of the audio, langauge, relation and copy rights of the
 * audio content.
 * </p>
 */

public class AudioItem extends Item {

	private String genre = null;

	private String description = null;

	private String longDescription = null;

	private String publisher = null;

	private String language = null;

	private String relation = null;

	private String rights = null;

	private int duration;

	private int bitrate;

	protected AudioItem() {
		// For restricting creation of object outside this package.
	}

	protected AudioItem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetAudioItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns genre of an audio item.
	 * 
	 * @return String that indicates genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns description of an audio item.
	 * 
	 * @return String that indicates description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns long description of an audio item.
	 * 
	 * @return String that indicates long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that return the publisher of an audio item.
	 * 
	 * @return String that indicates the publisher.
	 */
	public String getPublisher() {
		return this.publisher;
	}

	/**
	 * Method that returns the language of an audio item.
	 * 
	 * @return String that indicates language.
	 */
	public String getLanguage() {
		return this.language;
	}

	/**
	 * Method that retuns the relation.
	 * 
	 * @return String that indicates the relation.
	 */
	public String getRelation() {
		return this.relation;
	}

	/**
	 * Method that indicates about the audio item copy rights.
	 * 
	 * @return String that indicates the copy rights.
	 */
	public String getRights() {
		return this.rights;
	}

	/**
	 * Method to provide duration of this Audio item.
	 * 
	 * @return int that indicates duration.
	 */
	public int getDuration() {
		return this.duration;
	}

	/**
	 * Method that returns bitrate of this Audio item.
	 * 
	 * @return int that indicates bitrate.
	 */
	public int getBitrate() {
		return this.bitrate;
	}

	private static native int natGetAudioItem(HNDObjectLocator loc,
			AudioItem audioItemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
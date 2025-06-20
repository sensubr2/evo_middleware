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
 *  File Name           :  VideoItem.java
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
 * <code>VideoItem</code> is a concrete class which represents video item
 * object,extended from <code> Item </code> class and Item class is extended
 * from <code> HNDObject </code> abstract class.
 * </p>
 * 
 * <p>
 * <code>VideoItem</code> class is used to provide methods to EPG which
 * consists of VideoItem information regarding genre, long description producer,
 * actor, director,publisher, language and relation.
 * </p>
 * 
 */

public class VideoItem extends Item {

	private String genre = null;

	private String longDescription = null;

	private String producer = null;

	private String actor = null;

	private String director = null;

	private String description = null;

	private String publisher = null;

	private String language = null;

	private String relation = null;

	private int duration = 0;

	private int bitrate = 0;

	private int resolutionHeight = 0;

	private int resolutionWidth = 0;

	private int localLastViewedPosition = 0;

	private int globalLastViewedPosition = 0;

	private int localLastViewedTimePosition = 0;

	private int globalLastViewedTimePosition = 0;

	protected VideoItem() {
		// For restricting creation of object outside this package.
	}

	protected VideoItem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetVideoItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns the video item genre.
	 * 
	 * @return String that indicates the genre.
	 */
	public String getGenre() {
		return this.genre;
	}

	/**
	 * Method that returns the video item long description.
	 * 
	 * @return String that indicates the long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns the video item producer.
	 * 
	 * @return String that indicate the producer.
	 */
	public String getProducer() {
		return this.producer;
	}

	/**
	 * Method that returns the video item actor.
	 * 
	 * @return String that indicates the actor.
	 */
	public String getActor() {
		return this.actor;
	}

	/**
	 * Method that returns video item director.
	 * 
	 * @return String that indicates the director.
	 */
	public String getDirector() {
		return this.director;
	}

	/**
	 * Method that returns video item description.
	 * 
	 * @return String that indicates the description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns the video item publisher.
	 * 
	 * @return String that indicates the publisher.
	 */
	public String getPublisher() {
		return this.publisher;
	}

	/**
	 * Method that returns the vidoe item language.
	 * 
	 * @return String that indicates the language.
	 */
	public String getLanguage() {
		return this.language;
	}

	/**
	 * Method that returns the video item relation.
	 * 
	 * @return String that indicates the relation.
	 */
	public String getRelation() {
		return this.relation;
	}

	/**
	 * Method that returns the video item's Resolution.
	 * 
	 * @return int that indicates the Resolution Height.
	 */
	public int getResolutionHeight() {
		return this.resolutionHeight;
	}

	/**
	 * Method that returns the video item's Resolution.
	 * 
	 * @return int that indicates the Resolution Width.
	 */
	public int getResolutionWidth() {
		return this.resolutionWidth;
	}

	/**
	 * Method to provide duration of this Video item.
	 * 
	 * @return int that indicates duration.
	 */
	public int getDuration() {
		return this.duration;
	}

	/**
	 * Method that returns bitrate of this Video item.
	 * 
	 * @return int that indicates bitrate.
	 */
	public int getBitrate() {
		return this.bitrate;
	}

	/**
	 * Method that returns the video item's last viewed position on this STB.
	 * 
	 * @return int that indicates the last viewed position.
	 */
	public int getLastViewedPositionOnSTB() {
		return this.localLastViewedPosition;
	}

	/**
	 * Method that returns the video item's last viewed position on any player
	 * in network.
	 * 
	 * @return int that indicates the last viewed position.
	 */
	public int getLastViewedPositionOnNetwork() {
		return this.globalLastViewedPosition;
	}

	/**
	 * Method that returns the video item's last viewed time position on this STB.
	 *
	 * @return int that indicates the last viewed time position (in msec).
	 */
	public int getLastViewedTimePositionOnSTB() {
		return this.localLastViewedTimePosition;
	}

	/**
	 * Method that returns the video item's last viewed time position on any player
	 * in network.
	 *
	 * @return int that indicates the last viewed time position (in msec).
	 */
	public int getLastViewedTimePositionOnNetwork() {
		return this.globalLastViewedTimePosition;
	}

	/**
	 * Method to set video item's last viewed time position. This method just
	 * sets the value to the object. To store all the updated values to the
	 * server, {@link #commit()} shall be used.
	 *
	 * @param lastViewedPosition
	 *            Indicates the last viewed time position (in msec).
	 */
	public void setLastViewedTimePosition(int lastViewedTimePosition) {
		this.localLastViewedTimePosition = lastViewedTimePosition;
	}

	/**
	 * It's an over-ridden method. Please refer HNDObject.java for javadoc. 
	 */
	public void commit() throws DLNAException {
		if(natSetVideoItem() != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.DLNA_OBJECT_STORING_FAILED);
		}
	}

	private static native int natGetVideoItem(HNDObjectLocator loc,
			VideoItem videoItemObj);

	private native int natSetVideoItem();
}
//[FEATURE_MEDIA_EXTENDER_END]//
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
 *  File Name           :  ImageItem.java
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
 * <code>ImageItem</code> is a concrete class which represents Image item
 * object, extended from <code> Item </code> and Item class is extended from
 * <code> HNDObject </code> abstract class.
 * </p>
 * 
 * <p>
 * <code>ImageItem</code> class is used to provide methods to EPG which
 * consists of ImageItem information regarding storage medium, rating,publisher,
 * date, rights.
 * </p>
 * 
 */

public class ImageItem extends Item {

	private String longDescription = null;

	private String storageMedium = null;

	private String description = null;

	private String publisher = null;

	private String date = null;

	private String time = null;

	private String rights = null;

	private int resolutionHeight = 0;

	private int resolutionWidth = 0;

	private int size;

	protected ImageItem() {
		// For restricting creation of object outside this package.
	}

	protected ImageItem(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetImageItem(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns long description for an image item.
	 * 
	 * @return String that indicates the long description.
	 */
	public String getLongDescription() {
		return this.longDescription;
	}

	/**
	 * Method that returns storage medium for an image item.
	 * 
	 * @return String that indicates the storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns size of an image item.
	 * 
	 * @return int that indicates the size.
	 */
	public int getSize() {
		return this.size;
	}

	/**
	 * Method that returns Description of an image item.
	 * 
	 * @return String that indicates the Description.
	 */
	public String getDescription() {
		return this.description;
	}

	/**
	 * Method that returns publisher of an image item.
	 * 
	 * @return String that indicates publisher.
	 */
	public String getPublisher() {
		return this.publisher;
	}

	/**
	 * Method that returns the date on which the image item is captured.
	 * 
	 * @return String that indicates the date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns the time of creation of image item.
	 *
	 * @return String that indicates the time.
	 */
	public String getTime() {
		return this.time;
	}

	/**
	 * Method that returns an image item right holder.
	 * 
	 * @return String that indicates the rights.
	 */
	public String getRights() {
		return this.rights;
	}

	/**
	 * Method that returns Resolution Height of the Image item.
	 * 
	 * @return int that indicates the Resolution Height.
	 */
	public int getResolutionHeight() {
		return this.resolutionHeight;
	}

	/**
	 * Method that returns Resolution Width of the Image item.
	 * 
	 * @return int that indicates the Resolution Width.
	 */
	public int getResolutionWidth() {
		return this.resolutionWidth;
	}

	private static native int natGetImageItem(HNDObjectLocator loc,
			ImageItem imageItemObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.dlna							*
 *  File Name           :  HNDObjectLocator.java        						*
 *  Author              :  Vijay Prakash                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:   $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import com.nds.core.content.ContentOriginType;
import com.nds.core.util.CloneNotSupportedException;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;

/**
 * <p>
 * <code>HNDObjectLocator</code>
 * </p>
 *
 * <p>
 * Locator interface for the HNDObjectLocator.
 * </p>
 */
public class HNDObjectLocator implements Locator {

	/**
	 * Represents the HND Object ID.
	 */
	private String hndObjId;

	/**
	 * Represents the HND Object type.
	 */
	private int hndObjType;

	/**
	 * Points to the list index in native data structures.
	 */
	private int listIndex;

	/**
	 * Points to the index in the list where object lies.
	 */
	private int objectIndex;

	/**
	 * Represents the locator type.
	 */
	private int locType;

	/**
	 * Default constructor
	 */
	protected HNDObjectLocator() {
		this.hndObjType = DLNAObjectType.UNKNOWN_DLNA_OBJECT;
		this.hndObjId = null;
		this.listIndex = -1;
		this.locType = Locator.LOCATOR_TYPE_HND_OBJECT;
	}

	/**
	 * Parameterised constructor.
	 *
	 * @param objectId
	 *            HND Object ID
	 * @param objectType
	 *            HND Object Type
	 *
	 * @throws IllegalArgumentException
	 *             If the objectId is null.
	 */
	protected HNDObjectLocator(String objectId, int objectType)
			throws IllegalArgumentException {
		if (objectId == null) {
			throw new IllegalArgumentException();
		}
		this.hndObjId = objectId;
		this.hndObjType = objectType;
		this.listIndex = -1;
		this.locType = Locator.LOCATOR_TYPE_HND_OBJECT;
	}

	/**
	 * Method to get the HND Object ID.
	 *
	 * @return String HND Object ID
	 */
	public String getHNDObjectId() {
		return this.hndObjId;
	}

	/**
	 * Method to get the HND Object Type.
	 *
	 * @return int Type of HND Object.
	 */
	public int getHNDObjectType() {
		return this.hndObjType;
	}

	/**
	 * Method to get the Locator Type.
	 *
	 * @return int Locator Type.
	 */
	public int getType() {
		return this.locType;
	}

	public int getOrigin() {
		return ContentOriginType.HOME_NETWORK;
	}

	/**
	 * Used to check the equality of the locator object.
	 *
	 * @see com.nds.core.util.Locator#equal(Locator)
	 */
	public boolean equal(Locator locator) throws InvalidLocatorException {
		boolean isEqual = false;

		// validate the locator object not null.
		if (locator == null) {
			throw new InvalidLocatorException(0);
		}

		// validate the locator type.
		if (locator.getType() != this.locType) {
			throw new InvalidLocatorException(0);
		}

		final HNDObjectLocator loc = (HNDObjectLocator) locator;

		// validate the locator origin type.
		if (ContentOriginType.HOME_NETWORK == loc.getOrigin()) {
			isEqual = true;
		}

		if (isEqual == true) {
			// Compare the locator.
			if (this.hndObjId == loc.hndObjId) {
				isEqual = true;
				/* Locator is equal. */
			} else {
				isEqual = false;
			}
		}

		return isEqual;
	}

	/**
	 * Used to compare the current locator with the given locator object.
	 *
	 * @see com.nds.core.util.Locator#compareLocator(Locator)
	 */
	public boolean compareLocator(Locator locator)
			throws InvalidLocatorException {
		return equal(locator);
	}

	/**
	 * Clone the current object.
	 *
	 * @see com.nds.core.util.Locator#clone()
	 */
	public Object clone() throws CloneNotSupportedException {
		return new HNDObjectLocator(hndObjId, hndObjType);
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//
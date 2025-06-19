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
 *  File Name           :  AudioBook.java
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
 * <code>AudioBook</code> is concrete class which represents the Audio Book .
 * Audio Book class is extended from <code> AudioItem </code> .
 * </p>
 *
 * <p>
 * <code>AudioBook</code> class is used by Application to get the Audio Book
 * properties. Methods that are provided are get storage Medium, producer of the
 * Audio Book, contributor, date of the Audio Book.
 */

public class AudioBook extends AudioItem {

	private String storageMedium = null;

	private String producer = null;

	private String contributor = null;

	private String date = null;

	private String time = null;

	protected AudioBook() {
		// For restricting creation of object outside this package.
	}

	protected AudioBook(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetAudioBook(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns storage Medium of the Audio Book.
	 *
	 * @return String that indicates storage Medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns producer of the Audio Book.
	 *
	 * @return String that indicates Description.
	 */
	public String getProducer() {
		return this.producer;
	}

	/**
	 * Method that returns contributor of the Audio Book.
	 *
	 * @return String that indicates contributor.
	 */
	public String getContributor() {
		return this.contributor;
	}

	/**
	 * Method that returns date of the Audio Book.
	 *
	 * @return String that indicates date.
	 */
	public String getDate() {
		return this.date;
	}

	/**
	 * Method that returns creation time of Audio Book.
	 *
	 * @return String that indicates time.
	 */
	public String getTime() {
		return this.time;
	}

	private static native int natGetAudioBook(HNDObjectLocator loc,
			AudioBook audioBookObj);
}
//[FEATURE_MEDIA_EXTENDER_END]//
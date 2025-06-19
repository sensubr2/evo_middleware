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
 *  File Name           :  Movie.java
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
 * <code>Movie</code> is concrete class which represents the Movie . Movie
 * class is extended from <code> VideoItem </code> .
 * </p>
 * 
 * <p>
 * <code>Movie</code> class is used by EPG to get Movie properties. Methods
 * that are provided are to get storage Medium, dvd region code of the Movie,
 * channel name, scheduled start time and scheduled endtime of the Movie.
 * 
 */

public class Movie extends VideoItem {

	private String storageMedium = null;

	private String dvdRegionCode = null;

	private String channelName = null;

	private String scheduledStartTime = null;

	private String scheduledEndTime = null;

	protected Movie() {
		// For restricting creation of object outside this package.
	}

	protected Movie(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetMovie(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns storage medium of the Movie.
	 * 
	 * @return String that indicates storage medium.
	 */
	public String getStorageMedium() {
		return this.storageMedium;
	}

	/**
	 * Method that returns dvd region code of the Movie.
	 * 
	 * @return String that indicates dvd region code.
	 */
	public String getDvdRegionCode() {
		return this.dvdRegionCode;
	}

	/**
	 * Method that returns channel name of the Movie.
	 * 
	 * @return String that indicates channel name.
	 */
	public String getChannelName() {
		return this.channelName;
	}

	/**
	 * Method that returns scheduled start time of the Movie.
	 * 
	 * @return String that indicates scheduled start time.
	 */
	public String getScheduledStartTime() {
		return this.scheduledStartTime;
	}

	/**
	 * Method that returns scheduled end time of the Movie.
	 * 
	 * @return String that indicates scheduled end time.
	 */
	public String getScheduledEndTime() {
		return this.scheduledEndTime;
	}

	private static native int natGetMovie(HNDObjectLocator loc, Movie movieObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
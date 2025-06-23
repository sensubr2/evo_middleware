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
 *  File Name           :  VideoBroadcast.java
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
 * <code>VideoBroadcast</code> is concrete class which represents the Video
 * Broadcast. VideoBroadcast class is extended from <code> Item </code>.
 * </p>
 * 
 * <p>
 * <code>VideoBroadcast</code> class is used by EPG to get the Video Broadcast
 * properties. Methods that are provided are to get icon, publisher of the
 * region, channel number of the Video Broadcast.
 * 
 */

public class VideoBroadcast extends VideoItem {

	private String region = null;

	private String channelNumber = null;

	protected VideoBroadcast() {
		// For restricting creation of object outside this package.
	}

	protected VideoBroadcast(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetVideoBroadcast(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns region of the Video Broadcast.
	 * 
	 * @return String that indicates region.
	 */
	public String getRegion() {
		return this.region;
	}

	/**
	 * Method that returns channel number of the Video Broadcast.
	 * 
	 * @return String that indicates channel number.
	 */
	public String getChannelNumber() {
		return this.channelNumber;
	}

	private static native int natGetVideoBroadcast(HNDObjectLocator loc,
			VideoBroadcast videoBroadcastObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
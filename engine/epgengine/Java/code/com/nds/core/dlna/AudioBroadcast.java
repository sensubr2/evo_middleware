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
 *  File Name           :  AudioBroadcast.java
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
 * <code>AudioBroadcast</code> is concrete class which represents the Audio
 * Broadcast. Audio Broadcast class is extended from <code> AudioItem </code>.
 * </p>
 * 
 * <p>
 * <code>AudioBroadcast</code> class is used by EPG to get the Audio Broadcast
 * properties. Methods that are provided are to get region, radio call sign of
 * the Audio Broadcast, radio stationId, radio Band and channel num of the Audio
 * Broadcast.
 * 
 */

public class AudioBroadcast extends AudioItem {

	private String region = null;

	private String radioCallSign = null;

	private String radioStationId = null;

	private String radioBand = null;

	private String channelNum = null;

	protected AudioBroadcast() {
		// For restricting creation of object outside this package.
	}

	protected AudioBroadcast(HNDObjectLocator loc) throws DLNAException {
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		int ret = DLNAConstants.ERROR;
		ret = natGetAudioBroadcast(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns region of the Audio Broadcast.
	 * 
	 * @return String that indicates region.
	 */
	public String getRegion() {
		return this.region;
	}

	/**
	 * Method that returns radio call sign of the Audio Broadcast.
	 * 
	 * @return String that indicates radioCallSign.
	 */
	public String getRadioCallSign() {
		return this.radioCallSign;
	}

	/**
	 * Method that returns radio StationId of the Audio Broadcast.
	 * 
	 * @return String that indicates radioStationId.
	 */
	public String getRadioStationId() {
		return this.radioStationId;
	}

	/**
	 * Method that return the radio band of the Audio Broadcast.
	 * 
	 * @return String that indicates the radioBand.
	 */
	public String getRadioBand() {
		return this.radioBand;
	}

	/**
	 * Method that returns the channel number of the Audio Broadcast
	 * 
	 * @return String that indicates channel Num.
	 */
	public String getChannelNum() {
		return this.channelNum;
	}

	private static native int natGetAudioBroadcast(HNDObjectLocator loc,
			AudioBroadcast audioBroadcastObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//
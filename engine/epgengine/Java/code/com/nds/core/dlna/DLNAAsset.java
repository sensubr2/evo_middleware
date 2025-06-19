/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNAAsset.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   vijayp  $$Date: $
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

public class DLNAAsset extends com.nds.core.media.Asset {
	/**
	 * Bitrate of the content.
	 */
	private int bitrate;

	/**
	 * Content duration in seconds.
	 */
	private int duration;

	/**
	 * DLNAAsset Constructor
	 */
	public DLNAAsset() {
		this.bitrate = 0;
		this.duration = 0;
	}

	/**
	 * Sets the bitrate of the content.
	 * 
	 * @param bitrate
	 */
	public void setBitrate(int bitrate) throws IllegalArgumentException {

		if (bitrate < 0) {
			throw new IllegalArgumentException();
		}
		this.bitrate = bitrate;
	}

	/**
	 * Sets the duration of the content to be played back.
	 * 
	 * @param duration
	 */
	public void setDuration(int duration) throws IllegalArgumentException {

		if (duration < 0) {
			throw new IllegalArgumentException();
		}
		this.duration = duration;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//
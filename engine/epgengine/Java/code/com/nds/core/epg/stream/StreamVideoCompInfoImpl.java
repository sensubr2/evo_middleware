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
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  StreamVideoCompInfoImpl.java    								*
 *  Author              :  Ramanan M	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamVideoCompInfo;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.JNI;

/**
 * Implementation of the Video Configuration interface
 */
public class StreamVideoCompInfoImpl implements StreamVideoCompInfo {

	private int horzResolution;

	private int vertResolution;

	private int aspectRatio;

	private int frameRate;

	private boolean isLineStdAllowed;

	/**
	 * Consrtuctor for the StreamVideoCompInfoImpl.
	 */
	public StreamVideoCompInfoImpl() throws StreamException {

		horzResolution = -1;
		vertResolution = -1;
		aspectRatio = -1;
		frameRate = -1;
		isLineStdAllowed = true;

		if (natGetStreamVideoParameter(this) == JNI.ERROR) {
			throw new StreamException(StreamException.GET_FAILED);
		}
	}

	/**
	 * @see Stream <code>Stream</code> for more information.
	 */
	public int getVideoHorizResolution () {
		return horzResolution;
	}

	/**
	 * @see Stream <code>Stream</code> for more information.
	 */
	public int getVideoVertResolution () {
		return vertResolution;
	}

	/**
	 * @see Stream <code>Stream</code> for more information.
	 */
	public int getVideoAspectRatio () {
		return aspectRatio;
	}

	/**
	 * @see Stream <code>Stream</code> for more information.
	 */
	public int getVideoFrameRate () {
		return frameRate;
	}

	/**
	 * @see Stream <code>Stream</code> for more information.
	 */
	public boolean isLineStandardAllowed () {
		return isLineStdAllowed;
	}

	/* ****** Native method ******* */

	 private static native int natGetStreamVideoParameter(
			StreamVideoCompInfoImpl streamVideoCompInfoImpl);
}

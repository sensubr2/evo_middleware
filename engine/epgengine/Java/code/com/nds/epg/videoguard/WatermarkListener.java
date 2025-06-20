/*******************************************************************************
 * WatermarkEventImpl.java, Created: February 23, 2021
 *
 *   Copyright (c) Synamedia Limited 2019
 *
 *   P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *   The copyright of this code and related documentation together with
 *   any other associated intellectual property rights are vested in
 *   Synamedia Limited and may not be used except in accordance with the terms
 *   of the licence that you have entered into with Synamedia Limited. 
 *   Use of this material without an express license from Synamedia Limited
 *   shall be an infringement of copyright and any other intellectual
 *   property rights that may be incorporated with this material.
 **************************************************************************************/
package com.nds.epg.videoguard;

/**
 * The <code>WatermarkListener</code> provides information on Error status of
 * the watermarking reported NG API's . The Watermark OSD needs to changes based
 * on the status.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#addWatermarkListener(WatermarkListener)
 * 
 * @author gbalasubramani
 */
public interface WatermarkListener {

	/**
	 * This notification method needs to be implemented by the application if it
	 * has to receive the NG Error for Watermarking from Engine.The NG library
	 * should support the Watermark feature else the callback will not be
	 * received.
	 * 
	 * @param {@link com.nds.epg.videoguard.WatermarkEvent} object. The object
	 *        representing the current Watermarking error status.
	 * 
	 */
	public void eventReceived(WatermarkEvent event);

}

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
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.WatermarkEvent;

/**
 * The class WatermarkEventImpl, provides the possible Error notification for
 * Watermark from NG API's.
 *
 * @author gbalasubramani
 *
 */
public class WatermarkEventImpl implements WatermarkEvent {
	private int functionID;
	private int eventID;

	public WatermarkEventImpl(final int functionID, final int eventID) {
		this.functionID = functionID;
		this.eventID = eventID;
	}

	/**
	 * Method returns the function ID posted for Watermark error
	 * 
	 * @return The Watermark function ID
	 */
	public int getFunctionID() {
		return functionID;
	}

	/**
	 * Method returns the event posted for Watermark error
	 * 
	 * @return The Watermark error.
	 */
	public int getID() {
		return eventID;
	}

}

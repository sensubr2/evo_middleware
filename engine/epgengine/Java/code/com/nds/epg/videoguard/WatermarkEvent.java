/*******************************************************************************
 * WatermarkEvent.java, Created: February 23, 2021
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
 * The interface WatermarkEvent, provides the possible Error notification for
 * Watermark from NG API's.
 *
 * @author gbalasubramani
 *
 */
public interface WatermarkEvent {
	/**
	 * The event is posted to clear all the Error
	 */
	public static final int CLEAR = 0;

	/**
	 * Method returns the function ID posted for Watermark error
	 * 
	 * @return The Watermark function ID
	 */
	public int getFunctionID();

	/**
	 * Method returns the event posted for Watermark error
	 * 
	 * @return The Watermark error.
	 */
	public int getID();

}

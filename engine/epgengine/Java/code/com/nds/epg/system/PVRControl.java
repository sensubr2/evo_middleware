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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  XTVEventSettings.java                   				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with xtv control settings 			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 27 2007 18:08:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * <code>PVRControl</code> is the interface for managing the XTV system
 * settings.
 * </p>
 */

public interface PVRControl {

	/**
	 * @deprecated
	 * Enable/disable all the PVR Functionality.
	 */
	public static final int PVR_ENABLED_TYPE_ALL = 1;

	/* **************** Review Buffer Related Settings ******************** */

	/**
	 * Returns the maximum duration of the review buffer.
	 * 
	 * @return maximum duration of the review buffer file in milliSeconds
	 */
	public int getRBDuration();

	/**
	 * Sets the maximum duration of the review buffer. Note: If review buffer
	 * limit is not set, the default duration is 30 minutes
	 * 
	 * @param duration
	 *            The maximum duration of the review buffer file in milliSeconds
	 * @param fastUpdate
	 *            true if the RB has to be updated immediately, false otherwise
	 * @throws InvalidParameterException
	 *             If the duration is invalid
	 */
	public void setRBDuration(int duration, boolean fastUpdate)
			throws InvalidParameterException;

	/**
	 * Gets the delay time at which the Review Buffer should start after tuning
	 * to a service.
	 * 
	 * @return delay time(in Seconds) after tuning to the service, at which the
	 *         RB starts
	 */
	public int getRBRecordDeferStartTime();

	/**
	 * Sets the delay time at which the Review Buffer should start after tuning
	 * to a service.
	 * 
	 * @param deferStartTime
	 *            the delay time (in Seconds).
	 * @throws InvalidParameterException
	 *             for an invalid delay time
	 */
	public void setRBRecordDeferStartTime(int deferStartTime)
			throws InvalidParameterException;

	/* **************** Stream Related Settings ******************** */

	/**
	 * Gets the default average bit rate at which the data is being streamed.
	 * 
	 * @return default avg bit rate
	 */
	public int getDefaultAverageBitrate();

	/**
	 * Sets the default average bit rate at which the data is being streamed.
	 * 
	 * @param defaultAvgBitRate
	 *            the average bit rate that is to be set as default
	 * @throws InvalidParameterException
	 *             if an error occured
	 */
	public void setDefaultAverageBitrate(int defaultAvgBitRate)
			throws InvalidParameterException;

	/* **************** Subtitle Related Settings ******************** */

	/**
	 * Returns whether the closed captions are set for the system.
	 * 
	 * @return true if closed captions are enabled, false otherwise
	 */
	public boolean isClosedCaptionsEnabled();

	/**
	 * Enables or Disables the closed captions for the system.
	 * 
	 * @param enable
	 *            true if it has to enabled, false if it has to be disabled
	 */
	public void setClosedCaptionsEnabled(boolean enable);

	/* The foll two should go into Display Control */
	/**
	 * Gets the list of preffered ISO639 subtitle languages
	 * 
	 * @return ISO639 Language that is the preffered subtitile language
	 */
	public String[] getPrefferedAudioLanguages();

	/**
	 * Sets the list of preffered ISO639 subtitle languages
	 * 
	 * @param iso639Lang
	 *            ISO639 Language that has to be set as the subtitle language
	 * @throws InvalidParameterException
	 *             If the lang is invalid
	 */
	public void setPrefferedAudioLanguages(String[] iso639Lang)
			throws InvalidParameterException;

	/**
	 * Gets the list of preffered ISO639 subtitle languages
	 * 
	 * @return ISO639 Language that is the preffered subtitile language
	 */
	public String[] getPrefferedSubtitleLanguages();

	/**
	 * Sets the list of preffered ISO639 subtitle languages
	 * 
	 * @param iso639Lang
	 *            ISO639 Language that has to be set as the subtitle language
	 * @throws InvalidParameterException
	 *             If the lang is invalid
	 */
	public void setPrefferedSubtitleLanguages(String[] iso639Lang)
			throws InvalidParameterException;

	/* **************** LED Related Settings ******************** */

	/**
	 * Gets the mode in which the LEDs are displayed on the front panel. The
	 * values could be: 0 - LED Mode Off, 1 - LED Mode Normal, 2 - LED Mode Demo
	 * (special mode for demostrating leds operations)
	 * 
	 * @return the current LED Mode
	 */
	public int getLEDMode();

	/**
	 * Sets the mode in which the LEDs are displayed on the front panel. The
	 * values could be: 0 - LED Mode Off, 1 - LED Mode Normal, 2 - LED Mode Demo
	 * (special mode for demostrating leds operations)
	 * 
	 * @param ledMode
	 *            the current LED Mode to set.
	 * @throws InvalidParameterException
	 *             Invalid LED mode
	 */
	public void setLEDMode(int ledMode) throws InvalidParameterException;

	/* The foll two should go into TransportStream package */

	/**
	 * Gets the number of tuners currently available for XTV Services usage
	 * 
	 * @return number of tuners
	 */
	public int getNumTuners();

	/**
	 * Sets the number of tuners that are currently available for the system.
	 * 
	 * @param numTuners
	 *            number of tuners to set
	 * @throws InvalidParameterException
	 *             Invalid number of tuners
	 */
	public void setNumTuners(int numTuners) throws InvalidParameterException;

	/* **************** Recording Related Settings ******************** */

	/**
	 * Set the both Event start & End guard time in seconds
	 * 
	 * @param time
	 *            The guard time in milliSeconds
	 * @param mode
	 *            0-Start gurad time, 1-End gurard time
	 * @throws InvalidParameterException
	 *             Invalid Guard Time pr guard time type
	 */
	public void setRecordGuardTime(int time, int guardTimeType)
			throws InvalidParameterException;

	/**
	 * get the Event guard time
	 * 
	 * @param mode
	 *            0-Start guard time, 1-End guard time
	 * @return The guard time in milliSeconds
	 * @throws InvalidParameterException
	 *             Invalid Guard Time type
	 */
	public int getRecordGuardTime(int guardTimeType)
			throws InvalidParameterException;

	/**
	 * Retrieves the maximum latency allowed for a recording. Beyond this
	 * amount, the recording is considered a partial recording
	 * 
	 * @return The allowed latency (in milliseconds).
	 * @throws StreamException
	 *             if an error occurred.
	 */
	public int getAllowedLatency();

	/**
	 * Sets the maximum latency allowed for a recording. Beyond this amount, the
	 * recording is considered a partial recording
	 * 
	 * @param duration
	 *            The allowed latency (in milliseconds).
	 * @throws InvalidParameterException
	 *             if an error occurred.
	 */
	public void setAllowedLatency(int duration)
			throws InvalidParameterException;
}

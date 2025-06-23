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
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  XTVControlimpl.java                  				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv control settings 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   rajaneethy  $$Date:   Nov 10 2006 18:24:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class PVRControlImpl implements PVRControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_RB_DURATION_MASK = 0x0001;

	private static final int COMMIT_RB_START_TIME_MASK = 0x0002;

	private static final int COMMIT_LED_MODE_MASK = 0x0004;

	private static final int COMMIT_PVR_AVG_BIT_RATE_MASK = 0x0008;

	private static final int COMMIT_PVR_CLOSED_CAPTION_ENABLED_MASK = 0x0010;

	private static final int COMMIT_PVR_SUBTITLE_LANG_MASK = 0x0020;

	private static final int COMMIT_PVR_AUDIO_LANG_MASK = 0x0040;

	private static final int COMMIT_PVR_NUM_TUNERS_MASK = 0x0080;

	private static final int COMMIT_PVR_ALLOWED_LATENCY_MASK = 0x0100;

	private static final int COMMIT_PVR_START_RECORD_GUARD_TIME_MASK = 0x0200;

	private static final int COMMIT_PVR_END_RECORD_GUARD_TIME_MASK = 0x0400;

	/**
	 * Max RB Duration = 180 mins (180*60*1000) mSec
	 */
	private static final int MAX_RB_DURATION_ALLOWED = 10800000;

	private static final int MAX_PREF_XLANGUAGES = 15;

	/**
	 * Data Members
	 */
	private String[] pvrSubtitleLang;

	private String[] pvrAudioLang;

	private int commitMask;

	private int rbDuration;

	private int rbStartTime;

	private int ledMode;

	private int pvrAvgBitRate;

	private int pvrCcEnabled;

	private int numTuners;

	private int pvrAllowedLatency;

	private int pvrStartRecordGuardTime;

	private int pvrEndRecordGuardTime;

	/**
	 * Empty Constructor
	 */
	public PVRControlImpl() {

		commitMask = COMMIT_NONE_MASK;
		rbDuration = JNI.ERROR;
		rbStartTime = JNI.ERROR;
		ledMode = JNI.ERROR;
		pvrAvgBitRate = JNI.ERROR;
		pvrCcEnabled = JNI.ERROR;
		numTuners = JNI.ERROR;
		pvrStartRecordGuardTime = JNI.ERROR;
		pvrEndRecordGuardTime = JNI.ERROR;
		pvrAllowedLatency = JNI.ERROR;
		pvrSubtitleLang = new String[MAX_PREF_XLANGUAGES];
		pvrAudioLang = new String[MAX_PREF_XLANGUAGES];

	}

	/* **************** Review Buffer Related Settings ******************** */

	/**
	 * Returns the maximum duration of the review buffer file.
	 * 
	 * @return maximum duration of the review buffer file
	 */
	public int getRBDuration() {
		return rbDuration;
	}

	/**
	 * Sets the maximum duration of the review buffer file. Note: If review
	 * buffer limit is not set, the default duration is 30 minutes
	 * 
	 * @param duration
	 *            The maximum duration of the review buffer file
	 * @throws InvalidParameterException
	 *             If the duration is invalid
	 */
	public void setRBDuration(final int duration, final boolean fastUpdate)
			throws InvalidParameterException {

		if (duration < 0 && duration > MAX_RB_DURATION_ALLOWED) {
			throw new InvalidParameterException(0,
					"Invalid RB Duration, should be b/w 0 -180 mins");
		}

		natSetRBUpdateMode(fastUpdate);

		rbDuration = duration;
		commitMask |= COMMIT_RB_DURATION_MASK;
	}

	/**
	 * Gets the delay time at which the Review Buffer should start after tuning
	 * to a service.
	 * 
	 * @return delay time after tuning to the service, at which the RB starts
	 */
	public int getRBRecordDeferStartTime() {
		return rbStartTime;
	}

	/**
	 * Sets the delay time at which the Review Buffer should start after tuning
	 * to a service.
	 * 
	 * @param deferStartTime
	 *            the delay time
	 * @throws InvalidParameterException
	 *             for an invalid delay time
	 */
	public void setRBRecordDeferStartTime(final int deferStartTime)
			throws InvalidParameterException {

		if (deferStartTime < 0) {
			throw new InvalidParameterException(0,
					"Invalid RB defer start time");
		}
		rbStartTime = deferStartTime;
		commitMask |= COMMIT_RB_START_TIME_MASK;
	}

	/* **************** Stream Related Settings ******************** */

	/**
	 * Gets the default average bit rate at which the data is being streamed.
	 * 
	 * @return default avg bit rate
	 */
	public int getDefaultAverageBitrate() {
		return pvrAvgBitRate;
	}

	/**
	 * Sets the default average bit rate at which the data is being streamed.
	 * 
	 * @param defaultAvgBitRate
	 *            the average bit rate that is to be set as default
	 * @throws InvalidParameterException
	 *             if an error occured
	 */
	public void setDefaultAverageBitrate(final int defaultAvgBitRate)
			throws InvalidParameterException {

		if (defaultAvgBitRate < 0) {
			throw new InvalidParameterException(0, "Invalid Avg bit rate");
		}
		pvrAvgBitRate = defaultAvgBitRate;
		commitMask |= COMMIT_PVR_AVG_BIT_RATE_MASK;
	}

	/* **************** Subtitle Related Settings ******************** */

	/**
	 * Returns whether the closed captions are set for the system.
	 * 
	 * @return true if closed captions are enabled, false otherwise
	 */
	public boolean isClosedCaptionsEnabled() {
		return (pvrCcEnabled > 0);
	}

	/**
	 * Enables or Disables the closed captions for the system.
	 * 
	 * @param enable
	 *            true if it has to enabled, false if it has to be disabled
	 */
	public void setClosedCaptionsEnabled(final boolean enable) {

		if (enable) {
			pvrCcEnabled = 1;
		} else {
			pvrCcEnabled = 0;
		}
		commitMask |= COMMIT_PVR_CLOSED_CAPTION_ENABLED_MASK;
	}

	/* The foll two should go into Display Control */

	/**
	 * Gets the preffered ISO639 subtitle language
	 * 
	 * @return ISO639 Language that is the preffered subtitile language
	 */
	public String[] getPrefferedAudioLanguages() {
		return pvrAudioLang;
	}

	/**
	 * Sets the preffered ISO639 subtitle language to the given language.
	 * 
	 * @param iso639Lang
	 *            ISO639 Language that has to be set as the subtitle language
	 * @throws InvalidParameterException
	 *             If the lang is invalid
	 */
	public void setPrefferedAudioLanguages(final String[] iso639Lang)
			throws InvalidParameterException {

		if ((iso639Lang == null) || (iso639Lang.length < 1)
				|| (iso639Lang.length > 3)) {
			throw new InvalidParameterException(0, "Invalid ISO 639 Language");
		}
		pvrAudioLang = iso639Lang;
		commitMask |= COMMIT_PVR_AUDIO_LANG_MASK;
	}

	/**
	 * Gets the preffered ISO639 subtitle language
	 * 
	 * @return ISO639 Language that is the preffered subtitile language
	 */
	public String[] getPrefferedSubtitleLanguages() {
		return pvrSubtitleLang;
	}

	/**
	 * Sets the preffered ISO639 subtitle language to the given language.
	 * 
	 * @param iso639Lang
	 *            ISO639 Language that has to be set as the subtitle language
	 * @throws InvalidParameterException
	 *             If the lang is invalid
	 */
	public void setPrefferedSubtitleLanguages(final String[] iso639Lang)
			throws InvalidParameterException {

		if ((iso639Lang == null) || (iso639Lang.length < 1)
				|| (iso639Lang.length > 3)) {
			throw new InvalidParameterException(0, "Invalid ISO 639 Language");
		}
		pvrSubtitleLang = iso639Lang;
		commitMask |= COMMIT_PVR_SUBTITLE_LANG_MASK;
	}

	/* **************** LED Related Settings ******************** */

	/**
	 * Gets the mode in which the LEDs are displayed on the front panel. The
	 * values could be: 0 - LED Mode Off, 1 - LED Mode Normal, 2 - LED Mode Demo
	 * (special mode for demostrating leds operations)
	 * 
	 * @return the current LED Mode
	 */
	public int getLEDMode() {
		return ledMode;
	}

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
	public void setLEDMode(final int ledMode) throws InvalidParameterException {

		if ((ledMode < 0) || (ledMode > 2)) {
			throw new InvalidParameterException(0, "Invalid led mode");
		}
		this.ledMode = ledMode;
		commitMask |= COMMIT_LED_MODE_MASK;
	}

	/* The foll two should go into TransportStream package */

	/**
	 * Gets the number of tuners currently available for XTV Services usage
	 * 
	 * @return number of tuners
	 */
	public int getNumTuners() {
		return numTuners;
	}

	/**
	 * Sets the number of tuners that are currently available for the system.
	 * 
	 * @param numTuners
	 *            number of tuners to set
	 * @throws InvalidParameterException
	 *             Invalid number of tuners
	 */
	public void setNumTuners(final int numTuners)
			throws InvalidParameterException {

		if ((numTuners < TransportStreamManager.TUNER_1)
				|| (numTuners > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid num of tuners");
		}
		this.numTuners = numTuners;
		commitMask |= COMMIT_PVR_NUM_TUNERS_MASK;
	}

	/* **************** Recording Related Settings ******************** */

	/**
	 * get the Event guard time in seconds
	 * 
	 * @param mode
	 *            0-Start guard time, 1-End guard time
	 * @return The guard time in seconds
	 */
	public int getRecordGuardTime(final int guardTimeType)
			throws InvalidParameterException {

		int recordGuardTime = 0;

		switch (guardTimeType) {
		case 0:
			// Start Guard Time
			recordGuardTime = pvrStartRecordGuardTime;
			break;

		case 1:
			// End Guard Time
			recordGuardTime = pvrEndRecordGuardTime;
			break;

		default:
			throw new InvalidParameterException(0, "Invalid Guard Time Type");
		}
		return recordGuardTime;
	}

	/**
	 * Set the both Event start & End guard time in seconds
	 * 
	 * @param time
	 *            The guard time in seconds
	 * @param mode
	 *            0-Start gurad time, 1-End gurard time
	 */
	public void setRecordGuardTime(final int time, final int guardTimeType)
			throws InvalidParameterException {

		if (time < 0 || guardTimeType < 0 || guardTimeType > 2) {
			throw new InvalidParameterException(0, "Invalid Guard Time");
		}

		switch (guardTimeType) {
		case 0:
			// Start Guard Time
			pvrStartRecordGuardTime = time;
			commitMask |= COMMIT_PVR_START_RECORD_GUARD_TIME_MASK;
			break;

		case 1:
			// End Guard Time
			pvrEndRecordGuardTime = time;
			commitMask |= COMMIT_PVR_END_RECORD_GUARD_TIME_MASK;
			break;

		default:
			throw new InvalidParameterException(0, "Invalid Guard Time Type");
		}
	}

	/**
	 * Retrieves the maximum latency allowed for a recording. Beyond this
	 * amount, the recording is considered a partial recording
	 * 
	 * @return The allowed latency (in milliseconds).
	 * @throws StreamException
	 *             if an error occurred.
	 */
	public int getAllowedLatency() {
		return pvrAllowedLatency;
	}

	/**
	 * Sets the maximum latency allowed for a recording. Beyond this amount, the
	 * recording is considered a partial recording
	 * 
	 * @param duration
	 *            The allowed latency (in milliseconds).
	 * @throws StreamException
	 *             if an error occurred.
	 */
	public void setAllowedLatency(final int duration)
			throws InvalidParameterException {

		if (duration < 0) {
			throw new InvalidParameterException(0, "Invalid AllowedLatency");
		}
		pvrAllowedLatency = duration;
		commitMask |= COMMIT_PVR_ALLOWED_LATENCY_MASK;
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setXTVControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/* Native Function */

	private static native int natSetRBUpdateMode(boolean fastUpdate);
}

/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  DisplayControl.java
 *  Author              :  raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.DisplayControl;
import java.awt.Rectangle;

/**
 * <code>DisplayControlImpl</code> is the implementation of the
 * <code>DisplayControl</code> abstract class
 * 
 */
public class DisplayControlImpl implements DisplayControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_DISPLAY_LANGUAGE_MASK = 0x0001;

	private static final int COMMIT_CA_LANGUAGE_MASK = 0x0002;

	private static final int COMMIT_CHANNEL_BANNER_TIME_MASK = 0x0004;

	private static final int COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK = 0x0008;

	private static final int COMMIT_CUSTOM_OSD_LANGUAGE_MASK = 0x0010;

	private static final int COMMIT_SD_OSD_SAFE_AREA_MASK = 0x0020;

	private static final int COMMIT_PREFERRED_DISPLAY_LANGUAGE_MASK = 0x0040;    

	public static final int MAX_DISPLAY_LANG_PREF = 1; //this value should be same as EPGE_NV_MAX_EPG_PREF_LANG. when this value is Changed, we have to change the value of EPGE_NV_MAX_EPG_PREF_LANG in nvcfg_project.h
	
	/*
	 * Rectangle OSD area
	 */

	private Rectangle recArea;

	/*
	 * Preferred Display language
	 */
	private String[] preferredDisplayLanguage;

	/*
	 * Display language
	 */
	private String displayLanguage;

	/*
	 * CA language
	 */
	private String caLanguage;

	/* The custom osd language. */
	private String customOSDLang;
	
	/*
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * number of seconds to display the channel banner for
	 */
	private int channelBannerTimeSecs;

	/**
	 * event remainder notification time
	 */
	private int eventReminderNotificationTime;

	/**
	 * On screen langauge enable data.
	 */
	private int onScreenLanguages;
    
	/**
	 * Constructor, it makes a native call and populates the
	 * <code>DisplayControl</code> object
	 */
	public DisplayControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		channelBannerTimeSecs = JNI.ERROR;
		eventReminderNotificationTime = JNI.ERROR;
		displayLanguage = null;
        preferredDisplayLanguage = new String[MAX_DISPLAY_LANG_PREF];
		caLanguage = null;
		recArea = new Rectangle();
		onScreenLanguages = JNI.ERROR;
	}

	/**
	 * Get the number of seconds to display the channel banner for
	 * 
	 * @return The number of seconds to display the channel banner for
	 */
	public int getChannelBannerTime() {
		return channelBannerTimeSecs;
	}

	/**
	 * Set the number of seconds to display the channel banner for
	 * 
	 * @param iSecs
	 *            The number of seconds to display the channel banner for
	 * @throws InvalidParameterException
	 */
	public void setChannelBannerTime(final int iSecs)
			throws InvalidParameterException {
		if (iSecs < 0) {
			throw new InvalidParameterException(0,
					"Banner Time can not be negative");
		}

		channelBannerTimeSecs = iSecs;
		commitMask |= COMMIT_CHANNEL_BANNER_TIME_MASK;
	}

	/**
	 * get the event reminder notification time
	 * 
	 * @return event reminder notification time in seconds
	 */
	public int getEventReminderNotificationTime() {

		return eventReminderNotificationTime;
	}

	/**
	 * Set the event reminder notification time
	 * 
	 * @param iSecs
	 *            The number of seconds to set the event reminder notification
	 *            time for
	 * @throws InvalidParameterException
	 */
	public void setEventReminderNotificationTime(final int iSecs)
			throws InvalidParameterException {
		if (iSecs < 0)
			throw new InvalidParameterException(0,
					"Banner Time can not be negative");

		eventReminderNotificationTime = iSecs;
		commitMask |= COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK;
	}

	/**
	 * Get the ISO639 code of the current box language
	 *
	 * @return The ISO639 code of the current box language
	 */
	public String getDisplayLanguage() {

		return displayLanguage;
	}

	/**
	 * Get the ISO639 code of the preferred language
	 *
	 * @return The ISO639 code of the preferred language      
	 */
	public String getPreferredDisplayLanguage(int prefType)
			throws InvalidParameterException {

		if (prefType < DisplayControl.DISPLAY_PREF1_LANG
				|| prefType > DisplayControl.DISPLAY_PREF2_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}

		return preferredDisplayLanguage[prefType];
	}

	/**
	 * Get the ISO639 code of the current CA language
	 * 
	 * @return The ISO639 code of the current CA language
	 */
	public String getCALanguage() {
		return caLanguage;
	}

	/**
	 * Set the ISO639 code of the current box language
	 * 
	 * @param lang
	 *            The ISO639 code of the language to set
	 * @throws InvalidParameterException
	 */
	public void setDisplayLanguage(final String lang)
			throws InvalidParameterException {
		if ((lang == null) || (lang.length() != OSD_LANG_CODE_STR_LEN)) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		}

		displayLanguage = lang;
		commitMask |= COMMIT_DISPLAY_LANGUAGE_MASK;
	}


	/**
	 * Set the ISO639 code of the preferred language
	 * 
	 * @param prefType
	 *            The preference type for which the language has to be set
	 *        isoLang
	 *            The ISO639 code of the language to set.
	 * @throws InvalidParameterException
	 */
	public void setPreferredDisplayLanguage(int prefType, String isoLang)
			throws InvalidParameterException {

		if (prefType < DisplayControl.DISPLAY_PREF1_LANG
				|| prefType > DisplayControl.DISPLAY_PREF2_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}
		if ((isoLang == null) || (isoLang.length() != OSD_LANG_CODE_STR_LEN)) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		} else {
			preferredDisplayLanguage[prefType] = isoLang;
		}
		commitMask |= COMMIT_PREFERRED_DISPLAY_LANGUAGE_MASK;
	}

	/**
	 * Set the ISO639 code of the current CA language
	 * 
	 * @param lang
	 *            The ISO639 code of the language to set
	 * @throws InvalidParameterException
	 */
	public void setCALanguage(final String lang)
			throws InvalidParameterException {
		if ((lang == null) || (lang.length() != OSD_LANG_CODE_STR_LEN)) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		}

		caLanguage = lang;
		commitMask |= COMMIT_CA_LANGUAGE_MASK;
	}

	public String getCustomOSDLanguage() {
		return customOSDLang;
	}

	public void setCustomOSDLanguage(final String lang) {
		if ((lang == null) || (lang.length() != OSD_LANG_CODE_STR_LEN)) {
			throw new IllegalArgumentException();
		}
		customOSDLang = lang;
		commitMask |= COMMIT_CUSTOM_OSD_LANGUAGE_MASK;
	}

	/**
	 * Set Default HourGlass using ResourceID
	 * 
	 * @param ResourceID
	 *            ID for specific Image type
	 * @param xPos
	 *            X coordinate of top-left of displayed hourglass
	 * @param yPos
	 * @param waitTimeBeforeShow
	 *            Number of seconds to wait during loading before showing
	 *            hourglass
	 * 
	 * @throws InvalidParameterException
	 *             If one of the above parameters are Invalid
	 */
	public void setDefaultHourGlass(final int ResourceID, final int xPos,
			final int yPos, final int waitTimeBeforeShow)
			throws InvalidParameterException {
		final int rStatus = natSetDefaultHourGlass(ResourceID, xPos, yPos,
				waitTimeBeforeShow);

		if (rStatus < 0) {
			if (rStatus == -1) {
				throw new InvalidParameterException(0, "Invalid ResourceID ");
			} else {
				throw new InvalidParameterException(0, "Invalid parameter ");
			}
		}
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}
	
	public void setSDOSDSafeArea(final Rectangle area) {

		if (area == null) {
			throw new IllegalArgumentException();
		}
		this.recArea = area;
		commitMask |= COMMIT_SD_OSD_SAFE_AREA_MASK;
	}

	public Rectangle getSDOSDSafeArea() {
		return this.recArea;
	}    

	public int getOnScreenLanguageEnableData() {
		return this.onScreenLanguages;
	}
	
	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setDisplayControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * ********************************* Native Calls
	 * ************************************************
	 */
	private native int natSetDefaultHourGlass(int ResourceID, int xPos,
			int yPos, int waitTimeBeforeShow);

}

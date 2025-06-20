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

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import java.awt.Rectangle;

/**
 * The interface <code>DisplayControl</code> controls the On Screen Display
 * settings, such as the banner timeout, the display language and so on.
 *
 */
public interface DisplayControl {

	/**
	 * Length of ISO639 Language Code
	 */
	public static final int OSD_LANG_CODE_STR_LEN = 3;

	/**
	 * Max number of channels supported
	 */
	public static final int OSD_MAX_CHANNEL_NUMBER = 255;

	public static final int DISPLAY_PREF1_LANG = 0;

	public static final int DISPLAY_PREF2_LANG = 1;

	/**
	 * Get the number of seconds to display the channel banner for
	 *
	 * @return The number of seconds to display the channel banner for
	 */
	public int getChannelBannerTime();

	/**
	 * Set the number of seconds to display the channel banner for. Stores only
	 * in local cache. Manager needs to call setOSDControl to save the changes
	 * to NVRAM
	 *
	 * @param iSecs
	 *            The number of seconds to display the channel banner for
	 * @throws InvalidParameterException
	 * 			If banner display time is negative
	 */
	public void setChannelBannerTime(int iSecs)
			throws InvalidParameterException;

	/**
	 * Get the event reminder notification time
	 *
	 * @return the event reminder notification time in seconds
	 */
	public int getEventReminderNotificationTime();

	/**
	 * Set the event reminder notification time which Stores only in local cache.
	 * Manager needs to call setOSDControl to save the changes to NVRAM
	 *
	 * @param iSecs
	 *            The number of seconds to set for event reminder notification time
	 * @throws InvalidParameterException
	 * 		   	If banner display time is negative
	 */
	public void setEventReminderNotificationTime(int iSecs)
			throws InvalidParameterException;

	/**
	 * Get the ISO639 code of the current box language
	 *
	 * @return The ISO639 code of the current box language
	 */
	public String getDisplayLanguage();

	/**
	 * Get the ISO639 code of the preferred language
	 *
	 * @param prefType
	 *            Gets the preferred language based on the pref type
	 * @throws InvalidParameterException
	 *          if pref type is not in valid range 
	 */
	public String getPreferredDisplayLanguage(int prefType)
			throws InvalidParameterException;

	/**
	 * Set the ISO639 code of the current box language. Stores only in local
	 * cache. Manager needs to call setOSDControl to save the changes to NVRAM
	 *
	 * @param lang
	 *            The ISO639 code of the language to set
	 * @throws InvalidParameterException
	 * 			if Invalid/null language ISO code is mentioned
	 */
	public void setDisplayLanguage(String lang)
			throws InvalidParameterException;

	/**
	 * Set the ISO639 code of the preferred menu language. Stores only in local
	 * cache. Manager needs to call setOSDControl to save the changes to NVRAM
	 *
	 * @param prefType
	 *            The preference type for which the language has to be set
	 *        isoLang
	 *            The ISO639 code of the language to set.
	 * @throws InvalidParameterException
	 * 			if Invalid/null language ISO code is mentioned
	 *          if pref type is not in valid range 
	 */
	public void setPreferredDisplayLanguage(int prefType, String isoLang)
			throws InvalidParameterException;

	/**
	 * @deprecated This method will not be supported
	 *
	 * Because of CA legacy restriction, the get method may return different
	 * language code, when two different language codes are referred for single
	 * language.
	 * Middleware is planned to not support this method. EPG is also not using
	 * this method for any functional purpose. EPG is always setting the display
	 * language (OSD Language)
	 *
	 * Get the ISO639 code of the current CA language
	 *
	 * @return The ISO639 code of the CA language
	 */
	public String getCALanguage();

	/**
	 * Set the ISO639 code of the current CA language. Stores only in local
	 * cache. Manager needs to call setOSDControl to save the changes to CASM
	 *
	 * @param lang
	 *            The ISO639 code of the language to set
	 * @throws InvalidParameterException
	 * 			if Invalid/null language ISO code is mentioned
	 */
	public void setCALanguage(String lang)
			throws InvalidParameterException;


	/**
	 * Set default HourGlass using ResourceID
	 *
	 * @param int ResourceID  ID for specific Image type
	 * @param int xPos X coordinate of top-left of displayed hourglass
	 * @param int yPos
	 * @param int waitTimeBeforeShow  Number of seconds to wait during loading
	 * 							 before showing hourglass
	 *
	 *
	 * @throws InvalidParameterException
	 *				If one of the above parameters are Invalid
	 */
	public void setDefaultHourGlass(int ResourceID,  int xPos, int yPos, int waitTimeBeforeShow)
				throws InvalidParameterException;

	/**
	 * Get the ISO639 code of the current custom OSD language. In case NVRAM read fails,
	 * default language specified in client.h will be returned.
	 *
	 * @return The ISO639 code of the current language
	 */
	public String getCustomOSDLanguage();

	/**
	 * Set the ISO639 code of the current custom OSD language. Stores only in local
	 * cache. To persist in NVRAM call {@link SystemManager#setDisplayControl}.
	 *
	 * @param lang
	 *            The ISO639 code of the language to set
	 * @throws IllegalArgumentException
	 * 			if lang length is not 3 / null language ISO code is mentioned
	 */
	public void setCustomOSDLanguage(String lang);

	/**
	 * Set the area for SD OSD for re-sizing the SD OSD.This data will be
	 * persist and will be applicable in subsequent boot-up also. <b>This method
	 * expects Rectangle object as input which has dimension and coordinate
	 * information. <br>
	 * The first 2 parameters x, y of Rectangle represents the top-left
	 * coordinates of SD OSD window w.r.t original top left corner.The
	 * parameters width and height represents the dimension of SD OSD.</b> <li>
	 * <b>Example:</b><li>If current resolution is (720 * 576) and application
	 * passes area as (1,0,719,576), OSD will be drawn from x coordinate 1 and
	 * will be right aligned(means will be shifted 1 pixel left and right
	 * dimensions will not be changed in horizontal resize)<br> <li>
	 * Similarly if the parameters passed are <b>(1,0,718,576)</b>, OSD will be
	 * drawn by shrinking 1 pixel from both the sides(horizontal center aligned)
	 * <br><li>
	 * If parameters passed are <b>(0,1,720,575)</b>, OSD will be drawn by
	 * shrinking 1 pixel from top(means will be shifted 1 pixel down and bottom
	 * dimensions will not be changed in vertical resize)<br><li>
	 * If parameters passed are <b>(0,1,720,574)</b>,OSD will be drawn by
	 * shrinking 1 pixel from both the sides-top and bottom(Vertical center
	 * aligned)
	 * 
	 * @param area
	 *            : {@link java.awt.Rectangle} area object which contains
	 *            {@link java.awt.Dimension} & {@link java.awt.Point} for SD OSD
	 *            re-sizing.
	 * 
	 * @throws IllegalArgumentException
	 *             - if input object is null.
	 * 
	 */
	public void setSDOSDSafeArea(Rectangle area);

	/**
	 * Get the area of SD OSD from PersistentStore.<b>This method will return a
	 * rectangle object which has dimension and coordinate information</b>. <br>
	 * <b>The first 2 parameters x, y of Rectangle represents the top-left
	 * coordinates of SD OSD window w.r.t original top left corner.The
	 * parameters width and height represents the dimension of SD OSD</b><br>
	 * .
	 * 
	 * Please see the set API <b> setSDOSDSafeArea</b> for more details
	 * 
	 * @return {@link java.awt.Rectangle} object which contains
	 *         {@link java.awt.Dimension} & {@link java.awt.Point}
	 * 
	 */
	public Rectangle getSDOSDSafeArea();

	/**
	 * Get the supported on screen languages. It is project specific raw data, 
	 * each bit represents a language. EPG decodes the data. 
	 *
	 * @return enable data.
	 */
	public int getOnScreenLanguageEnableData();

}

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
 *  File Name           :  LocaleControl.java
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

/**
 * The <code>LocaleControl</code> provides an interface to control the
 * settings pertaining to the region such as the region ID, the box language,
 * local time zone etc.
 * 
 */
public interface LocaleControl {

	/**
	 * The region_time_offset field is an 8 bit value. Bit 7 (MSB) indicates
	 * whether DST is currently on, Bits 6-0 provide the actual time offset in
	 * 0.5 hour increments in an eastware direction from the international date
	 * line.
	 */
	public static final byte TIME_OFFSET_BITMASK = (byte) 127;

	/**
	 * The automatic region time offset increment used
	 * 
	 */
	public static final byte TIME_OFFSET_AUTO = (byte) 127;

	/**
	 * Max value of the region ID
	 */
	public static final int MAX_REGION_ID = 15;

	/**
	 * Get the region id
	 * 
	 * @return int region id ranging from 0 to 15.
	 */
	public int getRegionId();

	/**
	 * Set the region id. Stores only in local cache. Manager needs to call
	 * setLocaleControl to save the changes to NVRAM
	 * 
	 * @param int
	 *            regionId that is to be set
	 * @throws InvalidParameterException
	 *             when the regionID is invalid
	 */
	public void setRegionId(int regionID) throws InvalidParameterException;

	/**
	 * Get the default box language
	 * 
	 * @return the default box language String
	 */
	public String getBoxLanguage();

	/**
	 * Set the default box language to the ISO639 lang mentioned in the
	 * parameter. Stores only in local cache. Manager needs to call
	 * setLocaleControl to save the changes to NVRAM
	 * 
	 * @param lang
	 *            The default Box Language to be set in ISO639
	 * @throws InvalidParameterException
	 *             when the language passed as String is invalid
	 */
	public void setBoxLanguage(String lang) throws InvalidParameterException;

	/**
	 * Get the number of half hours the user has selected as their timezone
	 * 
	 * @return The number of half-hours the user has selcted as their timezone
	 */
	public int getTimeZone();

	/**
	 * Set the number of half hours the user has selected as their timezone Stores only in
	 * local cache. Manager needs to call setLocaleControl to save the changes
	 * to NVRAM
	 * 
	 * @param iHalfHours
	 *            The number of half hours to save as the region offset 
	 * @throws InvalidParameterException
	 *             when the timeZone is greater than the difference of 24 hours
	 */
	public void setTimeZone(int iHalfHours) throws InvalidParameterException;

}

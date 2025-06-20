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
 *  Task/Module Name    :  com.nds.epg.setup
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

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.LocaleControl;

public final class LocaleControlImpl implements LocaleControl {

	/**
	 * Default box language
	 */
	public String boxLanguage;

	/**
	 * Local Time zone
	 */
	public int timeZoneOffset;

	/**
	 * The region ID
	 */
	public int regionID;

	/**
	 * Constructs a <code>LocaleControlImpl</code>
	 */
	public LocaleControlImpl() {
		/* Initialise attributes to default values */
		timeZoneOffset = JNI.ERROR;
		regionID = JNI.ERROR;
		boxLanguage = new String();
	}

	/**
	 * Get the region id from the NVRAM
	 * 
	 * @return int region id ranging from 0 to 15.
	 */
	public int getRegionId() {

		return this.regionID;
	}

	/**
	 * Set the region id to the NVRAM
	 * 
	 * @param int region
	 * @return 0 if successful <0 if not successful
	 * @throws InvalidParameterException
	 */
	public void setRegionId(final int regionID)
			throws InvalidParameterException {
		if (regionID < 0 || regionID > MAX_REGION_ID) {
			throw (new InvalidParameterException(0,
					"Region ID must be between 0 and 15"));
		}
		this.regionID = regionID;
	}

	/**
	 * Get the default box language
	 * 
	 * @return the default box language String
	 */
	public String getBoxLanguage() {

		return this.boxLanguage;
	}

	/**
	 * Set the default box language to the lang mentioned in the parameter
	 * 
	 * @param lang
	 *            The default Box Language to be set
	 * @return
	 * @throws UnableToSetParameterException
	 */
	public void setBoxLanguage(final String lang)
			throws InvalidParameterException {
		if (lang == null)
			throw new InvalidParameterException(0,
					"Null String passed as argument to setBoxLanguage");
		this.boxLanguage = lang;

	}

	/**
	 * Get the number of half hours the user has selected as their timezone
	 * 
	 * @return The number of half-hours the user has selcted as their timezone
	 */
	public int getTimeZone() {

		return this.timeZoneOffset;
	}

	/**
	 * Set the number of half hours the user has selected as their timezone
	 * 
	 * @param iHalfHours
	 *            The number of half hours to save as the region offset
	 * @return 0 if set successful Non-zero (error number) if failed
	 * @throws InvalidParameterException
	 */
	public void setTimeZone(final int iHalfHours)
			throws InvalidParameterException {

		if (iHalfHours < (byte) (-24) || iHalfHours > (byte) 24) {
			throw (new InvalidParameterException(0,
					"Time Zone Offset can not be more than 24 Hours"));
		}
		this.timeZoneOffset = iHalfHours;
	}
}
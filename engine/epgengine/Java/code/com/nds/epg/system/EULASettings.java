/* ******************************************************************************
 *           Copyright (c) 2013       : CISCO Video Technology PVT Ltd          *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in CISCO Video Technology PVT Ltd.  *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.system                                   *
 *  File Name           :  EULASettings.java                                    *
 *  Author              :  Gangatharan R/Tomy Joseph                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Provides EULA (End User License Aggrement) status    *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.system;

/**
 * <p>
 * <CODE>EULASettings</CODE> interface for providing EULA(End User License
 * Aggrement) related settings. This interface must be installed using
 * <CODE>SystemManager</CODE>
 * </p>
 */
public interface EULASettings {

	/**
	 * EULA license type - None
	 */
	public static final int EULA_TYPE_NONE = 0;

	/**
	 * EULA license type - Recommendation
	 */
	public static final int EULA_TYPE_RECOMMENDATION = 1;

	/**
	 * EULA license type - Voice over mike key of RCU
	 */
	public static final int EULA_TYPE_VOICE_OVER_MIKE_RCU = 2;

	/**
	 * EULA license is accepted by user.
	 */
	public static final int ACCEPTED = 1;

	/**
	 * EULA license will be accepted by user later.
	 */
	public static final int REMIND_LATER = 2;

	/**
	 * EULA license is declined by user.
	 */
	public static final int DECLINED = 3;

	/**
	 * Method to get the EULA license status.
	 *
	 * returns {@link #ACCEPTED} or {@link #REMIND_LATER} or {@link #DECLINED}
	 */
	public int getEULALicenseStatus();

	/**
	 * Method to set the EULA license status.
	 *
	 * @param licenseStatus
	 *            {@link #ACCEPTED} - When user accept the license <br>
	 *            {@link #REMIND_LATER} - When user says remind later <br>
	 *            {@link #DECLINED} - When user declines the license
	 *
	 * @throws IllegalArgumentException
	 *             when status passed other than {@link #ACCEPTED},
	 *             {@link #REMIND_LATER} or {@link #DECLINED}
	 */
	public void setEULALicenseStatus(int licenseStatus);

	/**
	 * Method to get the EULA license type
	 *
	 * returns {@link #EULA_TYPE_RECOMMENDATION} or <br>
	 * {@link #EULA_TYPE_VOICE_OVER_MIKE_RCU}
	 */
	public int getEULALicenseType();
}

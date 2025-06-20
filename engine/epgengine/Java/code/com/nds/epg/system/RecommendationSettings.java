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
 *  File Name           :  RecommendationSettings.java                          *
 *  Author              :  Devendhiran Subbaiah/Tomy Joseph                     *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Provides recommendation related settings.            *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_RENG_SUPPORT_START]//
package com.nds.epg.system;

/**
 * <p>
 * <CODE>RecommendationSettings</CODE> interface for providing recommendation
 * related settings. This interface must be installed using
 * <CODE>SystemMannager</CODE>
 * </p>
 */
public interface RecommendationSettings {

	/**
	 * Recommendation functionality is disabled.
	 */
	public static final int DISABLE = 0;

	/**
	 * Recommendation functionality is enabled.
	 */
	public static final int ENABLE = 1;

	/**
	 * Recommendation license is accepted by user.
	 */
	public static final int ACCEPTED = 1;

	/**
	 * Recommendation license will be accepted by user later.
	 */
	public static final int REMIND_LATER = 2;

	/**
	 * Recommendation license is declined by user.
	 */
	public static final int DECLINED = 3;

	/**
	 * Method to get the recommendation status enabled/disabled.
	 *
	 * returns {@link #DISABLE} or {@link #ENABLE}
	 */
	public int getRecommendationStatus();

	/**
	 * Method to set the recommendation status enabled/disabled.
	 *
	 * @param status
	 *            {@link #DISABLE} - To disable the recommendation<br>
	 *            {@link #ENABLE} - To enable the recommendation
	 *
	 * @throws IllegalArgumentException
	 *             when status passed other than {@link #DISABLE},
	 *             {@link #ENABLE}
	 */
	public void setRecommendationStatus(int status);

	/**
	 *
	 * @deprecated get EULASettings by
	 *             {@link SystemManager#getEULASettings(EULASettings#EULA_TYPE_RECOMMENDATION)}
	 *             and call {@link EULASettings#getEULALicenseStatus()}
	 *
	 *             Method to get the recommendation license status.
	 *
	 *             returns {@link #ACCEPTED} or {@link #REMIND_LATER} or
	 *             {@link #DECLINED}
	 */
	public int getRecommendationLicenseStatus();

	/**
	 *
	 * @deprecated get EULASettings by
	 *             {@link SystemManager#getEULASettings(EULASettings#EULA_TYPE_RECOMMENDATION)}
	 *             and call {@link EULASettings#setEULALicenseStatus(int)}
	 *
	 *             Method to set the recommendation license status.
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
	public void setRecommendationLicenseStatus(int licenseStatus);
}
//[FEATURE_RENG_SUPPORT_END]//


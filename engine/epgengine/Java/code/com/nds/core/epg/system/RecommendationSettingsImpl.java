/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems             	            *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system                              *
 *  File Name           :  RecommendationSettingsImpl.java                      *
 *  Author              :  Devendhiran Subbaiah/Tomy Joseph                     *
 *  Originated          :                                                       *
 *                                                                             	*
 *  Description         : Allows EPG to get and set Media server settings       *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_RENG_SUPPORT_START]//
package com.nds.core.epg.system;

import com.nds.epg.system.RecommendationSettings;

public class RecommendationSettingsImpl implements RecommendationSettings {
	private int recommendationStatus;
	private int recommendationLicenseStatus;

	public RecommendationSettingsImpl() {
		recommendationStatus = RecommendationSettings.DISABLE;
		recommendationLicenseStatus = RecommendationSettings.REMIND_LATER;
	}

	public int getRecommendationStatus() {
		return recommendationStatus;
	}

	public void setRecommendationStatus(int status) {
		if (status != DISABLE && status != ENABLE) {
			throw new IllegalArgumentException();
		}
		recommendationStatus = status;
	}

	public int getRecommendationLicenseStatus() {
		return recommendationLicenseStatus;
	}

	public void setRecommendationLicenseStatus(int licenseStatus) {
		if (licenseStatus < ACCEPTED || licenseStatus > DECLINED) {
			throw new IllegalArgumentException();
		}
		recommendationLicenseStatus = licenseStatus;
	}
}
//[FEATURE_RENG_SUPPORT_END]//


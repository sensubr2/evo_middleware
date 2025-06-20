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
 *  File Name           :  EULASettingsImpl.java                                *
 *  Author              :  Devendhiran Subbaiah/Tomy Joseph                     *
 *  Originated          :                                                       *
 *                                                                             	*
 *  Description         : Allows user to get/set EULA license status            *
 *                                                                            	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.EULASettings;

public class EULASettingsImpl implements EULASettings {
	private int eulaType;
	private int eulaStatus;

	protected EULASettingsImpl(int eulaType) {
		this.eulaType = eulaType;
		this.eulaStatus = EULASettings.REMIND_LATER;
	}

	public int getEULALicenseStatus() {
		return eulaStatus;
	}

	public void setEULALicenseStatus(int licenseStatus) {
		if (licenseStatus < EULASettings.ACCEPTED || licenseStatus > EULASettings.DECLINED) {
			throw new IllegalArgumentException();
		}
		eulaStatus = licenseStatus;
	}

	public int getEULALicenseType() {
		return eulaType;
	}
}


/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.epgads				*
 *  File Name           :  AdConfigImpl .java        				*
 *  Author              :  Sindhu Raj G                                      	*
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Interface for getting Ad configuration         	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_EPG_ADS_START]//
package com.nds.core.epg.epgads;

import com.nds.epg.epgads.AdConfig;

public class AdConfigImpl implements AdConfig {

	private static final int BOOTUP_AD_CONFIG_MASK = 0x0001;
	
	private boolean acquisitionRequired;
	
	private int duration;
	
	private int commitMask;

     /* Method to know if ad data need to be acquired during boot up or not. */
     
	public boolean isAdAcquisitionRequiredOnBootup() {
			return this.acquisitionRequired;
	}
	
	public void setBootupAdDuration(int duration)
			throws IllegalArgumentException {
		if (duration <= 0) {
			throw new IllegalArgumentException();
		}
		this.duration = duration;
		this.commitMask |= BOOTUP_AD_CONFIG_MASK;
	}

	public int getBootupAdDuration() {
		return this.duration;
	}
}
//[FEATURE_EPG_ADS_END]//

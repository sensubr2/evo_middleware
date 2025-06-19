/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
 *
 *  Project Name        :  Ads substitution to STB
 *  Task/Module Name    :  Proj.com.nds.core.adssubst
 *  File Name           :  AdsSubstStatusEventImpl.java
 *  Author              :  Ravi V
 *  Originated          :
 *  Description         :  Contains Ads substitution status event information
 *
 *
 ******************************************************************************/

//[FEATURE_IRIS_CLIENT_START]//
//[FEATURE_IRIS_RESTRICTIONS_START]//
package com.nds.core.adssubst;

/**
 * <code>AdsSubstStatusEventImpl</code> provide information of Ads substitution
 * status event.
 * 
 */

public class AdsSubstStatusEventImpl implements
		AdsSubstStatusEvent {
	private int adsSubstStatus;

	AdsSubstStatusEventImpl(final int adsSubstStatus) {
		this.adsSubstStatus = adsSubstStatus;
	}

	/**
	 * This Method is used to get the adsSubstStatus
	 * 
	 * @see AdsSubstStatusListener
	 */
	public int getAdsSubstStatus() {
		return this.adsSubstStatus;
	}
}
//[FEATURE_IRIS_RESTRICTIONS_END]//
//[FEATURE_IRIS_CLIENT_END]//
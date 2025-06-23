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
 *  File Name           :  AdsSubstStatusListener.java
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
 * <p>
 * <code>AdsSubstStatusListener</code> listener interface for Ads substitution
 * painrg status.
 * </p>
 * <code>AdsSubstStatusListener</code> needs to be implemented by
 * application to capture Ads substitution status event.<br>
 * Application should register for Ads substitution status related listener
 * event by calling {@link AdsSubstManager#addAdsSubstStatusListener}.<br>
 * AdsSubstStatusListener callback provides below mentioned Ads substitution
 * status to application. Also @see
 * {@link AdsSubstManager#removeAdsSubstStatusListener(AdsSubstStatusListener)}
 * for removal of listener once application does not need this notification
 * anymore.
 */
public interface AdsSubstStatusListener {

	public static final int ADS_SUBST_STATUS_NONE = 0;
	/*
	 * Live to Substitution transition
	 */
	public static final int ADS_SUBST_LIVE_TO_SUBST_TRANSITION = 1;
	/*
	 * Substitution to Live transition
	 */
	public static final int ADS_SUBST_SUBST_TO_LIVE_TRANSITION = 2;

	public void notifyAdsSubstStatus(AdsSubstStatusEvent event);

}
//[FEATURE_IRIS_RESTRICTIONS_END]//
//[FEATURE_IRIS_CLIENT_END]//

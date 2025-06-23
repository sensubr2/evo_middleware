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
 *  File Name           :  AdsSubstManager.java
 *  Author              :  Ravi V
 *  Originated          :
 *  Description         :  Interface for Ads Substitution Manager
 *
 ******************************************************************************/

//[FEATURE_IRIS_CLIENT_START]//
package com.nds.core.adssubst;

/**
 * <code>AdsSubstManager</code> is a singleton class to provide the primary
 * information for managing the basic functionalities of Ads substitution. <br>
 * <br>
 * 
 */
public abstract class AdsSubstManager {
	/*
	 * private manager instance
	 */
	private static AdsSubstManager _Instance = null;

	/**
	 * Method returns Singleton AdsSubstManager object.
	 * 
	 * @return an Instance of the AdsSubstManager.
	 */
	public static AdsSubstManager getInstance() {
		if (_Instance == null) {
			_Instance = new AdsSubstManagerImpl();
		}
		return _Instance;
	}

//[FEATURE_IRIS_RESTRICTIONS_START]//

	/**
	 * Method to add the Ads substitution status listener object
	 * {@link AdsSubstStatusListener}to get Ads substitution
	 * status events.<br>
	 * 
	 * @param listener
	 *            - {@link AdsSubstStatusListener}
	 */

	public abstract void addAdsSubstStatusListener(
			AdsSubstStatusListener listener);

	/**
	 * Method to remove the Ads substitution status listener.
	 * 
	 * @param listener
	 *            : {@link AdsSubstStatusListener}
	 */
	public abstract void removeAdsSubstStatusListener(
			AdsSubstStatusListener listener);

	/**
	 * Method to Get the Ads substitution status.
	 * 
	 * @param none
	 */
	public abstract boolean isAdsSubstitutionRunning();
	
	/**
	 * Method to Notify NON_SKIPPABLE_ADS Popup visibility.
	 * @param visibility
	 */
	public abstract void notifyNonSkippableAdsPopupVisibility(boolean visibility);
	
//[FEATURE_IRIS_RESTRICTIONS_END]//
	
	
//[FEATURE_IRIS_SCREEN_START]//

	/**
	 * Method to return get the Ads substitution diagnostics information.
	 *
	 * @param int daiSDKDiagnosticsType
	 */
	public abstract String getAdsSubstitutionDiagnosticsInfo(int daiSDKDiagnosticsType);
//[FEATURE_IRIS_SCREEN_END]//
	
}
//[FEATURE_IRIS_CLIENT_END]//
/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.girgit  							*
 *  File Name           :  DuControlImpl.java         				            *
 *  Author              :  Arunkumar C                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation for targeting dynamic updates			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_GIRGIT_1_0_START]//

package com.nds.core.epg.girgit;

import java.net.MalformedURLException;
import java.net.URL;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.girgit.DuControl;
import com.nds.epg.girgit.GirgitException;
import com.nds.epg.si.service.ServiceLocator;

public class DuControlImpl implements DuControl {	 

    public static final boolean featureEnabled = true;
//[FEATURE_GIRGIT_1_0_END]//

//[FEATURE_DU_TARGETING_START]//
	
    /**
	 * Tuning mode to indicate BAT linkage.
	 */
    public static final int TUNING_MODE_BAT = 0;
    /**
	 * Tuning mode to indicate NIT linkage.
	 */
    public static final int TUNING_MODE_NIT = 1;
    /**
	 * Tuning mode to indicate service reference from EMM.
	 */
    public static final int TUNING_MODE_SERVICE_REF = 2;
    /**
	 * Invalid DU Version.
	 */
    private static final int INVALID_DU_VERSION = -1;
    
    private ServiceLocator servLoc;
    private String duURL;
    private int emmCfgVer;
    private int duCfgVer;
    private int girgitAction;
    private int updateMode;
    private int tuningMode;
    private int startDate;
    private int endDate;
    private int linkageId;

    public DuControlImpl()
    {
        servLoc = new DVBServiceLocatorImpl();
		duURL = "";
        emmCfgVer = -1;
        duCfgVer = -1;
        girgitAction = -1;
        updateMode = -1;
        tuningMode = -1;
        startDate = -1;
        endDate = -1;
        linkageId = -1;
    }
//[FEATURE_DU_TARGETING_END]//

//[FEATURE_GIRGIT_1_0_START]//
    public boolean isTunerAvailable(final int seconds) throws InvalidParameterException{
    	if(seconds < 0) {
    		throw new InvalidParameterException(0,"Invalid time");
    	}    	
    	return natIsTunerAvailable(seconds);
    }
    
    public int getNextAvailableTunerSlot(final int seconds) throws InvalidParameterException{
    	if(seconds < 0) {
    		throw new InvalidParameterException(0,"Invalid time");
    	} 
    	return natGetNextTunerSlot(seconds);
    }

	public boolean isUpdateable() {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			boolean isUpdate = false;
			if (emmCfgVer != duCfgVer) {
				switch (girgitAction) {
				case DuControl.GIRGIT_ACTION_LOAD_DU:
					/*
					 * Compare with the GMT time, since data publisher refereing
					 * the GMT
					 */
					final int currentTime = EPGTime.getUTCCurrentTime();
					if (currentTime >= startDate && currentTime <= endDate) {
						isUpdate = true;
					}
					break;

				case DuControl.GIRGIT_ACTION_REMOVE_DU:
					if (duCfgVer != INVALID_DU_VERSION) {
						isUpdate = true;
					}
					break;
				default:
					break;
				}
			}
			return isUpdate;
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public int getDUUpdateMode() {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			return updateMode;
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public int getGirgitActionType() {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			return girgitAction;
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public ServiceLocator getDUServRef() throws GirgitException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			if (girgitAction != DuControl.GIRGIT_ACTION_LOAD_DU) {
				throw new GirgitException(0, "Invalid Girgit Action");
			}

			switch (tuningMode) {
			case TUNING_MODE_BAT:
			case TUNING_MODE_NIT:
				if (natGetDUServiceLocator(linkageId, tuningMode, servLoc) == JNI.ERROR) {
					throw new GirgitException(0,
							"Unable to get the DU service reference");
				}
				break;

			case TUNING_MODE_SERVICE_REF:
				break;
			default:
				break;
			}

			return servLoc;
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public URL getURL() throws GirgitException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			URL url = null;
			if (duURL != null) {
				try {
					url = new URL(duURL);
				} catch (MalformedURLException e) {
					e.printStackTrace();
					throw new GirgitException(0, "Unable to get the DU URL");
				}
			} else {
				throw new GirgitException(0,
						"Unable to get the DU URL.  URL object is null");
			}
			return url;
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public void updateCurrCfgVer() throws GirgitException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			if (natUpdateCurrCfgVer() == JNI.ERROR) {
				throw new GirgitException(0,
						"Unable to update the current cfg version");
			}
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public void resetCurrCfgVer() throws GirgitException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			if (natResetCurrCfgVer() == JNI.ERROR) {
				throw new GirgitException(0,
						"Unable to reset the current cfg version");
			}
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public void setGirgitId(final int girgitProjId, final int girgitProjVer)
			throws InvalidParameterException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			if (girgitProjId < 0 || girgitProjVer < 0) {
				throw new InvalidParameterException(0, "Invalid Girgit Id");
			}
			natSetGirgitId(girgitProjId, girgitProjVer);
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	public void setCurrentStatus(final int duStatus) throws IllegalArgumentException,
			GirgitException {
		//[FEATURE_GIRGIT_1_0_END]//

		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			if (duStatus < DuControl.GIRGIT_STATUS_DU_LOADED
					|| duStatus > DuControl.GIRGIT_STATUS_DU_LOAD_FAILED) {
				throw new IllegalArgumentException();
			}

			if (natSetDUStatus(duStatus) == JNI.ERROR) {
				throw new GirgitException(0,
						"Unable to set the current DU status.");
			}
		} else
		//[FEATURE_DU_TARGETING_END]//

		//[FEATURE_GIRGIT_1_0_START]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

	//[FEATURE_GIRGIT_1_0_END]//

	//[FEATURE_DU_TARGETING_START]//
	private static native int natGetDUServiceLocator(int linkageId,
			int tuningMode, ServiceLocator servLoc);

	private static native int natUpdateCurrCfgVer();

	private static native int natResetCurrCfgVer();

	private static native void natSetGirgitId(int girgitProjID,
			int girgitProjVer);

	private static native int natSetDUStatus(int duStatus);

	//[FEATURE_DU_TARGETING_END]//

	//[FEATURE_GIRGIT_1_0_START]//
	private static native boolean natIsTunerAvailable(int seconds);

	private static native int natGetNextTunerSlot(int seconds);
}
//[FEATURE_GIRGIT_1_0_END]//


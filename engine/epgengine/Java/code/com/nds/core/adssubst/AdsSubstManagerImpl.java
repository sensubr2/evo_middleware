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
 *  File Name           :  AdsSubstManagerImpl.java
 *  Author              :  Ravi V
 *  Originated          :
 *  Description         :  Implements AdsSubstManager Interface for Ads substitution status
 *  						Notification
 *
 ******************************************************************************/

//[FEATURE_IRIS_CLIENT_START]//
package com.nds.core.adssubst;

import java.util.Vector;
import com.nds.epg.appbase.JNI;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

public class AdsSubstManagerImpl extends AdsSubstManager {

	
	public AdsSubstManagerImpl() {
	}

//[FEATURE_IRIS_RESTRICTIONS_START]//
	private AdsSubstStatusHandler adsSubstStatusHandler = null;
	
	public void addAdsSubstStatusListener(
			AdsSubstStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (adsSubstStatusHandler == null) {
			this.adsSubstStatusHandler = new AdsSubstStatusHandler();
		}
		adsSubstStatusHandler
				.registerAdsSubstStatusListener(listener);
	}

	public void removeAdsSubstStatusListener(
			AdsSubstStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (adsSubstStatusHandler != null) {
			adsSubstStatusHandler
					.deRegisterAdsSubstStatusListener(listener);
		}
	}

	public boolean isAdsSubstitutionRunning(){
		return natGetAdRunningStatus();
	}

	public void notifyNonSkippableAdsPopupVisibility(boolean visibility) {
		natNotifyNonSkippableAdsPopupVisibility(visibility);
	}

	private class AdsSubstStatusHandler {
		/*
		 * Vector that maintains the Ads substitution status listener objects
		 */
		private Vector AdsSubstStatusListenerList = null;

		/*
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Callback method registered with native to get the Ads substitution
		 * status event
		 */
		public void notifyAdsSubstStatus(int adsSubstStatus) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			AdsSubstStatusEvent adsSubstStatusEvent = new AdsSubstStatusEventImpl(adsSubstStatus);

				for (int i = 0; i < AdsSubstStatusListenerList.size(); i++) {

					if (((AbstractListener) (AdsSubstStatusListenerList
							.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {

						final AdsSubstStatusListener listener = (AdsSubstStatusListener) ((AbstractListener) (AdsSubstStatusListenerList
								.elementAt(i))).getListener();
						/* Notify listeners */
						listener.notifyAdsSubstStatus(adsSubstStatusEvent);
					}
				}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil
						.synchronize(AdsSubstStatusListenerList);

				if (AdsSubstStatusListenerList.size() == 0) {
					natAdsSubstStatusCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Default constructor.
		 */
		public AdsSubstStatusHandler() {
			AdsSubstStatusListenerList = new Vector(0, 5);
		}

		/*
		 * Method to register Ads substitution status Listener.
		 */
		private void registerAdsSubstStatusListener(
				AdsSubstStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (AdsSubstStatusListenerList.size() == 0) {
				natAdsSubstStatusCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			/* add abstract listener object to the list of listeners registered */
			if (null == (AbstractListenerUtil.getAbstractListener(
					AdsSubstStatusListenerList, listener))) {
				AdsSubstStatusListenerList
						.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to de-register Ads substitution status Listener.
		 */
		private void deRegisterAdsSubstStatusListener(
				AdsSubstStatusListener listener) {

			if (AdsSubstStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(
								AdsSubstStatusListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {

						AdsSubstStatusListenerList.removeElement(obj);
					}
				}

				if (AdsSubstStatusListenerList.size() == 0) {
					natAdsSubstStatusCallback(null);
				}
			}
		}
	}
	
	private static native void natAdsSubstStatusCallback(
			AdsSubstStatusHandler adsSubstStatushandler);

	private static native boolean natGetAdRunningStatus();

	
	private static native void natNotifyNonSkippableAdsPopupVisibility(boolean visibility);
	
//[FEATURE_IRIS_RESTRICTIONS_END]//

//[FEATURE_IRIS_SCREEN_START]//
	/**
	 * Method to return get the Ads substitution diagnostics information.
	 *
	 * @param int daiSDKDiagnosticsType
	 */

	public String getAdsSubstitutionDiagnosticsInfo(int daiSDKDiagnosticsType) {
		return natAdsSubstGetDiagnosticsInfo(daiSDKDiagnosticsType);
	}
	
	private static native String natAdsSubstGetDiagnosticsInfo(int daiSDKDiagnosticsType);
	
//[FEATURE_IRIS_SCREEN_END]//

}
//[FEATURE_IRIS_CLIENT_END]//

/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  karaoke                                       	*
 *  Task/Module Name    :  com.nds.core.pluggable.device.audiodevice.micdevice                		*
 *  File Name           :  MicDeviceImpl		     	        				 	*
 *  Author              :  briju mohan                           	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  MicDeviceImpl Interface.		                    		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_PLUGGABLE_DEVICE_START]//
package com.nds.core.pluggable.device.audiodevice.micdevice;

import java.util.Vector;

import com.nds.core.pluggable.device.DeviceImpl;
import com.nds.core.FeatureNotSupportedException;

public class MicDeviceImpl extends DeviceImpl implements MicDevice {

	/** Private fields */

	private pitchInformationHandler pitchInfoHandler;

	private int micsensitivity;

	private static final int MIN_SENSITIVITY = -120;
	private static final int MAX_SENSITIVITY = 0;

	public MicDeviceImpl() {
		super();
		micsensitivity = 0;
		pitchInfoHandler = null;
	}

	/**
	 * Method to set the Mic sensitivity in dB
	 *
	 * @param sensitivity
	 *            sensitivity value in the range [-120 to 0dB]
	 *
	 * @throws IllegalArgumentException
	 *             if sensitivity is not in the valid range
	 *
	 * @return if the sensitivity was set successfully or not.
	 */
	public boolean setMicSensitivity(final int sensitivity)
			throws IllegalArgumentException {
		if (FeatureNotSupportedException.featureEnabled) {
			boolean MicSensitivitySet = false;
			if ((sensitivity < MIN_SENSITIVITY)
					|| (sensitivity > MAX_SENSITIVITY)) {
				throw new IllegalArgumentException(
						"sensitivity not in valid range");
			} else {
				MicSensitivitySet = natSetMicSensitivity(deviceHandle,
						sensitivity);
			}

			return MicSensitivitySet;
		} else

		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Method to install a listener for recieving the pitch information.
	 *
	 * @param listener
	 *            the
	 *            {@link com.nds.core.pluggable.device.audiodevice.micdevice.PitchInfoListener}
	 *            to be installed for recieving pitch information.
	 *
	 */
	public void addPitchInformationListener(final PitchInfoListener listener) {

		if (FeatureNotSupportedException.featureEnabled) {
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (pitchInfoHandler == null) {
				pitchInfoHandler = new pitchInformationHandler();
			}
			pitchInfoHandler.addPitchInformationListner(listener);
		} else {
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	/**
	 * Method to remove the listener installed for recieving the pitch
	 * information.
	 *
	 * @param listener
	 *            the
	 *            {@link com.nds.core.pluggable.device.audiodevice.micdevice.PitchInfoListener}
	 *            to be removed.
	 *
	 */
	public void removePitchInformationListener(final PitchInfoListener listener) {
		if (FeatureNotSupportedException.featureEnabled) {
			if (listener == null) {
				throw new IllegalArgumentException("Invalid listener object");
			}
			if (pitchInfoHandler != null) {
				pitchInfoHandler.removePitchInformationListner(listener);
			}
		} else {
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PLUGGABLE_DEVICE);
		}
	}

	int getMicSensitivity() {
		return micsensitivity;
	}

	/*
	 * pitch Information Handler
	 */
	private class pitchInformationHandler {
		/**
		 * Vector that maintains the listners for all registerd applications
		 */
		private Vector notifypitchInfoHandlerList = null;

		void notifypitchInformation(final int pitch) {

			final PitchInfoEvent pitchinfo = new PitchInfoEvent(pitch);

			for (int i = 0; i < notifypitchInfoHandlerList.size(); i++) {
				((PitchInfoListener) notifypitchInfoHandlerList.elementAt(i))
						.pitchInfoChanged(pitchinfo);
			}
		}

		/**
		 * Constructor that constructs a pitch info handler object
		 */
		public pitchInformationHandler() {
			notifypitchInfoHandlerList = new Vector(0, 5);
		}

		/**
		 * Method to register the listener for pitch information.
		 */
		void addPitchInformationListner(final PitchInfoListener listener) {
			if (notifypitchInfoHandlerList.size() == 0) {
				natSetPitchInfoHandlerCallback(this);
			}
			// add listener object to the list of listeners registered
			if (!notifypitchInfoHandlerList.contains(listener)) {
				notifypitchInfoHandlerList.addElement(listener);
			}
		}

		/**
		 * Method to deregister the listener for pitch information.
		 *
		 */
		void removePitchInformationListner(final PitchInfoListener listener) {
			if (notifypitchInfoHandlerList.size() > 0) {
				// remove listener object from the list of listeners registered
				if (notifypitchInfoHandlerList.contains(listener)) {
					notifypitchInfoHandlerList.removeElement(listener);
				}
				if (notifypitchInfoHandlerList.size() == 0) {
					natSetPitchInfoHandlerCallback(null);
				}
			}
		}
	}

	/**
	 * **************** Native functions ****************
	 */

	/**
	 * sets the mic sensitivity
	 */
	private static native boolean natSetMicSensitivity(int deviceId,
			int sensitivity);

	/**
	 * Sets the pitch information handler callback
	 */
	private static native void natSetPitchInfoHandlerCallback(
			pitchInformationHandler listener);
}
//[FEATURE_PLUGGABLE_DEVICE_END]//


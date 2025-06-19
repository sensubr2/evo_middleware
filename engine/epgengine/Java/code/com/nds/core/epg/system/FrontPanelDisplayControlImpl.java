/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems                  *
 *                                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                       *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                                              *
 *  Project Name            :  VMEngine                                                     *
 *  Task/Module Name        :  com.nds.core.epg.system                          *
 *  File Name               :  FrontPanelDisplayControlImpl.java                        *
 *  Author                  :  Kalyanasundaram G                                            *
 *  Originated              :                                                       *
 *                                                                                              *
 *  Description             :  Interface to deal with front panel display control           *
 *                                                                                              *
 ********************************************************************************
 *                                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                         *
 *  -------------------------------------------------------                *
 *                                                                  *
 *                                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.system;

import java.util.Vector;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.FrontPanelControlType;
import com.nds.epg.system.FrontPanelDisplayControl;
import com.nds.epg.system.FrontPanelDisplayException;
import com.nds.epg.system.FrontPanelDisplayItem;
import com.nds.epg.system.FrontPanelIndicatorType;
import com.nds.epg.system.FrontPanelTransitionStateListener;

import com.nds.epg.system.persistentstore.PersistentStoreException;

public class FrontPanelDisplayControlImpl implements FrontPanelDisplayControl {

	/**
	 * Front panel Type
	 */
	private int frontPanelType;

	/**
	 * Max items to be displayed on front panel at at a time
	 */
	private static final int MAX_DISPLAY_ITEMS = 2;

	/**
	 * Front panel transition state listenre.
	 */

	private TransitionStateListenerHandler transitionStateListener = null;

	/**
	 * Default constructor of the FrontPanelDisplayControl.
	 * 
	 */
	public FrontPanelDisplayControlImpl() {
		this.frontPanelType = ((ClientProfileImpl) ClientProfile.getInstance())
				.getClientFrontPanelType();
	}

	/**
	 * Constructor of the FrontPanelDisplayControl.
	 * 
	 * @param frontPanelType
	 *            This will indicate the front panel Type.
	 * @return
	 */
	public FrontPanelDisplayControlImpl(final int frontPanelType) {
		this.frontPanelType = frontPanelType;
		this.transitionStateListener = new TransitionStateListenerHandler(
				frontPanelType);
	}

	public void setAlignment(final int alignment) {
		if (this.frontPanelType == FrontPanelControlType.VFD_DISPLAY_CONTROL) {
			natSetAlignmentType(this.frontPanelType, alignment);
		}

	}

	public void displayAlphaNumericString(final String displayString)
			throws InvalidParameterException, FrontPanelDisplayException {
		int jRetValue = JNI.ERROR;
		if ((displayString == null)) {
			throw new InvalidParameterException(0);
		}

		jRetValue = natDispalyAlphaNumericString(this.frontPanelType,
				displayString);

		if (jRetValue != JNI.OK) {
			throw new FrontPanelDisplayException(
					FrontPanelDisplayException.ALPHA_NUMERIC_STRING_DISPLAY_FAILED);
		}
	}

	public void setFrontPanelIndicator(final byte frontPanelIndicatorType,
			final boolean onOff) throws InvalidParameterException,
			FrontPanelDisplayException {
		int jRetValue = JNI.ERROR;
		if (frontPanelIndicatorType < FrontPanelIndicatorType.INDICATOR_MAIL
				|| frontPanelIndicatorType > FrontPanelIndicatorType.INDICATOR_REWIND) {
			throw new InvalidParameterException(0);
		}

		jRetValue = natSetFrontPanelIndicator(this.frontPanelType,
				frontPanelIndicatorType, onOff);

		if (jRetValue != JNI.OK) {
			throw new FrontPanelDisplayException(
					FrontPanelDisplayException.FRONT_PANEL_INDICATOR_DISPLAY_FAILED);
		}
	}

	public void setTransitionState(final int transitionState,
			final int timeOutTime) throws InvalidParameterException,
			FrontPanelDisplayException {
		int jRetValue = JNI.ERROR;
		if (timeOutTime <= 0
				|| (transitionState < FrontPanelDisplayControl.DISPLAY_BLANK || transitionState >= FrontPanelDisplayControl.INVALID_TRANSITION_STATE)) {
			throw new InvalidParameterException(0);
		}

		jRetValue = natSetTransitionState(this.frontPanelType, transitionState,
				timeOutTime);

		if (jRetValue != JNI.OK) {
			throw new FrontPanelDisplayException(
					FrontPanelDisplayException.TRANSITION_STATE_FAILED);
		}
	}

	public void setAlphanumericTimeoutString(final String alphanumericString)
			throws InvalidParameterException, FrontPanelDisplayException {
		int jRetValue = JNI.ERROR;
		if (alphanumericString == null) {
			throw new InvalidParameterException(0);
		}

		jRetValue = natSetAlphanumericTimeoutString(this.frontPanelType,
				alphanumericString);

		if (jRetValue != JNI.OK) {
			throw new FrontPanelDisplayException(
					FrontPanelDisplayException.ALPHA_NUMERIC_TIME_OUT_STRING_DISPLAY_FAILED);
		}
	}

	public void displayCurrentTime(final int timeFormat)
			throws FrontPanelDisplayException {
		int jRetValue = JNI.ERROR;

		jRetValue = natDisplayCurrentTime(this.frontPanelType, timeFormat);

		if (jRetValue != JNI.OK) {
			throw new FrontPanelDisplayException(
					FrontPanelDisplayException.CURRENT_TIME_DISPLAY_FAILED);
		}
	}

	public void displayBlank() {
		natDisplayBlank(this.frontPanelType);
	}
	

	/**
 	 * Method to get the front panel display mode store in NVRAM. If the NVRAM get 
        * failed then the project default setting will be returned. If the front panel display is
	 * enabled then the luminosity/intensity of the front panel is changed to Y% in standby. 
	 * If the front panel display is disabled then front panel display is switched off in
	 * standby. Currently this is supported only for seven segment display.
	 * 
	 * @return true/false
	 *             If nvram read fails, the configuration set by the client will be read.
	 * @throws FrontPanelDisplayException
	 *             If the standby setting is not supported for the front panel
	 *             display.
	 */
	public boolean isStandbyDisplayEnabled() throws FrontPanelDisplayException{
		if (this.frontPanelType != FrontPanelControlType.LED_DISPLAY_CONTROL){
			throw new FrontPanelDisplayException();
		}
		return natGetStandbyDisplay();
	}

	/**
	 * Method to set the front panel display. If the front panel display is
	 * enabled then the front panel display is enabled and luminosity of the
	 * front panel is changed to Y% in standby. If the front panel display is
	 * disable then the front panel display is switched off in standby.
	 * Currently this is supported only for seven segment display.
	 * 
	 * @param true/false
	 * @return void
	 * @throws FrontPanelDisplayException
	 *             If the standby setting is not supported for the front panel
	 *             display. supported.
	 * @throws PersistentStoreException
	 *             If the NVRAM get failed.
	 */
	public void setStandbyDisplayStatus(final boolean enable)
			throws FrontPanelDisplayException, PersistentStoreException{
		
		if (this.frontPanelType != FrontPanelControlType.LED_DISPLAY_CONTROL){
			throw new FrontPanelDisplayException();
		}
		if (natSetStandbyDisplay(enable) == JNI.ERROR){
			throw new PersistentStoreException();
		}	
	}



	private class TransitionStateListenerHandler {

		private int frontPanelType;

		private Vector notifyTransitionStateListenerList = null;

		/**
		 * Callback from native
		 */
		public void notifyTransitionStateChangeNotification(
				final byte fromState, final byte toState) {
			for (int i = 0; i < notifyTransitionStateListenerList.size(); i++) {
				((FrontPanelTransitionStateListener) notifyTransitionStateListenerList
						.elementAt(i)).transitionStateChangeNodification(
						fromState, toState);
			}
		}

		public TransitionStateListenerHandler(final int frontPanelType) {
			notifyTransitionStateListenerList = new Vector(0, 1);
			this.frontPanelType = frontPanelType;
		}

		public void registerFrontPanelTransitionStateListener(
				final FrontPanelTransitionStateListener listener) {

			if (notifyTransitionStateListenerList.size() == 0) {
				natSetFrontPanelTransitionStateListenerHandlerCallback(
						this.frontPanelType, transitionStateListener);
				notifyTransitionStateListenerList.addElement(listener);
			} else if (notifyTransitionStateListenerList.contains(listener) == false) {
				notifyTransitionStateListenerList.addElement(listener);
			}
		}

		public void deRegisterFrontPanelTransitionStateListener(
				final FrontPanelTransitionStateListener listener) {
			if (notifyTransitionStateListenerList.size() > 0) {
				notifyTransitionStateListenerList.removeElement(listener);
				if (notifyTransitionStateListenerList.size() == 0) {
					natSetFrontPanelTransitionStateListenerHandlerCallback(
							this.frontPanelType, null);
				}
			}
		}
	}

	public void registerFrontPanelTransitionStateListener(
			final FrontPanelTransitionStateListener listener) {
		transitionStateListener
				.registerFrontPanelTransitionStateListener(listener);
	}

	public void deRegisterFrontPanelTransitionStateListener(
			final FrontPanelTransitionStateListener listener) {
		transitionStateListener
				.deRegisterFrontPanelTransitionStateListener(listener);
	}

	public void displayItems(final FrontPanelDisplayItem item[])
			throws FrontPanelDisplayException {
		/* restrict the number of items to max supported */
		int jRetValue = JNI.ERROR;
		int size = 0;

		size = item.length;
		if (size <= 0) {
			throw new IllegalArgumentException();
		}

		if (size > MAX_DISPLAY_ITEMS) {
			size = MAX_DISPLAY_ITEMS;
		}

		/* Throw exception if any object is null */
		for (int i = 0; i < size; i++) {
			if (null == item[i]) {
				throw new IllegalArgumentException();
			}
		}

		/* Throw exception if more than one object has same type or alignment */
		for (int i = 0; i < size; i++) {
			for (int j = i + 1; j < size; j++) {
				if (item[i].getType() == item[j].getType()) {
					throw new IllegalArgumentException();
				}
				if (item[i].getAlignment() == item[j].getAlignment()) {
					throw new IllegalArgumentException();
				}
			}
		}

		/*
		 * If only one item is passed use existing APIs to display that item.
		 * LED type dosen't support multiple items at a time. So use the last
		 * object and display the info based on type and ignore the alignment
		 */
		if (FrontPanelControlType.LED_DISPLAY_CONTROL == this.frontPanelType) {
			if (FrontPanelDisplayItem.ITEM_TYPE_TEXT == item[size - 1]
					.getType()) {
				jRetValue = natDispalyAlphaNumericString(this.frontPanelType,
						((String) item[size - 1].getDisplayInfo()));

				if (jRetValue != JNI.OK) {
					throw new FrontPanelDisplayException(
							FrontPanelDisplayException.ALPHA_NUMERIC_STRING_DISPLAY_FAILED);
				}
			} else if (FrontPanelDisplayItem.ITEM_TYPE_TIME == item[size - 1]
					.getType()) {
				final int timeFormat = ((Integer) item[size - 1]
						.getDisplayInfo()).intValue();

				jRetValue = natDisplayCurrentTime(this.frontPanelType,
						timeFormat);

				if (jRetValue != JNI.OK) {
					throw new FrontPanelDisplayException(
							FrontPanelDisplayException.CURRENT_TIME_DISPLAY_FAILED);
				}
			}
		} else if (FrontPanelControlType.VFD_DISPLAY_CONTROL == this.frontPanelType) {
			jRetValue = natDisplayItems(this.frontPanelType, item, size);
			if (jRetValue != JNI.OK) {
				throw new FrontPanelDisplayException(
						FrontPanelDisplayException.ITEM_DISPLAY_FAILED);
			}
		}
	}

	/*
	 * Native method for set the front panel transition state listener.
	 */
	private static native void natSetFrontPanelTransitionStateListenerHandlerCallback(
			int frontPanelType,
			TransitionStateListenerHandler transitionStateListener);

	/*
	 * Native method for set the alignment type.
	 */
	private static native void natSetAlignmentType(int frontPanelType,
			int alignment);

	/*
	 * Native method to set the AlphaNumeric Number value on LED
	 */
	private static native int natDispalyAlphaNumericString(int frontPanelType,
			String displayString);

	/* Native method to send front Panel LEDs on or off */
	private static native int natSetFrontPanelIndicator(int frontPanelType,
			byte frontPanelIndicatorType, boolean onOff);

	/* Native method to set the pending transition and time out time */
	private static native int natSetTransitionState(int frontPanelType,
			int transitionState, int timeOutTime);

	/* Native method to set the alphanumeric string */
	private static native int natSetAlphanumericTimeoutString(
			int frontPanelType, String alphanumericString);

	/* Native method to display current time */
	private static native int natDisplayCurrentTime(int frontPanelType,
			int timeFormat);

	/* Native method to clear front panel display */
	private static native void natDisplayBlank(int frontPanelType);

	/* Native method to display multiple items */
	private static native int natDisplayItems(int frontPanelType,
			FrontPanelDisplayItem item[], int size);
	

	private static native int natSetStandbyDisplay(boolean enable);
	
	private static native boolean natGetStandbyDisplay();
	
}

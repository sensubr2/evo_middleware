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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  LedDisplayControlImpl.java                   				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with LED display control       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   latishg  $$Date:   Jan 23 2007 21:57:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.FrontPanelIndicatorType;
import com.nds.epg.system.LedDisplayControl;

public class LedDisplayControlImpl implements LedDisplayControl {

	public void enable(final boolean enableDisplay, final boolean alignment) {
		natEnableLedDisplay(alignment);
	}

	public void enable(final boolean alignment) {
		natEnableLedDisplay(alignment);
	}

	public void setChannelNumber(final Locator serviceLocator)
			throws InvalidLocatorException {
		if (serviceLocator == null
				|| serviceLocator.getType() == Locator.LOCATOR_TYPE_UNKNOWN
				|| serviceLocator.getType() == Locator.LOCATOR_TYPE_XTV_EVENT) {
			throw new InvalidLocatorException(0, "Invalid service locator");
		}
		natSetChannelNumber(serviceLocator);
	}

	public void setChannelNumber(final int pseudoChannelNumber)
			throws InvalidParameterException {
		if (pseudoChannelNumber < 0) {
			throw new InvalidParameterException(0);
		}
		natSetChannelNumberFromPseudoChannel(pseudoChannelNumber);
	}

	public void setAlphaNumericValue(final String displayString)
			throws InvalidParameterException {
		if ((displayString == null)) {
			throw new InvalidParameterException(0);
		}
		natDisplayAlphaNumericString(displayString);
	}

	/**
	 * Sets the Front Panel Indicator Value , which will switch on or off the
	 * given Front Panel Indicator
	 * 
	 * @param byte frontPanelIndicatorId , boolean glowChoice
	 * @return
	 * @throws InvalidParameterException
	 * @see FrontPanelIndicatorType
	 */

	public void setFrontPanelIndicator(final byte frontPanelIndicatorType,
			final boolean onOff) throws InvalidParameterException {
		if (frontPanelIndicatorType < FrontPanelIndicatorType.INDICATOR_MAIL
				|| frontPanelIndicatorType > FrontPanelIndicatorType.INDICATOR_REWIND) {
			throw new InvalidParameterException(0);
		}
		final int frontPanelIndicatorStatus = natSetFrontPanelIndicator(
				frontPanelIndicatorType, onOff);
		if (frontPanelIndicatorStatus < 0) {
			throw new InvalidParameterException(0);
		}
	}

	public void setTransitionState(final short transitionState,
			final int timeOutTime) throws InvalidParameterException {
		if (timeOutTime < 0
				|| transitionState > LedDisplayControl.INVALID_TRANSITION_STATE) {
			throw new InvalidParameterException(0);
		}
		natSetTransitionState(transitionState, timeOutTime);
	}

	public void setAlphanumericTimeoutString(final String alphanumericString)
			throws InvalidParameterException {
		if (alphanumericString == null) {
			throw new InvalidParameterException(0);
		}
		natSetAlphanumericTimeoutString(alphanumericString);
	}

	public void displayCurrentTime() {
		natDisplayCurrentTime();
	}

	public void displayBlank() {
		natDisplayBlank();
	}

	/*
	 * Native method to enable the seven segment display
	 */
	private static native void natEnableLedDisplay(boolean alignment);

	/*
	 * Native method to set the tuned service cahnnel number
	 */
	private static native void natSetChannelNumber(Locator serviceLocator);

	/*
	 * Native method to set the tuned service cahnnel number from the given
	 * pseudo channel number.
	 */
	private static native void natSetChannelNumberFromPseudoChannel(
			int pseudoChannelNumber);

	/*
	 * Native method to set the AlphaNumeric Number value on LED
	 */
	private static native void natDisplayAlphaNumericString(String displayString);

	/* Native method to send front Panel LEDs on or off */
	private static native int natSetFrontPanelIndicator(
			byte frontPanelIndicatorType, boolean onOff);

	/* Native method to set the pending transition and time out time */
	private static native void natSetTransitionState(short transitionState,
			int timeOutTime);

	/* Native method to set the alphanumeric string */
	private static native void natSetAlphanumericTimeoutString(
			String alphanumericString);

	private static native void natDisplayCurrentTime();

	private static native void natDisplayBlank();
}

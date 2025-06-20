/* ****************************************************************************
 *  Copyright (c) 2015  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.rtctimer
 *  File Name           :  RTCTimerManagerImpl
 *  Author              :  Jogachary C
 *  Originated          :
 *  Description         : Core implementation of the RTCTimerManager class
 *                        Allows application to start RTC timer which can be 
 *                        active across EPG & ITV
 ******************************************************************************/
package com.nds.core.epg.rtctimer;

import com.nds.epg.rtctimer.RTCTimer;
import com.nds.epg.rtctimer.RTCTimerListener;
import com.nds.epg.rtctimer.RTCTimerManager;

/**
 * The is a Singleton class & is the central point of contact for creating new
 * RTC timer & registering/de-registering for timer call backs by application.
 */
public class RTCTimerManagerImpl extends RTCTimerManager {

	RTCTimerHandler rtcTimerHandler;

	/**
	 * Default constructor
	 */
	public RTCTimerManagerImpl() {
	}

	/**
	 * This method registers a listener with the RTCTimerManager for RTC Timer
	 * related changes.
	 * 
	 * @throws - IllegalArgumentException when listener reference is null
	 */
	public void addRTCTimerListener(RTCTimerListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (rtcTimerHandler == null) {
			rtcTimerHandler = new RTCTimerHandler(listener);
		}
		rtcTimerHandler.addRTCTimerListener();
	}

	/**
	 * This method De-Registers a listener with the RTCTimerManager for RTC
	 * Timer related changes.
	 */
	public void removeRTCTimerListener() {
		if (rtcTimerHandler != null) {
			rtcTimerHandler.removeRTCTimerListener();
			rtcTimerHandler = null;
		}
	}

	/**
	 * This method is to create new RTC timer object
	 */
	public RTCTimer createRTCTimer() {
		return new RTCTimerImpl();
	}

	/**
	 * Handler class used to handle the TIMER expiry call back from Core
	 * component.
	 */
	private class RTCTimerHandler {

		/**
		 * Application listener reference for notifying timer call backs.
		 */
		RTCTimerListener rtcTimerListener;

		/**
		 * Timer expiry Call method from Core to Engine
		 * 
		 * @param timerId
		 */
		public void rtcTimerExpired(long timerId) {
			if (rtcTimerListener != null) {
				rtcTimerListener.rtcTimerWentOff(new RTCTimerImpl(timerId));
			}
		}

		/**
		 * Default Constructor
		 */
		public RTCTimerHandler(RTCTimerListener rtcTimerListener) {
			this.rtcTimerListener = rtcTimerListener;
		}

		/**
		 * registers listener with native
		 */
		public void addRTCTimerListener() {
			natSetRtcTimerListener(rtcTimerHandler);
		}

		/**
		 * deRegisters listener from native
		 */
		public void removeRTCTimerListener() {
			this.rtcTimerListener = null;
			natSetRtcTimerListener(null);
		}
	}

	/* ****** Native methods ******* */

	private static native void natSetRtcTimerListener(
			RTCTimerHandler handlerObject);

}
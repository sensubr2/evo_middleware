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
 *  File Name           :  RTCTimerImpl
 *  Author              :  Jogachary C
 *  Originated          :
 *  Description         : Core implementation of the RTCTimer class
 *                        Allows application to start/stop RTC timer by 
 *                        verifying the timer id passed as part of RTCTimer Payload
 *
 ******************************************************************************/

package com.nds.core.epg.rtctimer;

import com.nds.epg.rtctimer.RTCTimer;
import com.nds.epg.rtctimer.RTCTimerData;

/**
 * RTCTimer implementation allows application to start/stop RTC timer
 */
public class RTCTimerImpl implements RTCTimer {

	/**
	 * INVALID TIMER ID
	 */
	static final int INVALID_TIMER_ID = -1;

	/**
	 * The timer id
	 */
	long timerId = INVALID_TIMER_ID;

	/**
	 * Default constructor
	 */
	public RTCTimerImpl() {
	}

	/**
	 * Constructor with Timer_id as parameter
	 * 
	 * @param timer_Id
	 */
	public RTCTimerImpl(long timer_Id) {
		timerId = timer_Id;
	}

	/**
	 * This method starts the RTC Timer
	 * 
	 * @param duration
	 *            - for which timer has to run
	 * @param rtcTimerData
	 *            - payload passed from EPG to Engine having information related
	 *            to timer
	 * @return
	 * @throws IllegalArgumentException
	 *             - when duration is less than or equal to zero.
	 */
	public void start(long duration, RTCTimerData rtcTimerData)
			throws IllegalArgumentException {
		if (duration <= 0) {
			throw new IllegalArgumentException();
		}
		timerId = natStartTimer(duration, rtcTimerData);
	}

	/**
	 * This method stops RTC Timer.
	 */
	public void stop() {
		natStopTimer(timerId);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	public boolean equals(Object obj) {
		boolean isEqual = false;
		if ((obj != null) && (obj instanceof RTCTimerImpl)) {
			long passedTimerId = ((RTCTimerImpl) obj).timerId;
			if (passedTimerId == timerId) {
				isEqual = true;
			}
		}
		return isEqual;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#hashCode()
	 */
	public int hashCode() {
		return 0;
	}

	/* ****** Native methods ******* */

	private static native long natStartTimer(long duration,
			RTCTimerData timerPayload);

	private static native int natStopTimer(long rtcTimerId);

}

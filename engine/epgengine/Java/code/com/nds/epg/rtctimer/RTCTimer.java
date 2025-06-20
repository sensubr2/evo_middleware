/* ***************************************************************************
 *  Copyright (c) 2015  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :
 *  Task/Module Name    :  com.nds.epg.rtctimer.RTCTimer
 *  File Name           :  RTCTimer.java
 *  Author              :  Jogachary C
 *  Originated          :  Jogachary C
 *  Description         :  Interface to allow application to start timer from 
 *  						EPG Engine
 *
 ******************************************************************************/
               
package com.nds.epg.rtctimer;

/**
 * RTCTimer interface allows application to start/stop RTC timer
 */
public interface RTCTimer {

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
	 *            - when duration is less than or equal to zero.
	 */
	public void start(long duration, RTCTimerData rtcTimerData)
			throws IllegalArgumentException;

	/**
	 * This method stop the RTC Timer
	 */
	public void stop();
}

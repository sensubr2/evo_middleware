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
 *  Task/Module Name    :  com.nds.epg.rtctimer.RTCTimerManager
 *  File Name           :  RTCTimerManager.java
 *  Author              :  Jogachary C
 *  Originated          :  Jogachary C
 *  Description         :  Interface to allow application to start timer which 
 *  						can be active across EPG & ITV
 *
 ******************************************************************************/
package com.nds.epg.rtctimer;

import com.nds.core.epg.rtctimer.RTCTimerManagerImpl;

/**
 * The is a Singleton class & is the central point of contact for creating 
 * new RTC timer & registering/de-registering for timer call backs by application.
 */
public abstract class RTCTimerManager {

	/**
	 * Instance of RTCTimerManagerImpl class
	 */
	private static RTCTimerManager instance = null;
	
	/**
	 * This is used to retrieve RTCTimerManager instance.
	 * @return the instance of the RtcTimerManager. 
	 * Note: subsequent calls to this method will return the same instance
	 */
	public static RTCTimerManager getInstance() {
		if (instance == null) {
			instance = new RTCTimerManagerImpl();
		}
		return instance;
	}

	/**
	 * This method registers a listener with the RTCTimerManager for RTC Timer
	 * related changes.
	 * @throws
	 * 		- IllegalArgumentException when listener reference is null
	 */
	public abstract void addRTCTimerListener(RTCTimerListener listener)
			throws IllegalArgumentException;

	/**
	 * This method De-Registers a listener with the RTCTimerManager for RTC
	 * Timer related changes.
	 */
	public abstract void removeRTCTimerListener();
	
	/**
	 * This method is to create new RTC timer object
	 */
	public abstract RTCTimer createRTCTimer();

}

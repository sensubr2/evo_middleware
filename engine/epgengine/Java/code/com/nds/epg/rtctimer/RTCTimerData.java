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
 *  Description         :  Interface to configure RTC Timer data as payload 
 *  					   object at Engine level 
 *
 ******************************************************************************/

package com.nds.epg.rtctimer;

/**
 * JAVA Interface to configure payload for RTC Timer. 
 */
public interface RTCTimerData {

	/**
	 * gets the flag set by application mentioning ITV app to be 
	 * killed on timer expiry.
	 */
	public boolean isITVExitRequired();

	/**
	 * application can set a flag based on which ITV app will be
	 * killed on timer expiry.
	 * @param itvExitRequired
	 * 	if True - ITV exit happens on timer expiry and resumes to EPG
	 * 	if False - ITV exit doesn't happen on timer expiry 
	 */
	public void enableITVExitRequired(boolean itvExitRequired);
}

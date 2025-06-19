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
 *  Task/Module Name    :  com.nds.epg.rtctimer.RTCTimerListener interface
 *  File Name           :  RTCTimerListener.java
 *  Author              :  Jogachary
 *  Originated          :  Jogachary
 *
 ******************************************************************************/

package com.nds.epg.rtctimer;

/**
 * <code>RTCTimerListener</code> interface provided to the application to get
 * callback from RTCTimerManager for timers started
 */
public interface RTCTimerListener {

	/**
	 * call back to application on timer expiry
	 * @param rtcTimer
	 */
	public void rtcTimerWentOff(RTCTimer rtcTimer);
}

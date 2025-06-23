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
 *  File Name           :  RTCTimerDataImpl
 *  Author              :  Jogachary C
 *  Originated          :
 *  Description         : JAVA interface for the RTCTimerData
 ******************************************************************************/
package com.nds.core.epg.rtctimer;

import com.nds.epg.rtctimer.RTCTimerData;

/**
 * JAVA Interface to configure payload for RTC Timer. 
 */
public class RTCTimerDataImpl implements RTCTimerData {

	/**
	 * ITV exit required flag.
	 */
	boolean isITVExitRequired;

	/**
	 * gets the flag set by application mentioning ITV app to be 
	 * killed on timer expiry.
	 */
	public boolean isITVExitRequired() {
		return isITVExitRequired;
	}

	/**
	 * application can set a flag based on which ITV app will be
	 * killed on timer expiry.
	 * @param itvExitRequired
	 * 	if True - ITV exit happens on timer expiry and resumes to EPG
	 * 	if False - ITV exit doesn't happen on timer expiry 
	 */
	public void enableITVExitRequired(boolean isITVExitRequired) {
		this.isITVExitRequired = isITVExitRequired;
	}
}

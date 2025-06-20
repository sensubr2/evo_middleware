//[FEATURE_PROXIMITY_SUPPORT_START]//
/* **************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ProximityControl
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DomainDeviceProximityInfoImpl.java
 *  Author              :  Abhoy Kumar Goyal
 *  Originated          :  
 *                         
 *  
 ******************************************************************************/
package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.DomainDeviceProximityInfo;

public class DomainDeviceProximityInfoImpl implements DomainDeviceProximityInfo {

	private String deviceID;
	private String extraInfo;
	private int lastTestTime;
	private int lastSuccessfulTestTime;
	private int lastRTT;
	private int lastTestStatus;

	public DomainDeviceProximityInfoImpl() {
		deviceID = null;
		extraInfo = null;
		lastTestTime = 0;
		lastSuccessfulTestTime = 0;
		lastRTT = 0;
		lastTestStatus = TEST_STATUS_FAIL;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.diagnostics.DomainDeviceProximityInfo#getDeviceID()
	 */
	public String getDeviceID() {
		return deviceID;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.diagnostics.DomainDeviceProximityInfo#getLastTestTime()
	 */
	public int getLastTestTime() {
		return lastTestTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.diagnostics.DomainDeviceProximityInfo#getLastSuccessfulTestTime
	 * ()
	 */
	public int getLastSuccessfulTestTime() {
		return lastSuccessfulTestTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.diagnostics.DomainDeviceProximityInfo#getLastRTT()
	 */
	public int getLastRTT() {
		return lastRTT;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.diagnostics.DomainDeviceProximityInfo#getLastTestStatus()
	 */
	public int getLastTestStatus() {
		return lastTestStatus;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.diagnostics.DomainDeviceProximityInfo#getExtraInfo()
	 */
	public String getExtraInfo() {
		return extraInfo;
	}
}
//[FEATURE_PROXIMITY_SUPPORT_END]//
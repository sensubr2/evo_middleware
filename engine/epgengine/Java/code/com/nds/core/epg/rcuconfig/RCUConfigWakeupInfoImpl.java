/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigWakeupInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigWakeupInfo;

/**
 * <p>
 * <code>RCUConfigWakeupInfoImpl</code> class for implementation of the
 * <code>RCUConfigWakeupInfo</code> interface which was used to hold the RCU
 * config wakeup related information
 * </p>
 */
public class RCUConfigWakeupInfoImpl implements RCUConfigWakeupInfo {

	private String[] wakeupKey;
	private String keyInfo;
	private int wakeupReason;

	protected RCUConfigWakeupInfoImpl(final int numWakeupKey) {
		this.wakeupReason = REASON_CODE_SET_SELECTION;
		this.wakeupKey = new String[numWakeupKey];
		this.keyInfo = null;
	}

	public int getReason() {
		return this.wakeupReason;
	}

	public String[] getKey() {
		return this.wakeupKey;
	}

	public String getInfo() {
		return this.keyInfo;
	}
}

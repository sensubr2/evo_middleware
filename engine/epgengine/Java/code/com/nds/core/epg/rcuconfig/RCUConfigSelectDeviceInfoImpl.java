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
 *  File Name           :  RCUConfigSelectDeviceInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigSelectDeviceInfo;

/**
 * <p>
 * <code>RCUConfigSelectDeviceInfoImpl</code> class for implementation of the
 * <code>RCUConfigSelectDeviceInfo</code> interface which was used to hold the
 * RCU config device selection related information
 * </p>
 */
public class RCUConfigSelectDeviceInfoImpl implements RCUConfigSelectDeviceInfo {

	private int deviceType;
	private int numDeviceAvailable;

	protected RCUConfigSelectDeviceInfoImpl(final int deviceType, final int numDevice) {
		this.deviceType = deviceType;
		this.numDeviceAvailable = numDevice;
	}

	public int getDeviceType() {
		return this.deviceType;
	}

	public int getNumberOfDeviceAvailable() {
		return this.numDeviceAvailable;
	}
}

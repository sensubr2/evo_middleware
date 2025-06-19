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
 *  File Name           :  RCUConfigDeviceInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.*;

/**
 * <p>
 * <code>RCUConfigDeviceInfoImpl</code> class for implementation of the
 * <code>RCUConfigDeviceInfo</code> interface which was used to hold the RCU
 * config device related information
 * </p>
 */
public class RCUConfigDeviceInfoImpl implements RCUConfigDeviceInfo {

	private String deviceName;
	private int deviceType;
	private int identifier;

	protected RCUConfigDeviceInfoImpl() {
		this.deviceName = null;
		this.deviceType = RCUConfigManager.DEVICE_TYPE_DEFAULT;
		this.identifier = 0;
	}

	public int getDeviceType() {
		return this.deviceType;
	}

	public String getDeviceName() {
		return this.deviceName;
	}
}

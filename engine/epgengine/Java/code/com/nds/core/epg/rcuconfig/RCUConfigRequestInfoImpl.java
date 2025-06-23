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
 *  File Name           :  RCUConfigRequestInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.*;

/**
 * <p>
 * <code>RCUConfigRequestInfoImpl</code> class for implementation of the
 * <code>RCUConfigRequestInfo</code> interface which was used to hold the RCU
 * config request related information
 * </p>
 */
public class RCUConfigRequestInfoImpl implements RCUConfigRequestInfo {

	private byte[] remoteAddress;
	private byte[] edidInfo;
	private int remoteType;
	private int deviceType;

	protected RCUConfigRequestInfoImpl() {
		this.remoteAddress = null;
		this.edidInfo = null;
		this.remoteType = RCUConfigManager.REMOTE_DEVICE_TYPE_RF4CE;
		this.deviceType = RCUConfigManager.DEVICE_TYPE_DEFAULT;
	}

	public int getDeviceType() {
		return deviceType;
	}

	public int getRemoteType() {
		return remoteType;
	}

	public byte[] getRemoteAddress() {
		return remoteAddress;
	}

	public byte[] getDeviceEDIDInfo() {
		return edidInfo;
	}

	public void setDeviceType(int deviceType) {
		if ((deviceType != RCUConfigManager.DEVICE_TYPE_TV) && (deviceType != RCUConfigManager.DEVICE_TYPE_AMP)
				&& (deviceType != RCUConfigManager.DEVICE_TYPE_DEFAULT)) {
			throw new IllegalArgumentException();
		}
		this.deviceType = deviceType;
	}

	public void setDeviceEDIDInfo(byte[] edid) {
		if (edid == null || edid.length == 0) {
			throw new IllegalArgumentException();
		}
		this.edidInfo = edid;
	}

	public void setRemoteType(int remoteType) {
		if (remoteType != RCUConfigManager.REMOTE_DEVICE_TYPE_RF4CE) {
			throw new IllegalArgumentException();
		}
		this.remoteType = remoteType;
	}

	public void setRemoteAddress(byte[] address) {
		if (address == null || address.length == 0) {
			throw new IllegalArgumentException();
		}
		this.remoteAddress = address;
	}
}

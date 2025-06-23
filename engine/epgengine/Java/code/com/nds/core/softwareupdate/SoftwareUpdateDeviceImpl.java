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
 *  Task/Module Name    :  com.nds.core.softwareupdate
 *  File Name           :  SoftwareUpdateEnabler.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;



public class SoftwareUpdateDeviceImpl extends SoftwareUpdateDevice {

	private byte[] address = null;

	private int device_type;

	protected SoftwareUpdateDeviceImpl() {
		this.device_type = DEVICE_TYPE_INVALID;
	}

	public int getDeviceType() {
		return this.device_type;
	}

	public void setDeviceType(int device_type) throws SoftwareUpdateException {
		if(device_type != DEVICE_TYPE_RF4CE)
			throw new SoftwareUpdateException(SoftwareUpdateException.INVALID_DEVICE);

		this.device_type = device_type;
	}
	public void setMacAddress(byte[] address) {
		if(address == null) {
			throw new IllegalArgumentException();
		}

		this.address = address;
	}

}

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
 *  Task/Module Name    :  com.nds.core.device.swUPDATE
 *  File Name           :  SoftwareUpdateRequestInfoImpl.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * SoftwareUpgradeRequestInfo contains the required information for the Manager
 * to create the Provider object
 *
 */
public class SoftwareUpdateRequestInfoImpl extends SoftwareUpdateRequestInfo {

	private SoftwareUpdateDevice updateDevice = null;

	protected SoftwareUpdateRequestInfoImpl() {
		this.updateDevice = null;
	}

	/**
	 * This method is used to set the required information like
	 * <code>Device</code> for {@link SoftwareUpdateManager} to create
	 * {@link SoftwareUpdateProvider} object
	 * 
	 * @param device
	 *            of type {@link SoftwareUpdateEnabler} which is interested
	 *            in software update
	 */
	public void setSWUpdateDevice(SoftwareUpdateDevice device) {
		if(device == null) {
			throw new IllegalArgumentException();
		}

		this.updateDevice = device;
	}
}
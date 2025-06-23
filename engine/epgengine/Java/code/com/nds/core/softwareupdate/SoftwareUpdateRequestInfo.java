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
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateRequestInfo.java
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
public abstract class SoftwareUpdateRequestInfo {

	/*
	 * Singleton constructor
	 */
	protected SoftwareUpdateRequestInfo() {
	}

	/**
	 * Creates instance of its own and gives to the application
	 *
	 * @return <code>SoftwareUpdateRequestInfo</code>
	 */
	public static SoftwareUpdateRequestInfo getInstance() {
		return new SoftwareUpdateRequestInfoImpl();
	}

	/**
	 * This method is used to set the required information like
	 * <code>Device</code> for {@link SoftwareUpdateManager} to create
	 * {@link SoftwareUpdateProvider} object
	 *
	 * <p>
	 * <strong>Please Note:</strong> <br>
	 * The application should not call this method more than once. </br>
	 * </p>
	 *
	 */
	public abstract void setSWUpdateDevice(SoftwareUpdateDevice device);

}

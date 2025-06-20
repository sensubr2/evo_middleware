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
 *  Task/Module Name    :  com.nds.core.device.swupdate
 *  File Name           :  SoftwareUpdateStates.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This interface defines various states of SoftwareUpdate process
 *
 */
public interface SoftwareUpdateStates {
	/**
	 * Software update has not started yet
	 */
	public static final int SW_STATE_NONE = 0;

	/**
	 * Software update's internal state
	 */
	public static final int SW_STATE_CONFIGURED = 1;

	/**
	 * Software update has just started
	 */
	public static final int SW_STATE_STARTED = 2;

	/**
	 * Software update is in progress
	 */
	public static final int SW_STATE_IN_PROGRESS = 3;

	/**
	 * Software update has cancelled
	 */
	public static final int SW_STATE_CANCELLED = 4;

	/**
	 * Software update has completed
	 */
	public static final int SW_STATE_COMPLETED = 5;
}

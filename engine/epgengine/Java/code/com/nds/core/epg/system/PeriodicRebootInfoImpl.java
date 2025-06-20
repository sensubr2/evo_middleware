/*****************************************************************************
*  Copyright (c) 2024  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : 
*  Task/Module Name   : 
*  File Name          : PeriodicRebootInfoImpl.java
*  Author             : Saurabh Tak
*  Originated         :
*  Description        : Implementation for getting Periodic reboot information 
*
********************************************************************************/
//[FEATURE_PERIODIC_REBOOT_START]//
package com.nds.core.epg.system;

import com.nds.epg.system.PeriodicRebootInfo;

public class PeriodicRebootInfoImpl implements PeriodicRebootInfo {

	private int featureStatus;

	private int rebootReason;

	private int lastMuteStatus;

	private int lastAudioOutputlevel;

	private int lastTunedChannel;

	private int lastRebootTime;

	public PeriodicRebootInfoImpl() {
		/* Initialise attributes to default values */
		featureStatus = 0;
		rebootReason = 0;
		lastMuteStatus = 0;
		lastAudioOutputlevel = 0;
		lastTunedChannel = 0;
		lastRebootTime = 0;
	}

	/**
	 * Method to know if Periodic reboot feature is enabled or disabled
	 */
	public int getFeatureStatus() {
		return this.featureStatus;
	}

	/**
	 * Method to know if the reason for Periodic reboot
	 */
	public int getReason() {
		return this.rebootReason;
	}

	/**
	 * Method to know mute status before the periodic reboot
	 */
	public int getLastMuteStatus() {
		return this.lastMuteStatus;
	}

	/**
	 * Method to know the last Audio output level
	 */
	public int getLastAudioOutputLevel() {
		return this.lastAudioOutputlevel;
	}

	/**
	 * Method to know last tuned channel before periodic reboot.
	 */
	public int getLastTunedChannel() {
		return this.lastTunedChannel;
	}
	
	/**
	 * Method to know last periodic reboot time in UTC.
	 */
	public int getLastRebootTime() {
		return this.lastRebootTime;
	}

}
//[FEATURE_PERIODIC_REBOOT_END]//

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
*  Project Name       : VMEngine
*  Task/Module Name   : com.nds.core.epg.si.service;
*  File Name          : SwitchedServiceInfoImpl.java
*  Author             : Veeravenkata ram prasad y
*  Originated         :
*  Description        : Implementation for getting Switched Service information
*
********************************************************************************/
//[FEATURE_CHANNEL_SEGMENTATION_START]//
package com.nds.core.epg.si.service;

import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.SwitchedServiceInfo;


public class SwitchedServiceInfoImpl implements SwitchedServiceInfo {
	/**
	 * Switched service locator
	 */
	private ServiceLocator switchedServLocator;

	/**
	 * Enhanced Segmented service locator
	 */
	private ServiceLocator originalServLocator;

	/**
	 * Audio Lang to use
	 */
	private String audioLang;

	/**
	 * Slot End Time in Epoch format
	 */
	private long slotEndTime;

	public SwitchedServiceInfoImpl() {
		/* Initialise attributes to default values */
		this.switchedServLocator = new DVBServiceLocatorImpl();
		this.originalServLocator = new DVBServiceLocatorImpl();
		this.audioLang = null;
		this.slotEndTime = 0;
	}

	/**
	 * Method to know switched service locator
	 */
	public ServiceLocator getServiceLocator() {
		return this.switchedServLocator;
	}

	/**
	 * Method to know audio language
	.*.
	 * @return The ISO639 for the language at the passed 'type'
	 */
	public String getAudioLang() {
		return this.audioLang;
	}
}
//[FEATURE_CHANNEL_SEGMENTATION_END]//


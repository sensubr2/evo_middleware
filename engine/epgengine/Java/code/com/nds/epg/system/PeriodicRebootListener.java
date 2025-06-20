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
*  File Name          : PeriodicRebootListener.java 
*  Author             : Saurabh Tak
*  Originated         :
*  Description        : Define the interface by which clients are notified of 
*  						Periodic Reboot Action notifications
*
********************************************************************************/
/**
 * Define the interface by which clients are notified of Periodic Reboot Action
 * notifications.
 */
//[FEATURE_PERIODIC_REBOOT_START]//
package com.nds.epg.system;

public interface PeriodicRebootListener {

	/**
	 * Reboot period on reaching the maximum periodic reboot time
	 */
	public static final int PERIODIC_REBOOT_PERIOD_WARNING = 1;

	/**
	 * Reboot period on reaching the threshold reboot time
	 */
	public static final int PERIODIC_REBOOT_PERIOD_THRESHOLD = 2;

	/**
	 * This is the callback method by which EPG will get notified for
	 * handling the periodic reboot confirmation. After getting the callback
	 * Application should take the appropriate action using the method
	 * {@link #SystemManager.setPeriodicRebootControlStatus}.
	 *
	 * @param rebootPeriod, Supported values are
	 * {@link #PERIODIC_REBOOT_PERIOD_MPRT}
	 * {@link #PERIODIC_REBOOT_PERIOD_THRESHOLD}
	 *
	 */
	public void handleRebootConfirmation(int rebootPeriod);
}
//[FEATURE_PERIODIC_REBOOT_END]//

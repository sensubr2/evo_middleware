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
*  File Name          : PeriodicReboot.java
*  Author             : Saurabh Tak
*  Originated         :
*  Description        : It allows to get feature status,reboot reason mute status,
*                       last audio level and last tuned channel information for
*                       Periodic reboot feature 
*
********************************************************************************/
//[FEATURE_PERIODIC_REBOOT_START]//
package com.nds.epg.system;

/**
 * Define the interface by which clients get the periodic reboot information
 * like Feature status, Last Reboot reason, last Tuned channel, Last Audio
 * volume level, Last Reboot time.
 */

public interface PeriodicRebootInfo {

	/**
	 * STB periodic reboot status as 'Enabled'
	 * 
	 */
	public static final int PERIODIC_REBOOT_STATUS_ENABLED = 0;

	/**
	 * STB periodic reboot status as 'Disabled'
	 * 
	 */
	public static final int PERIODIC_REBOOT_STATUS_DISABLED = 1;

	/**
	 * STB periodic reboot reason as Normal Reboot
	 * 
	 */
	public static final int PERIODIC_REBOOT_REASON_REGULAR = 0;

	/**
	 * STB periodic reboot reason as Periodic Reboot
	 * 
	 */
	public static final int PERIODIC_REBOOT_REASON_AUTOMATIC = 1;

	/**
	 * STB periodic reboot last Mute status as 'unmute'
	 * 
	 */
	public static final int PERIODIC_REBOOT_LAST_MUTE_STATUS_UNMUTE = 0;

	/**
	 * STB periodic reboot last Mute status as 'mute'
	 * 
	 */
	public static final int PERIODIC_REBOOT_LAST_MUTE_STATUS_MUTE = 1;

	/**
	 * Method to get the periodic reboot feature status
	 * 
	 * @return int:Returns the feature enable or disable status
	 * 
	 */
	public int getFeatureStatus();

	/**
	 * Method to get the reason for the peridic reboot.
	 * 
	 * @return int:Returns reboot reason - Automatic or Regular the User.
	 * 
	 */
	public int getReason();

	/**
	 * Method to get the mute status before the periodic reboot
	 * 
	 * @return int:Returns the last mute status before periodic reboot
	 * 
	 */
	public int getLastMuteStatus();

	/**
	 * Get the last audio output level from NVRAM before the periodic reboot
	 * 
	 * @return Current output level. This is given as a percentage of the maximum
	 *         output level (0 - 100).
	 */
	public int getLastAudioOutputLevel();

	/**
	 * Method to get last tuned channel before periodic reboot.
	 * 
	 * @return int:Returns the LCN of last tuned channel before periodic reboot.
	 * 
	 */
	public int getLastTunedChannel();

	/**
	 * Method to get last periodic reboot time in UTC.
	 * 
	 * @return int:Returns the last periodic reboot time.
	 * 
	 */
	public int getLastRebootTime();
}
//[FEATURE_PERIODIC_REBOOT_END]//

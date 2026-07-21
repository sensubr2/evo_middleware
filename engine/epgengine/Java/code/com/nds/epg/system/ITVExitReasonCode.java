/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ITVExitReasonCode.java    								*
 *  Author              :  Anbalagan R	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the Interactive exit reason			        *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * Various ITV exit reason constants
 */
public interface ITVExitReasonCode {

	/**
	 * FP/IR key pressed
	 */
	public static final int KEY_PRESS = 0;

	/**
	 * Thermal state changed
	 */
	public static final int THERMAL_STATE_CHANGE = 1;

	/**
	 * Force tune
	 */
	public static final int FORCE_TUNE = 2;

	/**
	 * Autostandby warning
	 */
	public static final int AUTO_STANDBY_WARNING = 3;

	/**
	 * Conflict occurred
	 */
	public static final int CONFLICT = 4;

	/**
	 * Remainder
	 */
	public static final int REMINDER = 5;

	/**
	 * Book from Interactive application
	 */
	public static final int BOOK_FROM_ITV = 6;

	/**
	 * HDD Power State change warning, When HDD Power Failed.
	 */
	public static final int HDD_POWER_STATE_CHANGE = 7;

	/**
	 * Reminder Auto tune notification
	 */
	public static final int REMINDER_AUTO_TUNE = 8;

	/**
	 * ITV exit by EOF notification
	 */
	public static final int RECORDED_EOF_EXIT = 9;

	/**
	 * ITV exit by UserMonitoring timer expired notification
	 */
	public static final int USER_MONITORING_TIMER_EXPIRED = 10;

	/**
	 * ITV exit by UserMonitoring EMM notification
	 */
	public static final int USER_MONITORING_EMM_RECEIVED = 11;

	/**
	 * ITV exit by notification of SIMonitroing timer status
	 */
	public static final int ITV_EXIT_REASON_SI_MONITORING_TIMER_EXPIRED = 12;

	/**
	 * ITV exit by Device attach notification
	 */
	public static final int ITV_EXIT_REASON_DEVICE_ATTACHED = 13;

	/**
	 * ITV exit by Device detach notification
	 */
	public static final int ITV_EXIT_REASON_DEVICE_DETACHED = 14;

    /**
     * ITV exit by stop playback.
     */
    public static final int ITV_EXIT_REASON_STOP_PLAYBACK = 15;

	/**
	 * Unknown event
	 */
	public static final int UNKNOWN = 16;

	/**
	 * ITV exit by Standby key pressed
	 */
	public static final int STANDBY = 17;

	/**
	 * ITV exit by Signal loss
	 */
	public static final int SIGNAL_LOSS = 18;

	/**
	 * ITV exit due to Over Air Message.Even though the exit reason is given by
	 * iTV exit code, this reason can be lesser priority based on other CA
	 * messages, Application should always check the CAStatus which gives the
	 * high priority OSD.
	 *
	 * @see com.nds.epg.videoguard.CAMessage#OVER_AIR_OSD
	 */
	public static final int OVER_AIR_MESSAGE = 19;

	/**
	 * ITV exit due to change in card status. Interactive will be exited for all
	 * {@link com.nds.epg.videoguard.CACardStatus} except for
	 * {@link com.nds.epg.videoguard.CACardStatus#READY} and
	 * {@link com.nds.epg.videoguard.CACardStatus#INSERTED}. Even though the
	 * exit reason is given by iTV exit code, this reason can be lesser priority
	 * based on other CA messages, Application should always check the CAStatus
	 * which gives the high priority OSD.
	 */
	public static final int CARD_STATUS = 20;

	/**
	 * ITV exit due to data component for currently tuned service is
	 * de-authorized or primary component for currently tuned service is
	 * de-authorized.Based on client configuration value
	 * CLIENT_EXIT_INTERACTIVE_FOR_UNHANDLED_VIEWING_PROBLEM, if Viewing problem
	 * is unhandled in iApp, Engine will decide whether to exit iApp or not. If
	 * Engine kills iApp, exit reason code will be VIEWING_PROBLEM
	 */
	public static final int VIEWING_PROBLEM = 21;

	/**
	 * ITV exit due to change in viewing status to BLOCKED When profile viewing
	 * status becomes BLOCKED, Engine kills iApp and exit reason code will be
	 * PROFILE_VIEWING_BLOCKED
	 *
	 * @see com.nds.epg.user.ViewingTimeStatusEvent#VIEWING_ALLOWED
	 * @see com.nds.epg.user.ViewingTimeStatusEvent#VIEWING_BLOCKED
	 */
	public static final int PROFILE_VIEWING_BLOCKED = 22;

	/**
	 * ITV Exit due to a remote action which needs to be performed by EPG. The
	 * remote action request could be from Panorama agent or Companion device.
	 * When application gets this reason code, application needs to call
	 * {@link ITVTransitionInfo#getRemoteActionData()}
	 */
	public static final int REMOTE_ACTION = 23;

	/**
	 * ITV exit by PPC notification.
	 */
	public static final int ITV_EXIT_REASON_PPC = 24;

	/**
	 * ITV exits as STB enters into the blocked period due to Time Based
	 * Blocking functionality.
	 */
	public static final int TIME_BASED_BLOCKED = 25;

	/**
	 * ITV exit due to storage device unsafe removal and this is applicable only 
	 *for the projects with FEATURE_NO_REBOOT_ON_UNSAFE_REMOVAL enabled.
	 */
	public static final int DEVICE_UNORDERLY_DEACTIVATED = 26;
	
	/**
	 * ITV exit due to Ethernet removal and not having any access point data to
	 * connect. This notification should be sent only if wifi is enabled.
	 */
	public static final int NO_WIFI_ACCESS_POINT_DATA = 27;
	
	/**
	 * ITV exit due to RTC timer expiry.
	 */
	public static final int REAL_TIME_CLOCK_TIMER_EXPIRED = 28;

	/**
	 * ITV exit due to Periodic reboot and EPG confirmation required. <br>
	 * EPG to comeback to display the reboot warning confirmation popup.
	 */
	public static final int PERIODIC_REBOOT_EPG_CONFRIMATION = 34;

	/**
	 * ITV exit due to slot viewing completion on switched service. <br>
	 * EPG to tune back to Enhanced segmented service.
	 */
	public static final int SEG_SERVICE_TUNE_BACK_TIMER_EXPIRED = 35;

	/**
	 * ITV exit due to Periodic reboot threshold timeout. <br>
	 * EPG to display the periodic reboot popup and act.
	 */
	public static final int THRESHOLD_PERIODIC_REBOOT = 36;

	/**
	 * ITV exit due to FP monitoring sanction OSD. <br>
	 * EPG to display the anti-piracy sanction popup.
	 */
	public static final int FP_SANCTION_OSD = 37;
}

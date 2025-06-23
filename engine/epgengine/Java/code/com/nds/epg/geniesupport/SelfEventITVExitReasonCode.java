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
 *  Task/Module Name    :  com.nds.epg.geniesupport								*
 *  File Name           :  SelfEventITVExitReasonCode.java    					*
 *  Author              :  Manjunath	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  			        									*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.geniesupport;

/**
 * Various ITV exit reason constants
 */
public class SelfEventITVExitReasonCode {

	public static final int SELF_POST_START_OFFSET = 0x300;

	/*
	*	ITV exit reason code - Self post events are declared below
	*
	*/

	public static final int SELF_POST_ITV_KEY_PRESS 					= SELF_POST_START_OFFSET + 0;

	public static final int SELF_POST_ITV_THERMAL_STATE_CHANGE 			= SELF_POST_START_OFFSET + 1;

	public static final int SELF_POST_ITV_FORCE_TUNE	 				= SELF_POST_START_OFFSET + 2;

	public static final int SELF_POST_ITV_AUTO_STANDBY_WARNING 			= SELF_POST_START_OFFSET + 3;

	public static final int SELF_POST_ITV_CONFLICT 						= SELF_POST_START_OFFSET + 4;

	public static final int SELF_POST_ITV_REMINDER 						= SELF_POST_START_OFFSET + 5;

	public static final int SELF_POST_ITV_BOOK_FROM_ITV 				= SELF_POST_START_OFFSET + 6;

	public static final int SELF_POST_ITV_HDD_POWER_STATE_CHANGE 		= SELF_POST_START_OFFSET + 7;

	public static final int SELF_POST_ITV_REMINDER_AUTO_TUNE 			= SELF_POST_START_OFFSET + 8;

	public static final int SELF_POST_ITV_RECORDED_EOF_EXIT 			= SELF_POST_START_OFFSET + 9;

	public static final int SELF_POST_ITV_USER_MONITORING_TIMER_EXPIRED = SELF_POST_START_OFFSET + 10;

	public static final int SELF_POST_ITV_USER_MONITORING_EMM_RECEIVED 	= SELF_POST_START_OFFSET + 11;

	public static final int SELF_POST_ITV_SI_MONITORING_TIMER_EXPIRED 	= SELF_POST_START_OFFSET + 12;

	public static final int SELF_POST_ITV_DEVICE_ATTACHED 				= SELF_POST_START_OFFSET + 13;

	public static final int SELF_POST_ITV_DEVICE_DETACHED 				= SELF_POST_START_OFFSET + 14;

    public static final int SELF_POST_ITV_STOP_PLAYBACK 				= SELF_POST_START_OFFSET + 15;

	public static final int SELF_POST_ITV_UNKNOWN 						= SELF_POST_START_OFFSET + 16;

	public static final int SELF_POST_ITV_STANDBY 						= SELF_POST_START_OFFSET + 17;

	public static final int SELF_POST_ITV_SIGNAL_LOSS 					= SELF_POST_START_OFFSET + 18;

	public static final int SELF_POST_ITV_OVER_AIR_MESSAGE			 	= SELF_POST_START_OFFSET + 19;

	public static final int SELF_POST_ITV_CARD_STATUS 					= SELF_POST_START_OFFSET + 20;

	public static final int SELF_POST_ITV_VIEWING_PROBLEM 				= SELF_POST_START_OFFSET + 21;

	public static final int SELF_POST_ITV_PROFILE_VIEWING_BLOCKED 		= SELF_POST_START_OFFSET + 22;

	public static final int SELF_POST_ITV_REMOTE_ACTION 				= SELF_POST_START_OFFSET + 23;

	public static final int SELF_POST_ITV_ITV_PPC 						= SELF_POST_START_OFFSET + 24;

	public static final int SELF_POST_ITV_TIME_BASED_BLOCKED 			= SELF_POST_START_OFFSET + 25;

}

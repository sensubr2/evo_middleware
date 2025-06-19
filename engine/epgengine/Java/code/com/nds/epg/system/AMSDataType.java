/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system                                    *
 *  File Name           : AMSDataType.java                                      *
 *  Author              : Praveen K                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : For AMS, List of Data types for which are all EPG     *
 *                        has the control to log the data.                      *
 *                                                                              *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_AMS_START]//
package com.nds.epg.system;

public interface AMSDataType {

	/**
	 * Data Type none.
	 */
	public static final int NONE = 0;

	/**
	 * Data Type for launch or dismissal of a screen.
	 */
	public static final int SCREEN_MENU_DISPLAY_STATUS = 1;

	/**
	 * Data Type for open or close of a Bmail.
	 */
	public static final int BMAIL = 2;

	/**
	 * Data Type for accessing any of the data in the planner.
	 */
	public static final int PLANNER_ACCESS = 10;
	/**
	 * Data Type for accessing any of the negative event data.
	 */
	public static final int NEGATIVE_EVENT_ACCESS = 15;
	
	/**
	 * Data Type for selecting an ISU event to upgrade
	 */
	public static final int ISU_UPGRADE_INVITE = 21;
	
	/**
	 * Data Type for logging SatCr UB info. 
	 */
	public static final int SATCR_UB_INFO = 22;

	/**
	 * Data Type for logging Subtitle enabled or disabled
	 */
	public static final int SUBTITLE_SETTING = 23;
	/**
	 * Data Type for logging Key Pressed
	 */
	public static final int KEY_PRESS = 24;
	/**
	* Data Type for logging Tuning Initiation
	* (ie tuned from channel list, Guide, Live Banner and DCA)
	*/
	public static final int TUNE_INITIATED_SOURCE = 26;
	/**
	 * Data Type for logging Speed Test data
	*/
	public static final int SPEED_TEST = 27;
	/**
	 * Data Type for logging overlay app state
	*/
	public static final int AMS_DATA_TYPE_OVERLAY_APP_STATE = 28;
	
	public static final int AMS_APP_DATA_TYPE_SEARCH = 37;
	/**
	 * Data Type for launch or dismissal of a epg ad.
	 */
	public static final int EPG_AD_DISPLAY_STATUS  = 100;

}
//[FEATURE_AMS_END]//

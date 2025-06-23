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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  SystemStatus.java                   					*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with System status.		 	    *
 *  					                                    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * <code>SystemStatus</code> Interface gives the information about System
 * status.
 * </p>
 */
public interface SystemStatus {
	/**
	 * System Status NONE.
	 */
	public static final int NONE = 0x00000000;

	/**
	 * System Status to get the last CA status.
	 */
	public static final int CA = 0x00000001;

	/**
	 * System Status to get the last Signal Lock Status.
	 */
	public static final int SIGNAL_LOCK = 0x00000002;

    /**
    * System status to get the service information table NIT status
    */
    public static final int NIT_TABLE = 0x00000004;

    /**
    * System status to get the service information table BAT status
    */
    public static final int BAT_TABLE = 0x00000008;

    /**
    * System Status to get the last Service information table status.
    */
    public static final int SI_TABLE = NIT_TABLE | BAT_TABLE;

    /**
     * System Status to get the stream state status.
     */
    public static final int STREAM_STATE = 0x00000010;

    /**
     * System Status to get the record notification status.
     */
    public static final int RECORD = 0x00000020;

    /**
     * System Status to get the HDMI notification status.
     */
    public static final int HDMI = 0x00000040;

    /**
     * System Status to get the HDCP notification status.
     */
    public static final int HDCP = 0x00000080;

    /**
     * System Status to get the user confirm download notification status.
     */
    public static final int USER_CONFIRM_DOWNLAOD = 0x00000100;

    /**
     * System Status to get the Review buffer status.
     */
    public static final int REVIEW_BUFFER = 0x00000200;

    /**
     * System Status to get the Stream speed change status.
     * This status can be queried only if the current stream is PLAYBACK.
     */
    public static final int STREAM_SPEED_CHANGE = 0x00000400;

    /**
     * System Status to get the last Service List status.
     * Notification will be given via ServiceListUpdateListener.
     */
    public static final int SERVICE_LIST = 0x00000800;
    
    /**
     * System Status to get the last Watermark event status.
     */
    public static final int WATERMARK_EVENT = 0x00001000;

}

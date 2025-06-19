/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PlayerContextEventType.java                          *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface having different events related            * 
 *                          to player context                                   *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * PlayerContextEventType provides an interface to the application to get the
 * type of player context event notification.
 * 
 */
public interface PlayerContextEventType {
    /**
     * Notification is for service status change
     */
    public static final int EVENT_TYPE_SIGNAL_STATUS = 0X0000;

    /**
     * Notification is for change in tune status <br>
     * (TUNE_NONE/TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
     * 
     */
    public static final int EVENT_TYPE_TUNE_STATUS = 0X0001;

    /**
     * Notification is for change in the state of the stream <br>
     * (STREAM_STARTED/STREAM_STOPPED)
     */
    public static final int EVENT_TYPE_STREAM_STATE = 0X0002;

    /**
     * Notification type is review buffer status (for future use)
     */
    public static final int EVENT_TYPE_REVIEW_BUFFER_STATE = 0X0004;

    /**
     * Notification is for CA unknown CAS status
     */
    public static final int EVENT_TYPE_CA_UNKNOWN_CAS_STATUS = 0X0008;

    /**
     * When Notification is for blocked channel status
     */
    public static final int EVENT_TYPE_BLOCKED_CHANNEL_STATUS = 0X0010;

    /**
     * Notification type for viewing status problems
     */
    public static final int EVENT_TYPE_VIEWING_STATUS = 0X0020;

    /**
     * Notification for purchase status
     */
    public static final int EVENT_TYPE_PURCHASE_STATUS = 0X0040;

    /**
     * Notification is to show the CA OSDs
     */
    public static final int EVENT_TYPE_CA_OSD_STATUS = 0X0080;

    /**
     * Notification is for component running status
     * 
     */
    public static final int EVENT_TYPE_COMPONENT_STATUS = 0X0100;
	/**
	 * Notification type for Switch back
	 * 
	 */
	public static final int EVENT_TYPE_SWITCH_BACK = 0x0200;
}

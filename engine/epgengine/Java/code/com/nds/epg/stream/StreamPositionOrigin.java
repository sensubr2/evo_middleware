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
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamPositionOffset.java    						*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various stream module 				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * StreamPositionOrigin provides different stream position origin values
 * 
 */
public interface StreamPositionOrigin {

	/**
	 * Position origin pointing to the beginning of the stream
	 */
	public static final int BEGINING = 0;

	/**
	 * Position origin pointing to the end of the stream
	 */
	public static final int END = 1;

	/**
	 * Position origin pointing to the current position of the stream
	 */
	public static final int CURRENT = 2;
	
	/**
	 * Playback has reached a new event during review buffer playback
	 */
	public static final int REACHED_NEW_EVENT = 3;

	/**
	 * Notification has sent on server buffer depth expired while User has
	 * initiates Pause on OTT IP Service(Supports time shift pause operation)
	 * and buffer crosses paused position. Stream type will be live and
	 * application can perform below operation on this notification. 1. Catch up
	 * to Live. 2. Play from current position. 
	 * Example: 10.00 AM 		  10.15 AM        10.30 AM
	 * 			  |-----------------|---------------|
	 * 
	 *• Server buffer depth = 15 minutes. • User press pause = 10.15 AM. • XTV
	 * notify Server buffer depth expire = 10.30 AM
	 * 
	 */
	public static final int SERVER_BUFFER_DEPTH_EXPIRED = 4;

}

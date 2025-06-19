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
 *  File Name           :  StreamListener.java    								*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various stream 				*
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
 * <code>StreamListener</code> interface provides to the application the
 * different type of stream listeners available. The application can use one or
 * more of these listeners (stream state changed, stream speed changed, stream
 * position changed) to register for a notification from the Engine.
 * 
 */
public interface StreamListener {

	/**
	 * ID for stream speed listener
	 */
	public static final int STREAM_SPEED_LISTENER = 1;

	/**
	 * ID for stream state change listener
	 */
	public static final int STREAM_STATE_LISTENER = 2;

	/**
	 * ID for stream position listener
	 */
	public static final int STREAM_POSITION_LISTENER = 3;

	/**
	 * ID for listening to Review Buffer Updates.
	 */
	public static final int RB_LISTENER = 4;

	/**
	 * Listener ID for stream download monitor listener.
	 */
	public static final int STREAM_MONITOR_LISTENER = 6;

	/**
	 * Listener ID for stream live tune state listener.
	 */
	public static final int STREAM_TUNE_STATE_LISTENER = 7;

	/**
	 * Listener ID for stream state extended listener. If application registers
	 * for this listener then it need not register for
	 * {@link STREAM_STATE_LISTENER}. If registered for both Application
	 * will get two stream changed notifications.
	 */
	public static final int STREAM_STATE_LISTENER_EX = 8;

	/**
	 * Listener ID for stream updates listener.
	 */
	public static final int STREAM_UPDATE_LISTENER = 9;

	/**
	 * Listener ID for stream offset listener which takes #StreamOffsetListener.
	 */
	public static final int STREAM_OFFSET_LISTENER = 10;
}

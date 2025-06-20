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
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamLocatorList.java    							*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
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
 * The StreamStateListener provides the application with a listener for
 * recieving notifications related to the changes in the stream state
 */
public interface StreamStateListener extends StreamListener {

	/**
	 * Notification type that a new Stream has been started.
	 */
	public static final int STREAM_STARTED = 0;

	/**
	 * Notification type that a currently running Stream has been stopped
	 */
	public static final int STREAM_STOPPED = 1;

	/**
	 * Notification that the requested stream start has failed.
	 */
	public static final int STREAM_START_FAILED = 2;

	/**
	 * Notification that the requested stream start has Paused.
	 * <p>
	 * NOTE: This will be notified only when application starts IP VOD with speed zero.
	 * </p>
	 */
	public static final int STREAM_PAUSED = 7;


	/**
	 * Notification whenever there is a change in the stream state. For e.g, a
	 * new stream has just been started or stopped. NOTE: The application MUST
	 * get a new instance of the stream from the StreamManager upon receiving
	 * STREAM_STARTED notification.
	 *
	 * STREAM_STARTED notification is sent, when:
	 *  - LIVE StreamType is started as a result of the successful call to
	 * StreamManager.tune
	 *  - PLAYBACK StreamType is started as a result of the successful call to
	 * StreamManager.tune or StreamManager.playback
	 *  - RB_PLAYBACK StreamType is started as a result of a
	 * successful call to StreamManager.tune or Stream.setSpeed
	 *
	 *
	 * @param streamType
	 *            type of the stream (LIVE or PLAYBACK or RB_PLAYBACK)
	 * @see com.nds.epg.stream.StreamType
	 * @param newState
	 *            the new state of the stream (STARTED or STOPPED or START_FAILED or PAUSED)
	 */
	public void streamStateChanged(int streamType, int newState);
}

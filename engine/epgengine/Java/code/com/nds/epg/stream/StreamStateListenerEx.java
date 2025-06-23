/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamStateListenerEx.java  							*
 *  Author              :  Ajith J				                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener providing notifications for stream state    *
 *                      :  changes, with information like stream type, state    *
 *                      :  and reason code in case of error.                    *
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * The StreamStateListenerEx provides the application with a listener for
 * receiving notifications related to the changes in the stream state along with
 * reason code that can be used in case of any stream errors. The stream state
 * data is notified as StreamStateEvent type object.
 * <p>
 * This listener is same as StreamStateListener in terms of the stream
 * notifications, except the data that is notified. StreamStateEvent will
 * provide reason code as additional data (as compared to StreamStateListener
 * notification data: stream type and stream state ). If application registers
 * for this listener then it need not register for {@link StreamStateListener}.
 * If registered for both Application will get two stream changed notifications.
 * 
 * @see StreamStateListener
 * @see StreamStateEvent
 */

public interface StreamStateListenerEx extends StreamListener {

	/**
	 * Notification whenever there is a change in the stream state. For e.g, a
	 * new stream has just been started or stopped. NOTE: The application MUST
	 * get a new instance of the stream from the StreamManager upon receiving
	 * STREAM_STARTED notification.
	 * 
	 * STREAM_STARTED notification is sent, when: <br>
	 * - LIVE StreamType is started as a result of the successful call to
	 * StreamManager.tune <br>
	 * - PLAYBACK StreamType is started as a result of the successful call to
	 * StreamManager.tune or StreamManager.playback <br>
	 * - RB_PLAYBACK StreamType is started as a result of a successful call to
	 * StreamManager.tune or Stream.setSpeed
	 * 
	 * @param streamStateEvent
	 *            StreamStateEvent object holding the current state of the
	 *            stream.
	 * @see StreamStateEvent
	 */
	public void streamStateChangedEx(StreamStateEvent streamStateEvent);

}

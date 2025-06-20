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
 *  File Name           :  StreamUpdateEvent.java								*
 *  Author              :  Ajith J	                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class holding stream update data, received through   *
 *						   StreamUpdateListener notification					* 	
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * The StreamUpdateEvent provides the updates in the current stream (even though
 * the stream state remains unchanged). Currently, the only update given is for
 * a network timeout event during remote playback. StreamUpdateEvent object can
 * obtained only through StreamUpdateListener notification. StreamUpdateEvent
 * will provide the following information: stream type (LIVE or PLAYBACK or
 * RB_PLAYBACK) and reason code.
 * 
 * @see StreamUpdateListener
 */

public interface StreamUpdateEvent {

	/**
	 * Reason code that the stream playback has stopped due to a network
	 * timeout. (Possibly a network bandwidth issue at the client side). This is
	 * applicable to MRDVR scenarios only.
	 */
	public static final int REASON_CODE_HTTP_REQUEST_TIMED_OUT = 8;
	/**
	 * Reason code that stream playback has reached the buffering threshold due
	 * to the low bandwidth. This indicate application to show buffering state
	 * of currently playback content.This is applicable for ABR VOD playback
	 * scenarios.
	 */
	public static final int REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW = 10;
	/**
	 * 
	 * Reason code that stream playback has been recovered from the buffering
	 * state. This is applicable for ABR VOD playback scenarios.
	 */
	public static final int REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED = 11;

    /** 
     * Stream playback suspended. Reason can be wrong URL, failing to fetch manifest file,
     * failing to get download content chunk 
     */
    public static final int REASON_CODE_CONTENT_NOT_AVAILABLE = 18;
    
    /** 
     * Stream playback resumed from suspend.
     */
     /*  Note: This reason code and above 10 ,11 & 18 reason code should be deprecated 
         once new stream states suspend and resume_play are introduced. CQ ULive02397749 */
    public static final int REASON_CODE_RECOVERED_CONTENT_NOT_AVAILABLE = 31;

	/**
	 * Get the stream type of current stream.
	 * 
	 * @return stream type
	 * @see StreamType.LIVE
	 * @see StreamType.PLAYBACK
	 * @see StreamType.RB_PLAYBACK
	 */
	public int getStreamType();

	/**
	 * Get the reason for which the stream update notification was sent. This
	 * can be used to handle remote playback errors. If there is any error which
	 * resulted in StreamUpdateListener notification, then the reason code can
	 * give more information about it.
	 * 
	 * @return notification reason code
	 */
	public int getReasonCode();
}

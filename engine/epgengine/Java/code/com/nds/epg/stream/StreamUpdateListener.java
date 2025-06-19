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
 *  File Name           :  StreamUpdateListener.java							*
 *  Author              :  Ajith J	                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener providing notifications for stream updates  *
 *                         like network timeout, with information like stream   *
 *                         type  and reason code in case of error				* 	
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * The StreamUpdateListener provides the application with a listener for
 * receiving notifications related to the updates in the stream along with
 * reason code that can be used in case of any stream errors. This listener is
 * used to notify network timeout error. The stream update data is notified as
 * StreamUpdateEvent type object.
 * <p>
 * 
 * @see StreamUpdateEvent
 */

public interface StreamUpdateListener extends StreamListener {

	/**
	 * Notification whenever there is an update in the current stream state.
	 * This listener has been specifically designed to handle network timeout
	 * errors during playback. StreamUpdateEvent provides the stream type & the
	 * reason code. For network timeout error,
	 * REASON_CODE_HTTP_REQUEST_TIMED_OUT is returned.
	 * 
	 * @param streamUpdateEvent
	 *            StreamUpdateEvent object holding information related to
	 *            stream.
	 * @see StreamUpdateEvent
	 */
	public void streamUpdated(StreamUpdateEvent streamUpdateEvent);

}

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
 * The StreamSpeedListener provides the application with a listener for
 * recieving notifications related to the changes in the stream speed. This notification is
 * sent only for Playback or playback from Review Buffer type of streams, and not sent for the Live stream.
 */
public interface StreamSpeedListener extends StreamListener {
	/**
	 * Notification that the playback speed of the stream has changed. NOTE:
	 * Notification will not be sent for LIVE StreamType.
	 * 
	 * @param streamType
	 *            type of the stream (PLAYBACK or RB_PLAYBACK)
	 * @param newSpeed
	 *            the playback speed of the stream.
	 */
	public void streamSpeedChanged(int streamType, int newSpeed);
}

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
 *  File Name           :  StreamMonitorListener.java    				*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  														*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * The <CODE>StreamMonitorListener</CODE> provides the application with a
 * listener for receiving notifications related to the monitoring of stream
 * linked to a content download. The monitor is represented by
 * {@link com.nds.epg.stream.StreamMonitor}. Once the notification is received, the monitor should be destroyed.
 *
 */

public interface StreamMonitorListener extends StreamListener {


	/**
	 * Indicates Playback can be started as enough content is there to play.
	 */
	public static final int PPC_STATE_ENOUGH_CONTENT_TO_PLAY = 1;

	/**
	* Playback cannot be started as enough content is not there to play
	*/
	public static final int PPC_STATE_NOT_ENOUGH_CONTENT_TO_PLAY = 2;

	/**
	 * Indicates Download has stopped because of some interruption.
	 */
	public static final int PPC_STATE_DOWNLOAD_STOPPED = 3;

	/**
	 * Invoked when a monitored event occurs.
	 *
	 *@param xtvEventLocator - the locator of the program being downloaded.
	 * @param monitor -2
	 *            Stream monitor for which the event has occured.
	 *@param ppcState -
	 *            State can be enough content to playback or downloaded stopped.
	 *
	 *
	 *@see com.nds.epg.stream.StreamMonitor
	 */
	public void notifyPPCStatus(XTVEventLocator xtvEventLocator,
			StreamMonitor monitor, int ppcState);

}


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
 *  File Name           :  StreamTuneStateListener.java    							*
 *  Author              :  Satisha	                                    	*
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
 * The StreamTuneStateListener provides the application with a listener for
 * recieving notifications related to the tune initiated state when the
 * {@link com.nds.epg.stream.StreamManager#tune(com.nds.epg.appbase.Locator)}
 * method returns TUNE_PENDING status. The application can use this listener to
 * resume any further processing.
 */
public interface StreamTuneStateListener extends StreamListener {

	/**
	 * Notification whenever there is a live tune initiated to the middleware.
	 * This is notifed only if live tune() method returns TUNE_PENDING.
	 *
	 * @param tuneState
	 *            state of the live tune.
	 * @see com.nds.epg.stream.StreamManager#TUNE_INITIATED
	 */
	public void tuneStateChanged(int tuneState);
}

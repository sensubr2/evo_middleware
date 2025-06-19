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
 *  File Name           :  StreamRBListener.java    							*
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
 * Review Buffer is a file that starts recording while a live program is 
 * being watched. Review Buffer enables the viewer to pause and rewind the live program.
 * The StreamRBListener provides the application with a listener for recieving
 * notifications related to the changes in the Review Buffer state.
 */
public interface StreamRBListener extends StreamListener {

	/**
	 * Constant determining that Review Buffer has started
	 */
	public static final int RB_STARTED = 1;

	/**
	 * Constant determining that Review Buffer has stopped
	 */
	public static final int RB_STOPPED = 2;

	/**
	 * Constant determining that Review Buffer has stopped on Disk full
	 */
	public static final int RB_STOPPED_DISK_FULL = 7;

	/**
	 * Notification that the Review Buffer State for the stream has changed.
	 * 
	 * 
	 * @param newState
	 *            either RB_STARTED, RB_STOPPED or RB_STOPPED_DISK_FULL
	 */
	public void rbStateChanged(int newState);
}

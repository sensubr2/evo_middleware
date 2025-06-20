/*           Copyright (c) 2006       : NDS - News Digital Systems             	*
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
 *  File Name           :  StreamMonitor.java                  					*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  												       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.8  $$Author:   satisha  $$Date:   Apr 27 2007 17:43:52  $ 	*
 *                                                                             	*
 *******************************************************************************/

package com.nds.epg.stream;

/**
 * <P>
 * <CODE>StreamMonitor</CODE> provides functionality to monitor updates related
 * to a downloading event which could also be progressively played back. A downloading event 
 * cannot be played back unless the file grows to a specific threshold value depending
 * on the length of the event. 
 * As soon as enough content has been downloaded to allow progressive
 * playback, a Ready-to-Play notification is sent through the StreamMonitorListener.
 * </P>
 * <P>
 * A monitor can be created using
 * (@link StreamManager#createMonitor()}
 * for a desired XTV event. Once the monitor notification of <CODE>StreamMonitorListener</CODE>
 * is received, the monitor should be destroyed using
 * {@link StreamManager#destroyMonitor(StreamMonitor)}
 */
public interface StreamMonitor {
	
	/**
	 * Method to get time(in millliseconds) which required to playback a
	 * downloading asset. i.e.,The remaining time for ready to play notification
	 * {@link StreamMonitorListener#notifyPPCStatus(XTVEventLocator, StreamMonitor, int)
	 * 
	 * @return returns time required to start the playback in milliseconds.
	 * 
	 * @throws StreamException
	 *             {@link StreamException#INVALID_DATA} will be thrown if
	 *             invalid stream monitor is passed. Ex: If EPG is trying to
	 *             pass already destroyed/used monitor object.
	 *             {@link StreamException#DATA_NOT_AVAILABLE} will be thrown if
	 *             download size of an asset is not available.
	 *             {@link StreamException#GET_FAILED} will be thrown if unable
	 *             get the time.
	 * 
	 */
	public int getTimeForReadyToPlayback() throws StreamException;
}

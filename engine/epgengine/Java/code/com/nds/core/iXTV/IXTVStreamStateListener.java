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
 *  Project Name        :  NDS Core EPG Engine                                              	*
 *  Task/Module Name    :  com.nds.core.iXTV								*
 *  File Name           :  IXTVStreamStateListener.java    							*
 *  Author              :  	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Listener interface for stream state	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV;

//[FEATURE_IXTV_START]//

/**
 * The IXTVStreamStateListener provides the listener interface for
 * receiving notifications related to the changes in the stream state upon playback initiation.
 */
public interface IXTVStreamStateListener{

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
	 * Invoked whenever there is a change in the stream state. For e.g, a
	 * stream has just been started or stopped.
	 *
	 * STREAM_STARTED notification is sent when playback is started as a
	 * result of sucessfull call to {@link com.nds.core.iXTV.iXTV#playback(IXTVEventLocator xtvEventLocator, int positionOffset)}
	 * similarly, STREAM_START_FAILED is notified if call to iXTV.playback has
	 * failed and STREAM_STOPPED is notified when a playback is stopped.
	 * STREAM_PAUSED is notified only when application starts IP VOD with speed zero
	 *
	 * @see com.nds.core.iXTV.iXTV#installStreamStateHandler(IXTVStreamStateListener listener)
	 * @param newState
	 *            the new state of the stream
	 * 			{@link IXTVStreamStateListener#STREAM_STARTED},
	 * 			{@link IXTVStreamStateListener#STREAM_STOPPED},
	 * 			{@link IXTVStreamStateListener#STREAM_START_FAILED}
	 * 			{@link IXTVStreamStateListener#STREAM_PAUSED}
	 */
	public void streamStateChanged(int newState);
}

//[FEATURE_IXTV_END]//



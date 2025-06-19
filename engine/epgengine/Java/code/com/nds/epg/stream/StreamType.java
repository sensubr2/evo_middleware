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
 *  Description         :  Interface to deal with various Stream modules	        *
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
 * StreamType constants are the different types of streams that are present in
 * the system. The application can use one of these values for the stream
 * types.
 */
public interface StreamType {

	/**
	 * Stream Type LIVE - Determines that the stream being viewed is live
	 */
	public static final int LIVE = 0x001;

	/**
	 * Stream Type Record - Determines that the stream is being recorded
	 */
	public static final int RECORD = 0x002;

	/**
	 * Stream Type PLAYBACK - Determines that the stream is being played back.
	 */
	public static final int PLAYBACK = 0x004;

	/**
	 * Stream Type RB_PLAYBACK - Determines that the stream is being played back
	 * from the Review Buffer
	 */
	public static final int RB_PLAYBACK = 0x008;

	/**
	 * Stream Type HTTP_PLAYBACK - Determines that the stream being played is 
	 * http stream.
	 */
	public static final int HTTP_PLAYBACK = 0x020;
	
	/**
	 * Stream Type ALL - This stream type is notified to application when the 
	 *       {@link StreamManager#enableStreams(boolean ,int ,int )}is called. 
	 *       This stream type should not be used for any other case.
	 *       This stream type will be notified for below use cases 
	 *       <p>
	 *       Case 1: The stream type ALL will be notified through
	 *       {@link StreamStateListener#streamStateChanged(int,int)} with newState as
	 *       {@link StreamStateListener#STREAM_STOPPED}, if the
	 *       application calls {@link StreamManager#enableStreams(boolean ,int ,int)} (parameter as
	 *       enable=false ,functionalityType= {@link
	 *       StreamManager#ENABLED_TYPE_ALL}) to stop all the
	 *       active streams before starting any network scan.
	 *       </p>
	 *              
	 *       <p>
	 *       Case 2: This stream type ALL will be notified through with newState
	 *       as {@link StreamStateListener#STREAM_STARTED},if the application
	 *       calls
	 *       {@link StreamManager#enableStreams(boolean ,int ,int)}(parameter enable =
	 *       true , functionalityType = {@link StreamManager#ENABLED_TYPE_ALL}) to enable the
	 *       all streams after the network scan.
	 *       </p>
	 * 
	 *       <P>
	 *       Case 3: This Stream Type ALL will be notified with newState as
	 *       {@link StreamStateListener#STREAM_STOPPED},if the
	 *       application calls StreamManager::enableStreams(boolean ,int ,int)(parameter enable =
	 *       false ,functionalityType = {@link StreamManager#ENABLED_TYPE_RECORD_PLAY}).In this case all kind of PVR
	 *       stream activities will be disabled except live stream.
	 *       </p>
	 * 
	 * @see com.nds.epg.stream.StreamStateListener
	 * 
	 */

	 /* public static final int CONTENT_STREAMING  = 0x040; No need to expose to EPG */

	public static final int ALL = 0x080;

}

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
 *  File Name           :  StreamState.java    									*
 *  Author              :  Raghu G	                                    		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * StreamState interface exposes the possible values of the state of the stream
 * that is currently being decoded. The decoding of the stream can be one of
 * these states.
 * 
 * The application can query this state through the API
 * StreamManager.getCurrentStreamState()
 * 
 */
public interface StreamState {
	/**
	 * Current Stream State - Current decoding of the stream has started
	 */
	public static final int STREAM_STATE_STARTED = 0;

	/**
	 * Current Stream State - Current decoding of the stream has stopped
	 */
	public static final int STREAM_STATE_STOPPED = 1;

	/**
	 * Current Stream State - Current decoding of the stream has failed to start
	 */
	public static final int STREAM_STATE_START_FAILED = 2;

	/**
	 * Current Stream State - Current decoding of the stream is in process of
	 * starting
	 */
	public static final int STREAM_STATE_STARTING = 3;

	/**
	 * Current Stream State - The current decoding of the stream is configured
	 * to start, but has not yet started.
	 * <p>
	 * NOTE: This state is currently not supported and is for future use.
	 * </p>
	 * 
	 */
	public static final int STREAM_STATE_CREATED = 4;

	/**
	 * Current Stream State - Current decoding of the stream is in process of
	 * stopping
	 */
	public static final int STREAM_STATE_STOPPING = 5;

	/**
	 * Current Stream State - Current decoding of the stream has failed to stop
	 */
	public static final int STREAM_STATE_STOP_FAILED = 6;

	/**
	 * Current Stream State - Current decoding of the stream has paused
	 * <p>
	 * NOTE: This will be notified only when application starts IP VOD with speed zero.
	 * </p>
	 *
	 */
	public static final int STREAM_STATE_PAUSED = 7;

	/**
	 * Current Stream State - There is no active stream
	 */
	public static final int STREAM_STATE_NONE = 15;
}

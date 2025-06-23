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
 *  Task/Module Name    :  com.nds.core.media									*
 *  File Name           :  StreamListener.java                     				*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :               										*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.media;

/**
 * <P>
 * This interface is used to handle stream events that are triggered to indicate
 * the status of the stream of the current session.
 * </P>
 */

public interface StreamListener {

	/**
	 * Invoked when a change in the playback speed occurs for the asset that is
	 * currently being played out by the server.
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void speedChanged(StreamEvent event);

	/**
	 * Invoked when a change in the playback position occurs for the asset that
	 * is currently being played out by the server. This method will be invoked
	 * in response to successfully setting the playback position with the jump()
	 * or play(position) methods of the <CODE>Stream </CODE> class.
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void positionChanged(StreamEvent event);

	/**
	 * Invoked when the mode of the stream changes. This can be used to
	 * determine when an unexpected event has occurred (e.g. end of stream) or
	 * as confirmation that the server has successfully processed a request.
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */

	public void modeChanged(StreamEvent event);

	/**
	 * Invoked when stream error occurs. This method will be passed an error
	 * code that can be used to determine the type of error
	 * 
	 * @param event
	 *            details of the event that caused the method to be called
	 * 
	 */
	public void streamError(StreamEvent event);

	/**
	 * Invoked when there is a change in the content buffer(demux buffer) status
	 * for media playback.
	 * 
	 * @param status
	 */
	public void bufferStatusChanged(PlayerBufferStatus status);

}

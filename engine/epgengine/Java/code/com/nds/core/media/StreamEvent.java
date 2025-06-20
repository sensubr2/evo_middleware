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
 *  File Name           :  StreamEvent.java                     				*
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
 * This class is used to define asynchronous stream events A <CODE>StreamEvent</CODE>
 * object is passed into all the callback methods of the <CODE>StreamListener
 * </CODE> to convey further details of the stream status. The object can be
 * used to mark the event as consumed. This is to provide a simple way of
 * conveying the fact that the event has been handled when the same object is
 * passed across multiple handlers.
 * </P>
 */

public class StreamEvent {
	/**
	 * Code to indicate that there is no error.
	 */
	public static final int STREAM_ERROR_NONE = 0;

	/**
	 * An error code to indicate that a request to start playback has failed.
	 */
	public static final int STREAM_ERROR_PLAY_BACK_FAILED = 1;

	/**
	 * An error code to indicate that a request to stop playback of stream has
	 * failed.
	 */
	public static final int STREAM_ERROR_STOP_FAILED = 2;

	/**
	 * An error code to indicate that a request to change the speed of the
	 * stream has failed.
	 */
	public static final int STREAM_ERROR_SPEED_CHANGE_FAILED = 3;

	/**
	 * An error code to indicate that a request to change the playback position
	 * of the stream has failed.
	 */
	public static final int STREAM_ERROR_POSITION_CHANGE_FAILED = 4;

	// /////////////////////////////////////////
	// private members of the class ////
	// /////////////////////////////////////////

	private boolean consumed = false;

	private Stream stream = null;

	private int statusCode = 0;

	private int speedNumerator;

	private int speedDenominator;

	private int position;

	private int mode;

	private int errorGroupType;

	/**
	 * Constructor
	 * 
	 * @param stream
	 *            The stream for which this event is being created
	 * @param code
	 *            The status code
	 */
	protected StreamEvent(Stream stream, int code, int groupCode) {
		this.stream = stream;
		this.statusCode = code;
		this.errorGroupType = groupCode;
		this.speedNumerator = 0;
		this.speedDenominator = 0;
		this.position = 0;
		this.mode = Stream.STREAM_MODE_UNKNOWN;

	}

	/**
	 * Constructor
	 * 
	 * @param stream
	 *            The stream for which this event is being created
	 * @param code
	 *            The status code
	 * @param speedNumerator
	 *            The current speed numerator
	 * @param speedDenominator
	 *            The current speed denominator.
	 * @param position
	 *            The current postion
	 * @param mode
	 *            The current mode
	 */
	protected StreamEvent(Stream stream, int code, int speedNumerator,
			int speedDenominator, int position, int mode) {
		this.stream = stream;
		this.statusCode = code;
		this.errorGroupType = 0;
		this.speedNumerator = speedNumerator;
		this.speedDenominator = speedDenominator;
		this.position = position;
		this.mode = mode;
	}

	/**
	 * Marks the StreamEvent as being consumed. This can be used for event
	 * handling when the object is passed across multiple handlers.The handler
	 * which has consumed the event can mark it as consumed and other handlers
	 * can then know that this event is already consumed.
	 * 
	 */
	public void consume() {
		this.consumed = true;
	}

	/**
	 * Determines whether the stream event has been consumed perviously by a
	 * handler.
	 * 
	 * @return a boolean that to indicate if the event has been consumed.
	 */
	public boolean isConsumed() {
		return consumed;
	}

	/**
	 * Used to retrieve the status code assosiated with this Stream event.
	 * 
	 * @return int - status Code
	 */
	public int getErrorCode() {
		return statusCode;
	}

	/**
	 * Used to retrieve the speed at the time when this StreamEvent object was
	 * created
	 * 
	 * @return int[] - An array containing 2 elements which are. [0] Playback
	 *         speed numerator. [1] Playback speed denominator.
	 */
	public int[] getSpeed() {
		int combinedSpeed[] = new int[2];

		combinedSpeed[0] = speedNumerator;
		combinedSpeed[1] = speedDenominator;
		return combinedSpeed;
	}

	/**
	 * Used to retrieve the playback position at the time when this StreamEvent
	 * object was created.
	 * 
	 * @return int - playback position
	 */
	public int getPosition() {
		return position;
	}

	/**
	 * Used to retrieve the mode at the time when this StreamEvent object was
	 * created.
	 * 
	 * @return int - mode. Following values are supported-
	 * 
	 * {@link Stream#STREAM_MODE_PAUSED}, {@link Stream#STREAM_MODE_PLAYING},
	 * {@link Stream#STREAM_MODE_STOPPED},
	 * {@link Stream#STREAM_MODE_STOPPED_AT_BEGIN},
	 * {@link Stream#STREAM_MODE_STOPPED_AT_END} &
	 * {@link Stream#STREAM_MODE_UNKNOWN}.
	 */
	public int getMode() {
		return mode;
	}

	/**
	 * Gets the stream to which this StreamEvent is associated with.
	 * 
	 * @return Stream - the source Stream object
	 */
	public Stream getSource() {
		return stream;
	}

	/**
	 * Gets the Group type of the error occured in system.
	 * 
	 * @return int - Type of the error group, like
	 *         {@link com.nds.core.ip.IPDiagErrorGroupType#HTTP_GENERAL}
	 */
	public int getErrorGroupType() {
		return errorGroupType;
	}
}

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
 *  File Name           :  Stream.java                     						*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                										*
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
 * A <CODE>Stream</CODE> is used to control an HTTP stream (play, FF, rewind,
 * pause etc) after a succesful session creation. An object of this class can be
 * obtained ONLY via the <CODE>Session.tune()<CODE> method.
 * </P>
 *
 */

public class Stream {
	private static int speedNumerator;

	private static int speedDenominator;

	private static int position;

	private static int streamMode;

	private static int duration;

	/*
	 * NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS IN
	 * EpgEngine\Native\code\com\nds\core\media\natmedia.h
	 */
	private static final int MSG_STREAM_SPEED_CHANGED = 1;

	private static final int MSG_STREAM_POSITION_CHANGED = 2;

	private static final int MSG_STREAM_MODE_CHANGED = 3;

	private static final int MSG_STREAM_ERROR = 4;

	private static final int MSG_STREAM_BUFFER_STATUS_CHANGED = 5;

	/** A stream mode to indicate that playback has been initiated but not started. */
	public static final int STREAM_MODE_PLAY_INITIATED = 0;

	/** A stream mode to indicate that playback has paused. */
	public static final int STREAM_MODE_PAUSED = 1;

	/** A stream mode to indicate that playback is in progress. */
	public static final int STREAM_MODE_PLAYING = 2;

	/** A stream mode to indicate that playback has stopped. */
	public static final int STREAM_MODE_STOPPED = 3;

	/**
	 * A stream mode to indicate that playback has stopped at the beginning of
	 * the stream.
	 */
	public static final int STREAM_MODE_STOPPED_AT_BEGIN = 4;

	/**
	 * A stream mode to indicate that playback has stopped at the end of the
	 * stream.
	 */
	public static final int STREAM_MODE_STOPPED_AT_END = 5;

	/** A stream mode to indicate an unknown stream mode. */
	public static final int STREAM_MODE_UNKNOWN = 6;

	/** Used to specify the current position for certain operations. */
	public static final int STREAM_POSITION_CURRENT = 0x80000000;

	/**
	 * Used to specify the position as the end of the program for certain
	 * operations.
	 */
	public static final int STREAM_POSITION_END = 0x7FFFFFFF;

	// ////////////////////////
	// / private members ///
	// ////////////////////////
	private Session session;

	/* event handler object registered with native */
	private StreamEventHandler streamListenerObj = null;

	private native static int setStreamCallback(Session session,
			Object callBackObj);

	private native static int startPlay(Session session, int startPosition,
			int stopPosition, int speedNumerator, int speedDenominator);

	private native static int stopPlay(Session session);

	private native static int setStreamSpeed(Session session, int position,
			int speedNumerator, int speedDenominator);

	/*
	 * writes the speed into the private members (speedNumerator &
	 * speedDenominator) of this object
	 */
	private native static int getStreamSpeed(Session session);

	private native static int setStreamPosition(Session session, int jumpFrom,
			int jumpTo);

	/* writes the positon into the private member (position) of this object */
	private native static int getStreamPosition(Session session);

	/* writes the mode into the private member (streamMode) of this object */
	private native static int getStreamMode(Session session);

    /* writes the mode into the private member (duration) of this object */
    private native static int getStreamDuration(Session session);

	/**
	 * Constructor. This contructor is for internal use only. Stream object
	 * should only be obtained via the Session class.
	 *
	 * @throws MediaException
	 *             When Stream could not be created.
	 */
	protected Stream(Session session) throws MediaException {

		int errorCode;
		this.session = session;
		streamListenerObj = new StreamEventHandler();

		/*
		 * register this object with the native for doing stream callbacks which
		 * is associated with this session
		 */
		errorCode = setStreamCallback(session, streamListenerObj);

		if (errorCode != 0) {
			throw new MediaException(errorCode);
		}
	}

	/**
	 * Starts playback of the VOD asset at the specified speed from the
	 * beginning of the stream. A successful call to this method will cause the
	 * modeChanged() method of the installed StreamListener to be called with
	 * the stream mode as STREAM_MODE_PLAYING. This should be called only to
	 * start a not-yet-started or stopped playback.
	 *
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. </br> All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 *
	 * @throws MediaException
	 *             On some error in playing the content.
	 */
	public void play(int speedNumerator, int speedDenominator)
			throws MediaException {
		/* pass start position as 0 & end position as the end of the file */
		play(0, STREAM_POSITION_END, speedNumerator, speedDenominator);
	}

	/**
	 * Starts playback of the VOD asset at the specified speed from the
	 * specified location of the stream. A successful call to this method will
	 * cause the modeChanged() method of the installed StreamListener to be
	 * called with the stream mode as STREAM_MODE_PLAYING. This should be called
	 * only to start a not-yet-started or stopped playback.
	 *
	 * @param startPosition
	 *            Position in msec from where play has to start.
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. </br> All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 *
	 * @throws MediaException
	 *             On some error in playing the content.
	 */
	public void play(int startPosition, int speedNumerator, int speedDenominator)
			throws MediaException {
		/* pass end position as the end of the file */
		play(startPosition, STREAM_POSITION_END, speedNumerator,
				speedDenominator);

	}

	/**
	 * Starts playback of the VOD asset at the specified speed from & to the
	 * specified positions. A successful call to this method will cause the
	 * modeChangde() method of the installed StreamListener to be called with
	 * the stream mode as STREAM_MODE_PLAYING. This should be called only to
	 * start a not-yet-started or stopped playback.
	 *
	 * @param startPosition
	 *            Position in msec from where play has to start.
	 * @param stopPosition
	 *            Position in milliseconds where the play has to end. NOTE: In
	 *            the current implementation ONLY a value of STREAM_POSITION_END
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. </br> All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 *
	 * @throws MediaException
	 *             On some error in playing the content.
	 */
	public void play(int startPosition, int stopPosition, int speedNumerator,
			int speedDenominator) throws MediaException {
		int errorCode;

		errorCode = startPlay(session, startPosition, stopPosition,
				speedNumerator, speedDenominator);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error in starting the play");
		}
	}

	/**
	 * Stops playback of the VOD asset. A succesful call to this method would be
	 * cause the modeChanged() method of the installed listener to be invoked
	 * with the stream mode as STREAM_MODE_STOPPED. Once the stream is stopped
	 * it can be started again only by calling play().
	 *
	 * @throws MediaException
	 *             If the current stream couldn't be stopped.
	 */
	public void stop() throws MediaException {
		int errorCode;

		errorCode = stopPlay(session);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error in stoping stream");
		}

	}

	/**
	 * Changes the speed of the stream currently being played. This can be used
	 * to realise standard trick mode operations (FF, Rewind & normal play). A
	 * succesful call to this method will casue the speedChanged method the
	 * installed StreamListener to be called.
	 *
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. </br> All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 *
	 * @throws MediaException
	 *             If the given speed couldn't be set for the current stream.
	 */
	public void setSpeed(int speedNumerator, int speedDenominator)
			throws MediaException {
		setSpeed(STREAM_POSITION_CURRENT, speedNumerator, speedDenominator);
	}

	/**
	 * Changes the speed of the stream currently being played. This can be used
	 * to realise standard trick mode operations (FF, Rewind & normal play). A
	 * succesful call to this method will casue the speedChanged method the
	 * installed StreamListener to be called.
	 *
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. </br> All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 * @param position
	 *            The position where the speed has to be changed. NOTE: In the
	 *            current implementation this method should be ONLY be called
	 *            with position as STREAM_POSITION_CURRENT.
	 *
	 * @throws MediaException
	 *             If the given speed couldn't be set for the current stream.
	 */
	public void setSpeed(int position, int speedNumerator, int speedDenominator)
			throws MediaException {
		int errorCode;

		errorCode = setStreamSpeed(session, position, speedNumerator,
				speedDenominator);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error setting speed");
		}

	}

	/**
	 * Pauses playback of the VOD asset at the current position. A successful
	 * call to this method will cause the modeChanged() method of the installed
	 * StreamListener to be called.
	 *
	 * @throws MediaException
	 *             If the current stream couldn't be paused.
	 */
	public void pause() throws MediaException {
		/* call the pause(position) method with position as current */
		pause(STREAM_POSITION_CURRENT);

	}

	/**
	 * Pauses playback of the VOD asset at the specified position. A successful
	 * call to this method will cause the modeChanged() method of the installed
	 * StreamListener to be called.
	 *
	 * @param position -
	 *            The position where the pause command has to be executed. NOTE:
	 *            In the current implementation this method should be ONLY be
	 *            called with position as STREAM_POSITION_CURRENT.
	 *
	 * @throws MediaException
	 *             If the current stream couldn't be paused.
	 */
	public void pause(int position) throws MediaException {
		int errorCode;

		/* pause is nothing but to set the speed as 0 */
		/*
		 * SushovanS: Changed Denominator from 0 to 1 (as 0/1 means pause, not
		 * 0/0 )
		 */
		errorCode = setStreamSpeed(session, position, 0, 1);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error pausing play");
		}
	}

	/**
	 * Resumes playback (after a pause) of the VOD asset at the specified speed
	 * from the current position. A successful call to this method will cause
	 * the speedChanged() method of the installed StreamListener to be called.
	 *
	 * @param speedNumerator
	 *            the numerator of the speed value
	 * @param speedDenominator
	 *            the denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br> For a resume at normal speed Both
	 *            speedNumerator & speedDenominator should be 1.
	 *
	 * @throws MediaException
	 *             If the current stream's playback couldn't be resumed.
	 */

	public void resume(int speedNumerator, int speedDenominator)
			throws MediaException {
		/* call resume (position, speedNumerator, speedDenominator) */
		resume(STREAM_POSITION_CURRENT, speedNumerator, speedDenominator);
	}

	/**
	 * Resumes playback (after a pause) of the VOD asset at the specified speed
	 * from the specified position. A successful call to this method will cause
	 * the speedChanged() method of the installed StreamListener to be called.
	 *
	 * @param speedNumerator
	 *            The numerator of the speed value
	 * @param speedDenominator
	 *            The denominator of the speed value. This value should be 1 for
	 *            all speeds except for slow motion. Slow motion play back is
	 *            currently not supported. All supported speed (numerator,
	 *            denominator) pairs are: </br> (0,1), (1,1), (2,1), (4,1),
	 *            (8,1), (16,1), (32,1) and </br> (-2,1), (-4,1), (-8,1),
	 *            (-16,1), (-32,1) </br>
	 * @param position
	 *            The position where the resume command has to be executed.
	 *            NOTE: In the current implementation this method should be ONLY
	 *            be called with position as STREAM_POSITION_CURRENT.
	 *
	 * @throws MediaException
	 *             If the current stream's playback couldn't be resumed.
	 */
	public void resume(int position, int speedNumerator, int speedDenominator)
			throws MediaException {
		int errorCode;

		/* resume is nothing but to set the speed in the current impl of Core */
		errorCode = setStreamSpeed(session, position, speedNumerator,
				speedDenominator);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error resuming play");
		}
	}

	/**
	 * Sets the playback position of the VOD asset that is currently being
	 * played out by the VOD server. A successful call to this method will cause
	 * the positionChanged() method of the installed StreamListener to be
	 * called.
	 *
	 * @param position
	 *            position to jump to in milliseconds.
	 */
	public void jump(int position) throws MediaException {
		jump(STREAM_POSITION_CURRENT, position);

	}

	/**
	 * Sets the playback position of the VOD asset that is currently being
	 * played out by the VOD server. A successful call to this method will cause
	 * the positionChanged() method of the installed StreamListener to be
	 * called.
	 *
	 * @param jumpFromPosition
	 *            position to jump from i.e. the jump command will be executed
	 *            when this position is reached while playing the stream. NOTE:
	 *            In the current implementation ONLY a value of
	 *            STREAM_POSITION_CURRENT is valid. Otherwise an exception will
	 *            be thrown.
	 * @param jumpToPosition
	 *            position to jump to in milliseconds.
	 *
	 *
	 */
	public void jump(int jumpFromPosition, int jumpToPosition)
			throws MediaException {
		int errorCode;

		errorCode = setStreamPosition(session, jumpFromPosition, jumpToPosition);

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error jumping position");
		}

	}

	/**
	 * Gets the playback speed of the VOD asset that is currently being played
	 * out by the VOD server.
	 *
	 * @return - An array containing 2 elements which are. [0] speedNumerator
	 *         Playback speed numerator. <BR>
	 *         [1] speedDenominator Playback speed denominator. <BR>
	 */

	public int[] getSpeed() throws MediaException {
		int errorCode;

		/*
		 * this function will directly write into the static private member of
		 * this class
		 */
		errorCode = getStreamSpeed(session);
		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error getting speed");
		}

		int combinedSpeed[] = new int[2];
		combinedSpeed[0] = speedNumerator;
		combinedSpeed[1] = speedDenominator;
		return combinedSpeed;
	}

	/**
	 * Gets the playback position of the VOD asset that is currently being
	 * played out by the VOD server.
	 *
	 * @return Playback position in milliseconds.
	 */
	public int getPosition() throws MediaException {
		int errorCode;

		/*
		 * this function will directly write into the static private member of
		 * this class
		 */
		errorCode = getStreamPosition(session);
		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error getting position");
		}

		return position;
	}

	/**
	 * Gets the current mode of the VOD stream. The following values are
	 * supported: STREAM_MODE_PAUSED <BR>
	 * STREAM_MODE_PLAY_INITIATED <BR>
	 * STREAM_MODE_PLAYING <BR>
	 * STREAM_MODE_STOPPED <BR>
	 * STREAM_MODE_STOPPED_AT_BEGIN <BR>
	 * STREAM_MODE_STOPPED_AT_END <BR>
	 *
	 * @return - An integer that identifies the mode.
	 */
	public int getMode() throws MediaException {
		int errorCode;

		/*
		 * this function will directly write into the static private member of
		 * this class
		 */
		errorCode = getStreamMode(session);
		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error getting stream mode");
		}

		return streamMode;
	}

	/**
	 * Gets the playback content duration of the asset that is currently being
	 * played out by the server.
	 *
	 * @return Playback duration in milliseconds.
	 */
	public int getDuration() throws MediaException {
		int errorCode;
		/*
		* this function will directly write into the static private member of
		* this class
		*/
		errorCode = getStreamDuration(session);
		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error getting duration");
		}

		return duration;
	}

	/**
	 * Installs a StreamListener for handling VOD stream events.
	 *
	 * @param listener -
	 *            StreamListener to install
	 */
	public void addStreamListener(StreamListener listener) {
		streamListenerObj.addListener(listener);
	}

	/**
	 * Removes a StreamListener for handling VOD stream events.
	 *
	 * @param listener -
	 *            StreamListener to remove.
	 */
	public void removeStreamListener(StreamListener listener) {
		streamListenerObj.removeListener(listener);
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// Private methods
	// //////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////

	private void keepStreamEventDataReady() {
		getStreamSpeed(session);
		getStreamPosition(session);
		getStreamMode(session);
	}

	private void notifyEvent(int msg, int code, int groupCode,
			StreamListener listenerObj) {
		StreamEvent streamEvent;
		PlayerBufferStatus bufferStatus;

		switch (msg) {
		case MSG_STREAM_SPEED_CHANGED:
			keepStreamEventDataReady();
			streamEvent = new StreamEvent(this, code, speedNumerator,
					speedDenominator, position, streamMode);
			listenerObj.speedChanged(streamEvent);
			break;

		case MSG_STREAM_POSITION_CHANGED:
			keepStreamEventDataReady();
			streamEvent = new StreamEvent(this, code, speedNumerator,
					speedDenominator, position, streamMode);
			listenerObj.positionChanged(streamEvent);
			break;

		case MSG_STREAM_MODE_CHANGED:
			keepStreamEventDataReady();
			streamEvent = new StreamEvent(this, code, speedNumerator,
					speedDenominator, position, streamMode);
			listenerObj.modeChanged(streamEvent);
			break;

		case MSG_STREAM_ERROR:
			streamEvent = new StreamEvent(this, code, groupCode);
			listenerObj.streamError(streamEvent);
			break;

		case MSG_STREAM_BUFFER_STATUS_CHANGED:
			bufferStatus = new PlayerBufferStatus(code);
			listenerObj.bufferStatusChanged(bufferStatus);
			break;

		default:
			break;
		}
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// Inner classes
	// //////////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////

	/*
	 * EventHandler sub-class. An object of this will be used for handling
	 * notifications from the native
	 */
	private class StreamEventHandler {

		protected StreamListener streamListener = null;

		/*
		 * the Handler functions invoked from native, by magic. This should be
		 * the FIRST function
		 */
		private void streamNotification(int message, int code, int groupCode) {
			if (streamListener != null) {
				/*
				 * ask the stream object to actually send the message to the
				 * application
				 */
				notifyEvent(message, code, groupCode, streamListener);
			}
		}

		protected void addListener(StreamListener listener) {
			if (listener != null) {
				streamListener = listener;
			}
		}

		protected boolean removeListener(StreamListener listener) {
			if (listener.equals(streamListener)) {
				streamListener = null;
				return true;
			} else {
				return false;
			}
		}

		/* constructor - required to allow native callback to work */
		StreamEventHandler() {
			/* Default constructor */
		}
	}
}

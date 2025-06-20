/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.stream
 *  File Name           :  StreamException.java
 *  Author              :  Latish Gianchandani
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.stream;
//[FEATURE_IXTV_START]//


/**
 * StreamException is thrown whenever exceptional condition arises with respect to the currently decoded stream.
 */
public class StreamException extends Exception {


	/**
	 * Indicates retrieve data has failed
	 */
	public static final int GET_FAILED = 4;

	/**
	 * Indicates set the data has failed
	 */
	public static final int SET_FAILED = 5;

	/**
	 * Indicates list is empty
	 */
	public static final int LIST_EMPTY = 6;

	/**
	 * Indicates that creation of audio track list has failed
	 */
	public static final int AUDIO_TRACKLIST_CREATION_FAILED = 11;

	/**
	 * Indicates that setting the audio track has failed
	 */
	public static final int AUDIO_TRACK_SET_FAILED = 12;



	private int msgID;

	/**
	 * Constructs a new exception with <code>null</code> as its detail
	 * message. The cause is not initialized, and may subsequently be
	 * initialized by a call to {@link #initCause}.
	 *
	 * @param msgID
	 *            message ID for the exception
	 */
	public StreamException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with <code>msgID</code> and <code>msg</code>
	 * as the detailed message string
	 *
	 * @param msgID
	 *            message ID for the exception
	 * @param msg
	 *            Detailed description of the exception
	 */
	public StreamException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 *
	 * @return message ID of the exception occurred
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 *
	 * @return the <code>String</code> corresponding the message id is
	 *         returned
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the detailed description of the exception corresponding to the
	 * exception id
	 *
	 * @param exceptionID
	 *            is the exception identifier
	 *
	 * @return <code>String</code> message for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

			switch (exceptionID) {

			case GET_FAILED:
				message = "Unable to get";
				break;
			case SET_FAILED:
				message = "Unable to set";
				break;
			case LIST_EMPTY:
				message = "List Empty";
				break;
			case AUDIO_TRACKLIST_CREATION_FAILED:
				message = "Audio tracklist creation failed";
				break;
			case AUDIO_TRACK_SET_FAILED:
				message = "Audio tracklist set failed";
				break;

			default:
				message = "Unkown reason";
				break;
			}

		return message;
	}

}
//[FEATURE_IXTV_END]//
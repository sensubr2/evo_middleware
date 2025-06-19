/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *  Project Name        :  Section Filter                                       *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  SectionFilterException.java                          *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

import com.nds.buildconfig.BuildConfig;
/**
 * <code>SectionFilterException</code> class is used to throw exception if any
 * error occurs while trying to perform Section Filter operations.
 * <p>
 * The reason of failure could be : <br>
 * <ol>
 * <li> Filtering start failed </li>
 * <li> Filtering stop failed </li>
 * <li> Data not available </li> 
 * <li> Illegal operation </li> 
 * </ol>
 * </p>
 * 
 */
public class SectionFilterException extends Exception {

	/**
	 * This exception is thrown when API execution failed.
	 */
	public static final int OPERATION_FAILED = 1;

	/**
	 * This exception is thrown when invalid or bad parameters are passed.
	 */
	public static final int INVALID_PARAM = 2;

	/**
	 * This exception is thrown when memory is no more available.
	 */
	public static final int OUT_OF_MEMORY = 3;

	/**
	 * This exception is thrown when resources are fully utilized or are no more
	 * available.
	 */
	public static final int OUT_OF_RESOURCE = 4;

	/**
	 * This exception is thrown for when an illegal operation is performed.
	 */
	public static final int ILLEGAL_OPERATION = 5;

	/**
	 * This exception is thrown when maximum number of sessions are already
	 * reached and application is trying to create a new session without
	 * destroying the previous sessions.
	 */
	public static final int MAX_NUMBER_OF_SESSIONS_REACHED = 6;

	/**
	 * When previous section filtering  is not started.
	 */

	public static final int FILTERING_NOT_STARTED_PREVIOUSLY = 7;

	/**
	 * This exception is thrown when section data is not available.
	 */
	public static final int DATA_NOT_AVAILABLE = 8;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a new exception with default string as its detail message
	 * corresponding to the msgID
	 * 
	 * @param msgID
	 *            is the exception identifier
	 */
	public SectionFilterException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with the given messageID and string message as
	 * its detail message.
	 * 
	 * @param msgID
	 *            is the exception Identifier
	 * @param msg
	 *            is the detailed string for the exception
	 */
	public SectionFilterException(final int msgID,final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID for the exception
	 */
	public int getMessageId() {
		return msgID;
	}

	
	/**
	 * Gets the reason for the exception in String
	 * 
	 * @param messageId
	 *            exception identifier
	 * 
	 * @return String message for the message Id
	 */
	public static String getMessage(final int messageId) {

		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (messageId) {
			case OPERATION_FAILED:
				message = "Operation failed";
				break;
			case INVALID_PARAM:
				message = "Invalid params ";
				break;
			case OUT_OF_MEMORY:
				message = "Out of Memory";
				break;
			case OUT_OF_RESOURCE:
				message = "Out of Resource";
				break;
			case ILLEGAL_OPERATION:
				message = "Illegal operation";
				break;
			case MAX_NUMBER_OF_SESSIONS_REACHED:
				message = "max session reached ";
				break;
			case FILTERING_NOT_STARTED_PREVIOUSLY:
				message = "Filtering not started";
				break;
			case DATA_NOT_AVAILABLE:
				message = "Data not available";
				break;
			default:
				break;
			}
			}
	
		return message;
	}
}
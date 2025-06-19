//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GlobalSearchException.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>GlobalSearchException</code> class is used to throw exception if any
 * error occurs while trying to perform Global Search operations.
 * <p>
 * The reason of failure could be : <br>
 * <ol>
 * <li> Search start failed </li>
 * <li> Search stop failed </li>
 * <li> Search dispose failed </li>
 * <li> Search retrieval failed </li>
 * <li> Search expansion failed </li>
 * <li> Result list creation failed. </li>
 * </ol>
 * </p>
 * 
 */
public class GlobalSearchException extends Exception {

	/**
	 * Constant to indicate that the search was not started previously.
	 * 
	 * <p>
	 * This exception will be thrown when application is trying to stop or
	 * destroy the search which was not at all started previously.
	 * </p>
	 */
	public static final int SEARCH_NOT_STARTED_PREVIOUSLY = 100;

	/**
	 * When previous search is not stopped or destroyed.
	 */
	public static final int PREVIOUS_SEARCH_NOT_COMPLETED = 106;

	/**
	 * Thrown when failed to create result list
	 */
	public static final int RESULT_LIST_CREATION_FAILED = 107;

	/**
	 * When saving the search history is failed.
	 */
	public static final int SAVING_HISTORY_FAILED = 108;

	/**
	 * When clearing the search history is failed.
	 */
	public static final int CLEARING_HISTORY_FAILED = 109;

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
	 * This exception is thrown for when an illelegal operation is performed.
	 */
	public static final int ILLEGAL_OPERATION = 5;

	/**
	 * This exception is thrown when maximum number of sessions are already
	 * reached and application is trying to create a new session without
	 * destroying the previous sessions.
	 */
	public static final int MAX_NUMBER_OF_SESSIONS_REACHED = 8;

	/**
	 * This exception is thrown when previous retrieval process is not completed
	 * and a request for next retrieval is made by application.
	 * 
	 * <p>
	 * Application shall wait for the previous retrieval to be completed before
	 * making a new retrieval request.
	 * </p>
	 */
	public static final int RETRIEVAL_IN_PROGRESS = 9;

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
	public GlobalSearchException(final int msgID) {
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
	public GlobalSearchException(final int msgID, final String msg) {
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
	 * Gets the string corresponding to the exception Id
	 * 
	 * @return The String corresponding to the exception Id
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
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
			case SEARCH_NOT_STARTED_PREVIOUSLY:
				message = "Either search is not started previously or the search is already disposed";
				break;
			case PREVIOUS_SEARCH_NOT_COMPLETED:
				message = "Duplicate search";
				break;
			case RESULT_LIST_CREATION_FAILED:
				message = "Failed to create result list";
				break;
			case SAVING_HISTORY_FAILED:
				message = "Saving the search history failed.";
				break;
			case CLEARING_HISTORY_FAILED:
				message = "Clearing search history failed.";
				break;
			case OPERATION_FAILED:
				message = "Operation failed.";
				break;
			case INVALID_PARAM:
				message = "Invalid parameters were passed.";
				break;
			case OUT_OF_MEMORY:
				message = "No more memory available.";
				break;
			case OUT_OF_RESOURCE:
				message = "Resources unavailable to perform the operation.";
				break;
			case ILLEGAL_OPERATION:
				message = "Illegal Operation.";
				break;
			case MAX_NUMBER_OF_SESSIONS_REACHED:
				message = "Number of sessions have crossed max limit.";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//

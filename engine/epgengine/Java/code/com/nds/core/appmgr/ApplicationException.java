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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  ApplicationException.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Satisha  $$Date:   Jun 02 2009 15:32:58  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>ApplicationException</code> is thrown whenever we get an error from
 * application manager.
 */
public class ApplicationException extends Exception {

	/**
	 * Exception Raised if Get Failed
	 */
	public static final byte GET_FAILED = 1;

	/**
	 * Exception Raised if Application message delivery is failed
	 */
	public static final byte SEND_MESSAGE_FAILED = 2;

	/**
	 * Exception Raised due to denied permission
	 */
	public static final byte PERMISSION_DENIED = 3;

	/**
	 * Exception Raised due to unkown error
	 */
	public static final byte ERROR = 4;

	/**
	 * Exception Raised due to application already running
	 */
	public static final byte APPLICATION_RUNNING = 5;

	/**
	 * Exception Raised due to application failed to show.
	 */
	public static final byte SHOW_FAILED = 6;

	/**
	 * Exception Raised if advanced browser is not enabled. Application cannot be launched.
	 */
	public static final byte ADVANCED_HTMLENGINE_DISABLED = 7;

	/**
	 * Exception Raised if NETFLIX Engine is not enabled. Application cannot be launched.
	 */
	public static final byte NETFLIXENGINE_DISABLED = 8;


    /*These valies should be in sync with OFFLINEMSG_ERROR_CODES defined in api_ieng.h*/
    /**
     * Exception Raised because the list is full.
     */
    public static final int ERR_LIST_FULL = 2000;
    /**
     * Exception Raised because of memory allocation failure.
     */
    public static final int ERR_MEMORY_ALLOCATION_FAILURE = 2001;
    /**
     * Exception Raised because of memory operation failure.
     */
    public static final int ERR_MEMORY_OPERATION_FAILURE = 2002;
    /**
     * Exception Raised because message not found.
     */
    public static final int ERR_MSG_NOT_FOUND = 2003;
    /**
     * Exception Raised because of invalid message id.
     */
    public static final int ERR_INVALID_MSG_ID = 2004;
    /**
     * Exception Raised because of invalid arguments.
     */
    public static final int ERR_INVALID_ARGUMENTS = 2005;
    /**
     * Exception Raised because of message list initialization failure.
     */
    public static final int ERR_MSG_LIST_INITIALIZATION_FAILURE = 2006;
    /**
     * Exception Raised because of no messages in the list.
     */
    public static final int ERR_MSG_LIST_EMPTY = 2007;
    /**
     * Exception Raised because of no memory left for new messages.
     * In this case, unwanted messages should be deleted if a new message is to be sent.
     */
    public static final int ERR_NO_MEMORY = 2008;

	/**
	 * Message ID representing the type of exception
	 */
	private int msgID;

	/**
	 * Constructs an ApplicationException object with the given message id
	 *
	 * @param msgID
	 *            id of the exception
	 */
	public ApplicationException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs an ApplicationException object with the given message id and
	 * the String message
	 *
	 * @param msgID
	 *            id of the exception
	 * @param msg
	 *            string message
	 */
	public ApplicationException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Returns the message ID of the Exception
	 *
	 * @return message ID
	 */
	public long getMessageId() {
		return msgID;
	}

	/**
	 * Gets the error message of the id specified
	 *
	 * @param exceptionID
	 *            exception identifier
	 *
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;

		switch (exceptionID) {
		case GET_FAILED:
			message = "Exception Raised if Get Failed";
			break;
		case SEND_MESSAGE_FAILED:
			message = "Exception Raised due to Application message delivery is failed";
			break;
		case PERMISSION_DENIED:
			message = "Exception Raised due to denied permission";
			break;
		case ERROR:
			message = "Exception Raised due to unknown error";
			break;
		case APPLICATION_RUNNING:
			message = "Exception Raised due to application running";
			break;
		case ADVANCED_HTMLENGINE_DISABLED:
			message = "Exception Raised because Advanced HTML engine is not enabled";
			break;
		case ERR_LIST_FULL:
			message = "Exception Raised because the list is full";
			break;
		case ERR_MEMORY_ALLOCATION_FAILURE:
			message = "Exception Raised due to memory allocation failure";
			break;
		case ERR_MEMORY_OPERATION_FAILURE:
			message = "Exception Raised due to memory operation failure";
			break;
		case ERR_MSG_NOT_FOUND:
			message = "Exception Raised because message was not found";
			break;
		case ERR_INVALID_MSG_ID:
			message = "Exception Raised because message id was not found";
			break;
		case ERR_INVALID_ARGUMENTS:
			message = "Exception Raised because of invalid arguments";
			break;
		case ERR_MSG_LIST_INITIALIZATION_FAILURE:
			message = "Exception Raised because of message list initialization failure";
			break;
		case ERR_MSG_LIST_EMPTY:
			message = "Exception Raised because message list was empty";
			break;
		case ERR_NO_MEMORY:
			message = "Exception Raised because no memory left for new message";
			break;

		default:
			message = "This is not the Application Exception TYPE";
			break;
		}

		return message;
	}

}
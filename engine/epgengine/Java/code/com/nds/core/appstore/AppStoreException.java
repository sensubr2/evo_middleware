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
 *  Task/Module Name    :  com.nds.core.appstore
 *  File Name           :  AppStoreException.java
 *  Author              :  Mazahir Andaleeb
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.appstore;

import com.nds.buildconfig.BuildConfig;

/**
 * AppStoreException is thrown whenever we get an exception from the appstore.
 */
public class AppStoreException extends Exception {

	/**
	 * Indicates un known error
	 */
	public static final int UNKNOWN_ERROR = -1;
	/**
	 * Indicates download failure due to other downloads in prgress
	 */
	public static final int ERROR_DOWNLOAD_IN_PROGRESS = 0;
	/**
	 * Indicates failure in opening local data base
	 */
	public static final int ERROR_LOCAL_DATA_BASE = 1;
	/**
	 * Indicates failure in fetching diagnostics data
	 */
	public static final int ERROR_DIAGNOSTICS = 2;
	/**
	 * Indicates download failure due to maximum allocated size exceeded
	 */
	public static final int ERROR_MAX_SIZE_EXCEEDED = 3;

	private int msgID;

	/**
	 * Constructs a new exception with <code>null</code> as its detail
	 * message. The cause is not initialized, and may subsequently be
	 * initialized by a call to {@link #initCause}.
	 *
	 * @param msgID
	 *            message ID for the exception
	 */
	public AppStoreException(final int msgID) {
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
	public AppStoreException(final int msgID, final String msg) {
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

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case UNKNOWN_ERROR:
				message = "UNKNOWN_ERROR";
				break;
			case ERROR_DOWNLOAD_IN_PROGRESS:
				message = "ERROR_DOWNLOAD_IN_PROGRESS";
				break;
			case ERROR_LOCAL_DATA_BASE:
				message = "ERROR_LOCAL_DATA_BASE";
				break;
			case ERROR_DIAGNOSTICS:
				message = "ERROR_DIAGNOSTICS";
				break;
			case ERROR_MAX_SIZE_EXCEEDED:
				message = "ERROR_MAX_SIZE_EXCEEDED";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}

}

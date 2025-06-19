/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.rcm                                      *
 *  File Name           :  ConflictException.java                               *
 *  Author              :  SHIV KEDIA                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with various Conflict              *
 *                          exception codes                                     *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.rcm;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>ConflictException</code> class is used to throw exception if any error
 * occurs while any conflict operation performed using rcm package.
 * 
 */
public class ConflictException extends Exception {

	/**
	 * Error during execution.
	 */
	public static final int UNKNOWN_ERROR = 1;
	/**
	 * Invalid parameter
	 */
	public static final int INVALID_PARAMETER = 2;

	/**
	 * RCM module not initialized.
	 */
	public static final int MODULE_NOT_INITIALIZED = 3;

	/**
	 * All conflict resolver are full. No space for new request.
	 */
	public static final int RESOLVER_FULL = 4;
	/**
	 * All conflict module request are full. No space for new request.
	 */
	public static final int REQUEST_FULL = 5;

	/**
	 * Memory is no more available to complete an action on conflict handling.
	 */
	public static final int OUT_OF_MEMORY = 6;

	private int msgID;
	
	/*
	 * RCM module Internal. No need to expose
	 */

	// public static final int MODULE_ALREADY_INITIALIZED = 6;
	// public static final int TASK_CREATION_FAILED = 7;
	// public static final int SEMAPHORE_ERROR = 8;
	// public static final int RCM_MSG_QUEUE_ERROR = 9;
	// public static final int CONFLICT_CACHE_FULL = 10;
	// public static final int TARGET_NOT_RESPOND = 11;
	// public static final int NOT_SUPPORTED = 12;

	public ConflictException(final int exceptionID) {
		this.msgID = exceptionID;
	}

	public int getMessageId () {
		return this.msgID;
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
			case UNKNOWN_ERROR:
				message = "Unknown Error";
				break;
			case INVALID_PARAMETER:
				message = "Invalid Parameters";
				break;
			case MODULE_NOT_INITIALIZED:
				message = "Module not Initilized";
				break;
			case RESOLVER_FULL:
				message = "Resource unavailable for resolution";
				break;
			case REQUEST_FULL:
				message = "Max request limit";
				break;

			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}

}

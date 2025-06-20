/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NDS Core EPG Engine
 *  Task/Module Name    : Resource pool.
 *  File Name           : ResourcePoolException.java
 *  Author              : Ramaraj Bijur
 *  Originated          :
 *
 *  Description         : JAVA interface for the Application Base class.
 *******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   ajaym  $$Date:   Apr 27 2007 18:52:10  $
 ******************************************************************************/

package com.nds.epg.ResPool;

import com.nds.buildconfig.BuildConfig;

public class ResourcePoolException extends Exception {
	/**
	 * Identifier indicating the message-id of the exception.
	 */
	private long msgID;

	/**
	 * Load failed for resource parsed by engine for the given girgit Action
	 */
	public static final int LOAD_FAILED = 0;


	/**
	 * Resource pool not available in engine cache for the given girgit Action
	 */
	public static final int RESOURCEPOOL_NOT_AVAILABLE = 1;
	
	/**
	 * Constructs the ResourcePoolException object with message-id as an argument
	 *
	 * @param msgID
	 *		the message id for the constructor
	 */
	public ResourcePoolException(final long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructs the ResourPoolException object with message-id and message-string as an argument
	 *
	 * @param msgID
	 *		the message id for the constructor
	 * @param msg
	 *		String corresponding to the message-id
	 */
	public ResourcePoolException(final long msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return the value of the exception
	 */
	public long getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case LOAD_FAILED:
				message = "Load Failed";
				break;	

			case RESOURCEPOOL_NOT_AVAILABLE:
				message = "resource pool not available";
				break;

			default:
				message = "ResourcePool Error";

			}
		}	
		return message;
	}
}


/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  BmailException.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $Author:   dipankard  $Date:   Apr 30 2007 18:34:46  $
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown when a BMail related operation fails. For Example,
 * Unable to create the BMail List or Unable to get the body or header
 * information for the BMail.
 */
public class BmailException extends Exception {
	/**
	 * Unable to get the bmail
	 */
	public static final int UNABLE_TO_GET_THE_BMAIL = -1;

	/**
	 * Unable to get the title
	 */
	public static final int UNABLE_TO_GET_THE_TITLE = -2;

	/**
	 * Unable to get the body
	 */
	public static final int UNABLE_TO_GET_THE_BODY = -3;

	/**
	 * Unable to mark the bmail as read
	 */
	public static final int UNABLE_TO_MARK_AS_READ = -4;

	/**
	 * Unable to delete
	 */
	public static final int UNABLE_TO_DELETE = -5;

	/**
	 * Unable to create list
	 */
	public static final int UNABLE_TO_CREATE_LIST = -6;

	/**
	 * Unable to get the body
	 */
	public static final int UNABLE_TO_GET_THE_RAW_DATA = -7;

	/**
	 * Feature Not Supported
	 */
	public static final int FEATURE_NOT_SUPPORTED = 127;

	private int msgId;

	/**
	 * Default constructor for Bmail Exception
	 */
	public BmailException() {
		super();
	}

	/**
	 * Parameterized constructor for Bmail Exception
	 * 
	 * @param s
	 *            String holds the error message
	 */
	public BmailException(String s) {
		super(s);
	}

	/**
	 * Parameterized constructor for Bmail Exception
	 * 
	 * @param msgId
	 *            Holds the message id
	 */
	public BmailException(int msgId) {
		this.msgId = msgId;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID
	 */
	public int getMessageId() {
		return msgId;
	}

	/**
	 * Gets the error message of the id specified
	 * 
	 * @param msgId
	 *            Exception Message id.
	 * @return Error Message
	 */
	public String getErrorMessage(int msgId) {
		String msg = "";

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (msgId) {
			case UNABLE_TO_GET_THE_BMAIL:
				msg = "Unable to get the B-mail";
				break;
			case UNABLE_TO_GET_THE_TITLE:
				msg = "Unable to get the Title of B-mail";
				break;
			case UNABLE_TO_GET_THE_BODY:
				msg = "Unable to get the body of B-mail";
				break;
			case UNABLE_TO_MARK_AS_READ:
				msg = "Unable to mark this B-mail as read";
				break;
			case UNABLE_TO_DELETE:
				msg = "Unable to delete this B-mail";
				break;
			case UNABLE_TO_CREATE_LIST:
				msg = "Unable to create B-mail list";
				break;
			case UNABLE_TO_GET_THE_RAW_DATA:
				msg = "Unable to get B-mail raw text data";
				break;
			case FEATURE_NOT_SUPPORTED:
				msg = "Feature Not supported";
				break;
			default:
				msg = "This error id ( " + msgId
						+ " ) is not for Bmail Exception";
				break;
			}
		}

		return msg;
	}
}

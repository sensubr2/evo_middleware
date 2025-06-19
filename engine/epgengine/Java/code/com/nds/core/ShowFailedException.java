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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.CoreFile object implementation
*  File Name           :  ShowFailedException.java
*  Author              :  Simon King
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   kings  $$Date:   Apr 07 2003 11:59:00  $
*
******************************************************************************/

package com.nds.core;

/**
 * This exception is raised from the {@link CoreApp#showDocument(URL)} method whenever an
 * attempt to launch another application fails.
 */
public class ShowFailedException extends Exception
{

	/**
	 * Exception Raised if advanced browser is not enabled. Application cannot be launched.
	 */
	public static final byte ADVANCED_HTMLENGINE_DISABLED = 1;


	/**
	 * Message ID representing the type of exception
	 */
	private int msgID;

	/**
	 * Constructs an ShowFailedException object
	 *
	 */
	public ShowFailedException()
	{
	super();
	}

	/**
	 * Constructs an ShowFailedException object with a string message
	 *
	 * @param s
	 *            string message
	 */
	public ShowFailedException(final String s)
	{
	super(s);
	}

	/**
	 * Constructs an ShowFailedException object with the given message id
	 *
	 * @param msgID
	 *            id of the exception
	 */
	public ShowFailedException(final int msgID)
	{
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs an ShowFailedException object with the given message id and
	 * the String message
	 *
	 * @param msgID
	 *            id of the exception
	 * @param msg
	 *            string message
	 */
	public ShowFailedException(final int msgID, final String msg)
	{
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Returns the message ID of the Exception raised
	 *
	 * @return message ID which indicates the reason for failure
	 */
	public int getMessageId() {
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
		case ADVANCED_HTMLENGINE_DISABLED:
			message = "Advanced HTML engine is not enabled";
			break;

		default:
			message = "This is not the ShowFailedException TYPE";
			break;
		}

		return message;
	}


}


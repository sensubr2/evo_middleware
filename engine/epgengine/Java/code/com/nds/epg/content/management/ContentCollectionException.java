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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollectionException.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>ContentCollectionException</code> represents the Exceptions for the
 * Collection Objects
 */

public class ContentCollectionException extends Exception {

	/**
	 * Exception ID -Folder could not be created due to max number of folders
	 * exceeded
	 * 
	 */
	public static final int MAX_NUM_FOLDER_EXCEEDED = 1;

	/**
	 * Exception ID -Folder could not be created due to duplicate names
	 * 
	 */
	public static final int DUPLICATE_NAME = 2;
	/**
	 * Exception ID -Folder could not be created due to DB not ready yet
	 * 
	 */
	public static final int DB_NOT_READY = 3;

	private int exceptionID;

	/**
	 * Constructor which takes a exception id as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
	public ContentCollectionException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructor which takes a exception id and string as the input.
	 * 
	 * @param exception
	 *            exception Id of the Exception.
	 * @param msg
	 *            Message String
	 */
	public ContentCollectionException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Method is used to get the exception id.
	 * 
	 * @return the exception id.
	 */
	public int getExceptionID() {
		return this.exceptionID;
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

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case MAX_NUM_FOLDER_EXCEEDED:
				message = "Collection Creation Failed as maximum number of Folders exceeded";
				break;
			case DUPLICATE_NAME:
				message = "Collection creation Failed due to duplicate names";
				break;
			case DB_NOT_READY:
				message = "Collection creation Failed as DB not ready";
				break;
			default:
				message = "Error in creating the collection";
				break;
			}
		}
		return message;
	}
}

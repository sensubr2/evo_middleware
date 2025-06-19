/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  HistoryException.java                                *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.xtvsi;
import com.nds.buildconfig.BuildConfig;

/**
 * The Class HistoryException.
 */
public class HistoryException extends Exception {

	/** Exception ID - Get Operation Failed. */
	public static final int REQUEST_FAILED = 0;

	/**
	 * stores the Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public HistoryException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a HistoryException with the given ID and message
	 *
	 * @param exceptionID
	 *            In between 0 - 1
	 *
	 */
	public HistoryException(final int exceptionID) {
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
	 *
	 * @return Exception Id in between 0 - 1
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the error message of the id specified
	 *
	 * @param exceptionID
	 *			  exception identifier
	 *
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case REQUEST_FAILED:
				message = "History Request Failed";
				break;

			default:
				message = "Unrecognised exception";
				break;
			}
		}

		return message;
	}
}

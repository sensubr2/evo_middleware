
package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

public class Data2IRDException extends Exception {
	
	/**
	 * Exception ID - Invalid Action Type
	 */
	public static final int INVALID_ACTION_TYPE = 0;
	
	/**
	 * Exception Raised when not able to read the data .
	 */

	public static final int DATA_NOT_AVAILABLE = 1;
	
	/**
	 *  Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public Data2IRDException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a Data2IRDException with the given ID
	 * 
	 * @param exceptionID
	 *			exception id		
	 *
	 */
	public Data2IRDException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a Data2IRDException with the given ID and message
	 * 
	 * @param exceptionID
	 * 			exception id
	 * @param msg
	 */
	public Data2IRDException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
	 * 
	 * @return Exception Id
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message 
	 * 			Reason for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD){
			switch (exceptionID) {
			case INVALID_ACTION_TYPE:
				message = "Invalid Action Type";
				break;			
			case DATA_NOT_AVAILABLE:
				message = "Data Not Available";
				break;
			default:
				message = "Unrecognised exception";
			}
		}
		return message;
	}
}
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
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DownloadError.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * The <code>DownloadError</code> class defines the possible software download
 * errors. It also provides methods to get additional information such as the
 * error type, error level and error numbers related to download errors .
 */

public class DownloadError {

	/**
	 * Error Level of the download error encountered. This value states that the
	 * error level is unrecovarable.
	 */
	public static final int ERROR_LEVEL_UNRECOVERABLE = 0;

	/**
	 * Error Level of the download error encountered. This value states that the
	 * error level is recovarable.
	 */
	public static final int ERROR_LEVEL_RECOVERABLE = 1;

	/**
	 * Error Level of the download error encountered. This value states that
	 * there is no error level defined.
	 */
	public static final int ERROR_LEVEL_NONE = 2;

	/**
	 * Represents no download error encountered
	 */
	public static final int NO_ERROR = 0;

	/**
	 * General Error Number, represents code verification for the
	 * downloaded image failed
	 */
	public static final int ERROR_NUMBER_CODE_VERIFICATION_FAILURE = 1;

	/**
	 * General Error Number, represents flash programming has failed
	 */
	public static final int ERROR_NUMBER_PROGRAM_FLASH_FAILURE = 2;

	/**
	 * General Error Number, represents unexpected OS message
	 */
	public static final int ERROR_NUMBER_UNEXPECTED_OS_MESSAGE = 3;

	/**
	 * General Error Number, represents unexpected return
	 */
	public static final int ERROR_NUMBER_UNEXPECTED_RETURN = 4;

	/**
	 * General Error Number, represents unexpected event
	 */
	public static final int ERROR_NUMBER_UNEXPECTED_EVENT = 5;

	/**
	 * General Error Number, represents timer is not available
	 */
	public static final int ERROR_NUMBER_TIMER_NOT_AVAILABLE = 6;

	/**
	 * General Error Number, represents time out occured
	 */
	public static final int ERROR_NUMBER_TIMED_OUT = 7;

	/**
	 * General Error Number, represents no switch version
	 */
	public static final int ERROR_NUMBER_SWITCH_NO_VERSION = 8;

	/**
	 * General Error Number, represents the image to be downloaded is
	 *  already in flash
	 */
	public static final int ERROR_NUMBER_ALREADY_IN_FLASH = 9;

	/**
	 * General Error Number, represents no inactive code
	 */
	public static final int ERROR_NUMBER_NO_INACTIVE_CODE = 10;

	/**
	 * Section Error Number, represents locking section failed
	 */
	public static final int ERROR_NUMBER_CANNOT_LOCK_SECTION = 11;

	/**
	 * Section Error Number, represents description not found
	 */
	public static final int ERROR_NUMBER_DESC_NOT_FOUND = 12;

	/**
	 * Section Error Number, represents invalid header
	 */
	public static final int ERROR_NUMBER_INVALID_HEADER = 13;

	/**
	 * Section Error Number, represents section not available
	 */
	public static final int ERROR_NUMBER_SECTION_UNAVAILABLE = 14;

	/**
	 * Section Error Number, represents code stream not found
	 */
	public static final int ERROR_NUMBER_CODE_STREAM_NOT_FOUND = 15;

	/**
	 * Section Error Number, represents error number not in service
	 */
	public static final int ERROR_NUMBER_NOT_IN_SERVICE = 16;

	/**
	 * CDS Error Number, represents invalid CDS
	 */
	public static final int ERROR_NUMBER_INVALID_CDS = 17;

	/**
	 * CDS Error Number, represents incorrect Download info recieved
	 */
	public static final int ERROR_NUMBER_INCORRECT_DLD_RECEIVED = 18;

	/**
	 * CDS Error Number, represents invalid software size
	 */
	public static final int ERROR_NUMBER_SOFTWARE_SIZE_INVALID = 19;

	/**
	 * CDS Error Number, represents software description is not consistent
	 */
	public static final int ERROR_NUMBER_SW_DESC_INCONSISTENT = 20;

	/**
	 * CDS Error Number, represents CDB section not found
	 */
	public static final int ERROR_NUMBER_CDB_SECTION_NOT_FOUND = 21;

	/**
	 * CDS Error Number, represents invalid signature
	 */
	public static final int ERROR_NUMBER_INVALID_SIGNATURE = 22;

	/**
	 * Represents no Error
	 */
	public static final int ERROR_NUMBER_NONE = 23;

	/**
	 * Error Type, represents general error occured
	 */
	public static final int ERROR_TYPE_GENERAL = 0; /*
													 * values defined in
													 * apidldd.h
													 */

	/**
	 * Error Type, represents error in section
	 */
	public static final int ERROR_TYPE_SECTION = 1;

	/**
	 * Error Type, represents PMT error
	 */
	public static final int ERROR_TYPE_PMT = 2;

	/**
	 * Error Type, represents CDS error occured
	 */
	public static final int ERROR_TYPE_CDS = 3;

	/**
	 * Error type undefined
	 */
	public static final int ERROR_TYPE_NONE = 4;

	/**
	 * Text desribing the download error encountered
	 */
	private byte[] errorText;

	/**
	 * Level of the download error encountered
	 */
	private int errorLevel;

	/**
	 * Number that describes the reason of the download error encountered
	 */
	private int errorNumber;

	/**
	 * Type of download error
	 */
	private int errorType;

	/**
	 * Number of download errors encountered
	 */
	private int errorCount;

	/**
	 * Get the error Level
	 * 
	 * @return int representing error level
	 */
	public int getErrorLevel() {
		return errorLevel;
	}

	/**
	 * Get the error number
	 * 
	 * @return int representing error number
	 */
	public int getErrorNumber() {
		return errorNumber;
	}

	/**
	 * Get the error type
	 * 
	 * @return int representing error type
	 */
	public int getErrorType() {
		return errorType;
	}

	/**
	 * Get the error count
	 * 
	 * @return int giving error count
	 */
	public int getErrorCount() {
		return errorCount;
	}

	/**
	 * Get the error text
	 * 
	 * @return byte array representing error message
	 */
	public byte[] getErrorText() {
		return errorText;
	}

}
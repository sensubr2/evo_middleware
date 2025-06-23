/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.epg.ffs										*
 *  File Name           :  FFSException.java               						*
 *  Author              :  Latish G		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Possible Exceptions during FFS file operations 		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   LatishG  $$Date:   Jul 19 2007 18:06:20  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.ffs;

import com.nds.buildconfig.BuildConfig;

/**
 * The FFSException is thrown when a read, write or File operation on the FFS
 * file has control settings has failed.
 */
public class FFSException extends Exception {

	/**
	 * File Not Found
	 */
	public static final int FILE_NOT_FOUND = -31;

	/**
	 * No Flash Memory
	 */
	public static final int FLASH_NO_SPACE = -32;

	/**
	 * Attempt to write beyond end of file
	 */
	public static final int END_OF_FILE = -33;

	/**
	 * Corrupt file
	 */
	public static final int FILE_CORRUPT = -34;

	/**
	 * Too many files opened
	 */
	public static final int MANY_FILES_OPENED = -35;

	/**
	 * File already open
	 */
	public static final int FILE_ALREADY_OPEN = -36;

	/**
	 * Directory already exit
	 */
	public static final int DIR_ALREADY_EXISTS = -40;

	/**
	 * Directory path name is not found or Invalid path
	 */
	public static final int DIR_PATH_INVALID = -41;

	/**
	 * Invalid Open Mode
	 */
	public static final int INVALID_FILE_MODE = -101;

	/**
	 * Invalid File Offset
	 */
	public static final int INVALID_FILE_OFFSET = -102;

	/*
	 * Exception ID
	 */
	private int iExceptionId;

	/**
	 * Constructs a FFSException with the given ID and message
	 * 
	 * @param iExceptionId -
	 *            int
	 * @param strMsg -
	 *            String
	 */
	public FFSException(final int iExceptionId, final String strMsg) {
		super(strMsg);
		this.iExceptionId = iExceptionId;
	}

	/**
	 * Constructs a FFSException based on the given ID
	 * 
	 * @param iExceptionId
	 */
	public FFSException(final int iExceptionId) {
		super(FFSException.getMsg(iExceptionId));
		this.iExceptionId = iExceptionId;
	}

	/**
	 * Gets the Exception Id
	 * 
	 * @return Id - int
	 */
	public int getExceptionId() {
		return this.iExceptionId;
	}

	/**
	 * Gets the message of the FFSException with the given ID
	 * 
	 * @param msgId
	 * @return
	 */
	public static String getMsg(final int msgId) {

		String strMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (msgId) {

			case FILE_NOT_FOUND:
				strMsg = "File Not Found";
				break;

			case FLASH_NO_SPACE:
				strMsg = "No Flash Memory";
				break;

			case END_OF_FILE:
				strMsg = "Attempt to write beyond end of file";
				break;

			case FILE_CORRUPT:
				strMsg = "Corrupt file";
				break;

			case INVALID_FILE_MODE:
				strMsg = "Invalid File Access Mode";
				break;

			case INVALID_FILE_OFFSET:
				strMsg = "Invalid File Offset";
				break;

			case MANY_FILES_OPENED:
				strMsg = "Many Files Opened";
				break;

			case FILE_ALREADY_OPEN:
				strMsg = "File already Opened";
				break;

			case DIR_ALREADY_EXISTS:
				strMsg = "Directory already exists";
				break;

			case DIR_PATH_INVALID:
				strMsg = "Directory path invalid";
				break;

			default:
				strMsg = "FFS Exception - Unrecogonized";
			}
		}
		
		return strMsg;
	}
}

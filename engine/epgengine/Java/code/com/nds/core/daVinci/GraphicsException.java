/* ****************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	
 *                                                                             	
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	
 ******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	
 * without whose prior written permission its contents must not be published,  	
 * adapted or reproduced in any form or disclosed or issued to any third party.	
 ******************************************************************************
 *                                                                             	
 *  Project Name           :  EPGEngine                                            	
 *  Task/Module Name       :  com.nds.core.daVinci									
 *  File Name              :  GraphicsException.java         					
 *  Author                 :                                        	
 *  Originated             :									                  	
 *                                                                             	
 *  Description            : GraphicsException class for exception  handling.
 *                           GraphicsException is raised if no font is set on a
 *                           canvas or a feature is not supported on a platfrom 
 *                           or there is a system error like bad driver is passed
 *                           or cmm lock failed etc.                                                  	
 *                                                                             	
 ********************************************************************************/

package com.nds.core.daVinci;

public class GraphicsException extends RuntimeException {

	public int msgId;

	/*
	 * exception raised due to ERR_DAVINCI_CMM_LOCK_FAILED--if the block
	 * corresponding to the tag is discarded ERR_DAVINCI_BADDRIVER
	 * /ERR_DAVINCI_GLYPH_NOT_FOUND
	 */
	public static final int SYSTEM_ERROR = 1;

	/*
	 * No font set to canvas
	 */
	public static final byte NO_FONT_SET = 2;

	/*
	 * exception thrown, when a feature is not supported/disabled
	 */
	public static final int FEATURE_NOT_SUPPORTED = 3;

	/*
	 * Constructor which takes messageid as input.
	 * 
	 * @param msgId
	 */
	public GraphicsException(final int msgId) {
		this.msgId = msgId;
	}

	/*
	 * Default Constructor
	 */
	public GraphicsException() {
		/* Default Constructor */
	}

	/*
	 * Constructor which takes a message id and strings as inputs.
	 * 
	 * @param msgId
	 * 
	 * @param msg
	 */
	public GraphicsException(final int msgId, final String msg) {
		super(msg);
		this.msgId = msgId;
	}

	/*
	 * @return messageid of exception
	 */
	public int getMessageId() {
		return msgId;
	}

	/*
	 * @return message associated with exception
	 */
	public String getMessage() {
		return (getMessage(msgId));
	}

	/**
	 * Gets the reason with message in String
	 * 
	 * @param exceptionID
	 * 
	 * @see com.nds.core.daVinci.GraphicsException#SYSTEM_ERROR
	 * 
	 * @return String message
	 **/
	public static String getMessage(final int exceptionID) {
		String message = null;

		switch (exceptionID) {

		case SYSTEM_ERROR:
			message = "SYSTEM_ERROR";
			break;

		case NO_FONT_SET:
			message = "NO_FONT_SET";
			break;

		case FEATURE_NOT_SUPPORTED:
			message = "FEATURE_NOT_SUPPORTED";
			break;
		default:
			break;

		}
		return message;
	}
}

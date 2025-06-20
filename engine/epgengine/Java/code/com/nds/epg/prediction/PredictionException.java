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
 *  Task/Module Name    :  com.nds.epg.prediction
 *  File Name           :  PredictionException.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author: Vijay Prakash      $$Date:   Oct 05 2015 22:45:02  $
 *
 ******************************************************************************/
package com.nds.epg.prediction;

/**
 * This PredictionException is thrown when EPG attempts to predict a content
 * for processing in background and the request can't be processed due to various reasons
 * that would be mentioed by the exception value.
 */
public class PredictionException extends Exception {

	/* Exception id for  */
	public static final int RESOURCES_NOT_AVAILABLE = 1001;

	/* Exception id for  */
	public static final int PREDICTION_TYPE_NOT_SUPPORTED = 1002;

	/** The exceptionID. */
	private int exceptionID;

	/**
	 * Instantiates a new session exception.
	 *
	 * @param exceptionID the exception id
	 */
	public PredictionException(int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Method returns the error code.
	 *
	 * @return - Error code.
	 */
	public int getExceptionId() {
		return exceptionID;
	}

	/**
	 * Gets the reason for the message in String.
	 *
	 * @param exceptionID exception identifier
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;
		switch (exceptionID) {
		case RESOURCES_NOT_AVAILABLE:
			message = "PredictionException: Resources not available for background processing ";
			break;

		case PREDICTION_TYPE_NOT_SUPPORTED:
			message = "PredictionException: Requested prediction not supported.";
			break;
		default:
			message = "PredictionException: Unrecognised exception";
		}
		return message;
	}
}


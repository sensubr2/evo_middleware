/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.moca
 *  File Name           :  MoCAException.java
 *  Author              :  LakshmiShama
 *  Originated          :
 *
 *************************************************************************************/

package com.nds.epg.moca;

import com.nds.buildconfig.BuildConfig;

/**
 * <br>
 * MoCA Exception will raised under following condition. <br>
 * 1.Whenever requested MoCASettings information is not available. <br>
 * 2.Whenever requested MoCASettings get/set operation fails <br>
 *
 */
public class MoCAException extends Exception {

	/**
	 * MoCA Exception raised when get operation fails.
	 */
	public static final int MOCA_GET_OPERATION_FAILED = 1;

	/**
	 * MoCA Exception raised when set operation fails.
	 */
	public static final int MOCA_SET_OPERATION_FAILED = 2;

	/**
	 * MoCA Exception raised when set operation
	 * is called with insufficient parameter.
	 *
	 * When encryption is set to enabled,
	 * valid password must be set.
	 */
	public static final int MOCA_SET_INSUFFICIENT_PARAM = 3;

	/**
	 * MoCA Exception raised when disabling MoCA network fails.
	 */
	public static final int MOCA_DEACTIVATION_FAILED = 4;

	/**
	 * MoCA Exception raised when activation of MoCA netowrk fails.
	 */
	public static final int MOCA_ACTIVATION_FAILED = 5;

	/**
	 * MoCA Exception raised when reset of MoCA netowrk fails.
	 */
	public static final int RESET_FAILED = 6;


	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a MoCA Exception object
	 */
	public MoCAException() {
		super();
	}

	public MoCAException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	public MoCAException(final int exceptionId) {
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier
	 */
	public int getExceptionId() {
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

		String ErrMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case MOCA_GET_OPERATION_FAILED:
				ErrMsg = "MOCA_GET_OPERATION_FAILED";
				break;

			case MOCA_SET_OPERATION_FAILED:
				ErrMsg = "MOCA_SET_OPERATION_FAILED";
				break;

			case MOCA_SET_INSUFFICIENT_PARAM:
				ErrMsg = "MOCA_SET_INSUFFICIENT_PARAM";
				break;

			case MOCA_DEACTIVATION_FAILED:
				ErrMsg = "MOCA_DEACTIVATION_FAILED";
				break;

			case MOCA_ACTIVATION_FAILED:
				ErrMsg = "MOCA_ACTIVATION_FAILED";

			case RESET_FAILED:
				ErrMsg = "MOCA_RESET_FAILED";

			default:
				ErrMsg = "Incorrect Exception ID";
				break;
			}
		}

		return ErrMsg;
	}
}

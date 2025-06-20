/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DTV
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  UnableToSetParameterException.java
 *  Author              :  Raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.appbase;

/**
 * The UnableToSetParameterException is thrown when a write operation on the
 * control settings has failed.
 */
public class UnableToSetParameterException extends Exception {

	private int exceptionID;

	/**
	 * Default constructor with exception id  as 0
	 */
	public UnableToSetParameterException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a UnableToSetParameterException with the given ID and message
	 * 
	 * @param exceptionID id for the exception
	 * @param msg  The string message for the exception
	 */
	public UnableToSetParameterException(int exceptionID, String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
	 * 
	 * @return exception id for the exception occurred
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}
}

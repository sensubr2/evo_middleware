//[FEATURE_IP_SUPPORT_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name			:  NDS Core EPG Engine
 *  Task/Module Name		:  com.nds.core.ip.ErrorInfoImpl
 *  File Name 				:  ErrorInfoImpl.java
 *  Auth					:  SHIV KEDIA
 *  Originated				:
 *
 ******************************************************************************/

package com.nds.core.ip;

/**
 * The implemenation of <code>ErrorInfo</code> interface provides methods to
 * get all the ip diagnostics Error information [ ErrorCodes/Error Time] .
 */
/* Internally it is making core call APIGetDiagErrorInfo()*/
 final class ErrorInfoImpl implements ErrorInfo {

	/**
	 * Diagnostics Error code
	 */
	private int errorCode;

	/**
	 * Error Time (ANSI time)
	 */
	private int errorTime;

	/* Constants used locally to map the Error code from JNI return */

	private static final int JNI_ERROR = -1;

	/* Default constructor */
	protected ErrorInfoImpl() {
		/* Default constructor */
	}

	/**
	 * Constructs an <code>ErrorInfoImpl</code> below constructor can be used
	 * to set the error info from appplication
	 */
	public ErrorInfoImpl(int errorCode, int errorTime) throws IPException {

		this.errorCode = errorCode;
		this.errorTime = errorTime;

		if (JNI_ERROR == natSetDiagnosticsErrorInfo(this)) {
			throw new IPException(IPException.SET_DIAGNOSTICS_ERROR_INFO_FAILED);
		}
	}

	/**
	 * Interface getErrorCode()can be used to get the diagnostic error code info
	 * from Lower layer.
	 * 
	 * @returns the error code for requested diagnostics error group type
	 */
	public int getErrorCode() {
		return this.errorCode;
	}

	/**
	 * Interface getErrorTime()can be used to get the diagnostic error code time
	 * info from Lower layer.
	 * 
	 * @returns the time in seconds from 1970. ANSI time
	 */

	public int getErrorTime() {
		return this.errorTime;
	}

	/**
	 * Native method that Sets the <code>ErrorInfo</code> [error code and
	 * error time] with core
	 * 
	 * @param ErrorInfo
	 *            object of <code>ErrorInfoImpl class</code>
	 * @return status code of the execution of the native method
	 */
	private static native int natSetDiagnosticsErrorInfo(ErrorInfoImpl thisObject);
}
//[FEATURE_IP_SUPPORT_END]//


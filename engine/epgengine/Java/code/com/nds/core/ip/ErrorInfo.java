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
 *  Project Name		:  NDS Core EPG Engine
 *  Task/Module Name	:  com.nds.core.ip
 *  File Name			:  ErrorInfo.java
 *  Author				:  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.core.ip;

/**
 * The <code>ErrorInfo</code> interface provides methods to get the IP
 * diagnostics error code {@link com.nds.core.ip.IPDiagErrorCode} and error
 * time. Application will get the list of error info objects based on the requested diagnostics error group type.
 * {@link com.nds.core.ip.IPDiagErrorGroupType}.
 */
public interface ErrorInfo {

	/**
	 * Interface can be used to get the diagnostic error code information from
	 * system.
	 * 
	 * @returns the error code for requested diagnostics error group type.
	 *          {@link com.nds.core.ip.IPDiagErrorCode}
	 */

	public int getErrorCode();

	/**
	 * Interface can be used to get the error time from system.
	 * 
	 * @returns the time in seconds from 1970. ANSI time.
	 */

	public int getErrorTime();
}

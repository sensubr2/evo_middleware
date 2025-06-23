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
 *  Task/Module Name    :  com.nds.epg
 *  File Name           :  DiagnosticsException.java
 *  Author              :  Muhammad Burhanuddin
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
 * This <code>DiagnosticsException</code> is thrown by the
 * <code>DiagnosticsManager</code> when the objects holding the Diagnostics
 * information is not populated succesfully.
 * 
 */

public class DiagnosticsException extends Exception {

    	/**
     	* Diagnostics Exception ID - Operation Failed
     	*/
     	public static final int OPERATION_FAILED = 0;

	private int msgId;

	/**
	 * Constructs the <code>DiagnosticsException</code> object with the
	 * given <code>msgId</code>
	 * @param msgId Is the message id corresponding to the exception
	 */
	public DiagnosticsException(int msgId) {
		this.msgId = msgId;
	}

	/**
	 * Constructs the <code>DiagnosticsException</code> with the given details
	 * in <code>msg</code>
	 * 
	 * @param msgId corresponding to the diagnostic exception
	 * @param msg is the string corresponding to the diagnostic exception
	 */
	public DiagnosticsException(int msgId, String msg) {
		super(msg);
		this.msgId = msgId;
	}

	/**
	 * Gets the message ID of the exception.
	 * 
	 * @return message ID of Diagnostics Exception occured
	 */
	public int getMessageId() {
		return msgId;
	}

}
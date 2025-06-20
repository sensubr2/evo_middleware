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
 *  Project Name        :  iTV Engine
 *  Task/Module Name    :  java.net.UnKnownHostException.java class
 *  File Name           :  UnKnownHostException.java
 *  Author              :  Amit Sharma
 *  Originated          :  3rd Oct 2006
 *  Description         :  This file contains various Socket related Exceptions.
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 * $Revision:   1.0  $$Author:   nishanthcv  $$Date:   Oct 26 2006 19:30:08  $
 *
 ******************************************************************************/

package java.net;

import java.io.IOException;

/**
 * Thrown to indicate that the host could not be resolved.
 */
public class UnknownHostException extends IOException {
	/**
	 * Constructs a <code>UnknownHostException</code> with the specified
	 * message.
	 * 
	 * @param msg
	 *            the message.
	 */
	public UnknownHostException(String msg) {
		super(msg);
	}

	/**
	 * Constructs a <code>UnknownHostException</code> with <code>null</code>
	 * as the message.
	 */
	public UnknownHostException() {
	}
}

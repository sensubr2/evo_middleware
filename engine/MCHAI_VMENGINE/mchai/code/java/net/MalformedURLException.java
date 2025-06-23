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
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  java.net.MalformedURLException object implementation
 *  File Name           :  MalformedURLException.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:38  $
 *
 ******************************************************************************/

package java.net;

import java.io.IOException;

/**
 * Thrown to indicate that a malformed URL has occurred. Either no legal
 * protocol could be found in a specification string or the string could not be
 * parsed.
 */
public class MalformedURLException extends IOException {

	/**
	 * Constructs a MalformedURLException with no detail message.
	 */
	public MalformedURLException() {
	}

	/**
	 * Constructs a MalformedURLException with a detail message.
	 * 
	 * @param detail
	 *            the detail message.
	 */
	public MalformedURLException(String detail) {
	}

}

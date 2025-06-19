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
*  Task/Module Name    :  java.lang.IllegalStateException object implementation
*  File Name           :  IllegalStateException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Jul 17 2002 12:15:16  $
*
******************************************************************************/

package java.lang;

/**
 * Thrown to indicate that the requested operation is legal at this time/state.
 */

public class IllegalStateException extends RuntimeException {
	/**
	 * Constructs a <code>IllegalStateException</code> with no detail message.
	 */
	public IllegalStateException() {
	}

	/**
	 * Constructs a <code>IllegalStateException</code> with the specified
	 * detail message.
	 * 
	 * @param msg
	 *            the detail message.
	 */
	public IllegalStateException(String msg) {
	}

}

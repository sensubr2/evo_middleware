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
*  Task/Module Name    :  java.lang.UnsupportedOperationException object implementation
*  File Name           :  UnsupportedOperationException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   WILSONJ  $$Date:   Apr 05 2002 09:59:04  $
*
******************************************************************************/

package java.lang;

/**
 * Thrown to indicate that the requested operation is not supported.
 */

public class UnsupportedOperationException extends RuntimeException {
	/**
	 * Constructs a <code>UnsupportedOperationException</code> with no detail
	 * message.
	 */
	public UnsupportedOperationException() {
	}

	/**
	 * Constructs a <code>UnsupportedOperationException</code> with the
	 * specified detail message.
	 * 
	 * @param msg
	 *            the detail message.
	 */
	public UnsupportedOperationException(String msg) {
	}

}

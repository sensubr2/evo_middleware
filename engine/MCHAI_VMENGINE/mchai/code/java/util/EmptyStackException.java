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
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  EmptyStackException
 *  File Name           :  EmptyStackException.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   CoulS  $$Date:   Nov 28 2002 16:45:18  $
 *
 ******************************************************************************/

package java.util;

/**
 * Exception raised when accessing a Stack object which has no elements.
 */
public class EmptyStackException extends RuntimeException {
	/**
	 * Constructs a new <code>EmptyStackException</code> with null as its
	 * error message string.
	 */
	public EmptyStackException() {
		super();
	}
}

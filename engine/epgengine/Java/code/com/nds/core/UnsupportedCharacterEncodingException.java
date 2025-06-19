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
 *  Task/Module Name    :  com.nds.core.UnsupportedCharacterEncodingException object implementation
 *  File Name           :  UnsupportedCharacterEncodingException.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   May 31 2002 10:44:08  $
 *
 ******************************************************************************/

package com.nds.core;

/**
 * Raised when an attempt is made to perform BiDi analysis on a non BiDi string.
 */

public class UnsupportedCharacterEncodingException extends Exception {

	public UnsupportedCharacterEncodingException() {
		/* Default Constructor */
	}

	public UnsupportedCharacterEncodingException(String msg) {
		/* */
	}

}

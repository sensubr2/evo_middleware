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
 *  Task/Module Name    :  IllegalDownloadableFontException object implementation
 *  File Name           :  IllegalDownloadableFontException.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   CoulS  $$Date:   Jul 22 2002 15:07:52  $
 *
 ******************************************************************************/

package com.nds.core.FontManager;

/**
 * This exception may be raised when attempting to register a new font using
 * invalid data, or an unsupported font file format.
 */
public class IllegalDownloadableFontException extends RuntimeException {

	/**
	 * Constructs an IllegalDownloadableFontException object
	 * 
	 */
	public IllegalDownloadableFontException() {
		/* Default Constructor */
	}

	/**
	 * Constructs an IllegalDownloadableFontException object
	 * 
	 * @param message
	 *            message describing the exception.
	 */
	public IllegalDownloadableFontException(String msg) {
		/* */
	}

}

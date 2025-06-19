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
 *  Task/Module Name    :  FontDescriptionUnavailableException object implementation
 *  File Name           :  FontDescriptionUnavailableException.java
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
 * This exception is raised during Font queries, when the query object is
 * invalid, or no data is ready.
 */

public class FontDescriptionUnavailableException extends RuntimeException {

	/**
	 * Constructs an FontDescriptionUnavailableException object
	 * 
	 */
	public FontDescriptionUnavailableException() {
		/* Default Constructor */
	}

	/**
	 * Constructs an FontDescriptionUnavailableException object
	 * 
	 * @param message
	 *            message describing the exception.
	 */
	public FontDescriptionUnavailableException(String msg) {
		/* */
	}

}

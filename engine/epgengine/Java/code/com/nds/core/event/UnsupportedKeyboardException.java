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
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  UnsupportedKeyboardException.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *  Description         :  
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   WilsonJ  $$Date:   Sep 11 2002 17:49:38  $
 *
 ******************************************************************************/

package com.nds.core.event;

/**
 * This exception will be raised when attempting to select a keyboard that is
 * unavailable.
 */
public class UnsupportedKeyboardException extends RuntimeException {

	public UnsupportedKeyboardException() {
		/* Default Constructor */
	}

	public UnsupportedKeyboardException(String msg) {
		/* */
	}

}

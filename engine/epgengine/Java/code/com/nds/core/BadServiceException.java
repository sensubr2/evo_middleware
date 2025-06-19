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
 *  Task/Module Name    :  com.nds.core.BadServiceException object implementation
 *  File Name           :  BadServiceException.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:10  $
 *
 ******************************************************************************/

package com.nds.core;

/**
 * <p>
 * This exception is raised when an attempt to tune to a new service fails
 * because of a badly formatted URL, or the service reference not being valid.
 * </p>
 */

public class BadServiceException extends Exception {

	public BadServiceException() {
		/* Default Constructor */
	}

	public BadServiceException(String msg) {
		/* */
	}

}

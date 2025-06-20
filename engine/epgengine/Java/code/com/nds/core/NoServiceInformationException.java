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
 *  Task/Module Name    :  com.nds.core.NoServiceInformationException object implementation
 *  File Name           :  NoServiceInformationException.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   WILSONJ  $$Date:   May 23 2002 17:51:02  $
 *
 ******************************************************************************/

package com.nds.core;

/**
 * <p>
 * This exception is raised when a service enquiry is made on a service whose
 * service information is unavailable.
 */

public class NoServiceInformationException extends Exception {

	public NoServiceInformationException() {
		/* Default Constructor */
	}

	public NoServiceInformationException(String msg) {
		/* */
	}

}

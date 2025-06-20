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
 *  Task/Module Name    :  java.io.SyncFailedException object implementation
 *  File Name           :  SyncFailedException.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   WILSONJ  $$Date:   Apr 05 2002 09:58:56  $
 *
 ******************************************************************************/

package java.io;

import java.lang.String;

/**
 * 
 * Signals that a sync operation has failed.
 * 
 */

public class SyncFailedException extends IOException {
	/**
	 * Constructs an <code>SyncFailedException</code> with the specified
	 * message as its error detail message.
	 * 
	 * @param s
	 *            The detail message. This is ignored.
	 */
	public SyncFailedException(String s) {
	}
}

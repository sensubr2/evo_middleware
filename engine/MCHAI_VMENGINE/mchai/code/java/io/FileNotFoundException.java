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
 *  Task/Module Name    :  java.io.FileNotFoundException object implementation
 *  File Name           :  FileNotFoundException.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   WILSONJ  $$Date:   Apr 05 2002 09:58:54  $
 *
 ******************************************************************************/

package java.io;

import java.lang.String;

/**
 * 
 * Signals that an attempt to open the file denoted by a specified pathname has
 * failed.
 * 
 */
public class FileNotFoundException extends IOException {
	/**
	 * Constructs a <code>FileNotFoundException</code> with null as its error
	 * detail message.
	 */
	public FileNotFoundException() {
	}

	/**
	 * Constructs a <code>FileNotFoundException</code> with the specified
	 * message as its error detail message.
	 * 
	 * @param s
	 *            The detail message. This is ignored.
	 */
	public FileNotFoundException(String s) {
	}
}

/*
 (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

 The contents of this software are proprietary and confidential to
 the Hewlett-Packard Company. Use of this information is to be in
 accordance with the terms of the license agreement you entered
 into with Hewlett-Packard. Individuals having access to this
 software are responsible for maintaining the confidentiality of
 the content and for keeping the software secure when not in use.
 Transfer to any party is strictly forbidden other than as expressly
 permitted in writing by Hewlett-Packard Company.  Unauthorized
 transfer to or possession by any unauthorized party may be a
 criminal offense.

 HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
 INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
 SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
 OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

 HEWLETT-PACKARD COMPANY
 3000 Hanover St.
 Palo Alto, CA  94304
 */

package java.lang;

/**
 * 
 * Thrown to indicate that an array has been accessed with an illegal index.
 * 
 */
public class ArrayIndexOutOfBoundsException extends IndexOutOfBoundsException {
	/**
	 * Constructs a <code>ArrayIndexOutOfBoundsException</code> with no detail
	 * message.
	 */
	public ArrayIndexOutOfBoundsException() {
	}

	/**
	 * Constructs a <code>ArrayIndexOutOfBoundsException</code> with the
	 * specified illegal index.
	 * 
	 * @param index
	 *            the illegal index.
	 */
	public ArrayIndexOutOfBoundsException(int index) {
		super("Array index out of range: " + index);
	}

	/**
	 * Constructs a <code>ArrayIndexOutOfBoundsException</code> with the
	 * specified detail message.
	 * 
	 * @param message
	 *            the detail message.
	 */
	public ArrayIndexOutOfBoundsException(String message) {
		super(message);
	}
}



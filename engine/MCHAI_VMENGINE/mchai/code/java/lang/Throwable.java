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

/*
 * Note: printStackTrace cannot be implemented since current FreezeDry format
 * does not keep names
 */

/**
 * 
 * The Throwable class is the superclass of all errors and exceptions in the
 * Java language.
 * 
 */

public class Throwable {
	private String message;

	private short trace[];

	/**
	 * Constructs a new throwable with <code>null</code> as its message.
	 * 
	 */
	public Throwable() {
		message = null;
	}

	/**
	 * Constructs a new throwable with the specified detail message.
	 * 
	 * @param <CODE>message</CODE> the detail message. The detail message is
	 *            saved for later retrieval by the <A
	 *            HREF="../../java/lang/Throwable.html#getMessage()"><CODE>getMessage()</CODE></A>
	 *            method.
	 * 
	 */
	public Throwable(String message) {
		this.message = message;
	}

	/**
	 * Returns the detail message string of this throwable.
	 * 
	 * @return the detail message string of this Throwable instance (which may
	 *         be null).
	 */
	public String getMessage() {
		return message;
	}

	/**
	 * Prints this throwable and its backtrace to the standard error stream.
	 * This method prints a stack trace for this Throwable object on the error
	 * output stream that is the value of the field System.err.
	 */

	public native void printStackTrace();

	/**
	 * Returns a short description of this throwable. If this
	 * <code>Throwable</code> object was created with a non-null detail
	 * message string, then the result is the concatenation of three strings:
	 * <ul>
	 * <li>The name of the actual class of this object
	 * <li>": " (a colon and a space)
	 * <li> The result of the <code>getMessage()</code> method for this object
	 *  ,<BR>
	 * if this Throwable object was created with a null detail message string,
	 * then the name of the actual class of this object is returned. </BR>
	 *
	 * @return the description of the Throwable object
	 */
	public String toString() {
		if (message != null) {

			return getClass().getName() + ": " + message;

		} else {

			return getClass().getName();

		}
	}

}

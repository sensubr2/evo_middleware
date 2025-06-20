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

import java.io.*;

/**
 * 
 * The System class contains several useful class fields and methods.
 * 
 */

public final class System {

	/*
	 * Platform-specific simple output class
	 */
	private static class PDOutStream extends OutputStream {
		private static native void pdwrite(int b, boolean stream);

		private static native void pdwrite(byte[] b, int off, int len,
				boolean stream);

		private static native void pdflush(boolean stream);

		private boolean stream; /* true only for std err */

		public PDOutStream(boolean stream) {
			this.stream = stream;
		}

		public void write(int b) {
			pdwrite(b, stream);
		}

		public void write(byte[] b, int off, int len) {
			pdwrite(b, off, len, stream);
		}

		public void flush() {
			pdflush(stream);
		}
	}

	public static final PrintStream out = new PrintStream(
			new PDOutStream(false));
	public static final PrintStream err = new PrintStream(new PDOutStream(true));

	/**
	 * @return property string based on supplied parameter
	 *         <ul>
	 *         <li>ISO8859_1 if microedition.encoding.
	 *         <li>CLDC-1.0 if microedition.configuration.
	 *         </ul>
	 */
	public static String getProperty(String s) {
		if (s.equals("microedition.encoding"))
			return "ISO8859_1";
		if (s.equals("microedition.configuration"))
			return "CLDC-1.0";

		return null;
	}

	/**
	 * Returns the current time in milliseconds. Note that while the unit of
	 * time of the return value is a millisecond, the granularity of the value
	 * depends on the underlying operating system and may be larger. For
	 * example, many operating systems measure time in units of tens of
	 * milliseconds.
	 * 
	 * @return the difference, measured in milliseconds, between the current
	 *         time and midnight, January 1, 1970 UTC.
	 */

	public static native long currentTimeMillis();

	/**
	 * Returns the same hash code for the given object as would be returned by
	 * the default method hashCode(), whether or not the given object's class
	 * overrides hashCode(). The hash code for the null reference is zero.
	 * 
	 * @param x
	 *            object for which the hashCode is to be calculated
	 * @return the hashCode
	 */
	public static native int identityHashCode(Object x);

	/**
	 * @see java.lang.Runtime#exit(int)
	 */
	public static void exit(int status) {
		Runtime.getRuntime().exit(status);
	}

	/**
	 * Runs the garbage collector.
	 * <p>
	 * Calling the <code>gc</code> method suggests that the Java Virtual
	 * Machine expend effort toward recycling unused objects in order to make
	 * the memory they currently occupy available for quick reuse. When control
	 * returns from the method call, the Java Virtual Machine has made a best
	 * effort to reclaim space from all discarded objects.
	 * <p>
	 * The call <code>System.gc()</code> is effectively equivalent to the
	 * call: <blockquote>
	 * 
	 * <pre>
	 * 
	 * Runtime.getRuntime().gc()
	 * </pre>
	 * 
	 * </blockquote>
	 * <P>
	 */
	public static void gc() {
		Runtime.getRuntime().gc();
	}

	/**
	 * Copies an array from the specified source array, beginning at the
	 * specified position, to the specified position of the destination array. A
	 * subsequence of array components are copied from the source array
	 * referenced by <code>src</code> to the destination array referenced by
	 * <code>dest</code>.
	 * 
	 * @param src
	 *            the source array.
	 * @param srcPos
	 *            starting position in the source array.
	 * @param dest
	 *            the destination array.
	 * @param destPos
	 *            starting position in the destination data.
	 * @param length
	 *            the number of array elements to be copied.
	 */
	public native static void arraycopy(Object src, int srcIndex, Object dest,
			int destIndex, int length);

	private System() {
	}
}

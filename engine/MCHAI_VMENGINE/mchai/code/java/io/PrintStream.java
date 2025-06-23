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

package java.io;

/**
 * A PrintStream adds functionality to another output stream, namely the ability
 * to print representations of various data values conveniently.
 */

public class PrintStream extends OutputStream {
	private boolean autoflush;
	private boolean err;
	private static String lineterminator = "\n";

	private OutputStream out;

	/**
	 * Constructs a new print stream.
	 * 
	 * @param out
	 *            The output stream to which values and objects will be printed
	 */
	public PrintStream(OutputStream out) {
		this.out = out;
	}

	/* The 1.0 version of the CLDC spec does not include this method, */
	/* although comments in the docs refer to it. Commenting out */
	/* this constructor for now - if we remove it, should also remove the */
	/* autoflush field as well. */
	/*
	 * public PrintStream(OutputStream out, boolean autoflush) { this.out = out;
	 * this.autoflush = autoflush; }
	 */

	/**
	 * Flush the stream and check its error state.
	 * 
	 * @return True if and only if this stream has encountered an
	 *         <code>IOException</code> other than
	 *         <code>InterruptedIOException,</code> or the
	 *         <code>setError</code> method has been invoked
	 */
	public boolean checkError() {
		return err;
	}

	/**
	 * Close the stream.
	 */
	public void close() {
		try {
			out.close();
		} catch (IOException e) {
			err = true;
		}
	}

	/**
	 * Flush the stream.
	 */
	public void flush() {
		try {
			out.flush();
		} catch (IOException e) {
			err = true;
		}
	}

	/**
	 * Print a boolean value. The string produced by
	 * <code>String.valueOf(boolean)</code> is translated into bytes according
	 * to the platform's default character encoding, and these bytes are written
	 * in exactly the manner of the <code>write(int)</code> method.
	 * 
	 * @param b
	 *            The <code>boolean</code> to be printed
	 */
	public void print(boolean b) {
		print(String.valueOf(b));
	}

	/**
	 * Print a character. The character is translated into one or more bytes
	 * according to the platform's default character encoding, and these bytes
	 * are written in exactly the manner of the <code>write(int)</code>
	 * method.
	 * 
	 * @param c
	 *            The <code>char</code> to be printed
	 */
	public void print(char c) {
		write((int) c);
	}

	/**
	 * Print an array of characters. The characters are converted into bytes
	 * according to the platform's default character encoding, and these bytes
	 * are written in exactly the manner of the <code>write(int)</code>
	 * method.
	 * 
	 * @param s
	 *            The array of chars to be printed
	 */
	public void print(char[] s) {
		if (s == null)
			throw new NullPointerException();
		print(String.valueOf(s));
	}

	/**
	 * Print an integer. The string produced by <code>String.valueOf(int)</code>
	 * is translated into bytes according to the platform's default character
	 * encoding, and these bytes are written in exactly the manner of the
	 * <code>write(int)</code> method.
	 * 
	 * @param i
	 *            <code>int</code> to be printed
	 */
	public void print(int i) {
		print(String.valueOf(i));
	}

	/**
	 * Print a long integer. The string produced by </code>String.valueOf(long)</code>
	 * is translated into bytes according to the platform's default character
	 * encoding, and these bytes are written in exactly the manner of the <code>write(int)</code>
	 * method.
	 * 
	 * @param l
	 *            <code>long</code> to be printed
	 */
	public void print(long l) {
		print(String.valueOf(l));
	}

	/**
	 * Print an object. The string produced by the
	 * <code>String.valueOf(Object)</code> method is translated into bytes
	 * according to the platform's default character encoding, and these bytes
	 * are written in exactly the manner of the <code>write(int)</code>
	 * method.
	 * 
	 * @param o
	 *            <code>Object</code> to be printed
	 */
	public void print(Object o) {
		print(String.valueOf(o));
	}

	/**
	 * Print a string. If the argument is <code>null</code> then the string
	 * <code>"null"</code> is printed. Otherwise, the string's characters are
	 * converted into bytes according to the platform's default character
	 * encoding, and these bytes are written in exactly the manner of the
	 * <code>write(int)</code> method.
	 * 
	 * @param str
	 *            <code>String</code> to be printed
	 */
	public void print(String str) {
		if (str == null)
			str = "null";

		// convert string to byte array using default character encoding
		// (JDK1.1)
		byte[] strtobyte = str.getBytes();

		// write to output stream
		write(strtobyte, 0, strtobyte.length);
	}

	/**
	 * Terminate the current line by writing the line separator string. The line
	 * separator string is defined by the system property
	 * <code>line.separator,</code> and is not necessarily a single newline
	 * character ('\n').
	 */
	public void println() {
		print(lineterminator);
		flush();
	}

	/**
	 * Print a boolean and then terminate the line. This method behaves as
	 * though it invokes <code>print(boolean)</code> and then
	 * <code>println().</code>
	 * 
	 * @param b
	 *            <code>boolean</code> to be printed
	 */
	public void println(boolean b) {
		println(String.valueOf(b));
	}

	/**
	 * Print a character and then terminate the line.
	 * 
	 * @param c
	 *            <code>char</code> to be printed
	 */
	public void println(char c) {
		println(String.valueOf(c));
	}

	/**
	 * Print an array of characters and then terminate the line.
	 * 
	 * @param arry
	 *            <code>char</code> array to be printed
	 */
	public void println(char[] arry) {
		println(String.valueOf(arry));
	}

	/**
	 * Print an integer and then terminate the line.
	 * 
	 * @param i
	 *            <code>int</code> to be printed
	 */
	public void println(int i) {
		println(String.valueOf(i));
	}

	/**
	 * Print a long and then terminate the line.
	 * 
	 * @param l
	 *            <code>long</code> to be printed
	 */
	public void println(long l) {
		println(String.valueOf(l));
	}

	/**
	 * Print an Object and then terminate the line.
	 * 
	 * @param o
	 *            <code>Object</code> to be printed
	 */
	public void println(Object o) {
		println(String.valueOf(o));
	}

	/**
	 * Print a String and then terminate the line.
	 * 
	 * @param s
	 *            <code>String</code> to be printed
	 * 
	 */
	public void println(String s) {
		synchronized (out) {
			print(s);
			println();
		}
	}

	/**
	 * Set the error state of the stream to <code>true.</code>
	 */
	protected void setError() {
		err = true;
	}

	public void write(int b) // override outputstream.write(.)
	{
		synchronized (out) {
			try {
				out.write(b);
				if (autoflush && b == '\n')
					flush();
			} catch (IOException e) {
				err = true; // set checkerror flag
			}
		}
	}

	public void write(byte[] b, int off, int len) {
		synchronized (out) {
			try {
				out.write(b, off, len);
				if (autoflush)
					flush();
			} catch (IOException e) {
				err = true; // set checkerror flag
			}
		}
	}
}

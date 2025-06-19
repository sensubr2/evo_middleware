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
 * 
 * An abstract class which is the superclass of all classes representing an
 * output stream of bytes.
 * 
 */

public abstract class OutputStream {

	public OutputStream() {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void flush() throws IOException {
	}

	/**
	 * Writes the specified byte to this output stream.
	 * 
	 * @param b
	 *            int specifying a character to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public abstract void write(int b) throws IOException;

	/**
	 * Writes <code>b.length</code> bytes from the specified byte array to
	 * this output stream.
	 * 
	 * @param b
	 *            Array of characters to be written
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte[] b) throws IOException {
		write(b, 0, b.length);
	}

	/**
	 * Writes <code>len</code> bytes from the specified byte array starting at
	 * offset <code>off</code> to this output stream.
	 * 
	 * @param b
	 *            Array of characters
	 * @param off
	 *            Offset from which to start writing characters
	 * @param len
	 *            Number of characters to write
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte[] b, int off, int len) throws IOException {
		if (len < 0 || off < 0 || len > b.length - off)
			throw new IndexOutOfBoundsException();

		for (int i = 0; i < len; i++)
			write(b[off + i]);
	}
}

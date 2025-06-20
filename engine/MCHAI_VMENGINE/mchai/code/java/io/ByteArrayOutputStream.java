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

/**
 * This class implements an output stream in which
 * the data is written into a byte array. The buffer
 * automatically grows as data is written to it.
 * The data can be retrieved using toByteArray() .
 */

package java.io;

/**
 * This class implements an output stream in which the data is written into a
 * byte array.
 */
public class ByteArrayOutputStream extends OutputStream {
	/**
	 * The buffer where data is stored.
	 */
	protected byte[] buf;
	/**
	 * The number of valid bytes in the buffer.
	 */
	protected int count;

	/**
	 * Constructs a new byte array output stream.
	 */
	public ByteArrayOutputStream() {
		buf = new byte[32];
	}

	/**
	 * Creates a new byte array output stream, with a buffer capacity of the
	 * specified size, in bytes.
	 * 
	 * @param size
	 *            the initial size.
	 */
	public ByteArrayOutputStream(int size) {
		buf = new byte[size];
	}

	/**
	 * Closing a <code>ByteArrayOutputStream</code> has no effect.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
		buf = null;
	}

	/**
	 * Resets the count field of this byte array output stream to zero, so that
	 * all currently accumulated output in the ouput stream is discarded.
	 */
	public synchronized void reset() {
		count = 0;
	}

	/**
	 * Returns the current size of the buffer.
	 * 
	 * @return the number of valid bytes in this output stream.
	 */
	public int size() {
		return count;
	}

	/**
	 * Creates a newly allocated byte array. Its size is the current size of
	 * this output stream and the valid contents of the buffer have been copied
	 * into it.
	 * 
	 * @return the current contents of this output stream, as a byte array.
	 */
	public synchronized byte[] toByteArray() {
		byte[] newArray = new byte[count];
		System.arraycopy(buf, 0, newArray, 0, count);
		return newArray;
	}

	/**
	 * Writes <code>len</code> bytes from the specified byte array starting at
	 * offset <code>off</code> to this byte array output stream.
	 */
	public synchronized void write(byte[] b, int off, int len)
			throws IOException {
		if (buf == null)
			throw new IOException();

		int newCount = len + count;
		if (newCount > buf.length) {
			// not enough space, grow double the buffer size
			byte[] newbuf = new byte[newCount + newCount];
			System.arraycopy(buf, 0, newbuf, 0, count);
			buf = newbuf;
		}

		// append b to the end
		System.arraycopy(b, off, buf, count, len);

		// update count
		count = newCount;
	}

	/**
	 * Writes the specified byte to this byte array output stream.
	 */
	public synchronized void write(int b) throws IOException {
		if (buf == null)
			throw new IOException();

		if (count >= buf.length) {
			// not enough space, double the buffer size
			byte[] newbuf = new byte[count + count + 2];
			System.arraycopy(buf, 0, newbuf, 0, count);

			buf = newbuf;
		}

		buf[count++] = (byte) b;
	}

}


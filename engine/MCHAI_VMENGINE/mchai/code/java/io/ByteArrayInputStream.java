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
 * A ByteArrayInputStream contains an internal buffer that contains bytes that
 * may be read from the stream.
 * 
 */
public class ByteArrayInputStream extends InputStream {
	/**
	 * The byte array containing the data.
	 */
	protected byte[] buf;
	/**
	 * The index one greater than the last valid character in the input stream
	 * buffer.
	 */
	protected int count;
	/**
	 * The currently marked position in the stream.
	 */
	protected int mark;
	/**
	 * The index of the next character to read from the input stream buffer.
	 */
	protected int pos;

	/**
	 * Constructs a ByteArrayInputStream so that it uses <code>b</code> as its
	 * buffer array. The buffer array is not copied. The initial value of pos is
	 * <code>0</code> and the initial value of <code>count</code> is the
	 * length of <code>buf.</code>
	 * 
	 * @param b
	 *            the input buffer.
	 */
	public ByteArrayInputStream(byte[] b) {
		this(b, 0, b.length);
	}

	/**
	 * Constructs a ByteArrayInputStream that uses <code>b</code> as its
	 * buffer array. The initial value of pos is <code>off</code> and the
	 * initial value of <code>count</code> is the minimum of
	 * <code>off+length</code> and <code>b.length</code>. The buffer array
	 * is not copied. The buffer's mark is set to the specified
	 * <code>off.</code>
	 * 
	 * @param b
	 *            the input buffer.
	 * @param off
	 *            the offset in the buffer of the first byte to read.
	 * @param len
	 *            the maximum number of bytes to read from the buffer.
	 */
	public ByteArrayInputStream(byte[] b, int off, int len) {
		if (b == null)
			throw new NullPointerException();

		buf = b;
		count = len + off;
		pos = off;
		mark = off;
	}

	public synchronized int available() throws IOException {
		if (buf == null)
			throw new IOException();

		return count - pos;
	}

	public void close() throws IOException {
		buf = null;
	}

	public void mark(int readlimit) {
		mark = pos;
	}

	public boolean markSupported() {
		return true;
	}

	public synchronized int read() throws IOException {
		if (buf == null)
			throw new IOException();

		if (pos >= count) // no bytes available from input stream
			return -1;
		else {
			return buf[pos++] & 0xFF;
		}
	}

	public synchronized int read(byte[] b, int off, int len) throws IOException {
		if (buf == null)
			throw new IOException();

		if (pos >= count)
			return -1;

		int realCount = count - pos;
		if (len > realCount)
			len = realCount;
		System.arraycopy(buf, pos, b, off, len);
		pos += len;
		return len;
	}

	public synchronized void reset() {
		pos = mark;
	}

	public synchronized long skip(long n) throws IOException {
		if (buf == null)
			throw new IOException();

		int realCount = count - pos;
		if (n < 0)
			n = 0;
		else if (n > realCount)
			n = realCount;

		pos += n;
		return n;
	}
}


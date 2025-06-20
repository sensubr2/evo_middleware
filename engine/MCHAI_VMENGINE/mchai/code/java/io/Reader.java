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
 * Abstract class for reading character streams.
 * 
 */

public abstract class Reader {
	/**
	 * The object used to synchronize operations on this stream.
	 */
	protected Object lock;

	/**
	 * Constructs a character-stream reader whose critical sections will
	 * synchronize on the reader itself.
	 */
	protected Reader() {
		lock = this;
	}

	/**
	 * Constructs a character-stream reader whose critical sections will
	 * synchronize on the given object.
	 * 
	 * @param lockObj
	 *            Object to synchronize on.
	 */
	protected Reader(Object lockObj) {
		lock = lockObj;
	}

	/**
	 * Close the stream.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	abstract public void close() throws IOException;

	/**
	 * Mark the present position in the stream. This function is not supported.
	 * 
	 * @param readLimit
	 *            Limit on the number of characters that may be read while still
	 *            preserving the mark. After reading this many characters,
	 *            attempting to reset the stream may fail.
	 * @throws IOException
	 *             Throws <code>IOException</code> always.
	 */
	public void mark(int readLimit) throws IOException {
		throw new IOException("Reader does not support mark");
	}

	/**
	 * Tell whether this stream supports the mark() operation.
	 * 
	 * @return false
	 */
	public boolean markSupported() {
		return false;
	}

	/**
	 * Read characters into a portion of an array.
	 * 
	 * @param buf
	 *            Destination buffer
	 * @param offset
	 *            Offset at which to start storing characters
	 * @param count
	 *            Maximum number of characters to read
	 * 
	 * @return The number of characters read, or -1 if the end of the stream has
	 *         been reached
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	abstract public int read(char buf[], int offset, int count)
			throws IOException;

	/**
	 * Read a single character.
	 * 
	 * @return The character read, as an integer in the range 0 to 65535
	 *         <code>(0x00-0xffff),</code> or -1 if the end of the stream has
	 *         been reached
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int read() throws IOException {
		char[] buf = new char[1];

		return (read(buf, 0, 1) != -1) ? (int) (buf[0] & 0xffff) : -1;
	}

	/**
	 * Read characters into an array.
	 * 
	 * @param buf
	 *            Destination buffer
	 * 
	 * @return The number of characters read, or -1 if the end of the stream has
	 *         been reached
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int read(char buf[]) throws IOException {
		return read(buf, 0, buf.length);
	}

	/**
	 * Tell whether this stream is ready to be read.
	 * 
	 * @return False
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public boolean ready() throws IOException {
		return false;
	}

	/**
	 * Reset the stream.
	 * 
	 * @throws IOException
	 *             Throws <code>IOException</code> always.
	 */
	public void reset() throws IOException {
		throw new IOException("Reader does not support reset");
	}

	/**
	 * Skip characters.
	 * 
	 * @param count
	 *            The number of characters to skip
	 * 
	 * @return The number of characters actually skipped
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long skip(long count) throws IOException {
		long totalRead = 0;

		if (count < 0)
			throw new IllegalArgumentException();

		int numRead = 0;
		while (count > 0) {
			numRead = read(skipBuf, 0, (int) Math.min(count, skipBuf.length));
			if (numRead == -1)
				break;
			count -= numRead;
			totalRead += numRead;
		}
		return totalRead;
	}

	private static char[] skipBuf = new char[64];
}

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
 * An abstract class that represents a generic stream of bytes that may be read.
 * This class is usually sub-classed to provide more useful functionality
 */

public abstract class InputStream extends Object {
	public InputStream() {
	}

	/**
	 * Returns the number of bytes that can be read from this input stream.
	 * 
	 * <p>
	 * This method always returns 0 and should be overridden by subclasses.
	 * 
	 * @return the number of bytes that can be read from this input stream.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int available() throws IOException {
		return 0;
	}

	/**
	 * Closes this input stream and releases any system resources associated
	 * with the stream.
	 * 
	 * <p>
	 * This method does nothing and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
	}

	/**
	 * Mark the current position in the input stream. The current position is
	 * the location of the next byte that would be returned by
	 * <code>read()</code>.
	 * 
	 * <P>
	 * mark and reset are generally used as a pair. Following a call to
	 * <code>mark()</code>, a call to <code>reset()</code> will cause the
	 * internal stream position to be reset to the location it was at when
	 * <code>mark()</code> was called.
	 * 
	 * <P>
	 * Note that <code>mark()</code> may optionally not be supported. Check
	 * the return of the <code>markSupported()</code> method to determine if
	 * the <code>mark()</code> method is supported. If marking of the stream
	 * is not supported then calling <code>mark()</code> will not have any
	 * effect.
	 * 
	 * <p>
	 * This method does nothing and should be overridden by subclasses.
	 * 
	 * @param readlimit
	 *            the maximum limit of bytes that can be read before the mark
	 *            position becomes invalid.
	 * @see java.io.InputStream#markSupported()
	 * @see java.io.InputStream#reset()
	 */
	public void mark(int readlimit) {
	}

	/**
	 * Tests if this input stream supports the mark and reset methods.
	 * 
	 * <p>
	 * This method always returns false and should be overridden by subclasses.
	 * 
	 * @return true if this input stream supports the mark() method.
	 * @see java.io.InputStream#mark(int)
	 * @see java.io.InputStream#reset()
	 */
	public boolean markSupported() {
		return false;
	}

	/**
	 * Reads the next byte of data from the input stream. The byte is returned
	 * as an int in the range 0 to 255. If the stream is at EOF (end of file)
	 * then -1 is returned.
	 * 
	 * @return the next byte of data, or -1 if the stream is at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public abstract int read() throws IOException;

	/**
	 * Reads a number of bytes from the input stream and stores them into a
	 * buffer. The number of bytes to read is dictated by the length of the
	 * buffer, i.e <code>b.length</code>. The number of bytes read from the
	 * input stream is returned.
	 * <P>
	 * If the stream is already at EOF, the value -1 is returned; otherwise, at
	 * least one byte is read and stored into <code>b</code>.
	 * 
	 * <p>
	 * The bytes are stored into b starting at index 0.
	 * 
	 * <p>
	 * If the read fails for any reason other than EOF, then an IOException is
	 * thrown.
	 * 
	 * @param b
	 *            the buffer into which the data is read.
	 * @return the total number of bytes read from the stream, or -1 if the
	 *         stream is at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 * @see java.io.InputStream#read(byte[], int, int)
	 */
	public int read(byte[] b) throws IOException {
		return read(b, 0, b.length);
	}

	/**
	 * Reads up to <code>length</code> bytes of data from the input stream
	 * into a buffer. The maximum number of bytes to read is specified by
	 * <code>length</code>. The bytes read are stored into <code>b</code>,
	 * starting at <code>b[offset]</code>.
	 * 
	 * <p>
	 * If <code>offset</code> is negative, or <code>length</code> is
	 * negative, or <code>offset+length</code> is greater than
	 * <code>b.length</code> then an IndexOutOfBoundsException is thrown.
	 * 
	 * <P>
	 * If no byte is available because the input stream is already at EOF then
	 * -1 is returned.
	 * 
	 * <p>
	 * If the read fails for any reason other than stream at EOF, then an
	 * IOException is thrown.
	 * 
	 * @param b
	 *            the buffer into which the data is read.
	 * @param offset
	 *            the start offset in array b at which the data is stored.
	 * @param length
	 *            the maximum number of bytes to read.
	 * @return the total number of bytes read into the buffer, or -1 if the
	 *         stream is already at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 * @see java.io.InputStream#read()
	 */
	public int read(byte[] b, int offset, int length) throws IOException {
		int i = 0;

		if (offset < 0 || length < 0 || length > b.length - offset) {
			throw new IndexOutOfBoundsException();
		}

		if (length == 0) {
			return 0;
		}

		// Attempt to read at least one byte
		int byteValue = read();

		// If EOF is reached before any bytes are read
		if (byteValue == -1)
			return -1;

		// Store into buffer b at offset off
		b[offset] = (byte) byteValue;

		try {
			// Already read the first byte
			for (i = 1; i < length; i++) {
				byteValue = read();

				// Reach the EOF
				if (byteValue == -1) {
					break;
				}
				b[offset + i] = (byte) byteValue;
			}
		} catch (IOException e) {
		}
		return i;
	}

	/**
	 * Skips over the specified number of bytes in the input stream. The actual
	 * number of bytes skipped is returned. If <code>n</code> is negative, no
	 * bytes are skipped.
	 * 
	 * <P>
	 * This method creates a byte array and then repeatedly reads into it until
	 * <code>n</code> bytes have been read or EOF has been reached. Subclasses
	 * should provide a more efficient implementation of this method.
	 * 
	 * @param n
	 *            the number of bytes to be skipped.
	 * @return the actual number of bytes skipped.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long skip(long count) throws IOException {
		return (count >= 0) ? read(new byte[(int) count]) : 0;
	}

	/**
	 * Repositions the current stream position to the position it was at the
	 * time the last mark method was last called.
	 * 
	 * <P>
	 * If marking of the stream is supported then the stream position will be
	 * reset to the position it was at the last call to <code>mark()</code>.
	 * If <code>mark()</code> had not previously been called then the stream
	 * position is reset to the start of the stream.
	 * 
	 * <P>
	 * If marking of the stream is not supported then the stream position is
	 * reset to the start of the stream.
	 * 
	 * <p>
	 * This method always throws an IOException should be overridden by
	 * subclasses.
	 * 
	 * @see java.io.InputStream#mark(int)
	 * @see java.io.InputStream#markSupported()
	 * @see java.io.IOException
	 * @throws IOException
	 *             Throws <code>IOException</code> always.
	 */
	public void reset() throws IOException {
		throw new IOException("reset not supported");
	}
}

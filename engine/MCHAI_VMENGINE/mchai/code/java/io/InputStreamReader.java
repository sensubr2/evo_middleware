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
 * An InputStreamReader is a bridge from byte streams to character streams: It
 * reads bytes and translates them into characters according to a specified
 * character encoding.The encoding that it uses may be specified by name, or the
 * platform's default encoding may be accepted.
 * 
 * <p>
 * Each invocation of one of an InputStreamReader's read() methods may cause one
 * or more bytes to be read from the underlying byte-input stream. To enable the
 * efficient conversion of bytes to characters, more bytes may be read ahead
 * from the underlying stream than are necessary to satisfy the current read
 * operation.
 * 
 */

public class InputStreamReader extends Reader {
	/**
	 * Create an InputStreamReader that uses the default character encoding.
	 * 
	 * @param in
	 *            An InputStream
	 */
	public InputStreamReader(InputStream in) {
		this.in = in;
	}

	/**
	 * Create an InputStreamReader that uses the named character encoding.
	 * 
	 * @param in
	 *            An InputStream
	 * @param enc
	 *            The name of a supported character encoding. Supported values
	 *            are:
	 *            <ul>
	 *            <li>ASCII
	 *            <li>ISO8859_1
	 *            <li>8859_1
	 *            </ul>
	 * 
	 * @throws UnsupportedEncodingException
	 *             If the named encoding is not supported
	 */
	public InputStreamReader(InputStream in, String enc)
			throws UnsupportedEncodingException {
		this.in = in;
		if (!(enc.equals("ASCII") || enc.equals("ISO8859_1") || enc
				.equals("8859_1")))
			throw new UnsupportedEncodingException("Unsupported encoding "
					+ enc);
	}

	/**
	 * Closes this input stream and releases any system resources associated
	 * with the stream.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
		in.close();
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
	 * @param readlimit
	 *            the maximum limit of bytes that can be read before the mark
	 *            position becomes invalid.
	 * @see java.io.InputStream#markSupported()
	 * @see java.io.InputStream#reset()
	 */
	public void mark(int marker) {
		in.mark(marker);
	}

	/**
	 * Tests if this input stream supports the mark and reset methods.
	 * 
	 * @return true if this input stream supports the mark() method.
	 * @see java.io.InputStream#mark(int)
	 * @see java.io.InputStream#reset()
	 */
	public boolean markSupported() {
		return in.markSupported();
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
	public int read() throws IOException {
		return in.read();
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
	 * <code>buffer.length</code> then an IndexOutOfBoundsException is thrown.
	 * 
	 * <P>
	 * If no byte is available because the input stream is already at EOF then
	 * -1 is returned.
	 * 
	 * <p>
	 * If the read fails for any reason other than stream at EOF, then an
	 * IOException is thrown.
	 * 
	 * @param buffer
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
	public int read(char buffer[], int offset, int cnt) throws IOException {
		if (offset < 0 || offset >= buffer.length || cnt < 0
				|| cnt > (buffer.length - offset))
			throw new ArrayIndexOutOfBoundsException();

		byte[] tmp = new byte[cnt];
		int numRead = in.read(tmp);
		for (int i = 0; i < numRead; i++)
			buffer[offset + i] = (char) (0xff & tmp[i]);
		return numRead;
	}

	/**
	 * Return true is there are bytes in the input stream that may be read.
	 * 
	 * @throws IOException
	 *             If an I/O error occurs
	 * @return true if the input stream is ready for reading
	 */
	public boolean ready() throws IOException {
		return (in.available() > 0);
	}

	/**
	 * Skips over the specified number of bytes in the input stream. The actual
	 * number of bytes skipped is returned. If <code>n</code> is negative, no
	 * bytes are skipped.
	 * 
	 * @param n
	 *            the number of bytes to be skipped.
	 * @return the actual number of bytes skipped.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long skip(long bytes) throws IOException {
		return in.skip(bytes);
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
	 * @throws IOException
	 * @see java.io.InputStream#mark(int)
	 * @see java.io.InputStream#markSupported()
	 * @see java.io.IOException
	 */
	public void reset() throws IOException {
		in.reset();
	}

	private InputStream in; // the input stream from which to read
}

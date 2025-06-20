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
 * Abstract class for writing to character streams.
 * 
 */

public abstract class Writer {
	/**
	 * The object used to synchronize operations on this stream.
	 */
	protected Object lock;

	/**
	 * Construct a new character-stream writer whose critical sections will
	 * synchronize on the writer itself.
	 */
	protected Writer() {
		lock = this;
	}

	/**
	 * Construct a new character-stream writer whose critical sections will
	 * synchronize on the given object.
	 * 
	 * @param lockObj
	 *            Object to synchronize on.
	 */
	protected Writer(Object lockObj) {
		lock = lockObj;
	}

	/**
	 * Close the stream, flushing it first.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	abstract public void close() throws IOException;

	/**
	 * Flush the stream.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	abstract public void flush() throws IOException;

	/**
	 * Write a portion of an array of characters.
	 * 
	 * @param buf
	 *            Array of characters
	 * @param offset
	 *            Offset from which to start writing characters
	 * @param count
	 *            Count of characters to write
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	abstract public void write(char[] buf, int offset, int count)
			throws IOException;

	/**
	 * Write a single character.
	 * 
	 * @param oneChar
	 *            int specifying a character to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(int oneChar) throws IOException {
		char[] buffer = new char[1];

		buffer[0] = (char) oneChar;
		write(buffer, 0, 1);
	}

	/**
	 * Write an array of characters.
	 * 
	 * @param buf
	 *            Array of characters to be written
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(char[] buf) throws IOException {
		write(buf, 0, buf.length);
	}

	/**
	 * Write a string.
	 * 
	 * @param str
	 *            String to be written
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(String str) throws IOException {
		write(str.toCharArray(), 0, str.length());
	}

	/**
	 * Write a portion of a string.
	 * 
	 * @param str
	 *            A String
	 * @param offset
	 *            Offset from which to start writing characters
	 * @param count
	 *            Count of characters to write
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(String str, int offset, int count) throws IOException {
		write(str.substring(offset, offset + count).toCharArray());
	}
}

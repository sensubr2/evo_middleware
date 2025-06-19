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
 * The DataInput interface provides for reading bytes from a binary stream and
 * reconstructing from them data in any of the Java primitive types.
 *
 */
public interface DataInput {
	/**
	 * Reads one input byte and returns <code>true</code> if that byte is
	 * nonzero, <code>false</code> if that byte is zero. This method is
	 * suitable for reading the byte written by the <code>writeBoolean</code>
	 * method of interface <code>DataOutput.</code>
	 *
	 * @return the <code>boolean</code> value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public boolean readBoolean() throws IOException;

	/**
	 * Reads and returns one input byte. The byte is treated as a signed value
	 * in the range <code>-128</code> through <code>127,</code> inclusive.
	 * This method is suitable for reading the byte written by the
	 * <code>writeByte</code> method of interface <code>DataOutput.</code>
	 *
	 * @return the 8-bit value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public byte readByte() throws IOException;

	/**
	 * Reads an input char and returns the char value. A Unicode
	 * <code>char</code> is made up of two bytes. Let <code>a</code> be the
	 * first byte read and <code>b</code> be the second byte. The value
	 * returned is:
	 *
	 * <p>
	 * <code>(char)((a << 8) | (b & 0xff))</code>
	 * <p>
	 * This method is suitable for reading bytes written by the
	 * <code>writeChar</code> method of interface <code>DataOutput.</code>
	 *
	 * @return the Unicode <code>char</code> read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public char readChar() throws IOException;

	/**
	 * Reads some bytes from an input stream and stores them into the buffer
	 * array <code>b</code>. The number of bytes read is equal to the length
	 * of b.
	 * <p>
	 * This method blocks until one of the following conditions occurs:
	 *
	 * <p>
	 * <li><code> b.length</code> bytes of input data are available, in which
	 * case a normal return is made. <br>
	 * <li>An I/O error occurs, in which case an <code>IOException</code>
	 * other than <code>EOFException</code> is thrown.
	 *
	 * @param the buffer into which the data is read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void readFully(byte[] b) throws IOException;

	/**
	 * Reads <code>len</code> bytes from an input stream.
	 *
	 * <p>
	 * This method blocks until one of the following conditions occurs:
	 *
	 *
	 * <p>
	 * <li><code> len</code> bytes of input data are available, in which case
	 * a normal return is made. <br>
	 * <li> An I/O error occurs, in which case an <code>IOException</code> is
	 * thrown.
	 *
	 * @param b - the buffer into which the data is read.
	 * @param off - offset from which the buffer should be filled.
	 * @param len - length of the buffer.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void readFully(byte[] b, int off, int len) throws IOException;

	/**
	 * Reads four input bytes and returns an <code>int</code> value. Let
	 * <code>a</code> be the first byte read, <code>b</code> be the second
	 * byte, <code>c</code> be the third byte, and <code>d</code> be the
	 * fourth byte. The value returned is:
	 *
	 * <p>
	 * <code>
	 *  (((a & 0xff) << 24) | ((b & 0xff) << 16) |
	 * <br>
	 *  ((c & 0xff) << 8) | (d & 0xff))
	 * </code>
	 * <p>
	 * This method is suitable for reading bytes written by the
	 * <code>writeInt</code> method of interface <code>DataOutput.</code>
	 *
	 * @return the <code>int</code> value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int readInt() throws IOException;

	/**
	 * Reads eight input bytes and returns a <code>long</code> value. Let
	 * <code>a</code> be the first byte read, <code>b</code> be the second
	 * byte, <code>c</code> be the third byte, <code>d</code> be the fourth
	 * byte, <code>e</code> be the fifth byte, <code>f</code> be the sixth
	 * byte, <code>g</code> be the seventh byte, and <code>h</code> be the
	 * eighth byte. The value returned is:
	 * <p>
	 * <code>
	 * <br> (((long)(a & 0xff) << 56) |
	 * <br> ((long)(b & 0xff) << 48) |
	 * <br> ((long)(c & 0xff) << 40) |
	 * <br> ((long)(d & 0xff) << 32) |
	 * <br> ((long)(e & 0xff) << 24) |
	 * <br> ((long)(f & 0xff) << 16) |
	 * <br> ((long)(g & 0xff) <<  8) |
	 * <br> ((long)(h & 0xff)))
	 * </code>
	 * <p>
	 * This method is suitable for reading bytes written by the
	 * <code>writeLong</code> method of interface <code>DataOutput</code>.
	 *
	 *
	 * @return the <code>long</code> value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long readLong() throws IOException;

	/**
	 * Reads two input bytes and returns a <code>short</code> value. Let
	 * <code>a</code> be the first byte read and <code>b</code> be the
	 * second byte. The value returned is:
	 * <p>
	 * <p>
	 * <code>(short)((a << 8) * | (b & 0xff))</code>
	 * <p>
	 * This method is suitable for reading the bytes written by the
	 * <code>writeShort</code> method of interface <code>DataOutput.</code>
	 *
	 * @return the 16-bit value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public short readShort() throws IOException;

	/**
	 * Reads one input byte, zero-extends it to type <code>int</code>, and
	 * returns the result, which is therefore in the range <code>0</code>
	 * through <code>255</code>. This method is suitable for reading the byte
	 * written by the <code>writeByte</code> method of interface
	 * <code>DataOutput</code> if the argument to <code>writeByte</code> was
	 * intended to be a value in the range <code>0</code> through
	 * <code>255</code>.
	 *
	 * @return the unsigned 8-bit value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int readUnsignedByte() throws IOException;

	/**
	 * Reads two input bytes and returns an <code>int</code> value in the
	 * range <code>0</code> through <code>65535</code>. Let <code>a</code>
	 * be the first byte read and <code>b</code> be the second byte. The value
	 * returned is:
	 *
	 * <p>
	 * <code>(((a & 0xff) << 8) | (b & 0xff))</code>
	 * <p>
	 * This method is suitable for reading the bytes written by the
	 * <code>writeShort</code> method of interface <code>DataOutput</code>
	 * if the argument to <code>writeShort</code> was intended to be a value
	 * in the range <code>0</code> through <code>65535</code>.
	 *
	 * @return the unsigned 16-bit value read.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int readUnsignedShort() throws IOException;

	/**
	 * Reads in a string that has been encoded using a modified UTF-8 format.
	 * The general contract of <code>readUTF</code> is that it reads a
	 * representation of a Unicode character string encoded in Java modified
	 * UTF-8 format; this string of characters is then returned as a String.
	 * First, two bytes are read and used to construct an unsigned 16-bit
	 * integer in exactly the manner of the <code>readUnsignedShort</code>
	 * method . This integer value is called the <code>UTF length</code> and
	 * specifies the number of additional bytes to be read. These bytes are then
	 * converted to characters by considering them in groups. The length of each
	 * group is computed from the value of the first byte of the group. The byte
	 * following a group, if any, is the first byte of the next group.
	 * <p>
	 * If the first byte of a group matches the bit pattern
	 * <code>0xxxxxxx</code> (where x means "may be <code>0</code> or
	 * <code>1</code>"), then the group consists of just that byte. The byte
	 * is zero-extended to form a character.
	 * <p>
	 * If the first byte of a group matches the bit pattern
	 * <code>110xxxxx,</code> then the group consists of that byte a and a
	 * second byte <code>b.</code> If there is no byte b (because byte a was
	 * the last of the bytes to be read), or if byte b does not match the bit
	 * pattern <code>10xxxxxx</code>, then a
	 * <code>UTFDataFormatException</code> is thrown. Otherwise, the group is
	 * converted to the character:
	 *
	 * <p>
	 * <code>(char)(((a& 0x1F) << 6) | (b & 0x3F))</code>
	 * <p>
	 * If the first byte of a group matches the bit pattern
	 * <code>1110xxxx</code>, then the group consists of that byte a and two
	 * more bytes <code>b</code> and <code>c</code>. If there is no byte
	 * <code>c</code> (because byte a was one of the last two of the bytes to
	 * be read), or either byte <code>b</code> or byte <code>c</code> does
	 * not match the bit pattern <code>10xxxxxx</code>, then a
	 * <code>UTFDataFormatException</code> is thrown. Otherwise, the group is
	 * converted to the character:
	 *
	 * <p>
	 * <code>(char)(((a & 0x0F) << 12) | ((b & 0x3F) << 6) | (c & 0x3F))</code>
	 * <p>
	 * If the first byte of a group matches the pattern 1111xxxx or the pattern
	 * <code>10xxxxxx,</code> then a <code>UTFDataFormatException</code> is
	 * thrown.
	 * <p>
	 * If end of file is encountered at any time during this entire process,
	 * then an <code>EOFException</code> is thrown.
	 * <p>
	 * After every group has been converted to a character by this process, the
	 * characters are gathered, in the same order in which their corresponding
	 * groups were read from the input stream, to form a <code>String,</code>
	 * which is returned.
	 * <p>
	 * The <code>writeUTF</code> method of interface <code>DataOutput</code>
	 * may be used to write data that is suitable for reading by this method.
	 *
	 * @return a Unicode string.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public String readUTF() throws IOException;

	/**
	 * Makes an attempt to skip over <code>n</code> bytes of data from the
	 * input stream, discarding the skipped bytes. However, it may skip over
	 * some smaller number of bytes, possibly zero. This may result from any of
	 * a number of conditions; reaching end of file before n bytes have been
	 * skipped is only one possibility. This method never throws an
	 * EOFException. The actual number of bytes skipped is returned.
	 *
	 * @param n
	 *            the number of bytes to be skipped.
	 * @return the number of bytes actually skipped.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int skipBytes(int n) throws IOException;
}

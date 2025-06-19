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
 * The DataOutput interface provides for converting data from any of the Java
 * primitive types to a series of bytes and writing these bytes to a binary
 * stream.
 */
public interface DataOutput {
	/**
	 * Writes to the output stream all the bytes in array <code>b</code>. If
	 * <code>b.length</code> is zero, then no bytes are written. Otherwise,
	 * the byte <code>b[0]</code> is written first, then <code>b[1],</code>
	 * and so on; the last byte written is <code>b[b.length-1].</code>
	 *
	 * @param b
	 *            the data.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte[] b) throws IOException;

	/**
	 * Writes <code>len</code> bytes from array <code>b</code>, in order,
	 * to the output stream. If <code>off</code> is negative, or
	 * <code>len</code> is negative, or <code>off+len</code> is greater than
	 * the length of the array <code>b,</code> then an
	 * <code>IndexOutOfBoundsException</code> is thrown. If <code>len</code>
	 * is zero, then no bytes are written. Otherwise, the byte
	 * <code>b[off]</code> is written first, then <code>b[off+1],</code> and
	 * so on; the last byte written is <code>b[off+len-1].</code>
	 *
	 * @param b
	 *            the data.
	 * @param off
	 *            the start offset in the data.
	 * @param len
	 *            the number of bytes to write.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte[] b, int off, int len) throws IOException;

	/**
	 * Writes to the output stream all the bytes in array <code>b</code>. The
	 * 24 high-order bits of <code>b</code> are ignored.
	 *
	 * @param b
	 *            the byte to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(int b) throws IOException;

	/**
	 * Writes a <code>boolean</code> value to this output stream. If the
	 * argument <code>v</code> is true, the value <code>(byte)1</code> is
	 * written; if <code>v</code> is <code>false</code>, the value
	 * <code>(byte)0</code> is written. The byte written by this method may be
	 * read by the <code>readBoolean</code> method of interface
	 * <code>DataInput,</code> which will then return a <code>boolean</code>
	 * equal to <code>v.</code>
	 *
	 * @param v
	 *            the boolean to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeBoolean(boolean v) throws IOException;

	/**
	 * Writes to the output stream the eight low- order bits of the argument
	 * <code>v</code>. The 24 high-order bits of <code>v</code> are
	 * ignored. (This means that <code>writeByte</code> does exactly the same
	 * thing as <code>write</code> for an integer argument.) The byte written
	 * by this method may be read by the <code>readByte</code> method of
	 * interface <code>DataInput,</code> which will then return a
	 * <code>byte</code> equal to <code>(byte)v</code>.
	 *
	 * @param v
	 *            the byte value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeByte(int v) throws IOException;

	/**
	 * Writes a <code>char</code> value, which is comprised of two bytes, to
	 * the output stream. The byte values to be written, in the order shown,
	 * are:
	 *
	 *
	 * <code>
	 * <p>
	 * <br> (byte)(0xff & (v >> 8))
	 * <br> (byte)(0xff & v)
	 * <p>
	 * </code> The bytes written by this method may be read by the
	 * <code>readChar</code> method of interface <code>DataInput,</code>
	 * which will then return a <code>char</code> equal to
	 * <code>(char)v.</code>
	 *
	 * @param v
	 *            the <code>char</code> value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeChar(int v) throws IOException;

	/**
	 * Writes every character in the string <code>s</code>, to the output
	 * stream, in order, two bytes per character. If <code>s.length</code> is
	 * zero, then no characters are written. Otherwise, the character
	 * <code>s[0]</code> is written first, then <code>s[1],</code> and so
	 * on; the last character written is <code>s[s.length-1].</code> For each
	 * character, two bytes are actually written, high-order byte first, in
	 * exactly the manner of the <code>writeChar</code> method.
	 *
	 * @param s
	 *            the <code>string</code> value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeChars(String s) throws IOException;

	/**
	 * Writes an <code>int</code> value, which is comprised of four bytes, to
	 * the output stream. The byte values to be written, in the order shown,
	 * are:
	 *
	 * <p>
	 * <code>
	 * <br> (byte)(0xff & (v >> 24))
	 * <br> (byte)(0xff & (v >> 16))
	 * <br> (byte)(0xff & (v >>    8))
	 * <br> (byte)(0xff & v)
	 * </code>
	 * <p>
	 * The bytes written by this method may be read by the <code>readInt</code>
	 * method of interface <code>DataInput,</code> which will then return an
	 * <code>int</code> equal to <code>v.</code>
	 *
	 * @param v
	 *            the <code>int</code> value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 *
	 */
	public void writeInt(int v) throws IOException;

	/**
	 * Writes a <code>long</code> value, which is comprised of eight bytes, to
	 * the output stream. The <code>byte</code> values to be written, in the
	 * order shown, are:
	 * <p>
	 *
	 * <code>
	 * <br> (byte)(0xff & (v >> 56))
	 * <br> (byte)(0xff & (v >> 48))
	 * <br> (byte)(0xff & (v >> 40))
	 * <br> (byte)(0xff & (v >> 32))
	 * <br> (byte)(0xff & (v >> 24))
	 * <br> (byte)(0xff & (v >> 16))
	 * <br> (byte)(0xff & (v >>  8))
	 * <br> (byte)(0xff & v)
	 * </code>
	 * <p>
	 * The bytes written by this method may be read by the <code>readLong</code>
	 * method of interface <code>DataInput,</code> which will then return a
	 * <code>long</code> equal to <code>v.</code>
	 *
	 * @param v
	 *            the <code>long</code> value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 *
	 */
	public void writeLong(long v) throws IOException;

	/**
	 * Writes two bytes to the output stream to represent the value of the
	 * argument. The byte values to be written, in the order shown, are:
	 *
	 * <p>
	 * <code>
	 * <br>
	 * (byte)(0xff & (v >> 8))
	 * <br>
	 * (byte)(0xff & v)
	 * </code>
	 * <p>
	 * The bytes written by this method may be read by the
	 * <code>readShort</code> method of interface <code>DataInput,</code>
	 * which will then return a <code>short</code> equal to
	 * <code>(short)v.</code>
	 *
	 * @param v
	 *            the <code>short</code> value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeShort(int v) throws IOException;

	/**
	 * Writes two bytes of length information to the output stream, followed by
	 * the Java modified UTF representation of every character in the string
	 * <code>s</code>.
	 * <p>
	 * Each character in the string s is converted to a group of one, two, or
	 * three bytes, depending on the value of the character.
	 * <p>
	 * If a character c is in the range <code>&#92;u0001</code> through
	 * <code>&#92;u007f,</code> it is represented by one byte:
	 * <p>
	 * <code>(byte)c</code> If a character <code>c</code> is
	 * <code>&#92;u0000</code> or is in the range <code>&#92;u0080</code> through
	 * <code>&#92;u07ff,</code> then it is represented by two bytes, to be written
	 * in the order shown:
	 * <p>
	 * <p>
	 * <code>
	 * <br>
	 *  (byte)(0xc0 | (0x1f & (c >> 6)))
	 * <br>
	 *  (byte)(0x80 | (0x3f & c))
	 * </code>
	 * <p>
	 * If a character <code>c</code> is in the range <code>&#92;u0800</code>
	 * through <code>&#92;uffff,</code> then it is represented by three bytes, to
	 * be written in the order shown:
	 * <p>
	 * <p>
	 * <code>
	 *  (byte)(0xe0 | (0x0f & (c >> 12)))
	 * <br>
	 *  (byte)(0x80 | (0x3f & (c >>  6)))
	 * <br>
	 *  (byte)(0x80 | (0x3f & c))
	 * </code>
	 * <p>
	 * First, the total number of bytes needed to represent all the characters
	 * of <code>s</code> is calculated. If this number is larger than
	 * <code>65535,</code> then a <code>UTFDataFormatException</code> is
	 * thrown. Otherwise, this <code>length</code> is written to the output
	 * stream in exactly the manner of the <code>writeShort</code> method;
	 * after this, the one-, two-, or three-byte representation of each
	 * character in the string <code>s</code> is written.
	 *
	 * The bytes written by this method may be read by the <code>readUTF</code>
	 * method of interface <code>DataInput,</code> which will then return a
	 * <code>String</code> equal to <code>s.</code>
	 *
	 * @param s
	 *            the string value to be written.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void writeUTF(String s) throws IOException;
}

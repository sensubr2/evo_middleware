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

package java.lang;

/**
 * 
 * A string buffer implements a mutable sequence of characters.
 * 
 */

public final class StringBuffer {
	private char[] data;
	private int count;

	/**
	 * Constructs a string buffer with no characters in it and an initial
	 * capacity of 16 characters.
	 */
	public StringBuffer() {
		this(16);
	}

	/**
	 * Constructs a string buffer with no characters in it and an initial
	 * capacity specified by the <code>cap</code> argument.
	 * 
	 * @param cap
	 *            the initial capacity.
	 */
	public StringBuffer(int cap) {
		data = new char[cap];
	}

	/**
	 * Constructs a string buffer so that it represents the same sequence of
	 * characters as the string argument; in other words, the initial contents
	 * of the string buffer is a copy of the argument string. The initial
	 * capacity of the string buffer is <code>16</code> plus the length of the
	 * string argument.
	 * 
	 * @param s
	 *            the initial contents of the buffer.
	 */
	public StringBuffer(String s) {
		this(s.length() + 16);
		append(s);
	}

	/**
	 * Appends the string representation of the <code>boolean</code> argument
	 * to the string buffer.
	 * <p>
	 * The argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * appended to this string buffer.
	 * 
	 * @param b
	 *            a <code>boolean.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public StringBuffer append(boolean b) {
		return append(String.valueOf(b));
	}

	/**
	 * Appends the string representation of the <code>char</code> argument to
	 * the string buffer.
	 * <p>
	 * The argument is appended to the contents of this string buffer. The
	 * length of this string buffer increases by <code>1.</code>
	 * 
	 * @param c
	 *            a <code>char.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public synchronized StringBuffer append(char c) {
		ensureCapacity(count + 1);
		data[count] = c;
		++count;
		return this;
	}

	/**
	 * Appends the string representation of the <code>int</code> argument to
	 * the string buffer.
	 * <p>
	 * The argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * appended to this string buffer.
	 * 
	 * @param i
	 *            an <code>int.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public StringBuffer append(int i) {
		return append(String.valueOf(i));
	}

	/**
	 * Appends the string representation of the <code>long</code> argument to
	 * the string buffer.
	 * <p>
	 * The argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * appended to this string buffer.
	 * 
	 * @param l
	 *            a <code>long.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public StringBuffer append(long l) {
		return append(String.valueOf(l));
	}

	/**
	 * Appends the string representation of the <code>Object</code> argument
	 * to the string buffer.
	 * <p>
	 * The argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * appended to this string buffer.
	 * 
	 * @param o
	 *            an <code>Object.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public StringBuffer append(Object o) {
		return append(String.valueOf(o));
	}

	/**
	 * Appends the string to this string buffer.
	 * <p>
	 * The characters of the <code>String</code> argument are appended, in
	 * order, to the contents of this string buffer, increasing the length of
	 * this string buffer by the length of the argument. If <code>str</code>
	 * is <code>null,</code> then the four characters <code>"null"</code>
	 * are appended to this string buffer.
	 * <p>
	 * Let <code>n</code> be the length of the old character sequence, the one
	 * contained in the string buffer just prior to execution of the
	 * <code>append</code> method. Then the character at index <code>k</code>
	 * in the new character sequence is equal to the character at index
	 * <code>k</code> in the old character sequence, if <code>k</code> is
	 * less than <code>n;</code> otherwise, it is equal to the character at
	 * index <code>k-n</code> in the argument <code>s.</code> <br>
	 * 
	 * @param s
	 *            a <code>String.</code>
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public synchronized StringBuffer append(String s) {
		if (s == null) {
			s = "null";
		}
		int strLen = s.length();
		ensureCapacity(count + strLen);
		s.getChars(0, strLen, data, count);
		count += strLen;
		return this;
	}

	/**
	 * Appends the string representation of the <code>char</code> array
	 * argument to this string buffer.
	 * <p>
	 * The characters of the array argument are appended, in order, to the
	 * contents of this string buffer. The length of this string buffer
	 * increases by the length of the argument.
	 * <p>
	 * The overall effect is exactly as if the argument were converted to a
	 * string by the method <A
	 * HREF="../../java/lang/String.html#valueOf(char[])"><code>String.valueOf(char[])</code></A>
	 * and the characters of that string were then <A
	 * HREF="../../java/lang/StringBuffer.html#append(java.lang.String)"><code>appended</code></A>
	 * to this StringBuffer object. <br>
	 * 
	 * @param charArray
	 *            the characters to be appended.
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public StringBuffer append(char[] charArray) {
		return append(charArray, 0, charArray.length);
	}

	/**
	 * Appends the string representation of the <code>char</code> array
	 * argument to this string buffer.
	 * <p>
	 * Characters of the character array <code>charArray</code>, starting at
	 * index <code>offset</code>, are appended, in order, to the contents of
	 * this string buffer. The length of this string buffer increases by the
	 * value of <code>len.</code>
	 * <p>
	 * The overall effect is exactly as if the argument were converted to a
	 * string by the method <A HREF="../../java/lang/String.html#valueOf(char[],
	 * int, int)"><code>String.valueOf(char[])</code></A> and the characters
	 * of that string were then <A
	 * HREF="../../java/lang/StringBuffer.html#append(java.lang.String)"><code>appended</code></A>
	 * to this StringBuffer object. <br>
	 * 
	 * @param charArray
	 *            the characters to be appended.
	 * @param offset
	 *            the index of the first character to append.
	 * @param len
	 *            the number of characters to append.
	 * @return a reference to this <code>StringBuffer.</code>
	 */
	public synchronized StringBuffer append(char[] charArray, int offset,
			int len) {
		ensureCapacity(count + len);
		System.arraycopy(charArray, offset, data, count, len);
		count += len;
		return this;
	}

	/**
	 * Returns the current capacity of the String buffer. The capacity is the
	 * amount of storage available for newly inserted characters; beyond which
	 * an allocation will occur.
	 * 
	 * @return the current capacity of this string buffer.
	 */
	public synchronized int capacity() {
		return data.length;
	}

	/**
	 * The specified character of the sequence currently represented by the
	 * string buffer, as indicated by the index argument, is returned. The first
	 * character of a string buffer is at index 0, the next at index 1, and so
	 * on, for array indexing. <br>
	 * The index argument must be greater than or equal to 0, and less than the
	 * length of this string buffer. <br>
	 * 
	 * @param index
	 *            the index of the desired character.
	 * @return the character at the specified index of this string buffer.
	 * @throws ArrayIndexOutOfBoundsException
	 *             if <code>index</code> is negative or greater than or equal
	 *             to length of buffer.
	 * @see <A HREF="../../java/lang/StringBuffer.html#length()"><code>length()</code></A>
	 */
	public synchronized char charAt(int index) {
		if (index >= count)
			throw new ArrayIndexOutOfBoundsException();
		return data[index];
	}

	/**
	 * Removes the characters in a substring of this <code>StringBuffer</code>.
	 * The substring begins at the specified <code>start</code> and extends to
	 * the character at index <code>end - 1</code> or to the end of the
	 * <code>StringBuffer</code> if no such character exists. If
	 * <code>start</code> is equal to <code>end,</code> no changes are made.
	 * 
	 * @param start
	 *            The beginning index, inclusive.
	 * @param end
	 *            The ending index, exclusive.
	 * @return This string buffer.
	 * @throws StringIndexOutOfBoundsException
	 *             if <code>start</code> is negative, greater than
	 *             <code>length(),</code> or greater than <code>end.</code>
	 */
	public synchronized StringBuffer delete(int start, int end) {
		int len;
		if ((start < 0) || (start > count) || (start > end)) {
			throw new StringIndexOutOfBoundsException();
		}
		if (end >= count) {
			count = start;
		} else {
			len = end - start;
			if (len > 0) {
				System.arraycopy(data, end, data, start, (count - end));
				count -= len;
			}
		}
		return this;
	}

	/**
	 * Removes the character at the specified position in this
	 * <code>StringBuffer</code> (shortening the <code>StringBuffer</code>
	 * by one character).
	 * 
	 * @param index
	 *            Index of character to remove.
	 * @return This string buffer.
	 * @throws StringIndexOutOfBoundsException
	 *             if <code>index</code> is negative, greater than or equal to
	 *             <code>length().</code>
	 */
	public StringBuffer deleteCharAt(int index) {
		if ((index < 0) || (index >= count)) {
			throw new StringIndexOutOfBoundsException();
		}
		System.arraycopy(data, index+1, data, index, 
							(count - index - 1));
		--count;
		return this;
	}

	/**
	 * Ensures that the capacity of the buffer is at least equal to the
	 * specified minimum. If the current capacity of this string buffer is less
	 * than the argument, then a new internal buffer is allocated with greater
	 * capacity. The new capacity is the larger of: <br>
	 * <li>The <code>cap</code> argument.
	 * <li>Twice the old capacity, plus <code>2.</code> <br>
	 * If the <code>cap</code> argument is nonpositive, this method takes no
	 * action and simply returns.
	 * 
	 * @param cap
	 *            the minimum desired capacity.
	 */
	public synchronized void ensureCapacity(int cap) {
		if (cap <= data.length)
			return;

		int dblcap = 2 * data.length + 2;
		if (cap < dblcap)
			cap = dblcap;

		char[] tmp = new char[cap];
		System.arraycopy(data, 0, tmp, 0, count);
		data = tmp;
	}

	/**
	 * Characters are copied from this string buffer into the destination
	 * character array <code>dst</code>. The first character to be copied is
	 * at index <code>srcBegin;</code> the last character to be copied is at
	 * index <code>srcEnd-1.</code> The total number of characters to be
	 * copied is <code>srcEnd-srcBegin.</code> The characters are copied into
	 * the subarray of <code>dst</code> starting at index
	 * <code>dstBegin</code> and ending at index:
	 * <p>
	 * 
	 * <pre><code>
	 * dstbegin + (srcEnd - srcBegin) - 1
	 * </code></pre>
	 * 
	 * @param srcBegin
	 *            start copying at this offset in the string buffer.
	 * @param srcEnd
	 *            stop copying at this offset in the string buffer.
	 * @param dst
	 *            the array to copy the data into.
	 * @param dstBegin
	 *            offset into <code>dst.</code>
	 * @throws IndexOutOfBoundsException
	 *             if any of the following is <code>true:</code> <br>
	 *             <li>the <code>srcBegin</code> argument is greater than the
	 *             <code>srcEnd</code> argument.
	 *             <li><code>srcEnd</code> is greater than
	 *             <code>this.length(),</code> the current length of this
	 *             string buffer.
	 * 
	 */
	public synchronized void getChars(int srcBegin, int srcEnd, char[] dst,
			int dstBegin) {
		if (srcBegin > srcEnd || srcEnd > count)
			throw new IndexOutOfBoundsException();

		System.arraycopy(data, srcBegin, dst, dstBegin, srcEnd - srcBegin);
	}

	/**
	 * Inserts the string representation of the <code>boolean</code> argument
	 * into this string buffer.
	 * <p>
	 * The second argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * inserted into this string buffer at the indicated offset.
	 * <p>
	 * The offset argument must be greater than or equal to <code>0,</code>
	 * and less than or equal to the length of this string buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param b
	 *            a <code>boolean.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public StringBuffer insert(int offset, boolean b) {
		return insert(offset, String.valueOf(b));
	}

	/**
	 * Inserts the string representation of the <code>char</code> argument
	 * into this string buffer.
	 * <p>
	 * The second argument is inserted into the contents of this string buffer
	 * at the position indicated by <code>offset.</code> The length of this
	 * string buffer increases by one.
	 * <p>
	 * The overall effect is exactly as if the argument were converted to a
	 * string by the method <code>String.valueOf(char)</code> and the
	 * character in that string were then inserted into this
	 * <code>StringBuffer</code> object at the position indicated by
	 * <code>offset.</code>
	 * <p>
	 * The <code>offset</code> argument must be greater than or equal to
	 * <code>0,</code> and less than or equal to the length of this
	 * <code>string</code> buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param c
	 *            a <code>char.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public StringBuffer insert(int offset, char c) {
		return insert(offset, String.valueOf(c));
	}

	/**
	 * Inserts the string representation of the <code>char</code> array
	 * argument into this string buffer.
	 * <p>
	 * The characters of the array argument are inserted into the contents of
	 * this string buffer at the position indicated by <code>offset.</code>
	 * The length of this string buffer increases by the length of the argument.
	 * <p>
	 * The overall effect is exactly as if the argument were converted to a
	 * string by the method <code>String.valueOf(char)</code> and the
	 * character in that string were then inserted into this
	 * <code>StringBuffer</code> object at the position indicated by
	 * <code>offset.</code>
	 * 
	 * @param offset
	 *            the offset.
	 * @param charArray
	 *            a character array.
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public synchronized StringBuffer insert(int offset, char[] charArray) {
		int arrLen = charArray.length;

		if (offset < 0 || offset > count)
			throw new StringIndexOutOfBoundsException(offset);

		ensureCapacity(count + arrLen);
		System.arraycopy(data, offset, data, offset + arrLen, count - offset);
		System.arraycopy(charArray, 0, data, offset, arrLen);
		count += arrLen;
		return this;
	}

	/**
	 * Inserts the string representation of the second <code>int</code>
	 * argument into this string buffer.
	 * <p>
	 * The second argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * inserted into this string buffer at the indicated <code>offset.</code>
	 * <p>
	 * The offset argument must be greater than or equal to <code>0,</code>
	 * and less than or equal to the length of this string buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param i
	 *            an <code>int.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public StringBuffer insert(int offset, int i) {
		return insert(offset, String.valueOf(i));
	}

	/**
	 * Inserts the string representation of the second <code>long</code>
	 * argument into this string buffer.
	 * <p>
	 * The second argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * inserted into this string buffer at the indicated <code>offset.</code>
	 * <p>
	 * The offset argument must be greater than or equal to <code>0,</code>
	 * and less than or equal to the length of this string buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param l
	 *            a <code>long.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public StringBuffer insert(int offset, long l) {
		return insert(offset, String.valueOf(l));
	}

	/**
	 * Inserts the string into this string buffer.
	 * <p>
	 * The characters of the <code>String</code> argument are inserted, in
	 * order, into this string buffer at the indicated offset, moving up any
	 * characters originally above that position and increasing the length of
	 * this string buffer by the length of the argument. If <code>s</code> is
	 * <code>null,</code> then the four characters <code>"null"</code> are
	 * inserted into this string buffer.
	 * <p>
	 * The character at index <i><code>k</code></i> in the new character
	 * sequence is equal to:
	 * <li>the character at index <code>k</code> in the old character
	 * sequence, if <code>k</code> is less than <code>offset</code>
	 * <li>the character at index <code>k-offset</code> in the argument
	 * <code>s,</code> if <code>k</code> is not less than
	 * <code>offset</code> but is less than <code>offset+s.length()</code>
	 * <li>the character at index <code>k-s.length()</code> in the old
	 * character sequence, if <code>k</code> is not less than
	 * <code>offset+s.length()</code>
	 * <p>
	 * The offset argument must be greater than or equal to <code>0,</code>
	 * and less than or equal to the length of this string buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param s
	 *            a <code>String.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 * @throws StringIndexOutOfBoundsException
	 *             if <code>offset</code> is invalid.
	 */
	public synchronized StringBuffer insert(int offset, String s) {
		if (offset < 0 || offset > count)
			throw new StringIndexOutOfBoundsException(offset);

		int strLen = s.length();
		ensureCapacity(count + strLen);
		System.arraycopy(data, offset, data, offset + strLen, count - offset);
		s.getChars(0, strLen, data, offset);
		count += strLen;
		return this;
	}

	/**
	 * Inserts the string representation of the <code>Object</code> argument
	 * into this string buffer.
	 * <p>
	 * The second argument is converted to a string as if by the method
	 * <code>String.valueOf,</code> and the characters of that string are then
	 * inserted into this string buffer at the indicated <code>offset.</code>
	 * <p>
	 * The offset argument must be greater than or equal to <code>0,</code>
	 * and less than or equal to the length of this string buffer.
	 * 
	 * @param offset
	 *            the offset.
	 * @param o
	 *            an <code>Object.</code>
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public StringBuffer insert(int offset, Object o) {
		return insert(offset, String.valueOf(o));
	}

	/**
	 * Returns the length (character count) of this string buffer.
	 * 
	 * @return the length of the sequence of characters currently represented by
	 *         this string buffer.
	 */
	public synchronized int length() {
		return count;
	}

	/**
	 * The character sequence contained in this string buffer is replaced by the
	 * reverse of the sequence.
	 * <p>
	 * Let <code>n</code> be the length of the old character sequence, the one
	 * contained in the string buffer just prior to execution of the
	 * <code>reverse</code> method. Then the character at index <code>k</code>
	 * in the new character sequence is equal to the character at index
	 * <code>n-k-1</code> in the old character sequence.
	 * 
	 * @return a reference to this <code>StringBuffer</code> object.
	 */
	public synchronized StringBuffer reverse() {
		char tmp;
		for (int i = 0, j = count - 1; i < count / 2; i++, j--) {
			tmp = data[i];
			data[i] = data[j];
			data[j] = tmp;
		}
		return this;
	}

	/**
	 * The character at the specified index of this string buffer is set to
	 * <code>c</code>. The string buffer is altered to represent a new
	 * character sequence that is identical to the old character sequence,
	 * except that it contains the character ch at position <code>index.</code>
	 * <p>
	 * The index argument must be greater than or equal to <code>0,</code> and
	 * less than the length of this string buffer.
	 * 
	 * @param index
	 *            the index of the character to modify.
	 * @param c
	 *            the new character.
	 * @throws ArrayIndexOutOfBoundsException
	 *             if <code>index</code> is negative or greater than or equal
	 *             to <code>length().</code>
	 */
	public synchronized void setCharAt(int index, char c) {
		if (index >= count)
			throw new ArrayIndexOutOfBoundsException();
		data[index] = c;
	}

	/**
	 * Sets the length of this String buffer. This string buffer is altered to
	 * represent a new character sequence whose length is specified by the
	 * argument. For every nonnegative index <code>k</code> less than
	 * <code>newLength,</code> the character at index <code>k</code> in the
	 * new character sequence is the same as the character at index
	 * <code>k</code> in the old sequence if <code>k</code> is less than the
	 * length of the old character sequence; otherwise, it is the null character
	 * <code>'\u0000'.</code> In other words, if the <code>newLength</code>
	 * argument is less than the current length of the string buffer, the string
	 * buffer is truncated to contain exactly the number of characters given by
	 * the <code>newLength</code> argument.
	 * <p>
	 * If the <code>newLength</code> argument is greater than or equal to the
	 * current length, sufficient null characters <code>('\u0000')</code> are
	 * appended to the string buffer so that length becomes the
	 * <code>newLength</code> argument. The <code>newLength</code> argument
	 * must be greater than or equal to <code>0.</code>
	 * 
	 * @param newLength
	 *            the new length of the buffer.
	 * @throws StringIndexOutOfBoundsException
	 *             if the <code>newLength</code> argument is negative.
	 */
	public synchronized void setLength(int newLength) {
		if (newLength < 0) {
			throw new StringIndexOutOfBoundsException();
		} else {
			ensureCapacity(newLength);
			count = newLength;
		}
	}

	/**
	 * Converts to a string representing the data in this string buffer. A new
	 * <code>String</code> object is allocated and initialized to contain the
	 * character sequence currently represented by this string buffer. This
	 * <code>String</code> is then returned. Subsequent changes to the string
	 * buffer do not affect the contents of the <code>String.</code>
	 * <p>
	 * Implementation advice: This method can be coded so as to create a new
	 * <code>String</code> object without allocating new memory to hold a copy
	 * of the character sequence. Instead, the string can share the memory used
	 * by the string buffer. Any subsequent operation that alters the content or
	 * capacity of the string buffer must then make a copy of the internal
	 * buffer at that time. This strategy is effective for reducing the amount
	 * of memory allocated by a string concatenation operation when it is
	 * implemented using a string buffer.
	 * 
	 * @return a string representation of the string buffer.
	 */
	public synchronized String toString() {
		return new String(data, 0, count);
	}
}

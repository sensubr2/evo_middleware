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

import java.io.UnsupportedEncodingException;

/**
 * 
 * The String class represents character strings.
 * 
 */

public final class String {
	private static final String emptyStr = new String();

	/* private methods */

	/*
	 * Checks for supported encoding (currently only ASCII)
	 */
	private byte[] checkEncoding(byte[] bytes, String enc)
			throws UnsupportedEncodingException {
		if (!(enc.equals("ASCII") || enc.equals("ISO8859_1")
				|| enc.equals("8859_1") || enc.equals("DVB")))
			throw new UnsupportedEncodingException("Unsupported encoding "
					+ enc);
		return bytes;
	}

	private void setBytes(String enc, byte[] bytes, int off, int len) {
		if (enc.equals("DVB")) {
			setBytesDVB(bytes, off, len);
		} else {
			setBytes(bytes, off, len);
		}
	}

	// Quick version of charAt, which throws no exception
	private native int getChar(int index);

	// Quick version of getChars which does no bounds checking
	private native void getCharsSafe(int startIndex, int endIndex, char[] dest,
			int destIndex);

	// Returns a substring, with no bounds checking
	private native String getString(int beginIndex, int endIndex);

	// initialize strings from byte/char arrays or string
	private native void setBytesDVB(byte[] bytes, int off, int len);
	private native void setBytesUnicode(byte[] bytes, int off, int len);
	private native void setBytes(byte[] bytes, int off, int len);

	private native void setChars(Object obj, int off, int len);

	/**
	 * Initializes a newly created <code>String</code> object so that it
	 * represents an empty character sequence. Note that use of this constructor
	 * is unnecessary since Strings are immutable.
	 */
	public String() {
	}

	/**
	 * Constructs a new <code>String</code> by decoding the specified array of
	 * bytes using the platform's default charset. The length of the new
	 * <code>String</code> is a function of the charset, and hence may not be
	 * equal to the length of the byte array.
	 * <p>
	 * The behavior of this constructor when the given bytes are not valid in
	 * the default charset is unspecified. The CharsetDecoder class should be
	 * used when more control over the decoding process is required.
	 * </p>
	 * 
	 * @param <code>bytes</code> the bytes to be decoded into characters
	 */
	public String(byte[] bytes) {
		setBytes(bytes, 0, bytes.length);
	}

	/**
	 * Constructs a new <code>String</code> by decoding the specified subarray
	 * of bytes using the platform's default charset. The length of the new
	 * <code>String</code> is a function of the charset, and hence may not be
	 * equal to the length of the subarray.
	 * <p>
	 * The behavior of this constructor when the given bytes are not valid in
	 * the default charset is unspecified. The CharsetDecoder class should be
	 * used when more control over the decoding process is required.
	 * </p>
	 * 
	 * @param bytes
	 *            the bytes to be decoded into characters
	 * @param offset
	 *            the index of the first byte to decode
	 * @param length
	 *            the number of bytes to decode
	 * @throws IndexOutOfBoundsException
	 *             if the offset and the length arguments index characters
	 *             outside the bounds of the bytes array
	 */
	public String(byte[] bytes, int offset, int count) {
		/* checks are designed to avoid overflow */
		if (offset < 0 || count < 0 || count > bytes.length - offset)
			throw new IndexOutOfBoundsException();
		setBytes(bytes, offset, count);
	}

	/**
	 * Constructs a new <code>String</code> by decoding the specified subarray
	 * of bytes using the specified charset. The length of the new
	 * <code>String</code> is a function of the charset, and hence may not be
	 * equal to the length of the subarray.
	 * <P>
	 * The behavior of this constructor when the given bytes are not valid in
	 * the given charset is unspecified. The CharsetDecoder class should be used
	 * when more control over the decoding process is required.
	 * </P>
	 * 
	 * @param bytes
	 *            the bytes to be decoded into characters
	 * @param offset
	 *            the index of the first byte to decode
	 * @param length
	 *            the number of bytes to decode
	 * @param enc
	 *            the name of a supported charset
	 * 
	 */
    public String(byte[] bytes, int offset, int count, String enc)
           throws UnsupportedEncodingException
    {
		/* checks are designed to avoid overflow */
		if(offset < 0 || count < 0 || count > bytes.length - offset)
			throw new IndexOutOfBoundsException();
	if(enc.equals("UNICODE"))
		{
		setBytesUnicode(bytes, offset, count);
		}
	else
		{
       setBytes(enc, checkEncoding(bytes, enc), offset, count);
		}
    }
	/**
	 * Constructs a new <code>String</code> by decoding the specified array of
	 * bytes using the specified charset. The length of the new
	 * <code>String</code> is a function of the charset, and hence may not be
	 * equal to the length of the byte array.
	 * <P>
	 * The behavior of this constructor when the given bytes are not valid in
	 * the given charset is unspecified. The CharsetDecoder class should be used
	 * when more control over the decoding process is required.
	 * </P>
	 * 
	 * @param bytes
	 *            the bytes to be decoded into characters
	 * @param enc
	 *            the name of a supported charset
	 */
	public String(byte[] bytes, String enc) throws UnsupportedEncodingException {
		setBytes(enc, checkEncoding(bytes, enc), 0, bytes.length);
	}

	/**
	 * Allocates a new <code>String</code> so that it represents the sequence
	 * of characters currently contained in the character array argument. The
	 * contents of the character array are copied; subsequent modification of
	 * the character array does not affect the newly created string.
	 * 
	 * @param value
	 *            the initial value of the string.
	 */
	public String(char[] value) {
		setChars(value, 0, value.length);
	}

	/**
	 * Allocates a new <code>String</code> that contains characters from a
	 * subarray of the character array argument. The <code>offset</code>
	 * argument is the index of the first character of the subarray and the
	 * <code>count</code> argument specifies the length of the subarray. The
	 * contents of the subarray are copied; subsequent modification of the
	 * character array does not affect the newly created string.
	 * 
	 * @param value
	 *            array that is the source of characters.
	 * @param offset
	 *            the initial offset.
	 * @param length
	 *            the length.
	 * @throws IndexOutOfBoundsException
	 *             if the offset and count arguments index characters outside
	 *             the bounds of the value array.
	 */
	public String(char[] value, int offset, int count) {
		/* checks are designed to avoid overflow */
		if (offset < 0 || count < 0 || count > value.length - offset)
			throw new IndexOutOfBoundsException();
		setChars(value, offset, count);
	}

	/**
	 * Initializes a newly created <code>String</code> object so that it
	 * represents the same sequence of characters as the argument; in other
	 * words, the newly created string is a copy of the argument string. Unless
	 * an explicit copy of <code>original</code> is needed, use of this
	 * constructor is unnecessary since Strings are immutable.
	 * 
	 * @param original
	 *            a String.
	 */
	public String(String value) {
		setChars(value, 0, value.length());
	}

	/**
	 * Allocates a new string that contains the sequence of characters currently
	 * contained in the string buffer argument. The contents of the string
	 * buffer are copied; subsequent modification of the string buffer does not
	 * affect the newly created string.
	 * 
	 * @param buffer
	 *            a StringBuffer.
	 */
	public String(StringBuffer buffer) {
		this(buffer.toString());
	}

	/**
	 * Returns the character at the specified index. An index ranges from
	 * <code> 0</code> to <code>length() - 1</code>. The first character of
	 * the sequence is at index <code>0</code>, the next at index
	 * <code>1</code>, and so on, as for array indexing.
	 * 
	 * @param index
	 *            the index of the character.
	 * @return the character at the specified index of this string. The first
	 *         character is at index <code>0</code>.
	 * @throws IndexOutOfBoundsException
	 *             if the index argument is negative or not less than the length
	 *             of this string.
	 */

	public char charAt(int index) {
		int ch = getChar(index);
		if (ch == -1)
			throw new IndexOutOfBoundsException();
		return (char) ch;
	}

	/**
	 * Compares two strings lexicographically. The comparison is based on the
	 * Unicode value of each character in the strings.
	 * 
	 * @param str
	 *            the <code>String</code> to be compared.
	 * @return the value <code>0</code> if the argument string is equal to
	 *         this string; a value less than <code>0</code> if this string is
	 *         lexicographically less than the string argument; and a value
	 *         greater than <code>0</code> if this string is lexicographically
	 *         greater than the string argument.
	 */
	public native int compareTo(String str);

	/**
	 * Concatenates the specified string to the end of this string.
	 * <p>
	 * If the length of the argument string is <code>0</code>, then this
	 * <code>String</code> object is returned. Otherwise, a new
	 * <code>String</code> object is created, representing a character
	 * sequence that is the concatenation of the character sequence represented
	 * by this <code>String</code> object and the character sequence
	 * represented by the argument string.
	 * </p>
	 * 
	 * @param str
	 *            the <code>String</code> that is concatenated to the end of
	 *            this <code>String.</code>
	 * @return a string that represents the concatenation of this object's
	 *         characters followed by the string argument's characters.
	 */
	public String concat(String str) {
		if (str.length() == 0)
			return this;
		if (length() == 0)
			return str;

		return this + str;
	}

	/**
	 * Tests if this string ends with the specified suffix.
	 * 
	 * @param <code>suffix</code> - the suffix.
	 * @return <code>true </code> if the character sequence represented by the
	 *         argument is a suffix of the character sequence represented by
	 *         this object; <code>false </code> otherwise. Note that the result
	 *         will be <code></code>true if the argument is the empty string
	 *         or is equal to this <code>String</code> object as determined by
	 *         the <code>equals(Object)</code> method.
	 */
	public boolean endsWith(String suffix) {
		int slen = suffix.length();
		return regionMatches(false, length() - slen, suffix, 0, slen);
	}

	/**
	 * Compares this string to the specified object. The result is
	 * <code>true</code> if and only if the argument is not <code>null</code>
	 * and is a <code>String</code> object that represents the same sequence
	 * of characters as this object.
	 * 
	 * @param anObject
	 *            the object to compare this String against.
	 * @return <code>true</code> if the String are equal; <code>false</code>
	 *         otherwise.
	 */
	public boolean equals(Object obj) {
		if (obj instanceof String) {
			String s = (String) obj;
			int len = length();
			if (s.length() == len)
				return regionMatches(false, 0, s, 0, len);
		}
		return false;
	}

	/**
	 * Encodes this <code>String</code> into a sequence of bytes using the
	 * platform's default charset, storing the result into a new byte array.
	 * 
	 * @return The resultant byte array
	 */
	public native byte[] getBytes();

	/**
	 * Encodes this <code>String</code> into a sequence of bytes using the
	 * named charset, storing the result into a new byte array.
	 * <p>
	 * The behavior of this method when this string cannot be encoded in the
	 * given charset is unspecified. The CharsetEncoder class should be used
	 * when more control over the encoding process is required.
	 * </p>
	 * 
	 * @param enc
	 *            the name of a supported charset
	 * @return The resultant byte array
	 * @throws UnsupportedEncodingException
	 *             If the named charset is not supported
	 */	
public byte[] getBytes(String enc) throws UnsupportedEncodingException {
		checkEncoding(null, enc);
		return getBytes();
	}

	/**
	 * Copies characters from this string into the destination character array.
	 * <p>
	 * The first character to be copied is at index srcBegin; the last character
	 * to be copied is at index srcEnd-1 (thus the total number of characters to
	 * be copied is srcEnd-srcBegin). The characters are copied into the
	 * subarray of dst starting at index dstBegin and ending at index:
	 * </p>
	 * dstbegin + (srcEnd-srcBegin) - 1
	 * 
	 * @param startIndex
	 *            index of the first character in the string to copy.
	 * @param endIndex
	 *            index after the last character in the string to copy.
	 * @param dest
	 *            the destination array.
	 * @param destIndex
	 *            the start offset in the destination array.
	 *            IndexOutOfBoundsException - If any of the following is true:
	 * 
	 * @throws IndexOutOfBoundsException
	 *             If any of the following is true: srcBegin is negative.
	 *             srcBegin is greater than srcEnd srcEnd is greater than the
	 *             length of this string dstBegin is negative
	 *             dstBegin+(srcEnd-srcBegin) is larger than dst.length
	 */

	public void getChars(int startIndex, int endIndex, char[] dest,
			int destIndex) {
		if (startIndex < 0 || startIndex > endIndex || endIndex > length()
				|| destIndex < 0
				|| (destIndex + endIndex - startIndex) > dest.length)
			throw new StringIndexOutOfBoundsException();

		getCharsSafe(startIndex, endIndex, dest, destIndex);
	}

	/**
	 * Returns a hash code for this string. The hash code for a
	 * <code>String</code> object is computed as
	 * <p>
	 * <code>	s[0]*31^(n-1) + s[1]*31^(n-2) + ... + s[n-1] </code>
	 * <code>n</code>
	 * is the length of the string.
	 * 
	 * @return a hash code value for this object.
	 */
	public native int hashCode();

	/**
	 * Returns the index within this string of the first occurrence of the
	 * specified character. If a character with value <code>ch</code> occurs
	 * in the character sequence represented by this <code>String</code>
	 * object, then the index of the first such occurrence is returned
	 * 
	 * @param ch
	 *            a character.
	 * @return the index of the first occurrence of the character in the
	 *         character sequence represented by this object, or<code>-1</code>
	 *         if the character does not occur.
	 */
	public int indexOf(int ch) {
		return indexOf(ch, 0);
	}

	/**
	 * Returns the index within this string of the first occurrence of the
	 * specified character, starting the search at the specified index.
	 * 
	 * If a character with value <code>ch</code> occurs in the character
	 * sequence represented by this <code>String </code> object at an index no
	 * smaller than <code>fromIndex</code>, then the inde x of the first such
	 * occurrence is returned
	 * 
	 * @param ch
	 *            a character.
	 * @param fromIndex
	 *            the index to start the search from.
	 * @return the index of the first occurrence of the character in the
	 *         character sequence represented by this object that is greater
	 *         than or equal to <code>fromIndex</code>, or <code>-1</code>
	 *         if the character does not occur.
	 * 
	 */
	public int indexOf(int ch, int fromIndex) {
		int len = length();
		for (int i = Math.max(fromIndex, 0); i < len; i++) {
			if (getChar(i) == ch)
				return i;
		}
		return -1;
	}

	/**
	 * Returns the index within this string of the first occurrence of the
	 * specified substring
	 * 
	 * @param str
	 *            any string.
	 * @return if the string argument occurs as a substring within this object,
	 *         then the index of the first character of the first such substring
	 *         is returned; if it does not occur as a substring, -1 is returned.
	 */
	public int indexOf(String str) {
		return indexOf(str, 0);
	}

	/**
	 * Returns the index within this string of the first occurrence of the
	 * specified substring, starting at the specified index
	 * 
	 * @param str
	 *            the substring for which to search.
	 * @param fromIndex
	 *            the index from which to start the search.
	 * @return the index within this string of the first occurrence of the
	 *         specified substring, starting at the specified index.
	 */
	public int indexOf(String str, int fromIndex) {
		int strlen = str.length();
		int max = length() - strlen;
		int i = (fromIndex < 0) ? 0 : fromIndex;

		for (; i <= max; i++) {
			if (regionMatches(false, i, str, 0, strlen)) {
				return i;
			}
		}

		return -1;
	}

	/**
	 * Returns the index within this string of the rightmost occurrence of the
	 * specified substring
	 * 
	 * @param str
	 *            the substring to search for.
	 * @return if the string argument occurs one or more times as a substring
	 *         within this object, then the index of the first character of the
	 *         last such substring is returned. If it does not occur as a
	 *         substring, -1 is returned.
	 */
	public int lastIndexOf(int ch) {
		return lastIndexOf(ch, length() - 1);
	}

	/**
	 * Returns the index within this string of the last occurrence of the
	 * specified substring, searching backward starting at the specified index
	 * 
	 * @param str
	 *            the substring to search for.
	 * @param fromIndex
	 *            the index to start the search from.
	 * @return the index within this string of the last occurrence of the
	 *         specified substring.
	 */
	public int lastIndexOf(int ch, int fromIndex) {
		for (int i = fromIndex; i >= 0; i--)
			if (getChar(i) == ch)
				return i;
		return -1;
	}

	/**
	 * Returns the length of this string.
	 * 
	 * @return the length of the sequence of characters represented by this
	 *         object.
	 */
	public native int length();

	/**
	 * Tests if two string regions are equal.
	 * <p>
	 * A substring of this <code>String</code> object is compared to a
	 * substring of the argument <code>other</code>. The result is
	 * <code>true</code> if these substrings represent character sequences
	 * that are the same, ignoring case if and only if <code>ignoreCase</code>
	 * is <code>true</code>. The substring of this <code>String</code>
	 * object to be compared begins at index <code>toffset</code> and has
	 * length <code>len</code>. The substring of <code>other</code> to be
	 * compared begins at index <code>ooffset</code> and has length
	 * <code>len</code>. The result is <code>false</code> if and only if at
	 * least one of the following is true:
	 * <li><code>toffset</code> is negative.
	 * <li><code>ooffset</code> is negative.
	 * <li><code>toffset+len</code> is greater than the length of this
	 * <code>String</code> object.
	 * <li><code>ooffset+len</code> is greater than the length of the
	 * <code>other</code> argument.
	 * <li><code>ignoreCase</code> is <code>false</code> and there is some
	 * nonnegative integer <code>k</code> less than <code>len</code> such
	 * that:
	 * <p>
	 * <code>		this.charAt(toffset+k) != other.charAt(ooffset+k)</code>
	 * <p>
	 * <li><code>ignoreCase</code> is <code>true</code> and there is some
	 * nonnegative integer <code>k</code> less than <code>len</code> such
	 * that:
	 * <p>
	 * <code>		Character.toLowerCase(this.charAt(toffset+k)) != Character.toLowerCase(other.charAt(ooffset+k)) </code>
	 * <p>
	 * and:
	 * <p>
	 * <code>		Character.toUpperCase(this.charAt(toffset+k)) != Character.toUpperCase(other.charAt(ooffset+k)) </code>
	 * 
	 * @param ignoreCase
	 *            if <code>true,</code> ignore case when comparing characters.
	 * @param toffset
	 *            the starting offset of the subregion in this string.
	 * @param other
	 *            the string argument.
	 * @param ooffset
	 *            the starting offset of the subregion in the string argument.
	 * @param len
	 *            the number of characters to compare.
	 * @return <code>true</code> if the specified subregion of this string
	 *         matches the specified subregion of the string argument;
	 *         <code>false</code> otherwise. Whether the matching is exact or
	 *         case insensitive depends on the <code>ignoreCase</code>
	 *         argument.
	 */
	public native boolean regionMatches(boolean ignoreCase, int toffset,
			String other, int ooffset, int len);

	/**
	 * Returns a new string resulting from replacing all occurrences of
	 * <code>oldChar</code> in this string with <code>newChar</code>.
	 * 
	 * @param oldChar
	 *            the old character.
	 * @param newChar
	 *            the new character.
	 * @return a string derived from this string by replacing every occurrence
	 *         of <code>oldChar</code> with newChar.
	 */
	public String replace(char oldChar, char newChar) {
		char[] carr = toCharArray();
		boolean changed = false;

		for (int i = 0; i < carr.length; i++)
			if (carr[i] == oldChar) {
				carr[i] = newChar;
				changed = true;
			}

		return changed ? new String(carr) : this;
	}

	/**
	 * Tests if this string starts with the specified prefix.
	 * 
	 * @param prefix
	 *            the prefix.
	 * 
	 * @return <code>true</code> if the character sequence represented by the
	 *         argument is a prefix of the character sequence represented by
	 *         this string; <code>false</code> otherwise. Note also that
	 *         <code>true</code> will be returned if the argument is an empty
	 *         <code>string</code> or is equal to this String object as
	 *         determined by the <code>equals(Object)</code> method.
	 */
	public boolean startsWith(String prefix) {
		return startsWith(prefix, 0);
	}

	/**
	 * Tests if this string starts with the specified prefix.
	 * 
	 * @param prefix
	 *            the prefix
	 * @return <code>true</code> if the character sequence represented by the
	 *         argument is a prefix of the character sequence represented by
	 *         this string; <code>false</code> otherwise. Note also that
	 *         <code>true</code> will be returned if the argument is an empty
	 *         string or is equal to this <code>String</code> object as
	 *         determined by the <code>equals(Object)</code> method.
	 */

	public boolean startsWith(String prefix, int toffset) {
		return regionMatches(false, toffset, prefix, 0, prefix.length());
	}

	/**
	 * Returns a new string that is a substring of this string. The substring
	 * begins with the character at the specified index and extends to the end
	 * of this string.
	 * 
	 * @param beginIndex
	 *            the beginning index, inclusive
	 * @return the specified substring
	 * @throws IndexOutOfBoundsException
	 *             if beginIndex is negative or larger than the length of this
	 *             String object.
	 */
	public String substring(int beginIndex) {
		return substring(beginIndex, length());
	}

	/**
	 * Returns a new string that is a substring of this string. The substring
	 * begins at the specified <code>beginIndex</code> and extends to the
	 * character at <code>index endIndex - 1</code>. Thus the length of the
	 * substring is <code>endIndex-beginIndex</code>.
	 * 
	 * @param beginIndex
	 *            the beginning index, inclusive.
	 * @param endIndex
	 *            the ending index, exclusive.
	 */
	public String substring(int beginIndex, int endIndex) {
		int len = length();

		if (beginIndex < 0 || beginIndex > endIndex || endIndex > len)
			throw new StringIndexOutOfBoundsException();

		if (beginIndex == 0 && endIndex == len)
			return this;
		else if (beginIndex == endIndex)
			return emptyStr;

		return getString(beginIndex, endIndex);
	}

	/**
	 * Converts this string to a new character array.
	 * 
	 * @return a newly allocated character array whose length is the length of
	 *         this string and whose contents are initialized to contain the
	 *         character sequence represented by this string.
	 */
	public char[] toCharArray() {
		char[] carr = new char[length()];
		getCharsSafe(0, carr.length, carr, 0);
		return carr;
	}

	/**
	 * Converts all of the characters in this <code>String</code> to lower
	 * case using the rules of the default locale. This is equivalent to calling
	 * <code>toLowerCase(Locale.getDefault()).</code>
	 * 
	 * @return the <code>String</code>, converted to lowercase.
	 */
	public String toLowerCase()
	{
		char[] carr = toCharArray();

		for (int i = 0; i < carr.length; i++)
		{
			int page = (int)(carr[i] >> 8);

			switch(page)
			{
				case 0:
					carr[i] = page0ToLower(carr[i]);
					break;
					
				case 1:
					carr[i] = page1ToLower(carr[i]);
					break;

				case 4:
					carr[i] = page4ToLower(carr[i]);
					break;
			}
		}

		return new String(carr);
	}


	private char page0ToLower(char ch)
	{
		if (ch >= 'A' && ch <= 'Z')
		{
			ch = (char) ('a' + ch - 'A');
		}
		else
		{
			int unicod = (int)ch;

			if((unicod >= 0x00C0) && (unicod <= 0x00CF))
			{
				unicod = unicod+32;
			}
			else if((unicod >= 0x00D0) && (unicod <= 0x00DF))
			{
				switch(unicod)
				{
					case 0x00D0:
					case 0x00D7:
					case 0x00DF:
						break;
					default:
						unicod = unicod+32;
				}
			}

			ch = (char)unicod;
		}
		
		return ch;
	}


/* for unicode in the range 0100-01FF, using the following method:
	each unicode character is represented by 2 bits
	00 - no conversion required
	11 - upper case character, can be converted to lower case
	01 - lower case character, can be converted to upper case

	An int array is used to store the map data(hash) with each array element 
	holding data for each row of 16 characters.
	Eg: page_data[0] = 0xDDDDDDDD, i.e., 11011101110111011101110111011101 

	data for each unicode is extracted to check if case conversion is required
*/
static int[] page_data = {0xDDDDDDDD, 0xDDDDDDDD, 0xDDDDDDDD, 0xDDDD3777, 
                                       0x77774DDD, 0xDDDDDDDD, 0xDDDDDDDD, 0xDDDD3774, 
				           0x0DD34340, 0x3400D034, 0xDDD340D3, 0x4374D000, 
				           0x0034D377, 0x7777774D, 0xDDDDDDDD, 0xDD0DDDD};


private char page1ToLower(char ch)
	{
		int unicod = (int)ch;

		int row = (unicod >> 4) & 0xF;

		int row_data = page_data[row];

		int  indexing_data = unicod & 0x000F;

		/*int hash_value = row_data << (indexing_data*2);
		hash_value = (hash_value >> 30)&0x03;*/
		int hash_value = row_data >> (30 - (indexing_data*2)) &0x03;

		if((hash_value & 0x03) == 0x03)
		{
			unicod = unicod+1;
		}

		return (char)unicod;
	}
	

	private char page2ToLower(char ch)
	{
		int unicod = (int)ch;

		if((unicod >= 0x0200) && (unicod <= 0x0233))
		{
			switch(unicod)
			{
				case 0x0220:
				case 0x0221:
					break;
				default:
					if((unicod & 0x1) != 0x0001)
					{
						unicod = unicod+1;
					}
					break;
			}
		}

		return (char)unicod;
	}

	

	private char page4ToLower(char ch)
	{
		int unicod = (int)ch;

		if((unicod >= 0x0400) && (unicod <= 0x040F))
		{
			unicod = unicod + 80;
		}
		else if((unicod >= 0x0410) && (unicod <= 0x042F))
		{
			unicod = unicod + 32;
		}
		else if((unicod >= 0x0460) && (unicod <= 0x04FF))
		{
			switch(unicod)
			{
				case 0x0482:
				case 0x0483:
				case 0x0484:
				case 0x0485:
				case 0x0486:
				case 0x0487:
				case 0x0488:
				case 0x0489:
				case 0x04C0:
				case 0x04CF:
					break;
				default:
					if((unicod >= 0x04C1) && (unicod <= 0x04CE))
					{
						if((unicod & 0x1) == 0x0001)
						{
							unicod = unicod+1;
						}
					}
					else
					{
						if((unicod & 0x1) == 0x0)
						{
							unicod = unicod+1;
						}
					}
			}
		}
		
		ch = (char)unicod;

		return ch;
	}





	  

	/**
	 * This object (which is already a string!) is itself returned.
	 * 
	 * @return the string itself.
	 */
	public String toString() {
		return this;
	}

	/**
	 * Converts all of the characters in this String to upper case using the
	 * rules of the default locale. This method is equivalent to
	 * toUpperCase(Locale.getDefault()).
	 * 
	 * @return the <code>String</code>, converted to uppercase.
	 */
	public String toUpperCase()
	{
		char[] carr = toCharArray();

		for (int i = 0; i < carr.length; i++)
		{
			int page = (int)(carr[i] >> 8);

			switch(page)
			{
				case 0:
					carr[i] = page0ToUpper(carr[i]);
					break;
					
				case 1:
					carr[i] = page1ToUpper(carr[i]);
					break;

				case 2:
					carr[i] = page2ToUpper(carr[i]);
					break;	

				case 4:
					carr[i] = page4ToUpper(carr[i]);
					break;
			}
		}

		return new String(carr);
	}


	private char page0ToUpper(char ch)
	{
		
		if (ch >= 'a' && ch <= 'z')
		{
			ch = (char) ('A' + ch - 'a');
		}
		else
		{
			int unicod = (int)ch;

			if((unicod >= 0x00E0) && (unicod <= 0x00EF))
			{
				unicod = unicod-32;
			}
			else if((unicod >= 0x00F0) && (unicod <= 0x00FF))
			{
				switch(unicod)
				{
					case 0x00F0:
					case 0x00F7:
					case 0x00FF:
						break;
					default:
						unicod = unicod-32;
				}
			}
		
			ch = (char)unicod;

		}

		return ch;
		
	}

private char page1ToUpper(char ch)
	{
		int unicod = (int)ch;

		int row = (unicod >> 4) & 0xF;

		int row_data = page_data[row];

		int  indexing_data = unicod & 0x000F;

		/*int hash_value = row_data << (indexing_data*2);
		hash_value = (hash_value >> 30)&0x03;*/
		int hash_value = row_data >> (30 - (indexing_data*2)) &0x03;

		if((hash_value & 0x03) == 0x01)
		{
			unicod = unicod-1;
		}

		return (char)unicod;
	}

	private char page2ToUpper(char ch)
	{
		int unicod = (int)ch;

		if((unicod >= 0x0200) && (unicod <= 0x0233))
		{
			switch(unicod)
			{
				case 0x0220:
				case 0x0221:
					break;
				default:
					if((unicod & 0x1) == 0x0001)
					{
						unicod = unicod-1;
					}
					break;
			}
		}
	
		return (char)unicod;
	}

	private char page4ToUpper(char ch)
	{
		int unicod = (int)ch;

		if((unicod >= 0x0450) && (unicod <= 0x045F))
		{
			unicod = unicod - 80;
		}
		else if((unicod >= 0x0430) && (unicod <= 0x044F))
		{
			unicod = unicod - 32;
		}
		else if((unicod >= 0x0460) && (unicod <= 0x04FF))
		{
			switch(unicod)
			{
				case 0x0482:
				case 0x0483:
				case 0x0484:
				case 0x0485:
				case 0x0486:
				case 0x0487:
				case 0x0488:
				case 0x0489:
				case 0x04C0:
				case 0x04CF:
					break;
				default:
					if((unicod >= 0x04C1) && (unicod <= 0x04CE))
					{
						if((unicod & 0x1) == 0x0)
						{
							unicod = unicod-1;
						}
					}
					else
					{
						if((unicod & 0x1) == 0x0001)
						{
							unicod = unicod-1;
						}
					}
			}
		}

		ch = (char)unicod;

		return ch;
	}


	/**
	 * Returns a copy of the string, with leading and trailing whitespace
	 * omitted.
	 * 
	 * @return A copy of this string with leading and trailing white space
	 *         removed, or this string if it has no leading or trailing white
	 *         space.
	 */
	public String trim() {
		int first = 0;
		int last = length();

		while ((last-- > 0) && (charAt(last) <= '\u0020'))
			;

		if (last < 0)
			return emptyStr;

		while ((first < last) && (charAt(first) <= '\u0020'))
			first++;

		return substring(first, last + 1);
	}

	/**
	 * Returns the string representation of the <code>int</code> argument.The
	 * representation is exactly the one returned by the
	 * <code>Integer.toString </code> method of one argument.
	 * 
	 * @param i
	 *            an int.
	 * @return a string representation of the <code>int</code> argument.
	 */
	public static String valueOf(int i) {
		return new Integer(i).toString();
	}

	/**
	 * Returns the string representation of the <code>long</code> argument.The
	 * representation is exactly the one returned by the
	 * <code>long.toString </code> method of one argument.
	 * 
	 * @param l
	 *            a long.
	 * @return a string representation of the <code>long</code> argument.
	 */
	public static String valueOf(long l) {
		return new Long(l).toString();
	}

	/**
	 * Returns the string representation of the char argument.
	 * 
	 * @param c
	 *            a char.
	 * @return a string of length <code>1</code> containing as its single
	 *         character the argument <code>c</code>.
	 */
	public static String valueOf(char c) {
		char[] carr = { c };
		return new String(carr, 0, 1);
	}

	/**
	 * Returns a String that represents the character sequence in the array
	 * specified.
	 * 
	 * @param data
	 *            the character array.
	 * @return a <code>String</code> that contains the characters of the
	 *         character array.
	 */
	public static String valueOf(char[] data) {
		return new String(data);
	}

	/**
	 * Returns the string representation of a specific subarray of the char
	 * array argument.
	 * <p>
	 * The offset argument is the index of the first character of the subarray.
	 * The count argument specifies the length of the subarray. The contents of
	 * the subarray are copied; subsequent modification of the character array
	 * does not affect the newly created string.
	 * </p>
	 * 
	 * @param data
	 *            the character array.
	 * @param offset
	 *            the initial offset into the value of the String.
	 * @param count
	 *            the length of the value of the String.
	 * @return a string representing the sequence of characters contained in the
	 *         subarray of the character array argument.
	 * @throws IndexOutOfBoundsException
	 *             if offset is negative, or count is negative, or offset+count
	 *             is larger than data.length.
	 */
	public static String valueOf(char[] data, int offset, int count) {
		return new String(data, offset, count);
	}

	/**
	 * Returns the string representation of the <code>boolean</code> argument.
	 * 
	 * @param <code>b</code> a boolean.
	 * @return if the argument is <code>true</code>, a string equal to
	 *         <code>"true"</code> is returned; otherwise, a string equal to
	 *         <code>"false"</code> is returned.
	 */
	public static String valueOf(boolean b) {
		if (b)
			return "true";
		else
			return "false";
	}

	/**
	 * Returns the string representation of the Object argument.
	 * 
	 * @param obj
	 *            an Object.
	 * @return if the argument is <code>null</code>, then a string equal to
	 *         <code>"null"</code>; otherwise, the value of
	 *         <code>obj.toString()</code> is returned.
	 */
	public static String valueOf(Object obj) {
		if (obj == null) {
			return "null";
		}
		return obj.toString();
	}
}

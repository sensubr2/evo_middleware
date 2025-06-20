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
 * The Integer class wraps a value of the primitive type int in an object.
 * 
 */
public final class Integer {
	public static final int MAX_VALUE = 0x7fffffff;
	public static final int MIN_VALUE = 0x80000000;

	/**
	 * The <code>Class</code> instance representing the primitive type
	 * <code>int</code>.
	 */
    public static final Class	TYPE = Class.getPrimitiveClass("int");

	private int value = 0;

	/**
	 * Constructs a newly allocated Integer object that represents the specified
	 * int value i.
	 * 
	 * @param i
	 *            the value to be represented by the Integer object.
	 */
	public Integer(int i) {
		value = i;
	}

	/**
	 * Returns the value of this Integer as a <code>byte</code>.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>byte</code>.
	 */
	public byte byteValue() {
		return (byte) value;
	}

	/**
	 * Compares this object to the specified object. The result is
	 * <code>true</code> if and only if the argument is not null and is an
	 * Integer object that contains the same <code>int</code> value as this
	 * object.
	 * 
	 * @param <code>obj</code> the object to compare with.
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 */
	public boolean equals(Object obj) {
		if (obj != null && obj instanceof Integer)
			return (((Integer) obj).value == value);
		else
			return false;
	}

	/**
	 * Returns a hash code for this Integer.
	 * 
	 * @return a hash code value for this object, equal to the primitive
	 *         <code>int</code> value represented by this Integer object.
	 */
	public int hashCode() {
		return (int) value;
	}

	/**
	 * Returns the value of this Integer as an <code>int</code>
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>int</code>.
	 */
	public int intValue() {
		return (int) value;
	}

	/**
	 * Returns the value of this Integer as a <code>short</code>.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>short</code>.
	 */
	public short shortValue() {
		return (short) value;
	}

	/**
	 * Parses the string argument as a signed decimal integer. The characters in
	 * the string must all be decimal digits, except that the first character
	 * may be an ASCII minus sign '-' ('\u002D') to indicate a negative value.
	 * The resulting integer value is returned, exactly as if the argument and
	 * the radix 10 were given as arguments to the <A
	 * HREF="../../java/lang/Integer.html#parseInt(java.lang.String,
	 * int)">parseInt(java.lang.String, int)</A> method.
	 * 
	 * @return the integer value represented by the argument in decimal.
	 * @throws NumberFormatException
	 *             if the string does not contain a parsable integer.
	 */
	public static int parseInt(String s) throws NumberFormatException {
		return parseInt(s, 10);
	}

	/**
	 * Parses the <code>string</code> argument as a signed decimal integer.
	 * The characters in the string must all be decimal digits, except that the
	 * first character may be an ASCII minus sign '-' ('\u002D') to indicate a
	 * negative value. The resulting integer value is returned, exactly as if
	 * the argument and the radix 10 were given as arguments to the <A
	 * HREF="../../java/lang/Integer.html#parseInt(java.lang.String,
	 * int)">parseInt(java.lang.String, int)</A> method.
	 * 
	 * @param s
	 *            a String containing the int representation to be parsed
	 * @return the integer value represented by the argument in decimal.
	 * @throws NumberFormatException
	 *             if the string does not contain a parsable integer.
	 */
	/* Use Long routines */
	public static int parseInt(String s, int radix)
			throws NumberFormatException {
		long l = Long.parseLong(s, radix);
		if (l < MIN_VALUE || l > MAX_VALUE)
			throw new NumberFormatException();
		return (int) l;
	}

	/**
	 * Returns a <code>String</code> object representing this Integer's value.
	 * The value is converted to signed decimal representation and returned as a
	 * string, exactly as if the integer value were given as an argument to the
	 * toString(int) method.
	 * 
	 * @return a string representation of the value of this object in base 10.
	 * 
	 */
	public static String toString(int i, int radix) {
		return Long.toString(i, radix);
	}

	/**
	 * Returns a string representation of the integer argument as an unsigned
	 * integer in base 2.
	 * <p>
	 * The unsigned integer value is the argument plus 2<sup>32</sup> if the
	 * argument is negative; otherwise it is equal to the argument. This value
	 * is converted to a string of ASCII digits in binary (base&nbsp;2) with no
	 * extra leading <code>0</code>s. If the unsigned magnitude is zero, it
	 * is represented by a single zero character <code>'0'</code> (<code>'&#92;u0030'</code>);
	 * otherwise, the first character of the representation of the unsigned
	 * magnitude will not be the zero character. The characters <code>'0'</code>
	 *  (<code>'&#92;u0030'</code>) and <code>'1'</code> (<code>'&#92;u0031'</code>)
	 * are used as binary digits.
	 * 
	 * </p>
	 * 
	 * @param i
	 *            an integer to be converted to a string.
	 * @return the string representation of the unsigned integer value
	 *         represented by the argument in binary (base 2).
	 */
	public static String toBinaryString(int i) {
		return Long.toString((i < 0) ? (long) (i + 0x100000000L) : (long) i, 2);
	}

	/**
	 * Returns a string representation of the integer argument as an unsigned
	 * integer in base 16.
	 * <p>
	 * The unsigned integer value is the argument plus 2<sup>32</sup> if the
	 * argument is negative; otherwise, it is equal to the argument. This value
	 * is converted to a string of ASCII digits in hexadecimal (base&nbsp;16)
	 * with no extra leading <code>0</code>s. If the unsigned magnitude is
	 * zero, it is represented by a single zero character <code>'0'</code> (<code>'&#92;u0030'</code>);
	 * otherwise, the first character of the representation of the unsigned
	 * magnitude will not be the zero character. The following characters are
	 * used as hexadecimal digits:
	 * </p>
	 * <p>
	 * 0123456789abcdef
	 * </p>
	 * <p>
	 * These are the characters <code>'&#92;u0030'</code> through
	 * <code>'&#92;u0039'</code> and <code>'&#92;u0061'</code> through
	 * <code>'&#92;u0066'</code>. If uppercase letters are desired, the <A
	 * HREF="../../java/lang/String.html#toUpperCase()"><CODE>String.toUpperCase()</CODE></A>
	 * method may be called on the result: <blockquote>
	 * 
	 * <pre>
	 * Integer.toHexString(n).toUpperCase()
	 * </pre>
	 * 
	 * </blockquote>
	 * 
	 * @param i
	 *            an integer to be converted to a string.
	 * @return the string representation of the unsigned integer value
	 *         represented by the argument in hexadecimal (base 16).
	 */
	public static String toHexString(int i) {
		return Long
				.toString((i < 0) ? (long) (i + 0x100000000L) : (long) i, 16);
	}

	/**
	 * Returns a string representation of the integer argument as an unsigned
	 * integer in base&nbsp;8.
	 * <p>
	 * The unsigned integer value is the argument plus 2<sup>32</sup> if the
	 * argument is negative; otherwise, it is equal to the argument. This value
	 * is converted to a string of ASCII digits in octal (base&nbsp;8) with no
	 * extra leading <code>0</code>s.
	 * <p>
	 * If the unsigned magnitude is zero, it is represented by a single zero
	 * character <code>'0'</code>
	 *  (<code>'&#92;u0030'</code>); otherwise, the first character of the
	 * representation of the unsigned magnitude will not be the zero character.
	 * The following characters are used as octal digits: <blockquote>
	 * 
	 * <pre>
	 * 01234567
	 * </pre>
	 * 
	 * </blockquote> These are the characters <code>'&#92;u0030'</code>
	 * through <code>'&#92;u0037'</code>.
	 * 
	 * @param i
	 *            an integer to be converted to a string.
	 * @return the string representation of the unsigned integer value
	 *         represented by the argument in hexadecimal (base 16).
	 */
	public static String toOctalString(int i) {
		return Long.toString((i < 0) ? (long) (i + 0x100000000L) : (long) i, 8);
	}

	/**
	 * Returns the value of this Integer as a long.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type long.
	 */
	public long longValue() {
		return (long) value;
	}

	/**
	 * Returns an Integer object holding the value of the specified String. The
	 * argument is interpreted as representing a signed decimal integer, exactly
	 * as if the argument were given to the parseInt(java.lang.String) method.
	 * The result is an Integer object that represents the integer value
	 * specified by the string.
	 * 
	 * @param s
	 *            the string to be parsed.
	 * @return an Integer object holding the value represented by the string
	 *         argument.
	 * @throws NumberFormatException
	 *             if the string cannot be parsed as an integer.
	 */

	public static Integer valueOf(String s) throws NumberFormatException {
		return new Integer(parseInt(s, 10));
	}

	/**
	 * Returns an <code>Integer</code> object holding the value of the
	 * specified <code>String</code> when parsed with the radix given by the
	 * second argument. The first argument is interpreted as representing a
	 * signed integer in the radix specified by the second argument, exactly as
	 * if the arguments were given to the parseInt(java.lang.String, int)
	 * method. The result is an Integer object that represents the integer value
	 * specified by the string.
	 * 
	 * @param s
	 *            the string to be parsed.
	 * @param radix
	 *            the radix to be used in interpreting s
	 * @return an Integer object holding the value represented by the string
	 *         argument in the specified radix.
	 * @throws NumberFormatException
	 *             if the String does not contain a parsable int.
	 */
	public static Integer valueOf(String s, int radix)
			throws NumberFormatException {
		return new Integer(parseInt(s, radix));
	}

	/**
	 * Returns a <code>String</code> object representing this
	 * <code>Integer</code>'s value. The value is converted to signed decimal
	 * representation and returned as a string, exactly as if the integer value
	 * were given as an argument to the <A
	 * HREF="../../java/lang/Integer.html#toString(int)"><CODE>toString(int)</CODE></A>
	 * method.
	 * 
	 * @param i
	 *            an integer to be converted.
	 * @return a string representation of the argument in base 10.
	 */
	public static String toString(int i) {
		return toString(i, 10);
	}

	/**
	 * Returns a <code>String</code> object representing this
	 * <code>Integer's</code> value. The value is converted to signed decimal
	 * representation and returned as a <code>string</code>, exactly as if
	 * the integer value were given as an argument to the toString(int) method.
	 * 
	 * @return a string representation of the value of this object in base 10.
	 */
	public String toString() {
		return toString(value, 10);
	}

}




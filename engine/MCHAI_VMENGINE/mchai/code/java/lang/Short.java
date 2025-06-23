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
 * The Short class wraps a value of primitive type short in an object.
 * 
 */

public final class Short {
	public static final short MAX_VALUE = (short) 0x7fff;
	public static final short MIN_VALUE = (short) 0x8000;

	/**
	 * The <code>Class</code> instance representing the primitive type
     * <code>short</code>.
	 */
	public static final Class	TYPE = Class.getPrimitiveClass("short");

	private short value = 0;

	/**
	 * Constructs a newly allocated Short object that represents the specified
	 * short value.
	 * 
	 * @param s
	 *            the value to be represented by the Short.
	 */
	public Short(short s) {
		value = s;
	}

	/**
	 * Compares this object to the specified object. The result is true if and
	 * only if the argument is not null and is a Short object that contains the
	 * same short value as this object.
	 * 
	 * @param obj
	 *            the object to compare with
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 */
	public boolean equals(Object obj) {
		if (obj != null && obj instanceof Short)
			return (((Short) obj).value == value);
		else
			return false;
	}

	/**
	 * Returns a hash code for this Short.
	 * 
	 * @return a hash code value for this object.
	 */
	public int hashCode() {
		return (int) value;
	}

	/**
	 * Parses the string argument as a signed decimal <code>short</code>. The
	 * characters in the string must all be decimal digits, except that the
	 * first character may be an ASCII minus sign <code>'-'</code> (<code>'&#92;u002D'</code>)
	 * to indicate a negative value. The resulting <code>short</code> value is
	 * returned, exactly as if the argument and the radix 10 were given as
	 * arguments to the <A
	 * HREF="../../java/lang/Short.html#parseShort(java.lang.String, int)"><CODE>parseShort(java.lang.String,
	 int)</CODE></A>
	 * method.
	 * <P>
	 * 
	 * @param s
	 *            a String containing the short representation to be parsed
	 * @return the short value represented by the argument in decimal.
	 * @throws NumberFormatException
	 *             If the string does not contain a parsable short.
	 */
	public static short parseShort(String s) throws NumberFormatException {
		return parseShort(s, 10);
	}

	/**
	 * Parses the string argument as a signed <code>short</code> in the radix
	 * specified by the second argument. The characters in the string must all
	 * be digits, of the specified radix (as determined by whether <A
	 * HREF="../../java/lang/Character.html#digit(char, int)"><CODE>Character.digit(char,
	 int)</CODE></A>
	 * returns a nonnegative value) except that the first character may be an
	 * ASCII minus sign <code>'-'</code> (<code>'&#92;u002D'</code>) to
	 * indicate a negative value. The resulting <code>byte</code> value is
	 * returned.
	 * <p>
	 * 
	 * An exception of type <code>NumberFormatException</code> is thrown if
	 * any of the following situations occurs:
	 * <ul>
	 * <li> The first argument is <code>null</code> or is a string of length
	 * zero.
	 * 
	 * <li> The radix is either smaller than <A
	 * HREF="../../java/lang/Character.html#MIN_RADIX"><CODE>Character.MIN_RADIX</CODE></A>
	 * or larger than <A HREF="../../java/lang/Character.html#MAX_RADIX"><CODE>Character.MAX_RADIX</CODE></A>.
	 * 
	 * <li> Any character of the string is not a digit of the specified radix,
	 * except that the first character may be a minus sign <code>'-'</code> (<code>'&#92;u002D'</code>)
	 * provided that the string is longer than length 1.
	 * 
	 * <li> The value represented by the string is not a value of type
	 * <code>short</code>.
	 * </ul>
	 * 
	 * <P>
	 * 
	 * @param s
	 *            the String containing the short representation to be parsed
	 * @param radix
	 *            the radix to be used while parsing s
	 * @return the short represented by the string argument in the specified
	 *         radix.
	 * @throws NumberFormatException
	 *             If the String does not contain a parsable short.
	 */
	public static short parseShort(String s, int radix)
			throws NumberFormatException {
		int i = Integer.parseInt(s, radix);

		if (i > MAX_VALUE || i < MIN_VALUE)
			throw new NumberFormatException();

		return (short) i;
	}

	/**
	 * Returns the value of this Short as a short.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>short</code>.
	 */
	public short shortValue() {
		return value;
	}

	/**
	 * Returns a String object representing this Short's value. The value is
	 * converted to signed decimal representation and returned as a string,
	 * exactly as if the short value were given as an argument to the
	 * toString(short) method.
	 * 
	 * @return a string representation of the value of this object in base 10.
	 */
	public String toString() {

		return Long.toString(value);

	}
}

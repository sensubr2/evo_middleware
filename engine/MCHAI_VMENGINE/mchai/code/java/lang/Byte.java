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
 * The Byte class wraps a value of primitive type byte in an object.
 * 
 */

public final class Byte extends Object {
	/**
	 * A constant holding the maximum value a byte can have, 127.
	 */
  public static final byte MAX_VALUE = (byte)0x7f;
	/**
	 * A constant holding the minimum value a byte can have, -128.
	 */
	public static final byte MIN_VALUE = (byte) 0x80;

  /**
   * The <code>Class</code> instance representing the primitive type
   * <code>byte</code>.
   */
  public static final Class	TYPE = Class.getPrimitiveClass("byte");

  /**
   * Private Instance Variables
   */
  private byte value = 0;

	/**
	 * Constructs a newly allocated <code>Byte</code> object that represents
	 * the specified <code>byte</code> value <code>i</code>.
	 * @param i the byte value to be used.
	 */
	public Byte(byte i) {
		value = i;
	}

	/**
	 * Returns the value of this <code>Byte</code> as a <code>byte</code>.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>byte</code>.
	 */
	public byte byteValue() {
		return value;
	}

	/**
	 * Compares this object to the specified object.

	 * @param obj object to be compared.
	 *            
	 * @return
	 * 	<code>true</code> if and only if the argument is not null and is a
	 * 	<code>Byte</code> object that contains the same <code>byte</code> value as this object.
	 */

	public boolean equals(Object obj) {
		return (obj != null) && (obj instanceof Byte)
				&& (((Byte) obj).value == value);
	}

	/**
	 * Returns a hash code for this Byte.
	 * 
	 * @return a hash code value for this object.
	 */
	public int hashCode() {
		return (int) value;
	}

	/**
	 * Returns a String object representing this Byte's value. The value is
	 * converted to signed decimal representation and returned as a string,
	 * exactly as if the byte value were given as an argument to the
	 * <code>toString(byte)</code> method.
	 * @return a string representation of the value of this object in base 10.
	 */
	public String toString() {
		return Integer.toString(value);
	}

	/**
	 * Parses the string argument as a signed decimal byte. The characters in
	 * the string must all be decimal digits, except that the first character
	 * may be an ASCII minus sign '-' ('\u002D') to indicate a negative value.
	 * The resulting byte value is returned, exactly as if the argument and the
	 * radix 10 were given as arguments to the parseByte(java.lang.String, int)
	 * method.
	 * 
	 * @param s
	 *            a String containing the byte representation to be parsed
	 * @throws NumberFormatException
	 *             if the the string does not contain a parsable byte.
	 * @return byte value of the string with base 10.
	 */
	public static byte parseByte(String s) throws NumberFormatException {
		return parseByte(s, 10);
	}

	/**
	 * Parses the string argument as a signed byte in the radix specified by the
	 * second argument. The characters in the string must all be digits, of the
	 * specified radix (as determined by whether Character.digit(char, int)
	 * returns a nonnegative value) except that the first character may be an
	 * ASCII minus sign '-' ('\u002D') to indicate a negative value. The
	 * resulting byte value is returned. An exception of type
	 * NumberFormatException is thrown if any of the following situations
	 * occurs:
	 * 
	 * The first argument is null or is a string of length zero. The radix is
	 * either smaller than Character.MIN_RADIX or larger than
	 * Character.MAX_RADIX. Any character of the string is not a digit of the
	 * specified radix, except that the first character may be a minus sign '-'
	 * ('\u002D') provided that the string is longer than length 1. The value
	 * represented by the string is not a value of type byte.
	 * 
	 * @param s
	 *            the String containing the byte representation to be parsed
	 * @param radix
	 *            the radix to be used while parsing s
	 * @return byte value of the string with base radix.
	 */
	public static byte parseByte(String s, int radix)
			throws NumberFormatException {
		int i = Integer.parseInt(s, radix);
		if (i < MIN_VALUE || i > MAX_VALUE)
			throw new NumberFormatException();

		return (byte) i;
	}
}


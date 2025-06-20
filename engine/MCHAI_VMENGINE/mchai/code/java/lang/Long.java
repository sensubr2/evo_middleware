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
 * The Long class wraps a value of the primitive type long in an object.
 * 
 */
public final class Long {
	public static final long MAX_VALUE = 0x7fffffffffffffffL;
	public static final long MIN_VALUE = 0x8000000000000000L;

	/**
	 * The <code>Class</code> instance representing the primitive type
	 * <code>long</code>.
	 */
    public static final Class	TYPE = Class.getPrimitiveClass("long");
    
	private long value = 0;

	private static char[] charRepresentation = new char[36];
	static {
		int i = 0;
		char j = '\u0030';
		while (i < 10)
			charRepresentation[i++] = j++;
		j = '\u0061';
		while (i < 36)
			charRepresentation[i++] = j++;
	}

	/**
	 * Constructs a newly allocated Long object that represents the specified
	 * long argument.
	 * 
	 * @return value - the value to be represented by the Long object.
	 */
	public Long(long l) {
		value = l;
	}

	/**
	 * Compares this object to the specified object. The result is
	 * <code>true</code> if and only if the argument is not null and is a Long
	 * object that contains the same <code>long</code> value as this object.
	 * 
	 * @param obj
	 *            the object to compare with.
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 */
	public boolean equals(Object obj) {
		if (obj != null && obj instanceof Long)
			return (((Long) obj).value == value);
		else
			return false;
	}

	/**
	 * Returns a hash code for this <code>Long</code>. The result is the
	 * exclusive OR of the two halves of the primitive <code>Long</code> value
	 * held by this <code>Long</code> object. That is, the hashcode is the
	 * value of the expression:
	 * <p>
	 * (int)(this.longValue()^(this.longValue()>>>32))
	 * </p>
	 * 
	 * @return a hash code value for this object.
	 */
	public int hashCode() {
		return (int) (value ^ (value >>> 32));
	}

	/**
	 * Returns the value of this <code>Long</code> as a <code>Long</code>
	 * value.
	 * 
	 * @return the numeric value represented by this object after conversion to
	 *         type <code>Long</code>.
	 */
	public long longValue() {
		return value;
	}

	/**
	 * Parses the string argument as a signed decimal <code>long</code>. The
	 * characters in the string must all be decimal digits, except that the
	 * first character may be an ASCII minus sign <code>'-'</code> (<code>&#92;u002D'</code>)
	 * to indicate a negative value. The resulting <code>long</code>
	 * 
	 * value is returned, exactly as if the argument and the radix
	 * <code>10</code> were given as arguments to the <A
	 * HREF="../../java/lang/Long.html#parseLong(java.lang.String, int)"><CODE>parseLong(java.lang.String, int)</CODE></A>
	 * method.
	 * <p>
	 * Note that neither the character <code>L</code> (<code>'&#92;u004C'</code>)
	 * nor <code>l</code>
	 *  (<code>'&#92;u006C'</code>) is permitted to appear at the end of the
	 * string as a type indicator, as would be permitted in Java programming
	 * language source code.
	 * 
	 * </p>
	 * 
	 * @param s
	 *            a String containing the long representation to be parsed
	 * @return the long represented by the argument in decimal.
	 * @throws NumberFormatException
	 *             if the string does not contain a parsable long.
	 */
	public static long parseLong(String s) throws NumberFormatException {
		return parseLong(s, 10);
	}

	/**
	 * Parses the string argument as a signed <code>long</code> in the radix
	 * specified by the second argument. The characters in the string must all
	 * be digits of the specified radix (as determined by whether <A
	 * HREF="../../java/lang/Character.html#digit(char, int)"><CODE>Character.digit(char, int)</CODE></A>
	 * returns a nonnegative value), except that the first character may be an
	 * ASCII minus sign <code>'-'</code> (<code>'&#92;u002D'</code>) to
	 * indicate a negative value. The resulting <code>long</code> value is
	 * returned.
	 * <p>
	 * 
	 * Note that neither the character <code>L</code> (<code>'&#92;u004C'</code>)
	 * nor <code>l</code> (<code>'&#92;u006C'</code>) is permitted to
	 * appear at the end of the string as a type indicator, as would be
	 * permitted in Java programming language source code - except that either
	 * <code>L</code> or <code>l</code> may appear as a digit for a radix
	 * greater than 22.
	 * <p>
	 * 
	 * An exception of type <code>NumberFormatException</code> is thrown if
	 * any of the following situations occurs:
	 * <ul>
	 * <li>The first argument is <code>null</code> or is a string of length
	 * zero.
	 * <li>The <code>radix</code> is either smaller than <A
	 * HREF="../../java/lang/Character.html#MIN_RADIX"><CODE>Character.MIN_RADIX</CODE></A>
	 * or larger than <A HREF="../../java/lang/Character.html#MAX_RADIX"><CODE>Character.MAX_RADIX</CODE></A>.
	 * <li>Any character of the string is not a digit of the specified radix,
	 * except that the first character may be a minus sign <code>'-'</code> (<code>'&#92;u002d'</code>)
	 * provided that the string is longer than length 1.
	 * <li>The value represented by the string is not a value of type
	 * <code>long</code>.
	 * </ul>
	 * <p>
	 * 
	 * Examples: <blockquote>
	 * 
	 * <pre>
	 * 	 parseLong(&quot;0&quot;, 10) returns 0L
	 * 	 parseLong(&quot;473&quot;, 10) returns 473L
	 * 	 parseLong(&quot;-0&quot;, 10) returns 0L
	 * 	 parseLong(&quot;-FF&quot;, 16) returns -255L
	 * 	 parseLong(&quot;1100110&quot;, 2) returns 102L
	 * 	 parseLong(&quot;99&quot;, 8) throws a NumberFormatException
	 * 	 parseLong(&quot;Hazelnut&quot;, 10) throws a NumberFormatException
	 * 	 parseLong(&quot;Hazelnut&quot;, 36) returns 1356099454469L
	 * 	
	 * </pre>
	 * 
	 * </blockquote>
	 * <P>
	 * 
	 * @param s
	 *            the String containing the long representation to be parsed.
	 * @param radix
	 *            the radix to be used while parsing s.
	 * @return the long represented by the string argument in the specified
	 *         radix.
	 * @throws NumberFormatException
	 *             if the string does not contain a parsable long.
	 */
	public static long parseLong(String s, int radix)
			throws NumberFormatException {
		short i = 0;
		long result = 0, newresult;
		boolean negate = false;

		if(s == null || s.length() < 1 || 
			radix < Character.MIN_RADIX ||
			radix > Character.MAX_RADIX)
			throw new NumberFormatException();

		long limit = MAX_VALUE / radix;

		if (s.charAt(0) == '-') {
			negate = true;
			i++;
		}

		while (i < s.length()) {
			int val = Character.digit(s.charAt(i++), radix);
			if (val < 0)
				throw new NumberFormatException();

			newresult = result * radix + val;
			if (result >= limit) {
				/* possible overflow */

				// any more digits?
				if (i < s.length())
					throw new NumberFormatException();

				if (result == limit) {
					/* result*radix is guaranteed to be okay */

					if (newresult < 0 && !(newresult == MIN_VALUE && negate))
						throw new NumberFormatException();
				} else {
					/* definite overflow */
					if (newresult != MIN_VALUE || !negate
							|| (result - 1) > limit || val != 0)
						throw new NumberFormatException();
				}
			}

			result = newresult;
		}
		if (negate && i == 1)
			throw new NumberFormatException();
		return negate ? -result : result;
	}

	/**
	 * Returns a String object representing this Long's value. The value is
	 * converted to signed decimal representation and returned as a string,
	 * exactly as if the <code>long</code> value were given as an argument to
	 * the <A HREF="../../java/lang/Long.html#toString(long)"><CODE>toString(long)</CODE></A>
	 * method.
	 * 
	 * @return a string representation of the value of this object in base 10.
	 * 
	 */
	public String toString() {
		return toString(value);
	}

	/**
	 * Returns a String object representing the specified <code>long</code>.
	 * The argument is converted to signed decimal representation and returned
	 * as a <code>string</code>, exactly as if the argument and the radix 10
	 * were given as arguments to the <A
	 * HREF="../../java/lang/Long.html#toString(long, int)">toString(long,int)</A>method.
	 * 
	 * @param l
	 *            a long to be converted.
	 * @return a string representation of the argument in base 10.
	 * 
	 */
	public static String toString(long l) {
		return toString(l, 10);
	}

	/**
	 * Returns a string representation of the first argument in the radix
	 * specified by the second argument.
	 * <p>
	 * If the radix is smaller than <code>Character.MIN_RADIX</code> or larger
	 * than <code>Character.MAX_RADIX</code>, then the radix <code>10</code>
	 * is used instead.
	 * <p>
	 * If the first argument is negative, the first element of the result is the
	 * ASCII minus sign <code>'-'</code>
	 *  (<code>'&#92;u002d'</code>). If the first argument is not negative,
	 * no sign character appears in the result.
	 * 
	 * @param i-
	 *            a longto be converted to a string.
	 * @param radix
	 *            the radix to use in the string representation.
	 * @return a string representation of the argument in the specified radix.
	 *         </p>
	 */
	public static String toString(long i, int radix) {
		if (i == 0)
			return "0";

		StringBuffer buf = new StringBuffer();
		boolean negative = (i < 0);

		if ((radix < Character.MIN_RADIX) || (radix > Character.MAX_RADIX))
			radix = 10;

		if (i == MIN_VALUE) {
			/* special case, since negation has no effect */
			buf.append(charRepresentation[-(int) (i % radix)]);
			i = i / radix;
		}

		if (negative)
			i = -i;

		while (i != 0) {
			buf.append(charRepresentation[(int) (i % radix)]);
			i = i / radix;
		}

		if (negative)
			buf.append("-");

		return buf.reverse().toString();
	}
}

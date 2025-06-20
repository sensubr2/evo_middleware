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
 * The class Math contains methods for performing basic numeric operations such
 * as the elementary exponential, logarithm, square root, and trigonometric
 * functions.
 * 
 */

public final class Math extends Object {
	/**
	 * Returns the absolute value of a <code>int</code> value. If the
	 * argument is not negative, the argument is returned. If the argument is
	 * negative, the negation of the argument is returned.
	 * 
	 * @param a
	 *            the argument whose absolute value is to be determined
	 * @return the absolute value of the argument.
	 */
	public static int abs(int a) {
		return ((a >= 0) || (a == Integer.MIN_VALUE)) ? a : -a;
	}

	/**
	 * Returns the greater of two <code>int</code> values. That is, the result
	 * is the argument closer to the value of <code>Integer.MAX_VALUE</code>. If the
	 * arguments have the same value, the result is that same value.
	 * 
	 * @param a
	 *            an argument.
	 * @param b
	 *            another argument.
	 * @return the larger of a and b.
	 */
	public static int max(int a, int b) {
		return (a >= b) ? a : b;
	}

	/**
	 * Returns the smaller of two <code>int</code> values. That is, the result
	 * the argument closer to the value of <code>Integer.MIN_VALUE</code>. If the arguments
	 * have the same value, the result is that same value.
	 * 
	 * @param a
	 *            an argument.
	 * @param b
	 *            another argument.
	 * @return the smaller of a and b.
	 */
	public static int min(int a, int b) {
		return (a <= b) ? a : b;
	}

	/**
	 * Returns the absolute value of a <code>long</code> value. If the
	 * argument is not negative, the argument is returned. If the argument is
	 * negative, the negation of the argument is returned.
	 * <p>
	 * Note that if the argument is equal to the value of <code>Long.MIN_VALUE</code>, the
	 * most negative representable long value, the result is that same value,
	 * which is negative.
	 * </p>
	 * 
	 * @param a
	 *            the argument whose absolute value is to be determined
	 * @return the absolute value of the argument.
	 */

	public static long abs(long a) {
		return ((a >= 0) || (a == Long.MIN_VALUE)) ? a : -a;
	}

	/**
	 * Returns the greater of two <code>long</code> values. That is, the
	 * result is the argument closer to the value of <code>Long.MAX_VALUE</code>. If the
	 * arguments have the same value, the result is that same value.
	 * 
	 * @param a
	 *            an argument.
	 * @param b
	 *            another argument.
	 * @return the larger of a and b.
	 */
	public static long max(long a, long b) {
		return (a >= b) ? a : b;
	}

	/**
	 * Returns the smaller of two <code>long</code> values. That is, the result
	 * the argument closer to the value of <code>Long.MIN_VALUE</code>. If the arguments
	 * have the same value, the result is that same value.
	 * 
	 * @param a
	 *            an argument.
	 * @param b
	 *            another argument.
	 * @return the smaller of a and b.
	 */
	public static long min(long a, long b) {
		return (a <= b) ? a : b;
	}

	private Math() {
	}
}

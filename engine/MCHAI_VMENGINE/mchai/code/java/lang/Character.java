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
 * The Character class wraps a value of the primitive type char in an object.
 * 
 */

public final class Character extends Object {
  // public level
  public static final char MIN_VALUE = '\u0000';
  public static final char MAX_VALUE = '\uffff';
  public static final int MIN_RADIX = 2;
  public static final int MAX_RADIX = 36;

  /**
   * The <code>Class</code> instance representing the primitive type
   * <code>char</code>.
   */
  public static final Class TYPE = Class.getPrimitiveClass("char");

  private char value;

	/**
	 * Constructs a newly allocated Character object that represents the
	 * specified char value 'ch'.
	 * 
	 * @param ch
	 *            the value to be represented by the Character object.
	 */
	public Character(char ch) {
		this.value = ch;
	}

	/**
	 * Returns the value of this Character object.
	 * 
	 * @return the primitive <code>char</code> value represented by this
	 *         object.
	 */
	public char charValue() {
		return this.value;
	}

	/**
	 * Returns a String object representing this Character's value. The result
	 * is a string of length 1 whose sole component is the primitive
	 * <code>char</code> value represented by this Character object.
	 * 
	 * @return a string representation of this object.
	 */

	public String toString() {
		char ch[] = { this.value };
		return new String(ch);
	}

	/***************************************************************************
	 * Returns true if the argument is not null and is a Character object.
	 **************************************************************************/
	public boolean equals(Object obj) {
		return ((obj != null) && (obj instanceof Character) && (((Character) obj)
				.charValue() == this.value));
	}

	/**
	 * Returns a hash code for this Character.
	 * 
	 * @return a hash code value for this object.
	 */
	public int hashCode() {
		return (int) this.value;
	}

	/**
	 * Determines if the specified character is a lowercase character.
	 * 
	 * A character is lowercase if its general category type, provided by
	 * Character.getType(ch), is LOWERCASE_LETTER.
	 * 
	 * The following are examples of lowercase characters:
	 * <p>
	 * a b c d e f g h i j k l m n o p q r s t u v w x y z '\u00DF' '\u00E0'
	 * '\u00E1' '\u00E2' '\u00E3' '\u00E4' '\u00E5' '\u00E6' '\u00E7' '\u00E8'
	 * '\u00E9' '\u00EA' '\u00EB' '\u00EC' '\u00ED' '\u00EE' '\u00EF' '\u00F0'
	 * '\u00F1' '\u00F2' '\u00F3' '\u00F4' '\u00F5' '\u00F6' '\u00F8' '\u00F9'
	 * '\u00FA' '\u00FB' '\u00FC' '\u00FD' '\u00FE' '\u00FF'
	 * </p>
	 * 
	 * Many other Unicode characters are lowercase too.
	 * 
	 * @param ch
	 *            the character to be tested.
	 * @return <code>true</code> if the character is lowercase;
	 *         <code>false</code> otherwise.
	 */

	public static boolean isLowerCase(char ch) {
		// bug fix
		if ((ch >= '\u0061' && ch <= '\u007A'))
			return true;
		return false;
	}

	/**
	 * Determines if the specified character is an uppercase character. A
	 * character is uppercase if its general category type, provided by
	 * Character.getType(ch), is UPPERCASE_LETTER.
	 * 
	 * The following are examples of uppercase characters:
	 * <p>
	 * A B C D E F G H I J K L M N O P Q R S T U V W X Y Z
	 * <p>
	 * '\u00C0' '\u00C1' '\u00C2' '\u00C3' '\u00C4' '\u00C5' '\u00C6' '\u00C7'
	 * </p>
	 * <p>
	 * '\u00C8' '\u00C9' '\u00CA' '\u00CB' '\u00CC' '\u00CD' '\u00CE' '\u00CF'
	 * </p>
	 * <p>
	 * '\u00D0' '\u00D1' '\u00D2' '\u00D3' '\u00D4' '\u00D5' '\u00D6' '\u00D8'
	 * </p>
	 * <p>
	 * '\u00D9' '\u00DA' '\u00DB' '\u00DC' '\u00DD' '\u00DE'
	 * </p>
	 * </p>
	 * 
	 * Many other Unicode characters are uppercase too.
	 * 
	 * @param ch
	 *            the character to be tested.
	 * @return <code>true</code> if the character is Uppercase;
	 *         <code>false</code> otherwise.
	 */
	public static boolean isUpperCase(char ch) {

		if ((ch >= '\u00C0' && ch <= '\u00DE') || (ch >= 'A' && ch <= 'Z'))
			return true;
		return false;
	}

	/**
	 * Determines if the specified character is a digit.
	 * 
	 * A character is a digit if its general category type, provided by
	 * Character.getType(ch), is DECIMAL_DIGIT_NUMBER.
	 * 
	 * Some Unicode character ranges that contain digits:
	 * <p>
	 * '\u0030' through '\u0039', ISO-LATIN-1 digits ('0' through '9') '\u0660'
	 * through '\u0669', Arabic-Indic digits '\u06F0' through '\u06F9', Extended
	 * Arabic-Indic digits '\u0966' through '\u096F', Devanagari digits '\uFF10'
	 * through '\uFF19', Fullwidth digits
	 * </p>
	 * Many other character ranges contain digits as well.
	 * 
	 * @param ch
	 *            the character to be tested.
	 * @return <code>true</code> if the character is digit; <code>false</code>
	 *         otherwise.
	 */
	public static boolean isDigit(char ch) {
		return (ch >= '\u0030') && (ch <= '\u0039');
	}

	/**
	 * Converts the character argument to lowercase using case mapping
	 * information from the UnicodeData file.
	 * 
	 * Note that Character.isLowerCase(Character.toLowerCase(ch)) does not
	 * always return true for some ranges of characters, particularly those that
	 * are symbols or ideographs.
	 * 
	 * @param ch
	 *            the character to be converted.
	 * @return the lowercase equivalent of the character, if any; otherwise, the
	 *         character itself.
	 */
	public static char toLowerCase(char ch) {
		int i = (int) ch;

		if ((ch >= '\u0041') && (ch <= '\u005A'))
			return (char) (i + 32);
		else
			return ch;
	}

	/**
	 * Converts the character argument to uppercase using case mapping
	 * information from the UnicodeData file.
	 * 
	 * Note that Character.isUpperCase(Character.toUpperCase(ch)) does not
	 * always return true for some ranges of characters, particularly those that
	 * are symbols or ideographs.
	 * 
	 * @param ch
	 *            the character to be converted.
	 * @return the lowercase equivalent of the character, if any; otherwise, the
	 *         character itself.
	 */

	public static char toUpperCase(char ch) {
		int i = (int) ch;

		if ((ch >= '\u0061') && (ch <= '\u007A'))
			return (char) (i - 32);
		else
			return ch;
	}

	/**
	 * Returns the numeric value of the character ch in the specified radix.
	 * 
	 * If the radix is not in the range MIN_RADIX <= radix <= MAX_RADIX or if
	 * the value of ch is not a valid digit in the specified radix, -1 is
	 * returned. A character is a valid digit if at least one of the following
	 * is true:
	 * <p>
	 * <br>
	 * The method isDigit is true of the character and the Unicode decimal digit
	 * value of the character (or its single-character decomposition) is less
	 * than the specified radix. In this case the decimal digit value is
	 * returned.</br> <br>
	 * The character is one of the uppercase Latin letters 'A' through 'Z' and
	 * its code is less than radix + 'A' - 10. In this case, ch - 'A' + 10 is
	 * returned.</br> <br>
	 * The character is one of the lowercase Latin letters 'a' through 'z' and
	 * its code is less than radix + 'a' - 10. In this case, ch - 'a' + 10 is
	 * returned.</br>
	 * </p>
	 * 
	 * @param ch
	 *            the character to be converted.
	 * @return the numeric value represented by the character in the specified
	 *         radix.
	 */
	public static int digit(char ch, int radix) {
		if ((radix < MIN_RADIX) || (radix > MAX_RADIX))
			return -1;

		int i;
		if (isDigit(ch)) {
			i = (int) (ch - '\u0030');
			if ((i >= 0) && (i < radix))
				return i;
		}

		if (((ch >= 'A') && (ch <= 'Z'))
				&& ((int) ch < (radix + (int) ('A') - 10)))
			return (int) (ch - 'A') + 10;

		if (((ch >= 'a') && (ch <= 'z'))
				&& ((int) ch < (radix + (int) ('a') - 10))) {
			return (int) (ch - 'a') + 10;
		}

		return -1;
	}
}


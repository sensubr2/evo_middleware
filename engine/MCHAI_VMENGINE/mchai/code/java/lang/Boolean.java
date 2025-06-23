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
 * The Boolean class wraps a value of the primitive type boolean in an object.
 * 
 */

public final class Boolean extends Object {
  /**
   * The Class object representing the primitive type boolean.
   *
   */
  public static final Class	TYPE = Class.getPrimitiveClass("boolean");

	private boolean value;

	/**
	 * Allocates a Boolean object representing the value argument.
	 * 
	 * @param val
	 *            the value of the Boolean.
	 */
	public Boolean(boolean val) {
		this.value = val;
	}

	/**
	 * Returns <code>true</code> if and only if the argument is not null and
	 * is a Boolean object that represents the same boolean value as this
	 * object.
	 */
	public boolean equals(Object obj) {
		return (obj != null) && (obj instanceof Boolean)
				&& (((Boolean) obj).value == value);
	}

	/**
	 * Returns a String object representing this Boolean's value. If this object
	 * represents the value
	 * <code>true, a string equal to "true" is returned. Otherwise, a string equal to "false" is returned.
	 */
	public String toString() {
		return value ? "true" : "false";
	}

	/**
	 * Returns a hash code for this <code>Boolean</code> object.
	 */
	public int hashCode() {
		return value ? 1231 : 1237;
	}

	/**
	 * Returns the value of this <code>Boolean</code> object as a
	 * <code>boolean</code> primitive.
	 */
	public boolean booleanValue() {
		return value;
	}
}




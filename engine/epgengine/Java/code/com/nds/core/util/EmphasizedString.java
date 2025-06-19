/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.util									*
 *  File Name           :  EmphasizedString.java          						*
 *  Author              :  ashishg	                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to hold emphasis Strings utilities.	 		*                                                                            	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ashishg  $$Date:   Mar 19 2010 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.util;

public class EmphasizedString {

	/* Input string is not processed */
	private static final int NONE = 0;

	/**
	 * Input String is Mixed String.
	 */
	public static final int MIXED = 1;

	/**
	 * Input String is Emphasized String.
	 */
	public static final int EMPHASIZED = 2;

	/**
	 * Input String is Non Emphasized String.
	 */
	public static final int NON_EMPHASIZED = 3;

	/* Gives the short String */
	private String shortString;

	/* Gives the long String */
	private String longString;

	/* emphasised string object */
	private String emphasisedString;

	/* Input String type */
	private int type = NONE;

	/**
	 * Constructor create a new instance of a EmphasizedString using String. It
	 * will throw an exception if application pass null string.
	 */
	public EmphasizedString(String str) {
		if (str == null) {
			throw new IllegalArgumentException("Invalid String");
		}
		emphasisedString = str;
	}

	EmphasizedString(String str, int type) {
		emphasisedString = str;
		this.type = type;
	}

	/**
	 * This API uses DVB emphasis characters to return emphasized words only. <br>
	 * This API should ideally be used only if emphasis special characters are
	 * present in the source data. In single byte character table control code
	 * 0x86 in source data indicates start of short name and 0x87 indicates end
	 * of short name. In two byte character table control code 0xEO86 in source
	 * data indicates start of short name and 0xEO87 indicates end of short
	 * name. Following is an example of DVB string with emphasis characters
	 * [0x0086]Nat[0x0087]ional[0x0086]Geo[0x0087]graphic - Single byte
	 * [0xE086]Nat[0xE087]ional[0xE086]Geo[0xE087]graphic - Double byte
	 * 
	 * Invoking this API will return "NatGeo". if there are no emphasis
	 * character then this API will return null. But in case of input string is
	 * [0x0086][0x0087] or [0xE086][0xE087]it will return empty string.
	 * 
	 * If there are no emphasis characters in the source data. it will return
	 * NULL.
	 * 
	 * @see toLongString()
	 * @see getEmphasisedStringIterator()
	 * @return DVB short name.
	 */
	public String toShortString() {
		if (shortString == null) {
			final StringBuffer shortStrBuffer = new StringBuffer();
			int startIndex = 0;
			int endIndex = 0;
			boolean foundEmphasisedString = false;

			while (((startIndex = emphasisedString.indexOf(0x0086, startIndex)) >= 0)
					|| ((startIndex = emphasisedString.indexOf(0xE086,
							startIndex)) >= 0)) {
				if (((endIndex = emphasisedString.indexOf(0x0087, startIndex)) >= 0)
						|| ((endIndex = emphasisedString.indexOf(0xE087,
								startIndex)) >= 0)) {

					foundEmphasisedString = true;
					shortStrBuffer.append(emphasisedString.substring(
							startIndex + 1, endIndex));
					startIndex = endIndex + 1;
				} else {
					break;
				}
			}
			if ((shortStrBuffer.length() != 0)
					|| (foundEmphasisedString == true)) {
				shortString = shortStrBuffer.toString();
			}
		}
		return shortString;
	}

	/**
	 * This API returns the string after removing DVB emphasis characters. <br>
	 * This API should ideally be used only if emphasis special characters are
	 * present in the source data. In single byte character table control code
	 * 0x86 in source data indicates start of short name and 0x87 indicates end
	 * of short name. In two byte character table control code 0xEO86 in source
	 * data indicates start of short name and 0xEO87 indicates end of short
	 * name. Following is an example of DVB string with emphasis characters
	 * [0x0086]Nat[0x0087]ional[0x0086]Geo[0x0087]graphic. - Single byte
	 * [0xE086]Nat[0xE087]ional[0xE086]Geo[0xE087]graphic. - Double byte
	 * 
	 * Invoking this API will remove emphasis characters and return long name"
	 * National Geographic".
	 * 
	 * If there are no emphasis characters in the source data. it will return
	 * original source data.
	 * 
	 * @see toShortString()
	 * @see getEmphasisedStringIterator()
	 * @return DVB long name.
	 */
	public String toLongString() {
		if (longString == null) {
			final StringBuffer longStrBuffer = new StringBuffer();
			char character;
			int startIndex = 0;
			int strLength = 0;

			strLength = emphasisedString.length();
			while (startIndex < strLength) {
				character = emphasisedString.charAt(startIndex);
				if (character != 0x0086 && character != 0x0087
						&& character != 0xE086 && character != 0xE087) {
					longStrBuffer.append(character);
				}
				++startIndex;
			}
			longString = longStrBuffer.toString();
		}
		return longString;
	}

	/* method to find the type of string */
	private void updateType() {
		boolean foundEmphasisedString = false;
		boolean foundRegularString = false;
		char character;
		int index = 0;
		final int length = emphasisedString.length();
		if (length != 0) {
			while (index < length) {
				character = emphasisedString.charAt(index);
				if (character == 0x86) {
					foundEmphasisedString = true;
					while ((++index < length)
							&& ((character = emphasisedString.charAt(index)) != 0x87)) {
						;
					}
				} else {
					foundRegularString = true;
				}
				++index;
			}
			if (foundEmphasisedString && foundRegularString) {
				this.type = MIXED;
			} else {
				if (foundEmphasisedString) {
					this.type = EMPHASIZED;
				}
				if (foundRegularString) {
					this.type = NON_EMPHASIZED;
				}
			}
		} else {
			this.type = NON_EMPHASIZED;
		}
	}

	/**
	 * Application can call this method to know the type of string.<br>
	 * 
	 * @return {@link #MIXED} in case of Mixed string. {@link #EMPHASIZED} in
	 *         case of Emphasised string. {@link #NON_EMPHASIZED} in case of Non
	 *         Emphasized string.
	 */
	public int getType() {
		if (this.type == NONE) {
			updateType();
		}
		return this.type;
	}

	/**
	 * This API returns an iterator that can split DVB string based on emphasis
	 * characters. <br>
	 * This API should ideally be used only if emphasis special characters are
	 * present in the source data. Character 0x86 in source data indicates start
	 * of emphasis characters and 0x87 indicates end of the same. Following is
	 * an example of DVB string with emphasis characters [0x86]Nat[0x87]ional
	 * [0x86]Geo[0x87]graphic
	 * 
	 * Invoking this API will return an iterator. Calling iterator.next()
	 * multiple times for the specified string above shall return emphasized
	 * string objects "Nat", "ional ", "Geo" and "graphic".
	 * 
	 * @see #toShortString
	 * @see #toLongString
	 * @return An iterator that returns emphasized string objects split using
	 *         DVB emphasis characters.
	 */
	public EmphasizedStringIterator getEmphasisedStringIterator() {
		return new EmphasizedStringIterator(emphasisedString);
	}

	/**
	 * Application call this method to get the string.
	 * 
	 * @return String object for this object.
	 */
	public String toString() {
		return emphasisedString;
	}

}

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
 *  Task/Module Name    :  com.nds.epg.appbase							*
 *  File Name           :  DVBString.java               						*
 *  Author              :  Rajesh Jain                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with String and Language type of that String          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   rajeshj  $$Date:   Jan 30 2008 23:11:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.appbase;

/**
 * <p>
 * <code>DVBString</code> is an interface works as adapter that will provide the string with the language type of the String.
 * </p>
 * 
 * <p>
 * <code>DVBString</code>Implements the <code>DVBEvent</code>interface .
 * </p>
 */


public interface DVBString {

	/*These are the DVB Language type that a string can have*/
	int DVB_CHARSET_ANSI = 0x00;
	int DVB_CHARSET_CYRILLIC = 0x01;
	int DVB_CHARSET_ARABIC = 0x02;
	int DVB_CHARSET_GREEK = 0x03;
	int DVB_CHARSET_HEBREW	= 0x04;
	int DVB_CHARSET_LATIN5 = 0x05;
	int DVB_CHARSET_8859 = 0x10;
	int DVB_CHARSET_UNICODE  = 0x11;
	int DVB_CHARSET_GB2312 = 0x13;

	/**
	 * Gets the String set from other modules.
	 * 
	 * @return String
	 */
	public String getString();

	/**
	 * This API uses DVB emphasis characters to return emphasised words only.
	 * This API should ideally be used only if emphasis special characters
	 * are present in the source data. In single byte character table control code 
	 * 0x86 in source data indicates start of short name and 0x87 indicates end of
	 * short name. In two byte character table control code 0xEO86 in source data
	 * indicates start of short name and 0xEO87 indicates end of short
	 * name.
	 * Following is an example of DVB string with emphasis characters
	 * [0x0086]Nat[0x0087]ional [0x0086]Geo[0x0087]graphic  - Single byte
	 * [0xE086]Nat[0xEO87]ional [0xEO86]Geo[0xEO87]graphic  - Double byte
	 * 
	 * Invoking this API will return "NatGeo".
	 * 
	 * @return DVB short name.
	 * @see toLongString().
	 */
	public String toShortString();

	/**
	 * This API returns the string after removing DVB emphasis characters. This
	 * API should ideally be used only if emphasis special characters are
	 * present in the source data. In single byte character table control code 
	 * 0x86 in source data indicates start of short name and 0x87 indicates end of
	 * short name. In two byte character table control code 0xEO86 in source data
	 * indicates start of short name and 0xEO87 indicates end of short
	 * name. 
	 * Following is an example of DVB string with emphasis characters
	 * [0x0086]Nat[0x0087]ional[0x0086]Geo[0x0087]graphic.  - Single byte
	 * [0x0086]Nat[0x0087]ional[0x0086]Geo[0x0087]graphic.  - Double byte
	 * 
	 * Invoking this API will remove emphasis characters and return long name"
	 * National Geographic".
	 * 
	 * @return DVB long name.
	 * @see toShortString().
	 */
	public String toLongString();

	/**
	 * Method gives the DVB characterset of the string associated with this
	 * object like DVB_CHARSET_ANSI,DVB_CHARSET_UNICODE
	 * 
	 * @return int DVB character set
	 */
	public int getDVBCharacterSet();
}

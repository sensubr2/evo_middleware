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
 *  Task/Module Name    :  com.nds.epg.appbase									*
 *  File Name           :  DVBLanguageType.java               					*
 *  Author              :  SHIV KEDIA	                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface that have differebt DVB language Type		*
 *                      :                                                      	*
 ****************************************************************************** */

package com.nds.epg.appbase;

/**
 * <p>
 * <code>DVBLanguageType</code> is an interface provides the different DVB
 * language type for DVB encoding.
 * </p>
 */

public interface DVBLanguageType {

	/* These are the DVB Language type that a DVB string can have */

	public static final byte DVB_CHARSET_ANSI = 0x00;

	/**
	 * Digital Video Broadcasting(DVB) cyrillic prefix
	 */
	public static final byte DVB_CHARSET_CYRILLIC = 0x01;

	/**
	 * Digital Video Broadcasting(DVB) arabic prefix
	 */
	public static final byte DVB_CHARSET_ARABIC = 0x02;

	/**
	 * Digital Video Broadcasting(DVB) greek prefix
	 */
	public static final byte DVB_CHARSET_GREEK = 0x03;

	/**
	 * Digital Video Broadcasting(DVB) hebrew prefix
	 */
	public static final byte DVB_CHARSET_HEBREW = 0x04;

	/**
	 * Digital Video Broadcasting(DVB) latin5 prefix
	 */
	public static final byte DVB_CHARSET_LATIN5 = 0x05;

	/**
	 * Digital Video Broadcasting(DVB) latin6 prefix
	 */
	public static final byte DVB_CHARSET_LATIN6 = 0x06;

	/**
	 * Digital Video Broadcasting(DVB) Thai prefix
	 */
	public static final byte DVB_CHARSET_THAI = 0x07;

	/**
	 * Digital Video Broadcasting(DVB) Indian prefix
	 */
	public static final byte DVB_CHARSET_INDIAN = 0x08;

	/**
	 * Digital Video Broadcasting(DVB) latin7 prefix
	 */
	public static final byte DVB_CHARSET_LATIN7 = 0x09;

	/**
	 * Digital Video Broadcasting(DVB) Celtic prefix
	 */
	public static final byte DVB_CHARSET_CELTIC = 0x0A;

	/**
	 * Digital Video Broadcasting(DVB) latin9 prefix
	 */
	public static final byte DVB_CHARSET_LATIN9 = 0x0B;

	/**
	 * Digital Video Broadcasting(DVB) prefix extension. Extended 8859 is used
	 * to get at the following tables: 10 (Latin 6) 11 (Thai) 13 (Latin 7) 14
	 * (Latin 8) 15 (Latin 9)
	 */
	public static final byte DVB_CHARSET_8859_EXT = 0x10;

	/**
	 * Digital Video Broadcasting(DVB) Unicode Prefix
	 */
	public static final byte DVB_CHARSET_UNICODE = 0x11;

	/**
	 * Digital Video Broadcasting(DVB) Korean prefix
	 */
	public static final byte DVB_CHARSET_KOREAN = 0x12;

	/**
	 * Digital Video Broadcasting(DVB) GB2312 prefix
	 */
	public static final byte DVB_CHARSET_GB2312 = 0x13;

	/**
	 * Digital Video Broadcasting(DVB) Big 5 Traditional chinese prefix
	 */
	public static final byte BIG5_TRADITIONAL_CHINESE = 0x14;

	/**
	 * Digital Video Broadcasting(DVB) UTF8 prefix
	 */
	public static final byte DVB_CHARSET_UTF8 = 0x15;
}


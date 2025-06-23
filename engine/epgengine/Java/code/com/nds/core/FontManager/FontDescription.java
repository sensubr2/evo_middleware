/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  FontDescription object implementation
*  File Name           :  FontDescription.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Jan 06 2003 11:05:16  $
*
******************************************************************************/

package com.nds.core.FontManager;

/**
 * Instances of <code>FontDescription</code> describe a particular registered
 * Font within the system.
 *
 * <p><code>java.util.Enumeration</code> is implemented to handle lists of fonts,
 * such as that returned by <code>FontManager.getRegisteredFontList</code>. Any list
 * should be considered as invalid, if any new font has been registered.</p>
 *
 * <p>Attempts to query an invalid instance of this object will raise a <code>FontDescriptionUnavailableException</code> exception.</p>
 */
public abstract
class FontDescription implements java.util.Enumeration
{

	/** Describes a font's character set as ANSI */
	public static final int CHARSET_ANSI				=	0;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/** Describes a font's character set as CYRILLIC */
	public static final int CHARSET_CYRILLIC			=	1;
	/** Describes a font's character set as ARABIC */
	public static final int CHARSET_ARABIC				=	2;
	/** Describes a font's character set as GREEK */
	public static final int CHARSET_GREEK				=	3;
	/** Describes a font's character set as HEBREW */
	public static final int CHARSET_HEBREW				=	4;
	/** Describes a font's character set as LATIN-5 */
	public static final int CHARSET_LATIN5				=	5;
	/** Describes a font's character set as 8859 */
	public static final int CHARSET_8859				=	0x010;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/** Describes a font's character set as UNICODE */
	public static final int CHARSET_UNICODE				=	0x011;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/** Describes a font's character set as GB2312 */
	public static final int CHARSET_GB2312				=	0x013;
	/** Describes a font's character set as REVERSED HEBREW */
	public static final int CHARSET_REVERSED_HEBREW		=	0x09F;
	
	/** Describes a font's character set as LATIN-6 */
	public static final int CHARSET_LATIN6 				= 	0x06;
	/** Describes a font's character set as THAI */
	public static final int CHARSET_THAI 				= 	0x07;
	/** Describes a font's character set as INDIAN */
	public static final int CHARSET_INDIAN 				= 	0x08;
	/** Describes a font's character set as LATIN-7 */
	public static final int CHARSET_LATIN7 				= 	0x09;
	/** Describes a font's character set as CELTIC */
	public static final int CHARSET_CELTIC 				= 	0x0A;
	/** Describes a font's character set as LATIN-9 */
	public static final int CHARSET_LATIN9 				= 	0x0B;
	/** Describes a font's character set as KOREAN */
	public static final int CHARSET_KOREAN 				= 	0x12;
	/** Describes a font's character set as TRADITIONAL CHINESE */
	public static final int BIG5_TRADITIONAL_CHINESE 	= 	0x14;
	/** Describes a font's character set as UTF8 */
	public static final int CHARSET_UTF8 				= 	0x15;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/** FontFusion engine will be used to decode the font */
	public static final int FFS_FONT_ENGINE			=	2;
	/** SinoType engine will be used to decode the font */
	public static final int SINOTYPE_FONT_ENGINE	=	4;
	/** BORAZONE engine will be used to decode the font */
	public static final int BORAZONE_FONT_ENGINE	=	5;
	/** PANORAMA engine will be used to decode the font */
	public static final int PANORAMA_FONT_ENGINE	=	6;
	/** Dummy - cannot instantiate this class directly */
	
	FontDescription() {
		/* Default Constructor */
	}

	/**
	 * Get the font's face name for this instance.
	 * @return Font String.
	 * @throws FontDescriptionUnavailableException when data is not available.
	 */
	public abstract String		getName();

	/**
	 * Get the pointsize associated with this instance. Pointsizes of zero (0) indicate a
	 * scalable font.
	 *
	 * @returns point size of this font.
	 * @throws FontDescriptionUnavailableException when data is not available.
	 */
	public abstract int			getPointSize();

	/**
	 * Get the character set associated with this instance.
	 *
	 * @returns CHARSET_xxx constant associated with this instance.
	 * @throws FontDescriptionUnavailableException when data is not available.
	 */
	public abstract int			getCharSet();

	/**
	 * Check to see if there are more description objects in this enumeration.
	 * @see FontManager#getRegisteredFontList
	 */
	public abstract boolean		hasMoreElements();

	/**
	 * Get the next (if any) description object in this enumeration.
	 * @see FontManager#getRegisteredFontList
	 */
	public abstract Object		nextElement();

	/**
	 * Get a human readable string representation of this font description.
	 *
	 * @returns Printable string representation of this font description.
	 * @throws FontDescriptionUnavailableException when data is not available.
	 */
	public
	String toString()
	{
		String cs;
		final int c = getCharSet();
		switch( c )
		{
		case CHARSET_ANSI:		cs = "ANSI";		break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
		case CHARSET_CYRILLIC:	cs = "CYRILLIC";	break;
		case CHARSET_ARABIC:	cs = "ARABIC";		break;
		case CHARSET_GREEK:		cs = "GREEK";		break;
		case CHARSET_HEBREW:	cs = "HEBREW";		break;
		case CHARSET_LATIN5:	cs = "LATIN5";		break;
		case CHARSET_8859:		cs = "8859";		break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
		case CHARSET_UNICODE:	cs = "UNICODE";		break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
		case CHARSET_GB2312:	cs = "GB2312";		break;
		case CHARSET_REVERSED_HEBREW: cs = "REVERSE-HEBREW"; break;
		case CHARSET_LATIN6:	cs = "LATIN6";		break;
		case CHARSET_THAI:		cs = "THAI";		break;
		case CHARSET_INDIAN:	cs = "INDIAN";		break;
		case CHARSET_LATIN7:	cs = "LATIN7";		break;
		case CHARSET_CELTIC:	cs = "CELTIC";		break;
		case CHARSET_LATIN9:	cs = "LATIN9";		break;
		case CHARSET_KOREAN:	cs = "KOREAN";		break;
		case BIG5_TRADITIONAL_CHINESE: cs = "TRADITIONAL_CHINESE";		break;
		case CHARSET_UTF8:		cs = "UTF8";		break;			
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

		default:	cs = "<unknown[" + c + "]>";	break;
		}
		return getName() + ". PointSize = " + getPointSize() + ", Charset = " + cs;
	}

}

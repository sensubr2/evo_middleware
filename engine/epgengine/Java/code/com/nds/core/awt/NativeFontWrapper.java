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
*  Task/Module Name    :  com.nds.core.awt.NativeFontWrapper object implementation
*  File Name           :  NativeFontWrapper.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   CoulS  $$Date:   Sep 12 2002 09:25:22  $
*
******************************************************************************/

package com.nds.core.awt;

/**
 * This class implements code necessary for AWT Font handling.
 *
 * <p>This is a porting interface - user applications should not call directly
 * any methods in this class</p>
 */

public final
class NativeFontWrapper
{
	private
	com.nds.core.daVinci.Font	davinciFont		=	null;

	private
	java.awt.Font				awtFont			=	null;

	private static native
	NativeFontWrapper	getNativeFontWrapperFromAWTFont( java.awt.Font f );

	/* package level privilige */
	static
	java.awt.FontMetrics getFontMetricsFromAWTFont( java.awt.Font f )
	{
		NativeFontWrapper e = null;
		java.awt.FontMetrics rc = null;

		if ( f != null )
		{
			e = getNativeFontWrapperFromAWTFont( f );
			if ( e!= null )
			{
				rc = e.getFontMetrics();
			}
		}
		return rc;
	}

	/* package level privilige */
	static
	com.nds.core.daVinci.Font getNativeFontReference( java.awt.Font f )
	{
		com.nds.core.daVinci.Font	rc	=	null;
		NativeFontWrapper e				=	null;

		if ( f!=null )
		{
			e = getNativeFontWrapperFromAWTFont( f );
			if ( e != null )
			{
				rc = e.davinciFont;
			}
		}

		return rc;
	}

	private
	java.awt.FontMetrics getFontMetrics()
	{
		return new InternalFontMetrics( awtFont );
	}

	private
	class InternalFontMetrics extends java.awt.FontMetrics
	{
		InternalFontMetrics( java.awt.Font font )
		{
			super( font );
		}

	    public
		int charWidth(char ch)
		{
			if ( davinciFont == null ) return -1;
			return davinciFont.charWidth( ch );
	    }

	    public	/* overloaded from FontMetrics */
		int stringWidth(String str)
		{
			if ( davinciFont == null ) return -1;
			return davinciFont.stringWidth( str );
		}

		public					/* overload from FontMetrics */
		int getLeading()
		{
			return davinciFont.getLeading();
	    }

		public
		int getAscent()
		{
			return davinciFont.getAscent();
	    }

		public
		int getDescent()
		{
			return davinciFont.getDescent();
	    }

	}

	private
	class InternalLineMetrics extends java.awt.font.LineMetrics
	{
		private
		String		string		=	null;

		public
		InternalLineMetrics( String str )
		{
			string = str;
		}

	    public
		int getNumChars()
		{
			return string.length();
		}

		public
		int getBaseLineIndex()
		{
			return java.awt.Font.ROMAN_BASELINE;
		}
	}

	public
	NativeFontWrapper( String name, int size, java.awt.Font fontObject )
	{
		awtFont = fontObject;
		davinciFont = new com.nds.core.daVinci.Font( name, size );
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
		davinciFont.setEdgeAlgorithm(0);	/* use custom Core rendering when set */
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	}

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	public
	void setBold()
	{
		davinciFont.setBold();
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	public
	void setItalic()
	{
		davinciFont.setItalic();
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	public
	void setSize( int size )
	{
		davinciFont.setSize( size );
	}

	public
	int getHeight()
	{
		return davinciFont.getLeading()+davinciFont.getAscent()+davinciFont.getDescent();
	}

	public
	java.awt.font.LineMetrics getLineMetrics( String str )
	{
		return new InternalLineMetrics( str );
	}

	public
	void dispose()
	{
		davinciFont.dispose();
	}

}

